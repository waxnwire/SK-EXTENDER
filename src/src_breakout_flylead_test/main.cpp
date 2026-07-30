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

unsigned long lastReport = 0;

struct TestPin
{
    const char* portPin;
    volatile uint8_t* pinReg;
    uint8_t mask;
    const char* signalName;

    bool lastState = false;
    bool tested = false;
};


// -------------------------------------------------------
// Pins under test
// -------------------------------------------------------

TestPin pins[] =
{
    // PORT A - Data Lines
    {"PA0", &PINA, (1<<PA0), "P9", false},
    {"PA1", &PINA, (1<<PA1), "P10", false},
    {"PA2", &PINA, (1<<PA2), "P11", false},
    {"PA3", &PINA, (1<<PA3), "P12", false},
    {"PA4", &PINA, (1<<PA4), "P13", false},
    {"PA5", &PINA, (1<<PA5), "P14", false},
    {"PA6", &PINA, (1<<PA6), "P15", false},
    {"PA7", &PINA, (1<<PA7), "P16", false},


    // PORT C
    {"PC0", &PINC, (1<<PC0), "P24", false},
    {"PC1", &PINC, (1<<PC1), "P23", false},
    {"PC2", &PINC, (1<<PC2), "P22", false},
    {"PC3", &PINC, (1<<PC3), "P21", false},

    {"PC4", &PINC, (1<<PC4), "P20", false},
    {"PC5", &PINC, (1<<PC5), "P19", false},
    {"PC6", &PINC, (1<<PC6), "P18", false},
    {"PC7", &PINC, (1<<PC7), "P17", false},


    // PORT F - Select Lines
    {"PF0", &PINF, (1<<PF0), "P1", false},
    {"PF1", &PINF, (1<<PF1), "P2", false},
    {"PF2", &PINF, (1<<PF2), "P3", false},
    {"PF3", &PINF, (1<<PF3), "P4", false},
    {"PF4", &PINF, (1<<PF4), "P5", false},
    {"PF5", &PINF, (1<<PF5), "P6", false},
    {"PF6", &PINF, (1<<PF6), "P7", false},
    {"PF7", &PINF, (1<<PF7), "P8", false}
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
            pins[i].tested = true;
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
    Serial.println("ATmega128 BREAKOUT BOARDS INPUT TEST");
    Serial.println("TESTS THE PINS ON THE SELECT AND DATA BOARD");
    Serial.println("==============================");

    Serial.println("Touch test lead HIGH to a pin");
    Serial.println();


    setupInputs();
}

void printUntestedPins()
{
    bool first = true;

    Serial.print("Untested pins: ");

    for (uint8_t i = 0; i < NUM_PINS; i++)
    {
        if (!pins[i].tested)
        {
            if (!first)
                Serial.print(", ");

            Serial.print(pins[i].signalName);

            first = false;
        }
    }

    if (first)
    {
        Serial.print("None");
    }

    Serial.println();
}

// -------------------------------------------------------

void loop()
{
    scanPins();

    if (millis() - lastReport >= 10000)
    {
        printUntestedPins();
        lastReport = millis();
    }
}
