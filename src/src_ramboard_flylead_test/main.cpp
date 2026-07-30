#include <Arduino.h>

/*
========================================================

ATmega128 RAM LINE INPUT TEST

Touch test lead HIGH to a pin.
When detected, prints:

PORT PIN -> SYSTEM NAME

PORT B
PB2-PB7  = ADD5-0
PB0 = WRITE ENABLE

PORT G
PG0 - Env INH
PG1 - EnvA
PG2 - EnvB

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
    // PORT B - RAM LINES
    {"PB2", &PINB, (1<<PB2), "ADD5", false},
    {"PB3", &PINB, (1<<PB3), "ADD4", false},
    {"PB4", &PINB, (1<<PB4), "ADD3", false},
    {"PB5", &PINB, (1<<PB5), "ADD2", false},
    {"PB6", &PINB, (1<<PB6), "ADD1", false},
    {"PB7", &PINB, (1<<PB7), "ADD0", false},
    {"PB0", &PINB, (1<<PB0), "WE", false},

    // PORT G - RAM LINES
    {"PG0", &PING, (1<<PG0), "ENV INH", false},
    {"PG1", &PING, (1<<PG1), "ENV A", false},
    {"PG2", &PING, (1<<PG2), "ENV B", false}
};


const uint8_t NUM_PINS = sizeof(pins) / sizeof(pins[0]);


// -------------------------------------------------------

void setupInputs()
{
    // All inputs

    DDRB = 0x00;
    DDRG = 0x00;


    // Disable internal pull-ups
    // External pull-downs should hold LOW

    PORTB = 0x00;
    PORTG = 0x00;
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
    Serial.println("ATmega128 RAM XPANDER INPUT TEST");
    Serial.println("TESTS THE PINS ON THE RAM XPANDER BOARD");
    Serial.println("only the RAM LINES are tested, not power or ground");
    Serial.println("==============================");

    Serial.println("Touch test lead HIGH to a pin");
    Serial.println();


    setupInputs();
}

void printUntestedPins(){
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