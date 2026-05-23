#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>

#define B1 PD2
#define B2 PD3
#define B3 PD4
#define B4 PD5

#define GREEN PB0
#define RED PB1

int password[4] = {1,2,3,4};
int input[4];

void setup()
{
    DDRB |= (1<<GREEN) | (1<<RED);

    DDRD &= ~((1<<B1)|(1<<B2)|(1<<B3)|(1<<B4));
    PORTD |= (1<<B1)|(1<<B2)|(1<<B3)|(1<<B4); // pull-up
}

int main()
{
    setup();
    int i = 0;

    while(1)
    {
        if(!(PIND & (1<<B1))) { input[i]=1; i++; _delay_ms(300); }
        if(!(PIND & (1<<B2))) { input[i]=2; i++; _delay_ms(300); }
        if(!(PIND & (1<<B3))) { input[i]=3; i++; _delay_ms(300); }
        if(!(PIND & (1<<B4))) { input[i]=4; i++; _delay_ms(300); }

        if(i == 4)
        {
            int correct = 1;

            for(int j=0;j<4;j++)
            {
                if(input[j] != password[j])
                    correct = 0;
            }

            if(correct)
            {
                PORTB |= (1<<GREEN);
                PORTB &= ~(1<<RED);
            }
            else
            {
                PORTB |= (1<<RED);
                PORTB &= ~(1<<GREEN);
            }

            _delay_ms(2000);

            PORTB &= ~((1<<GREEN)|(1<<RED));
            i = 0;
        }
    }
}