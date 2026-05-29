// usart1.c
// USART1 initialisatie en interrupt handler voor communicatie met de ESP32-C3.
//
// De interrupt handler gebruikt een state machine met twee toestanden:
//   - idle:          wacht op het eerste karakter van een nieuwe lijn.
//   - busyReceiving: bezig met ontvangen van een lijn tot '\n'.
//
// Het '>' karakter wordt speciaal behandeld: er wordt automatisch '\r\n'
// toegevoegd zodat LookForString1() het correct kan herkennen als aparte lijn.
//
// Gebaseerd op het voorbeeld van de docent (versie 20251118).

#include "stm32f091xc.h"
#include "usart1.h"
#include "circularBuffer.h"

// ---------------------------------------------------------------------------
// State machine voor de ontvangst van data via USART1.
// ---------------------------------------------------------------------------
enum UsartState { idle, busyReceiving };
static volatile enum UsartState usart1State = idle;

// ---------------------------------------------------------------------------
// Verwijzing naar het circulaire buffer uit circularBuffer.c.
// ---------------------------------------------------------------------------
extern volatile CircularBuffer circularBuffer;

// ---------------------------------------------------------------------------
// USART1 initialiseren.
// ---------------------------------------------------------------------------
void InitUsart1(uint32_t baudRate)
{
    // Clock voor GPIOA inschakelen.
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN;

    // PA9 => TX-pin als alternate function instellen.
    GPIOA->MODER = (GPIOA->MODER & ~GPIO_MODER_MODER9) | GPIO_MODER_MODER9_1;
    GPIOA->AFR[1] |= 0x00000010;

    // PA10 => RX-pin als alternate function instellen.
    GPIOA->MODER = (GPIOA->MODER & ~GPIO_MODER_MODER10) | GPIO_MODER_MODER10_1;
    GPIOA->AFR[1] |= 0x00000100;

    // USART1 van een klok voorzien.
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    // Baudrate instellen.
    USART1->BRR = 48000000 / baudRate;

    // Overrun uitschakelen.
    USART1->CR3 |= USART_CR3_OVRDIS;

    // USART1 inschakelen.
    USART1->CR1 |= USART_CR1_UE;

    // Transmitter inschakelen.
    USART1->CR1 |= USART_CR1_TE;

    // Receiver inschakelen.
    USART1->CR1 |= USART_CR1_RE;

    // Receiver interrupt inschakelen.
    USART1->CR1 |= USART_CR1_RXNEIE;

    // Interrupt koppelen aan de NVIC.
    NVIC_SetPriority(USART1_IRQn, 0);
    NVIC_EnableIRQ(USART1_IRQn);
}

// ---------------------------------------------------------------------------
// String versturen via USART1.
// ---------------------------------------------------------------------------
void StringToUsart1(char* string)
{
    uint8_t indexer = 0;

    while(string[indexer] != 0)
    {
        USART1->TDR = (uint8_t)string[indexer++];
        while((USART1->ISR & USART_ISR_TC) != USART_ISR_TC);
    }
}

// ---------------------------------------------------------------------------
// USART1 interrupt handler.
// Elke binnenkomende byte van de ESP32-C3 wordt verwerkt via een state machine
// en opgeslagen in het circulaire buffer.
// ---------------------------------------------------------------------------
void USART1_IRQHandler(void)
{
    uint8_t temp;

    if((USART1->ISR & USART_ISR_RXNE) == USART_ISR_RXNE)
    {
        // Ontvangen byte uitlezen (wist de RXNE-vlag automatisch).
        temp = USART1->RDR;

        // Meevolgen op USART2 voor debugging in PuTTY.
        USART2->TDR = (uint8_t)temp;

        if(usart1State == busyReceiving)
        {
            if(!IsCircularBufferFull(&circularBuffer))
            {
                PushCharToCircularBuffer(&circularBuffer, temp);

                // Einde van de lijn ontvangen.
                if(temp == '\n')
                    usart1State = idle;
            }
        }
        else
        {
            if(usart1State == idle)
            {
                if(!IsCircularBufferFull(&circularBuffer))
                {
                    // Begin van een nieuwe lijn.
                    usart1State = busyReceiving;
                    PushCharToCircularBuffer(&circularBuffer, temp);

                    if(temp == '\n')
                    {
                        usart1State = idle;
                    }
                    else
                    {
                        // Speciaal geval: '>' karakter na AT+CIPSEND of MQTTPUBRAW.
                        // Voeg automatisch '\r\n' toe zodat LookForString1()
                        // het correct herkent als aparte lijn.
                        if(temp == '>')
                        {
                            PushCharToCircularBuffer(&circularBuffer, '\r');
                            PushCharToCircularBuffer(&circularBuffer, '\n');
                            usart1State = idle;
                        }
                    }
                }
            }
        }
    }
}