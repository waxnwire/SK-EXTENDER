#include <Arduino.h>

/*
=========================================================
Casio SK Matrix Analysis
Records every Select line transition and
how long that Select line remained HIGH.
Also records times when there are no Select lines HIGH, or multiple Select lines HIGH.
*/
struct Stats
{
    uint32_t scanCount = 0;

    uint32_t pulseCount = 0;
    uint32_t pulseTotal = 0;
    uint32_t longestPulse = 0;

    uint32_t noSelects = 0;
    uint32_t multiSelects = 0;
    uint32_t dataChanges = 0;
};

Stats stats;

uint8_t previousData = 0;
int8_t previousSelect = -1;

uint32_t selectStart = 0;

unsigned long lastPrint = 0;

int8_t getActiveSelect(uint16_t &mask)
{
    mask = 0;

    uint8_t pf = PINF;
    uint8_t pc = PINC & 0x0F;

    for(uint8_t i=0;i<8;i++)
        if(pf & (1<<i))
            mask |= (1<<i);

    for(uint8_t i=0;i<4;i++)
        if(pc & (1<<i))
            mask |= (1<<(i+8));

    uint8_t count = 0;
    int8_t active = -1;

    for(uint8_t i=0;i<12;i++)
    {
        if(mask & (1<<i))
        {
            count++;
            active = i;
        }
    }

    if(count==1)
        return active;

    if(count==0)
        return -1;

    return -2;      // multiple
}
void printMultiSelect(uint16_t mask)
{
    Serial.print("ERROR Multiple Selects: ");

    for(uint8_t i=0;i<12;i++)
    {
        if(mask & (1<<i))
        {
            Serial.print("SL");
            Serial.print(i);
            Serial.print(" ");
        }
    }

    Serial.print(" Data=");

    Serial.println((PINA>>4),BIN);
}
void scanMatrix()
{
    uint16_t mask;

    int8_t current = getActiveSelect(mask);

    if(current==-2)
    {
        stats.multiSelects++;

        printMultiSelect(mask);

        return;
    }

    if(current==-1)
    {
        stats.noSelects++;
        return;
    }

    stats.scanCount++;

    if(current!=previousSelect)
    {
        if(previousSelect!=-1)
        {
            uint32_t pulse = micros()-selectStart;

            stats.pulseCount++;
            stats.pulseTotal += pulse;

            if(pulse>stats.longestPulse)
                stats.longestPulse = pulse;
        }

        previousSelect=current;
        selectStart=micros();

        previousData=PINA & 0xF0;

        return;
    }

    uint8_t data=PINA & 0xF0;

    if(data!=previousData)
    {
        stats.dataChanges++;

        Serial.print("DATA CHANGE  SL");
        Serial.print(current);

        Serial.print("  ");

        Serial.print(previousData>>4,BIN);

        Serial.print(" -> ");

        Serial.println(data>>4,BIN);

        previousData=data;
    }
}

void printSummary()
{
    Serial.println();
    Serial.println("========= MATRIX =========");

    Serial.print("Scans: ");
    Serial.println(stats.scanCount);

    Serial.print("No Selects: ");
    Serial.println(stats.noSelects);

    Serial.print("Multiple Selects: ");
    Serial.println(stats.multiSelects);

    Serial.print("Data Changes: ");
    Serial.println(stats.dataChanges);

    if(stats.pulseCount)
    {
        Serial.print("Average Pulse: ");

        Serial.print(
            stats.pulseTotal /
            stats.pulseCount);

        Serial.println(" us");
    }

    Serial.print("Longest Pulse: ");
    Serial.print(stats.longestPulse);
    Serial.println(" us");
}

void duplicateDataLines()
{
    // Read data lines from keyboard
    uint8_t data = PINA & (0b1111 << 4); // Mask out everything except bits 4-7

    // Clear PC4..PC7 before writing
    PORTC &= ~(0b1111 << 4);

    // Write the bits to PC4..PC7
    PORTC |= data;
}

void setup()
{
    Serial.begin(115200);

    // Select lines inputs

    DDRF = 0x00;
    DDRC &= 0xF0;

    PORTF = 0x00;
    // data out from keyboard
    DDRA = 0x00; 
    PORTA = 0x00;
    // Data outputs to cpu
    DDRC = 0xFF;
    PORTC = 0x00;

    Serial.println();
    Serial.println("==========================");
    Serial.println("CASIO SK MATRIX ANALYSER");
    Serial.println("==========================");

    Serial.println("Starting in 2 seconds...");
    delay(2000);
}

void loop(){
    duplicateDataLines();
    scanMatrix();

    if(millis()-lastPrint>1000)
    {
        lastPrint=millis();

        printSummary();
    }
}