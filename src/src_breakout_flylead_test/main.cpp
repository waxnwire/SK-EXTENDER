#include <Arduino.h>

/*
========================================================

ATmega128 RAM LINE INPUT TEST

Touch test lead HIGH to a pin.
When detected, prints:

PORT PIN -> SYSTEM NAME

PORT A
PA0-PA7  = DL0-DL7

PORT C
PC0-PC3  = SL8-SL11
PC4-PC7  = DLC4-DLC7

PORT F
PF0-PF7  = SL0-SL7

========================================================
*/


struct TestPin
{
    const char* portPin;
    volatile uint8_t* pinReg;
    uint8_t mask;
    const char* signalName;
    bool lastState;
};


// -------------------------------------------------------
// Pins under test
// -------------------------------------------------------

TestPin pins[] =
{
    // PORT A - Data Lines
    {"PA0", &PINA, (1<<PA0), "DL0", false},
    {"PA1", &PINA, (1<<PA1), "DL1", false},
    {"PA2", &PINA, (1<<PA2), "DL2", false},
    {"PA3", &PINA, (1<<PA3), "DL3", false},
    {"PA4", &PINA, (1<<PA4), "DL4", false},
    {"PA5", &PINA, (1<<PA5), "DL5", false},
    {"PA6", &PINA, (1<<PA6), "DL6", false},
    {"PA7", &PINA, (1<<PA7), "DL7", false},


    // PORT C
    {"PC0", &PINC, (1<<PC0), "SL8", false},
    {"PC1", &PINC, (1<<PC1), "SL9", false},
    {"PC2", &PINC, (1<<PC2), "SL10", false},
    {"PC3", &PINC, (1<<PC3), "SL11", false},

    {"PC4", &PINC, (1<<PC4), "DLC4", false},
    {"PC5", &PINC, (1<<PC5), "DLC5", false},
    {"PC6", &PINC, (1<<PC6), "DLC6", false},
    {"PC7", &PINC, (1<<PC7), "DLC7", false},


    // PORT F - Select Lines
    {"PF0", &PINF, (1<<PF0), "SL0", false},
    {"PF1", &PINF, (1<<PF1), "SL1", false},
    {"PF2", &PINF, (1<<PF2), "SL2", false},
    {"PF3", &PINF, (1<<PF3), "SL3", false},
    {"PF4", &PINF, (1<<PF4), "SL4", false},
    {"PF5", &PINF, (1<<PF5), "SL5", false},
    {"PF6", &PINF, (1<<PF6), "SL6", false},
    {"PF7", &PINF, (1<<PF7), "SL7", false}
};


const uint8_t NUM_PINS = sizeof(pins) / sizeof(pins[0]);


// -------------------------------------------------------

void setupInputs()
{
    // All inputs

    DDRA = 0x00;
    DDRC = 0x00;
    DDRF = 0x00;


    // Disable internal pull-ups
    // External pull-downs should hold LOW

    PORTA = 0x00;
    PORTC = 0x00;
    PORTF = 0x00;
}


// -------------------------------------------------------

void scanPins()
{
    for(uint8_t i=0; i<NUM_PINS; i++)
    {

        bool state =
            (*(pins[i].pinReg) & pins[i].mask);


        // LOW -> HIGH transition

        if(state && !pins[i].lastState)
        {
            Serial.print(pins[i].portPin);
            Serial.print("  ->  ");
            Serial.println(pins[i].signalName);

            delay(20);   // debounce
        }


        pins[i].lastState = state;
    }
}


// -------------------------------------------------------

void setup()
{
    Serial.begin(115200);

    delay(500);

    Serial.println();
    Serial.println("==============================");
    Serial.println("ATmega128 BREAKOUT BOARD INPUT TEST");
    Serial.println("==============================");

    Serial.println("Touch test lead HIGH to a pin");
    Serial.println();


    setupInputs();
}


// -------------------------------------------------------

void loop()
{
    scanPins();
}