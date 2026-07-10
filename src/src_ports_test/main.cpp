#include <Arduino.h>

/*
========================================================

ATmega128 RAM BUS FLOATING TEST

Checks external pull-down resistors.

Pins should read LOW.

PORT A
PA0-PA7  Data Lines

PORT B
PB0      RAM Write Enable
PB2-PB7  RAM Address Lines

PORT C
PC0-PC3  Select Lines S8-S11
PC4-PC7  Data Lines TO CPU 4-7

PORT F
PF0-PF7  Select Lines S0-S7

========================================================
*/


struct TestPin
{
    const char* name;
    volatile uint8_t* pinReg;
    uint8_t mask;
};


// -------------------------------------------------------
// Pin lists
// -------------------------------------------------------

TestPin pins[] =
{

    // PORT A
    {"PA0", &PINA, (1<<PA0)},
    {"PA1", &PINA, (1<<PA1)},
    {"PA2", &PINA, (1<<PA2)},
    {"PA3", &PINA, (1<<PA3)},
    {"PA4", &PINA, (1<<PA4)},
    {"PA5", &PINA, (1<<PA5)},
    {"PA6", &PINA, (1<<PA6)},
    {"PA7", &PINA, (1<<PA7)},


    // PORT B
    {"PB0 WRITE", &PINB, (1<<PB0)},

    {"PB2", &PINB, (1<<PB2)},
    {"PB3", &PINB, (1<<PB3)},
    {"PB4", &PINB, (1<<PB4)},
    {"PB5", &PINB, (1<<PB5)},
    {"PB6", &PINB, (1<<PB6)},
    {"PB7", &PINB, (1<<PB7)},


    // PORT C
    {"PC0 S8", &PINC, (1<<PC0)},
    {"PC1 S9", &PINC, (1<<PC1)},
    {"PC2 S10", &PINC, (1<<PC2)},
    {"PC3 S11", &PINC, (1<<PC3)},

    {"PC4 CPU_D4", &PINC, (1<<PC4)},
    {"PC5 CPU_D5", &PINC, (1<<PC5)},
    {"PC6 CPU_D6", &PINC, (1<<PC6)},
    {"PC7 CPU_D7", &PINC, (1<<PC7)},


    // PORT F
    {"PF0 S0", &PINF, (1<<PF0)},
    {"PF1 S1", &PINF, (1<<PF1)},
    {"PF2 S2", &PINF, (1<<PF2)},
    {"PF3 S3", &PINF, (1<<PF3)},
    {"PF4 S4", &PINF, (1<<PF4)},
    {"PF5 S5", &PINF, (1<<PF5)},
    {"PF6 S6", &PINF, (1<<PF6)},
    {"PF7 S7", &PINF, (1<<PF7)}

};


const uint8_t NUM_PINS = sizeof(pins)/sizeof(pins[0]);


// -------------------------------------------------------

void setupPinsAsInputs()
{
    // All tested pins inputs

    DDRA = 0x00;

    DDRB &= ~(1<<PB0);
    DDRB &= ~(0b11111100);

    DDRC = 0x00;

    DDRF = 0x00;


    // Disable all internal pullups

    PORTA = 0x00;
    PORTB = 0x00;
    PORTC = 0x00;
    PORTF = 0x00;
}


// -------------------------------------------------------

void testFloating()
{
    Serial.println();
    Serial.println("==============================");
    Serial.println("FLOATING / PULL-DOWN TEST");
    Serial.println("==============================");

    uint8_t failures = 0;


    for(uint8_t i=0;i<NUM_PINS;i++)
    {
        bool state =
            (*(pins[i].pinReg) & pins[i].mask);


        Serial.print(pins[i].name);
        Serial.print(" : ");


        if(state)
        {
            Serial.println("HIGH  <-- FAIL");
            failures++;
        }
        else
        {
            Serial.println("LOW   OK");
        }
    }


    Serial.println();

    if(failures == 0)
    {
        Serial.println("ALL PINS LOW - PASS");
    }
    else
    {
        Serial.print("FAILED PINS: ");
        Serial.println(failures);
    }
}


// -------------------------------------------------------

void setup()
{
    Serial.begin(115200);

    delay(500);

    Serial.println();
    Serial.println("==============================");
    Serial.println("ATmega128 RAM LINE TEST");
    Serial.println("==============================");


    setupPinsAsInputs();

    delay(100);


    testFloating();
}


// -------------------------------------------------------

void loop()
{

}