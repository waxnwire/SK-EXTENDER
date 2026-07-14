#include <Arduino.h>

/*
=========================================================
Casio SK Matrix Duplicate Select Line
Data OUT Data IN

Select lines:
PF0-PF7 = S0-S7 (INPUTS from Casio)
PA4-7 (data out from keyboard) => PC4-7 (data in to casio CPU)
*/

void setup()
{
    Serial.begin(115200);

    Serial.println();
    Serial.println("==========================");
    Serial.println("CASIO SK DUPLICATE DATA LINES");
    Serial.println("==========================");


    // Select inputs

    DDRF = 0x00;
    PORTF = 0x00;

    // data out from keyboard
    DDRA = 0x00; 
    PORTA = 0x00;
    // Data outputs to cpu
    DDRC = 0xFF;
    PORTC = 0x00;

    Serial.println("Starting in 2 seconds...");
    delay(2000);
}
void loop()
{
    // Read select lines
    // Read data lines from keyboard
    uint8_t data = PINA & (0b1111 << 4); // Mask out everything except bits 4-7

    // Clear PC4..PC7 before writing
    PORTC &= ~(0b1111 << 4);

    // Write the bits to PC4..PC7
    PORTC |= data;
}