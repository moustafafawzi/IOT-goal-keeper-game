// game.c
#include "game.h"
#include "oled.h"
#include "i2c1.h"
#include "buttons.h"
#include "usart2.h"
#include "esp32c3.h"
#include "wifi.h"
#include "main.h"
#include "stdio.h"
#include "string.h"

extern volatile uint32_t ticks;
extern volatile CircularBuffer circularBuffer;

// ---------------------------------------------------------------------------
// Pseudo-willekeurig getal genereren.
// ---------------------------------------------------------------------------
uint32_t Game_Random(void)
{
    static uint32_t seed = 12345;
    seed = seed * 1664525UL + 1013904223UL + ticks;
    return seed;
}

// ---------------------------------------------------------------------------
// Nieuwe bal initialiseren vanuit het doel.
// ---------------------------------------------------------------------------
static void Game_NewBall(GameState* state)
{
    state->ballX  = BALL_START_X;
    state->ballY  = GOAL_TOP + (int16_t)(Game_Random() % (GOAL_BOTTOM - GOAL_TOP));
    state->ballDX = -BALL_SPEED_X;
    int16_t dy    = (int16_t)(Game_Random() % (2 * BALL_SPEED_Y_MAX + 1)) - BALL_SPEED_Y_MAX;
    if (dy == 0) dy = 1;
    state->ballDY = dy;
}

// ---------------------------------------------------------------------------
// Spelstatus initialiseren.
// ---------------------------------------------------------------------------
void Game_Init(GameState* state)
{
    // Keeper in het midden starten.
    state->keeperY = (GAME_SCREEN_HEIGHT / 2) - (KEEPER_HEIGHT / 2);

    // Bal initialiseren.
    Game_NewBall(state);

    // Score en status.
    state->saves            = 0;
    state->goalScored       = false;
    state->goalDisplayTimer = 0;
    state->paused           = false;

    // Scherm wissen.
    OLED_FillScreen(0x00);
}

// ---------------------------------------------------------------------------
// Score publiceren via MQTT en PuTTY.
// ---------------------------------------------------------------------------
void Game_PublishScore(uint16_t saves)
{
    char payload[32];
    char debug[48];

    // JSON payload opstellen en via MQTT publiceren.
    sprintf(payload, "{\"saves\":%d}", saves);
    MqttPublish(MQTT_PUB_TOPIC, payload, 0, 0);

    // Buffer leegmaken na publicatie zodat speldata niet verstoord wordt.
    InitCircularBuffer(&circularBuffer);

    // Score via PuTTY tonen.
    sprintf(debug, "Redding! Totaal: %d saves\r\n", saves);
    StringToUsart2(debug);
}

// ---------------------------------------------------------------------------
// Één frame verwerken.
// ---------------------------------------------------------------------------
void Game_Update(GameState* state)
{
    // ------------------------------------------------------------------
    // 0. Pauze toggle via User Button.
    // ------------------------------------------------------------------
    if (UserButtonActive())
    {
        state->paused = !state->paused;

        if (state->paused)
        {
            OLED_StringToPage("  GEPAUZEERD    ", 3, true);
            StringToUsart2("Spel gepauzeerd.\r\n");
        }
        else
        {
            OLED_FillScreen(0x00);
            StringToUsart2("Spel hervat.\r\n");
        }

        // Wachten tot knop losgelaten is.
        while (UserButtonActive());
        WaitForMs(50);
    }

    // Bij pauze: niets doen.
    if (state->paused)
    {
        WaitForMs(GAME_FRAME_DELAY_MS);
        return;
    }

    // ------------------------------------------------------------------
    // 1. Keeper bewegen via SW1 (omhoog) en SW2 (omlaag).
    // ------------------------------------------------------------------
    if (SW1Active())
    {
        state->keeperY -= KEEPER_STEP;
        if (state->keeperY < KEEPER_MIN_Y)
            state->keeperY = KEEPER_MIN_Y;
    }
    if (SW2Active())
    {
        state->keeperY += KEEPER_STEP;
        if (state->keeperY > KEEPER_MAX_Y)
            state->keeperY = KEEPER_MAX_Y;
    }

    // ------------------------------------------------------------------
    // 2. Bal bewegen (enkel als er geen goal bezig is).
    // ------------------------------------------------------------------
    if (!state->goalScored)
    {
        int16_t prevBallX = state->ballX;   // Vorige X-positie bijhouden voor tunneling fix.

        state->ballX += state->ballDX;
        state->ballY += state->ballDY;

        // Stuiteren op boven- en onderkant.
        if (state->ballY <= 0)
        {
            state->ballY  = 0;
            state->ballDY = -state->ballDY;
        }
        if (state->ballY >= GAME_SCREEN_HEIGHT - 1)
        {
            state->ballY  = GAME_SCREEN_HEIGHT - 1;
            state->ballDY = -state->ballDY;
        }

        // --------------------------------------------------------------
        // 3. Collision detection met tunneling fix.
        //    Vergelijk vorige én huidige X-positie zodat de bal niet
        //    door de keeper kan springen bij hoge snelheid.
        // --------------------------------------------------------------
        if ((prevBallX > KEEPER_X + KEEPER_WIDTH) &&
            (state->ballX <= KEEPER_X + KEEPER_WIDTH) &&
            (state->ballY >= state->keeperY) &&
            (state->ballY <= state->keeperY + KEEPER_HEIGHT))
        {
            // Redding!
            state->ballDX = -state->ballDX;
            state->ballX  = KEEPER_X + KEEPER_WIDTH + 1;
            state->saves++;

            // Score publiceren via MQTT en PuTTY.
            Game_PublishScore(state->saves);
        }

        // --------------------------------------------------------------
        // 4. Bal passeert de keeper ? GOAL!
        // --------------------------------------------------------------
        if (state->ballX < KEEPER_X - BALL_RADIUS)
        {
            state->goalScored       = true;
            state->goalDisplayTimer = 50;
            StringToUsart2("GOAL! Nieuwe bal wordt geschoten.\r\n");
        }

        // --------------------------------------------------------------
        // 5. Bal verdwijnt rechts ? nieuwe bal schieten.
        // --------------------------------------------------------------
        if (state->ballX > GAME_SCREEN_WIDTH)
            Game_NewBall(state);
    }
    else
    {
        // ------------------------------------------------------------------
        // Goal-timer aftellen. Na afloop nieuwe bal schieten.
        // ------------------------------------------------------------------
        if (state->goalDisplayTimer > 0)
            state->goalDisplayTimer--;
        else
        {
            state->goalScored = false;
            Game_NewBall(state);
        }
    }

    // ------------------------------------------------------------------
    // 6. Scherm tekenen.
    // ------------------------------------------------------------------
    Game_Draw(state);

    // ------------------------------------------------------------------
    // 7. Framevertraging.
    // ------------------------------------------------------------------
    WaitForMs(GAME_FRAME_DELAY_MS);
}

// ---------------------------------------------------------------------------
// Spelscène tekenen op het OLED-scherm.
// ---------------------------------------------------------------------------
void Game_Draw(GameState* state)
{
    uint8_t page;
    uint8_t frameBuffer[GAME_SCREEN_WIDTH];

    for (page = 0; page < GAME_NUMBER_OF_PAGES; page++)
    {
        int16_t pageTop    = page * 8;
        int16_t pageBottom = pageTop + 7;

        memset(frameBuffer, 0x00, GAME_SCREEN_WIDTH);

        // Bovenste doelpaal.
        if (GOAL_TOP >= pageTop && GOAL_TOP <= pageBottom)
        {
            uint8_t bit = GOAL_TOP - pageTop;
            uint8_t col;
            for (col = GOAL_X; col < GAME_SCREEN_WIDTH; col++)
                frameBuffer[col] |= (1 << bit);
        }

        // Onderste doelpaal.
        if (GOAL_BOTTOM >= pageTop && GOAL_BOTTOM <= pageBottom)
        {
            uint8_t bit = GOAL_BOTTOM - pageTop;
            uint8_t col;
            for (col = GOAL_X; col < GAME_SCREEN_WIDTH; col++)
                frameBuffer[col] |= (1 << bit);
        }

        // Rechter doelrand (verticale lijn).
        int16_t px;
        for (px = pageTop; px <= pageBottom; px++)
        {
            if (px >= GOAL_TOP && px <= GOAL_BOTTOM)
                frameBuffer[GAME_SCREEN_WIDTH - 1] |= (1 << (px - pageTop));
        }

        // Keeper tekenen.
        for (px = pageTop; px <= pageBottom; px++)
        {
            if (px >= state->keeperY && px < state->keeperY + KEEPER_HEIGHT)
            {
                uint8_t bit = px - pageTop;
                uint8_t w;
                for (w = 0; w < KEEPER_WIDTH; w++)
                {
                    if (KEEPER_X + w < GAME_SCREEN_WIDTH)
                        frameBuffer[KEEPER_X + w] |= (1 << bit);
                }
            }
        }

        // Bal tekenen.
        if (!state->goalScored)
        {
            int16_t dy;
            for (dy = -BALL_RADIUS; dy <= BALL_RADIUS; dy++)
            {
                int16_t py = state->ballY + dy;
                if (py >= pageTop && py <= pageBottom && py >= 0)
                {
                    uint8_t bit = (uint8_t)(py - pageTop);
                    int16_t dx;
                    for (dx = -BALL_RADIUS; dx <= BALL_RADIUS; dx++)
                    {
                        int16_t bx = state->ballX + dx;
                        if (bx >= 0 && bx < GAME_SCREEN_WIDTH)
                            frameBuffer[(uint8_t)bx] |= (1 << bit);
                    }
                }
            }
        }

        // Page verzenden naar OLED.
        OLED_SetPageStartAddress(page);
        OLED_SetColumnStartAddress(0);

        uint8_t i2cData[GAME_SCREEN_WIDTH + 1];
        i2cData[0] = OLED_DATA_CONTROL_BYTE;
        memcpy(&i2cData[1], frameBuffer, GAME_SCREEN_WIDTH);
        I2C1WriteArray(OLED_SSD1306_ADDRESS, i2cData, GAME_SCREEN_WIDTH + 1);
    }

    // Score tonen op bovenste lijn.
    char scoreText[32];
    sprintf(scoreText, "Saves: %d", state->saves);
    OLED_StringToPage(scoreText, 0, true);

    // GOAL! tonen indien van toepassing.
    if (state->goalScored)
        OLED_StringToPage("    GOAL!       ", 3, true);
}