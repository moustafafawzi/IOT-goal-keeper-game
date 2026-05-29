// game.h
// Bevat alle definities, types en prototypes voor het voetbalspelletje.
// Keeper beweegt via SW1/SW2. Bal wordt geschoten vanuit random positie.
// Reddingen worden via MQTT gepubliceerd.

#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <stdbool.h>

// ---------------------------------------------------------------------------
// Schermafmetingen (afgeleid van OLED-definities)
// ---------------------------------------------------------------------------
#define GAME_SCREEN_WIDTH       128
#define GAME_SCREEN_HEIGHT      64
#define GAME_NUMBER_OF_PAGES    8       // 1 page = 8 pixels hoog

// ---------------------------------------------------------------------------
// Keeper-instellingen
// ---------------------------------------------------------------------------
#define KEEPER_X                10      // Vaste X-positie van de keeper (pixels van links)
#define KEEPER_HEIGHT           16      // Hoogte van de keeper in pixels
#define KEEPER_WIDTH            3       // Breedte van de keeper in pixels
#define KEEPER_STEP             4       // Aantal pixels per beweging omhoog/omlaag
#define KEEPER_MIN_Y            0       // Bovengrens van het scherm
#define KEEPER_MAX_Y            (GAME_SCREEN_HEIGHT - KEEPER_HEIGHT)  // Ondergrens

// ---------------------------------------------------------------------------
// Bal-instellingen
// ---------------------------------------------------------------------------
#define BALL_START_X            120     // Startpositie bal (rechts = kant van het doel)
#define BALL_RADIUS             2       // "Straal" van de bal in pixels
#define BALL_SPEED_X            8       // Horizontale snelheid (pixels per frame)
#define BALL_SPEED_Y_MAX        8       // Maximale verticale snelheid

// ---------------------------------------------------------------------------
// Doel-instellingen
// ---------------------------------------------------------------------------
#define GOAL_X                  122     // X-positie van de doelpaal (rechts)
#define GOAL_TOP                16      // Bovenste rand van het doel (pixels van boven)
#define GOAL_BOTTOM             48      // Onderste rand van het doel (pixels van boven)
#define GOAL_WIDTH              6       // Breedte van de doelpaal (pixels)

// ---------------------------------------------------------------------------
// Framevertraging (in ms) — bepaalt de spelsnelheid
// ---------------------------------------------------------------------------
#define GAME_FRAME_DELAY_MS     15      // ~50 frames per seconde

// ---------------------------------------------------------------------------
// Struct die de toestand van het spel bijhoudt
// ---------------------------------------------------------------------------
typedef struct
{
    // Keeper
    int8_t  keeperY;            // Y-positie van de bovenkant van de keeper

    // Bal
    int16_t  ballX;              // X-positie van de bal
    int16_t  ballY;              // Y-positie van de bal
    int16_t  ballDX;             // Horizontale snelheidscomponent (negatief = naar links)
    int16_t  ballDY;             // Verticale snelheidscomponent

    // Score
    uint16_t saves;             // Aantal reddingen

    // Spelstatus
    bool    goalScored;         // True als er zojuist een goal gescoord is
    uint8_t goalDisplayTimer;   // Teller om "GOAL!" even op het scherm te houden
	
		// Pauze
		bool paused;
} GameState;

// ---------------------------------------------------------------------------
// Publieke functieprototypes
// ---------------------------------------------------------------------------

/**
 * @brief  Initialiseert de spelstatus. Roep op bij opstarten en na elke goal.
 * @param  state  Pointer naar de te initialiseren GameState.
 */
void Game_Init(GameState* state);

/**
 * @brief  Verwerkt één frame van het spel:
 *         - Leest knoppen
 *         - Beweegt de bal
 *         - Detecteert redding of goal
 *         - Tekent het scherm
 * @param  state  Pointer naar de huidige GameState.
 */
void Game_Update(GameState* state);

/**
 * @brief  Tekent de volledige spelscène op het OLED-scherm.
 * @param  state  Pointer naar de huidige GameState.
 */
void Game_Draw(GameState* state);

/**
 * @brief  Publiceert de huidige score via MQTT.
 * @param  saves  Het huidige aantal reddingen.
 */
void Game_PublishScore(uint16_t saves);

/**
 * @brief  Genereert een pseudo-willekeurig getal op basis van de SysTick-teller.
 * @return Pseudo-willekeurig getal (uint32_t).
 */
uint32_t Game_Random(void);

#endif // GAME_H