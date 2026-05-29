# Voetbal Game op STM32F091RC

Dit project is een embedded voetbalspel voor de **STM32F091RC / Nucleo-F091RC**. Het spel wordt weergegeven op een **SSD1306 OLED-scherm** en gebruikt knoppen om een keeper te besturen. Wanneer de keeper een bal tegenhoudt, wordt de score via **MQTT** gepubliceerd met behulp van een **ESP32-C3 WiFi-module**.

## Inhoud

- [Beschrijving](#beschrijving)
- [Functionaliteiten](#functionaliteiten)
- [Gebruikte hardware](#gebruikte-hardware)
- [Gebruikte software](#gebruikte-software)
- [Projectstructuur](#projectstructuur)
- [Besturing](#besturing)
- [MQTT](#mqtt)
- [Project openen en flashen](#project-openen-en-flashen)
- [Belangrijke opmerking over credentials](#belangrijke-opmerking-over-credentials)
- [Auteur](#auteur)

## Beschrijving

Het spel simuleert een eenvoudige voetbalkeeper-game op een OLED-scherm. De bal wordt vanuit de rechterkant van het scherm richting de keeper geschoten. De speler bestuurt de keeper met twee knoppen en probeert de bal tegen te houden.

Bij elke redding wordt de teller verhoogd en wordt de nieuwe score gepubliceerd via MQTT. Hierdoor kan de score extern opgevolgd worden, bijvoorbeeld via een MQTT-client, dashboard of IoT-platform.

## Functionaliteiten

- Voetbalspel op een 128x64 OLED-scherm.
- Keeper beweegt omhoog en omlaag via drukknoppen.
- Bal beweegt met horizontale en verticale snelheid.
- Botsing met de keeper wordt gedetecteerd.
- Score wordt bijgehouden als aantal reddingen.
- Score wordt gepubliceerd via MQTT in JSON-formaat.
- Pauzefunctie via de user button.
- Communicatie met ESP32-C3 via AT-commando's.
- Debug-output via USART2, bijvoorbeeld naar PuTTY.
- Gebruik van een circulaire buffer voor betrouwbare seriële ontvangst.

## Gebruikte hardware

- STM32F091RC / Nucleo-F091RC
- ESP32-C3 WiFi-module
- SSD1306 OLED-scherm via I2C
- Drukknoppen voor besturing
- Eventueel PuTTY of een andere seriële monitor voor debug-output

## Gebruikte software

- Keil µVision
- C, register-level STM32-code
- Geen HAL/CubeMX-project
- MQTT-broker
- Seriële terminal, bijvoorbeeld PuTTY

## Projectstructuur

```text
voetbal game/
├── main.c              # Startpunt van het programma
├── game.c / game.h     # Spellogica, keeper, bal, score en tekenfuncties
├── buttons.c / .h      # Inlezen van drukknoppen
├── leds.c / .h         # LED-aansturing
├── oled.c / .h         # OLED/SSD1306-aansturing
├── i2c1.c / .h         # I2C-communicatie
├── spi1.c / .h         # SPI-communicatie
├── usart1.c / .h       # Communicatie met ESP32-C3
├── usart2.c / .h       # Debug-output naar seriële monitor
├── esp32c3.c / .h      # ESP32-C3 AT-commando's, WiFi en MQTT
├── circularBuffer.c/.h # Circulaire buffer voor seriële data
├── watchdog.c / .h     # Watchdog-functionaliteit
├── wifi.h              # WiFi- en MQTT-instellingen
└── tutorial.uvprojx    # Keil µVision projectbestand
```

## Besturing

| Knop | Functie |
|---|---|
| SW1 | Keeper omhoog bewegen |
| SW2 | Keeper omlaag bewegen |
| User Button | Spel pauzeren of hervatten |

## MQTT

Wanneer de speler een bal redt, wordt de score gepubliceerd als JSON-payload:

```json
{"saves": 1}
```

Het gebruikte topic staat ingesteld in `wifi.h`:

```c
#define MQTT_PUB_TOPIC ".../voetbal/score"
```

De MQTT-connectie wordt tijdens het opstarten opgezet nadat de ESP32-C3 via AT-commando's gecontroleerd en gereset werd.

## Project openen en flashen

1. Clone of download deze repository.
2. Open het projectbestand `tutorial.uvprojx` in **Keil µVision**.
3. Controleer de WiFi- en MQTT-instellingen in `wifi.h`.
4. Bouw het project.
5. Flash het programma naar de STM32F091RC / Nucleo-F091RC.
6. Open eventueel PuTTY om debugberichten via USART2 te bekijken.
7. Start het bord opnieuw op.

Bij het opstarten voert het programma de volgende stappen uit:

1. Initialisatie van klok, knoppen, LED's, USART, I2C en OLED.
2. Controle van de ESP32-C3 met het `AT`-commando.
3. Reset van de ESP32-C3 en wachten op `ready`.
4. Verbinden met WiFi.
5. Verbinden met de MQTT-broker.
6. Publiceren van de beginstand.
7. Starten van de spellus.

## Belangrijke opmerking over credentials

Zet persoonlijke gegevens zoals WiFi-wachtwoorden, MQTT-gebruikersnamen en MQTT-wachtwoorden best **niet publiek op GitHub**.

Een betere aanpak is om een voorbeeldbestand te gebruiken, bijvoorbeeld:

```c
// wifi.example.h
#define WIFI_SSID        "jouw_wifi_naam"
#define WIFI_PWD         "jouw_wifi_wachtwoord"
#define MQTT_PUB_TOPIC   "jouw/topic"
#define MQTT_BROKER_ADDRESS "broker_adres"
#define MQTT_PORT        1883
#define MQTT_USER        "jouw_gebruiker"
#define MQTT_PWD         "jouw_wachtwoord"
#define MQTT_CLIENT_ID   "STM32_client"
```

Daarna kan je je echte `wifi.h` toevoegen aan `.gitignore`, zodat deze niet mee geüpload wordt naar GitHub.

Voorbeeld `.gitignore`:

```gitignore
# Keil build output
Objects/
Listings/
*.uvguix.*
*.build_log.htm
*.map
*.o
*.d
*.axf
*.htm
*.lnp
*.dep

# Persoonlijke instellingen
wifi.h
```

## Auteur

Gemaakt door **Mustafa Fawzi** als embedded/IoT-project met de STM32F091RC.
