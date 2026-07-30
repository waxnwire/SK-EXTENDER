#include <Arduino.h>

/*
============================================================

CASIO SELECT LINE TIMING TEST

Records every Select line transition and
how long that Select line remained HIGH.

Stores 30 events then prints them.

PF0-7 = SL0-SL7
PC0-3 = SL8-SL11

============================================================
*/

#define MAX_EVENTS 30

struct ScanEvent
{
    uint8_t select;
    uint32_t duration;
};

ScanEvent events[MAX_EVENTS];

uint8_t eventCount = 0;

int8_t currentSelect = -1;
uint32_t startTime = 0;


// ------------------------------------------------------------
// Return currently active Select line
// ------------------------------------------------------------

int8_t getActiveSelect()
{
    // PF0-7
    uint8_t pf = PINF;
    if (pf & (pf - 1)){
    // More than one bit is HIGH
        return -2;
    }
    for (uint8_t i = 0; i < 8; i++){
        if (pf & (1 << i))
            return i;
    }

    // PC0-3

    uint8_t pc = PINC;

    for (uint8_t i = 0; i < 4; i++){
        if (pc & (1 << i))
            return i + 8;
    }

    return -1;
}


// ------------------------------------------------------------

void printEvents()
{
    Serial.println();
    Serial.println("==============================");
    Serial.println("Captured Select Timing");
    Serial.println("==============================");

    for (uint8_t i = 0; i < eventCount; i++)
    {
        Serial.print("SL");
        Serial.print(events[i].select);

        Serial.print(" : ");

        Serial.print(events[i].duration);

        Serial.println(" us");
    }

    Serial.println();
}


// ------------------------------------------------------------

void setup()
{
    Serial.begin(115200);

    // Select lines inputs

    DDRF = 0x00;
    DDRC &= 0xF0;

    PORTF = 0x00;
    PORTC &= 0xF0;

    Serial.println();
    Serial.println("Casio Select Timing Test");

    currentSelect = getActiveSelect();
    startTime = micros();
}


// ------------------------------------------------------------

void loop()
{
    int8_t s = getActiveSelect();

    if (s != currentSelect)
    {
        if (currentSelect != -1 && currentSelect != -2){
            events[eventCount].select = currentSelect;
            events[eventCount].duration = micros() - startTime;

            eventCount++;

            if (eventCount >= MAX_EVENTS)
            {
                printEvents();
                delay(1000);
                eventCount = 0;
            }
        }else{
            // If currentSelect is -1 (no select line active) or -2 (multiple select lines active)
            events[eventCount].select = PINF; // Store the raw value of PINF for debugging
            events[eventCount].duration = micros() - startTime;
            Serial.print("Invalid select state: ");
            Serial.print(currentSelect);
            eventCount++;
        }

        currentSelect = s;
        startTime = micros();
    }
}