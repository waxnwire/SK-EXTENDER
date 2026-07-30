#include <Arduino.h>

/*
===========================================================
SHORT PULSE DETECTOR

Reports any HIGH pulse shorter than MIN_PULSE_US.

Monitors:

PF0-7  = SL0-SL7
PC0-3  = SL8-SL11
PA0-7  = DL0-DL7

===========================================================
*/

#define MIN_PULSE_US 100

struct WatchPin
{
    const char *name;
    volatile uint8_t *pinReg;
    uint8_t mask;

    bool lastState;
    uint32_t riseTime;
};

WatchPin pins[] =
{
    // ---------- Select Lines ----------

    {"SL0",&PINF,(1<<PF0),false,0},
    {"SL1",&PINF,(1<<PF1),false,0},
    {"SL2",&PINF,(1<<PF2),false,0},
    {"SL3",&PINF,(1<<PF3),false,0},
    {"SL4",&PINF,(1<<PF4),false,0},
    {"SL5",&PINF,(1<<PF5),false,0},
    {"SL6",&PINF,(1<<PF6),false,0},
    {"SL7",&PINF,(1<<PF7),false,0},

    {"SL8",&PINC,(1<<PC0),false,0},
    {"SL9",&PINC,(1<<PC1),false,0},
    {"SL10",&PINC,(1<<PC2),false,0},
    {"SL11",&PINC,(1<<PC3),false,0},

    // ---------- Data Lines ----------

    {"DL0",&PINA,(1<<PA0),false,0},
    {"DL1",&PINA,(1<<PA1),false,0},
    {"DL2",&PINA,(1<<PA2),false,0},
    {"DL3",&PINA,(1<<PA3),false,0},
    {"DL4",&PINA,(1<<PA4),false,0},
    {"DL5",&PINA,(1<<PA5),false,0},
    {"DL6",&PINA,(1<<PA6),false,0},
    {"DL7",&PINA,(1<<PA7),false,0}
};

const uint8_t NUM_PINS = sizeof(pins) / sizeof(pins[0]);

// -------------------------------------------------------

void setup()
{
    Serial.begin(115200);

    // Select inputs
    DDRF = 0x00;
    PORTF = 0x00;

    // data out from keyboard
    DDRA = 0x00; 
    PORTA = 0x00;
    // Data outputs to cpu
    DDRC = 0xFF;
    PORTC = 0x00;

    Serial.println();
    Serial.println("Short Pulse Detector");
    Serial.print("Reporting pulses under ");
    Serial.print(MIN_PULSE_US);
    Serial.println(" us");
}

// -------------------------------------------------------

void loop()
{
    // Read select lines
    // Read data lines from keyboard
    uint8_t data = PINA & (0b1111 << 4); // Mask out everything except bits 4-7

    // Clear PC4..PC7 before writing
    PORTC &= ~(0b1111 << 4);

    // Write the bits to PC4..PC7
    PORTC |= data;
    uint32_t now = micros();

    for(uint8_t i=0;i<NUM_PINS;i++)
    {
        bool state = (*(pins[i].pinReg) & pins[i].mask);

        // Rising edge
        if(state && !pins[i].lastState)
        {
            pins[i].riseTime = now;
        }

        // Falling edge
        else if(!state && pins[i].lastState)
        {
            uint32_t width = now - pins[i].riseTime;

            if(width < MIN_PULSE_US)
            {
                Serial.print(pins[i].name);
                Serial.print("  ");
                Serial.print(width);
                Serial.println(" us");
            }
        }

        pins[i].lastState = state;
    }
}