#include <Arduino.h>

//==============================================================
// ATmega128 Hardware Test
//==============================================================
//
// Encoder
// PE5 = Switch
// PE6 = DT
// PE7 = CLK
//
// MAX7219
// PE2 = CLK
// PE3 = LOAD (CS)
// PE4 = DIN
//
// No external libraries.
//
//==============================================================

// -------------------------------------------------------------
// USER SETTINGS
// -------------------------------------------------------------

const bool HOLD_MODE = false; // Set to true to hold a specific segment on the display  

// Digit:
// 0 = Left
// 1
// 2
// 3 = Right

const uint8_t HOLD_DIGIT = 2;

// Segment:
// 0=A
// 1=B
// 2=C
// 3=D
// 4=E
// 5=F
// 6=G
// 7=DP

const uint8_t HOLD_SEGMENT = 4;

const uint16_t SEGMENT_DELAY = 350;

// -------------------------------------------------------------
// Pin Masks
// -------------------------------------------------------------

#define DIS_CLK   (1 << PE2)
#define DIS_LOAD  (1 << PE3)
#define DIS_DIN   (1 << PE4)

#define ENC_SW    (1 << PE5)
#define ENC_DT    (1 << PE6)
#define ENC_CLK   (1 << PE7)

// -------------------------------------------------------------
// MAX7219 Registers
// -------------------------------------------------------------

#define REG_NOOP       0x00
#define REG_DIGIT0     0x01
#define REG_DIGIT1     0x02
#define REG_DIGIT2     0x03
#define REG_DIGIT3     0x04
#define REG_DECODE     0x09
#define REG_INTENSITY  0x0A
#define REG_SCANLIMIT  0x0B
#define REG_SHUTDOWN   0x0C
#define REG_DISPLAYTEST 0x0F

// -------------------------------------------------------------

void pulseClock()
{
    PORTE |= DIS_CLK;
    delayMicroseconds(2);

    PORTE &= ~DIS_CLK;
    delayMicroseconds(2);
}

// -------------------------------------------------------------

void maxWrite(uint8_t reg, uint8_t data)
{
    PORTE &= ~DIS_LOAD;

    for (int8_t i = 7; i >= 0; i--)
    {
        if (reg & (1 << i))
            PORTE |= DIS_DIN;
        else
            PORTE &= ~DIS_DIN;

        pulseClock();
    }

    for (int8_t i = 7; i >= 0; i--)
    {
        if (data & (1 << i))
            PORTE |= DIS_DIN;
        else
            PORTE &= ~DIS_DIN;

        pulseClock();
    }

    PORTE |= DIS_LOAD;
}

// -------------------------------------------------------------

void clearDisplay()
{
    for (uint8_t i = 1; i <= 4; i++)
        maxWrite(i, 0x00);
}

// -------------------------------------------------------------

void initMAX7219()
{
    maxWrite(REG_DISPLAYTEST, 0x00);
    maxWrite(REG_DECODE, 0x00);
    maxWrite(REG_SCANLIMIT, 0x03);
    maxWrite(REG_INTENSITY, 0x08);
    maxWrite(REG_SHUTDOWN, 0x01);

    clearDisplay();
}

// -------------------------------------------------------------

void showSegment(uint8_t digit, uint8_t segment)
{
    clearDisplay();

    uint8_t data = (1 << segment);

    maxWrite(digit + 1, data);
}

// -------------------------------------------------------------

void displayTest()
{
    Serial.println();
    Serial.println("===== DISPLAY TEST =====");

    const char *segNames[] =
    {
        "A","B","C","D","E","F","G","DP"
    };

    for (uint8_t digit = 0; digit < 4; digit++)
    {
        Serial.print("Digit ");
        Serial.println(digit);

        for (uint8_t seg = 0; seg < 8; seg++)
        {
            Serial.print("  Segment ");
            Serial.println(segNames[seg]);

            showSegment(digit, seg);

            delay(SEGMENT_DELAY);
        }
    }

    clearDisplay();
}

// -------------------------------------------------------------

void holdOutput()
{
    clearDisplay();

    showSegment(HOLD_DIGIT, HOLD_SEGMENT);

    Serial.println();
    Serial.println("===== HOLD MODE =====");
    Serial.print("Digit : ");
    Serial.println(HOLD_DIGIT);

    Serial.print("Segment : ");
    Serial.println(HOLD_SEGMENT);
}

void holdAllSegments()
{
    Serial.println();
    Serial.println("===== HOLD ALL SEGMENTS =====");

    for (uint8_t digit = 0; digit < 4; digit++)
    {
        maxWrite(digit + 1, 0xFF);
    }
}

// -------------------------------------------------------------
// Encoder
// -------------------------------------------------------------

uint8_t lastAB = 0;
bool lastButton = true;

void readEncoder()
{
    bool clk = (PINE & ENC_CLK);
    bool dt  = (PINE & ENC_DT);

    uint8_t current =
        (clk ? 2 : 0) |
        (dt  ? 1 : 0);

    uint8_t transition = (lastAB << 2) | current;

    switch (transition)
    {
        case 0b0001:
        case 0b0111:
        case 0b1110:
        case 0b1000:
            Serial.println("CW");
            break;

        case 0b0010:
        case 0b1011:
        case 0b1101:
        case 0b0100:
            Serial.println("CCW");
            break;
    }

    lastAB = current;

    bool button = (PINE & ENC_SW);

    if (button != lastButton)
    {
        if (!button)
            Serial.println("BUTTON PRESSED");
        else
            Serial.println("BUTTON RELEASED");

        lastButton = button;
    }
}

// -------------------------------------------------------------

void setup()
{
    Serial.begin(115200);

    Serial.println();
    Serial.println("--------------------------------");
    Serial.println("ATMega128 Hardware Test");
    Serial.println("--------------------------------");

    // Outputs
    DDRE |= DIS_CLK;
    DDRE |= DIS_LOAD;
    DDRE |= DIS_DIN;

    // Inputs
    DDRE &= ~(ENC_SW | ENC_DT | ENC_CLK);

    // Pullups
    PORTE |= ENC_SW;
    PORTE |= ENC_DT;
    PORTE |= ENC_CLK;

    // Initial states
    PORTE &= ~DIS_CLK;
    PORTE |= DIS_LOAD;
    PORTE &= ~DIS_DIN;

    initMAX7219();

    Serial.println("MAX7219 Initialised");

    displayTest();

    if (HOLD_MODE)
        holdOutput();
    else{
        //display all segments on all digits
        holdAllSegments();
    }
}

// -------------------------------------------------------------

void loop()
{
    readEncoder();

    delay(2);
}