#include <Arduino.h>

struct SelectLine
{
    const char *name;
    volatile uint8_t *pinReg;
    uint8_t mask;
    bool seen;
};

SelectLine selectLines[] =
{
    // PF0-7
    //name, pinReg, mask, seen
    {"SL0", &PINF, (1 << PF0), false},
    {"SL1", &PINF, (1 << PF1), false},
    {"SL2", &PINF, (1 << PF2), false},
    {"SL3", &PINF, (1 << PF3), false},
    {"SL4", &PINF, (1 << PF4), false},
    {"SL5", &PINF, (1 << PF5), false},
    {"SL6", &PINF, (1 << PF6), false},
    {"SL7", &PINF, (1 << PF7), false},

    // PC0-3

    {"SL8",  &PINC, (1 << PC0), false},
    {"SL9",  &PINC, (1 << PC1), false},
    {"SL10", &PINC, (1 << PC2), false},
    {"SL11", &PINC, (1 << PC3), false},
};

const uint8_t NUM_SELECTS =
    sizeof(selectLines) / sizeof(selectLines[0]);

unsigned long lastPrint = 0;

void setup()
{
    Serial.begin(115200);

    // Inputs
    DDRF = 0x00;
    DDRC &= 0xF0;

    // No pullups
    PORTF = 0x00;
    PORTC &= 0xF0;

    Serial.println();
    Serial.println("Casio Select Line Monitor");
}

void scanSelects()
{
    for (uint8_t i = 0; i < NUM_SELECTS; i++)
    {
            if (*(selectLines[i].pinReg) & selectLines[i].mask)
            {
            selectLines[i].seen = true;
        }
    }
}

void printStatus()
{
    Serial.println();
    Serial.println("Seen:");

    for (uint8_t i = 0; i < NUM_SELECTS; i++)
    {
        if (selectLines[i].seen)
        {
            Serial.print(selectLines[i].name);
            Serial.print(" ");
        }
    }

    Serial.println();

    Serial.print("Missing: ");

    bool first = true;

    for (uint8_t i = 0; i < NUM_SELECTS; i++)
    {
        if (!selectLines[i].seen)
        {
            if (!first)
                Serial.print(", ");

            Serial.print(selectLines[i].name);
            first = false;
        }
    }

    if (first)
        Serial.print("None");

    Serial.println();
}

void loop()
{
    scanSelects();

    if (millis() - lastPrint > 5000)
    {
        printStatus();
        lastPrint = millis();
    }
}