#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

/* ---------------- SERIAL BAUD RATE ---------------- */

#define BAUD 9600
#define MYUBRR F_CPU/16/BAUD-1

/* ---------------- LED DEFINITIONS ---------------- */

#define ROAD_RED       PB0
#define ROAD_YELLOW    PB1
#define ROAD_GREEN     PB2

#define PED_RED        PB3
#define PED_GREEN      PB4

/* ---------------- FLAGS ---------------- */

volatile uint8_t emergency_flag = 0;
volatile uint8_t pedestrian_flag = 0;
volatile uint8_t maintenance_flag = 0;

/* ---------------- FUNCTIONS ---------------- */

void USART_Init(unsigned int ubrr);
void USART_Transmit(char data);
void USART_SendString(char *str);

void normal_mode(void);
void emergency_mode(void);
void pedestrian_mode(void);
void maintenance_mode(void);

void all_leds_off(void);

/* ---------------- INTERRUPTS ---------------- */

ISR(INT0_vect)
{
    emergency_flag = 1;
}

ISR(INT1_vect)
{
    pedestrian_flag = 1;
}

ISR(PCINT0_vect)
{
    maintenance_flag = 1;
}

/* ---------------- MAIN ---------------- */

int main(void)
{
    DDRB |= (1 << ROAD_RED);
    DDRB |= (1 << ROAD_YELLOW);
    DDRB |= (1 << ROAD_GREEN);
    DDRB |= (1 << PED_RED);
    DDRB |= (1 << PED_GREEN);

    DDRD &= ~(1 << PD2);
    DDRD &= ~(1 << PD3);
    DDRB &= ~(1 << PB5);

    PORTD |= (1 << PD2);
    PORTD |= (1 << PD3);
    PORTB |= (1 << PB5);

    EICRA |= (1 << ISC01);
    EICRA |= (1 << ISC11);

    EIMSK |= (1 << INT0);
    EIMSK |= (1 << INT1);

    PCICR |= (1 << PCIE0);
    PCMSK0 |= (1 << PCINT5);

    USART_Init(MYUBRR);
    USART_SendString("System Started\r\n");

    sei();

    while (1)
    {
        if (emergency_flag)
        {
            USART_SendString("EMERGENCY\r\n");
            emergency_mode();
            emergency_flag = 0;
        }
        else if (pedestrian_flag)
        {
            USART_SendString("PEDESTRIAN REQUEST\r\n");
            pedestrian_mode();
            pedestrian_flag = 0;
        }
        else if (maintenance_flag)
        {
            USART_SendString("MAINTENANCE MODE\r\n");
            maintenance_mode();
            maintenance_flag = 0;
        }
        else
        {
            normal_mode();
        }
    }
}

/* =========================================================
                    USART
========================================================= */

void USART_Init(unsigned int ubrr)
{
    UBRR0H = (unsigned char)(ubrr >> 8);
    UBRR0L = (unsigned char)ubrr;

    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void USART_Transmit(char data)
{
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = data;
}

void USART_SendString(char *str)
{
    while (*str)
    {
        USART_Transmit(*str++);
    }
}

/* =========================================================
                    NORMAL MODE (UNCHANGED)
========================================================= */

void normal_mode(void)
{
    PORTB |= (1 << ROAD_RED);
    PORTB &= ~(1 << ROAD_GREEN);
    PORTB &= ~(1 << ROAD_YELLOW);

    PORTB |= (1 << PED_GREEN);
    PORTB &= ~(1 << PED_RED);

    for (int i = 0; i < 50; i++)
    {
        _delay_ms(100);
        if (emergency_flag || pedestrian_flag || maintenance_flag)
            return;
    }

    PORTB |= (1 << ROAD_GREEN);
    PORTB &= ~(1 << ROAD_RED);

    PORTB |= (1 << PED_RED);
    PORTB &= ~(1 << PED_GREEN);

    for (int i = 0; i < 50; i++)
    {
        _delay_ms(100);
        if (emergency_flag || pedestrian_flag || maintenance_flag)
            return;
    }
}

/* =========================================================
                    🔥 FIXED PEDESTRIAN MODE
========================================================= */

void pedestrian_mode(void)
{
    USART_SendString("Pedestrian Mode Start\r\n");

    /* STEP 1:
       Yellow ON + CURRENT ROAD SIGNAL stays ON */
    PORTB |= (1 << ROAD_YELLOW);

    USART_SendString("Yellow ON with current road state (5s)\r\n");

    for (int i = 0; i < 50; i++)
    {
        _delay_ms(100);
    }

    /* STEP 2:
       Force transition:
       - Road RED ON
       - Road GREEN OFF
       - Yellow OFF
    */
    PORTB |= (1 << ROAD_RED);
    PORTB &= ~(1 << ROAD_GREEN);
    PORTB &= ~(1 << ROAD_YELLOW);

    /* Pedestrian GREEN ON */
    PORTB |= (1 << PED_GREEN);
    PORTB &= ~(1 << PED_RED);

    USART_SendString("Pedestrian GREEN ON (10s)\r\n");

    for (int i = 0; i < 100; i++)
    {
        _delay_ms(100);
    }

    USART_SendString("Pedestrian Mode End\r\n");
}

/* =========================================================
                EMERGENCY MODE (UNCHANGED)
========================================================= */

void emergency_mode(void)
{
    all_leds_off();

    PORTB |= (1 << ROAD_GREEN);
    PORTB |= (1 << PED_RED);

    USART_SendString("Emergency 10s\r\n");

    _delay_ms(10000);
}

/* =========================================================
                MAINTENANCE MODE (UNCHANGED)
========================================================= */

void maintenance_mode(void)
{
    all_leds_off();

    for (int i = 0; i < 20; i++)
    {
        PORTB ^= (1 << ROAD_YELLOW);
        _delay_ms(500);
    }
}

/* =========================================================
                    ALL OFF
========================================================= */

void all_leds_off(void)
{
    PORTB &= ~((1 << ROAD_RED) |
               (1 << ROAD_YELLOW) |
               (1 << ROAD_GREEN) |
               (1 << PED_RED) |
               (1 << PED_GREEN));
}