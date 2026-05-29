// main.c
// Hoofdbestand voor het voetbalspelletje op de STM32F091RC.
// Initialiseert alle randapparatuur, verbindt met WiFi en MQTT,
// en start daarna de spellus.
//
// Opstartsequentie gebaseerd op het voorbeeld van de docent:
// - State machine in USART1 interrupt voor betrouwbare ontvangst.
// - Wachten op "ready\r\n" na reset in plaats van vaste wachttijd.
// - Eerst AT sturen om te controleren of de ESP32 reageert.

#include "stm32f091xc.h"
#include "stdio.h"
#include "stdbool.h"
#include "leds.h"
#include "buttons.h"
#include "usart1.h"
#include "usart2.h"
#include "i2c1.h"
#include "oled.h"
#include "circularBuffer.h"
#include "esp32c3.h"
#include "wifi.h"
#include "game.h"
#include "main.h"

// ---------------------------------------------------------------------------
// Globale variabelen.
// ---------------------------------------------------------------------------
extern volatile CircularBuffer circularBuffer;
volatile uint32_t ticks = 0;
static GameState gameState;

// ---------------------------------------------------------------------------
// Entry point.
// ---------------------------------------------------------------------------
int main(void)
{
    // Randapparatuur initialiseren.
    SystemClock_Config();
    InitButtons();
    InitLeds();
    InitUsart2(9600);
    InitUsart1(115200);
    InitI2C1();
    OLED_Init();

    StringToUsart2("=== Voetbalspelletje ===\r\n");
    OLED_FillScreen(0x00);

    // ------------------------------------------------------------------
    // Stap 1: Circulaire buffer initialiseren.
    // ------------------------------------------------------------------
    if(InitCircularBuffer(&circularBuffer) != initSucceeded)
        StringToUsart2("Initialisatie circulaire buffer mislukt!\r\n");

    // ------------------------------------------------------------------
    // Stap 2: Even wachten zodat ESP32 kan opstarten na power-on.
    // ------------------------------------------------------------------
    WaitForMs(1000);

    // ------------------------------------------------------------------
    // Stap 3: Controleren of ESP32 reageert via AT commando.
    // ------------------------------------------------------------------
    StringToUsart2("ESP32 controleren...\r\n");
    OLED_StringToPage("ESP32 testen... ", 3, true);
    StringToUsart1("AT\r\n");
    while(!LookForString1(&circularBuffer, "OK\r\n"));
    StringToUsart2("ESP32 reageert!\r\n");

    // ------------------------------------------------------------------
    // Stap 4: ESP32 resetten en wachten op "ready\r\n".
    //         De docent wacht op "ready\r\n" in plaats van een vaste
    //         wachttijd — dit is betrouwbaarder.
    // ------------------------------------------------------------------
    StringToUsart2("ESP32 resetten...\r\n");
    OLED_StringToPage("ESP32 resetten..", 3, true);
    StringToUsart1("AT+RST\r\n");
    while(!LookForString1(&circularBuffer, "ready\r\n"));
    StringToUsart2("ESP32 klaar na reset.\r\n");

    // Buffer leegmaken na reset — ESP32 stuurt veel opstartdata.
    InitCircularBuffer(&circularBuffer);

    // ------------------------------------------------------------------
    // Stap 5: WiFi verbinden.
    // ------------------------------------------------------------------
    StringToUsart2("WiFi verbinden...\r\n");
    OLED_StringToPage("WiFi verbinden..", 3, true);

    ConnectToWiFiNetwork(WIFI_SSID, WIFI_PWD);

    OLED_StringToPage("WiFi OK!        ", 3, true);
    StringToUsart2("WiFi OK!\r\n");

    // ------------------------------------------------------------------
    // Stap 6: MQTT verbinden.
    // ------------------------------------------------------------------
    StringToUsart2("MQTT verbinden...\r\n");
    OLED_StringToPage("MQTT verbinden..", 3, true);

    ConnectToMqttBroker(MQTT_BROKER_ADDRESS, MQTT_PORT,
                        MQTT_USER, MQTT_PWD, MQTT_CLIENT_ID);

    OLED_StringToPage("MQTT OK!        ", 3, true);
    StringToUsart2("MQTT OK!\r\n");

    // ------------------------------------------------------------------
    // Stap 7: Buffer leegmaken en beginstand publiceren (score = 0).
    // ------------------------------------------------------------------
    InitCircularBuffer(&circularBuffer);
    MqttPublish(MQTT_PUB_TOPIC, "{\"saves\":0}", 0, 0);
    StringToUsart2("Beginstand gepubliceerd.\r\n");

    // ------------------------------------------------------------------
    // Stap 8: Buffer leegmaken en spel initialiseren en starten.
    // ------------------------------------------------------------------
    InitCircularBuffer(&circularBuffer);
    Game_Init(&gameState);

    while (1)
    {
        Game_Update(&gameState);
    }

    return 0;
}

// ---------------------------------------------------------------------------
// SysTick interrupt handler — elke 1ms.
// ---------------------------------------------------------------------------
void SysTick_Handler(void)
{
    ticks++;
}

// ---------------------------------------------------------------------------
// Wachtfunctie op basis van de SysTick-teller.
// ---------------------------------------------------------------------------
void WaitForMs(uint32_t timespan)
{
    uint32_t startTime = ticks;
    while (ticks < startTime + timespan);
}

// ---------------------------------------------------------------------------
// Klokken instellen op 48MHz via PLL. Niet aanpassen.
// ---------------------------------------------------------------------------
void SystemClock_Config(void)
{
    RCC->CR |= RCC_CR_HSITRIM_4;
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0);

    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI);

    RCC->CR &= ~RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) != 0);

    RCC->CFGR  |= RCC_CFGR_PLLSRC_HSI_PREDIV;
    RCC->CFGR2 |= RCC_CFGR2_PREDIV_DIV2;
    RCC->CFGR  |= RCC_CFGR_PLLMUL12;

    FLASH->ACR |= FLASH_ACR_LATENCY;

    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0);
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;
    RCC->CFGR |= RCC_CFGR_PPRE_DIV1;

    SystemCoreClockUpdate();
    SysTick_Config(48000);
}