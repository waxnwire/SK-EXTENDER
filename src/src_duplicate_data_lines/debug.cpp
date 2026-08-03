#include <Arduino.h>
#include "debug.h"
#include "playScale.h"

char debugBuffer[32];
uint8_t debugBufferIndex = 0;
// Previous state of the Select Lines
uint16_t previousSelectState = 0; //binary representation of the previous state of the select lines (PINF and PINC)
//binary representation of the previous state of the data lines for each select line (0-11). 
// Each byte represents the state of the data lines for that select line.
uint8_t previousDataState[12] = {0,0,0,0,0,0,0,0,0,0,0,0}; 
uint8_t matrixCounter  = 0; // Counter for debugging purposes
uint32_t lastTime = 0;
#define MAX_EVENTS 30
struct MatrixEvent
{
    int16_t selectLine; // stores the number (0-11) of the select line that changed state
    uint16_t selectState; // Store the state (binary representation) of the select lines for this event
    uint32_t duration;
    uint8_t dataState; // Store the state of the data lines for this select line
};
MatrixEvent events[MAX_EVENTS];
uint8_t eventCount = 0;
void print8Bits(uint8_t value){
    for (int8_t i = 7; i >= 0; i--)
    {
        Serial.print((value >> i) & 1);
    }
}
void print12Bits(uint16_t value){
    for (int8_t i = 11; i >= 0; i--)
    {
        Serial.print((value >> i) & 1);
    }
}
void debugSetup() {
    Serial.begin(115200);
}
int8_t getSelectLine() {
    // Read the state of the select lines from PORTF (Select 0-7) and PORTC (Select 8-11)
    // Returns the index of the active select line (0-11) or -1 if no change
    //  or -2 if invalid state (multiple lines high or no lines high)
    uint8_t selectStateF = PINF; // Read the state of PORTF (Select 0-7)
    uint8_t selectStateC = PINC & 0x0F; // Read the state of PORTC (Select 8-11) and mask out other bits
    if(selectStateC != 0){
        //Serial.print("PORTC Select Lines (8-11) Active: ");
        //print8Bits(selectStateC);
        //Serial.println();
    }
    uint16_t combinedSelectState = selectStateF | (selectStateC << 8); // Combine into a 12-bit number
    if (combinedSelectState == previousSelectState) {
        return -1; // No change in select lines
    }
    // Update the previous state for the next call
    previousSelectState = combinedSelectState;
    if (combinedSelectState == 0){
        // No select lines are high, which is an invalid state for this application
        //Serial.println("No select lines are high. Invalid state.");
        return -2; // Invalid state: no select lines are high
    }
        
    if((combinedSelectState & (combinedSelectState - 1)) != 0) {
        /*
        Serial.print("MULTI: F-");
        print8Bits(selectStateF);
        Serial.print(" : C-");
        print8Bits(selectStateC);
        Serial.print(" : Combined-");
        print12Bits(combinedSelectState);
        Serial.println();
        */
        return -3; // Invalid state: either no select line is high or multiple lines are high
    }
    return __builtin_ctz(combinedSelectState); // Return the index of the lowest set bit (the active select line)
}
void storeSelectAndDataLines(){
    int selectLine = getSelectLine();
    if(selectLine > 0){
        uint8_t dataState = PINA; // Read the state of the data lines (D0-D7)
        events[eventCount].selectLine = selectLine; // Store the current select line (0-11)
        events[eventCount].selectState = previousSelectState; // Store the state of the select lines (binary representation)
        events[eventCount].duration = micros() - lastTime; // Store the timestamp (duration since last change)
        events[eventCount].dataState = dataState; // Store the state of the data lines  (binary representation)
        eventCount++;
        lastTime = micros(); // Update the last timestamp
    }
}
void selectAndDataLines() {
    while(eventCount < MAX_EVENTS){
        storeSelectAndDataLines();
        delay(10); // Small delay to avoid flooding the serial output
        
    }
    if(eventCount >= MAX_EVENTS){
        Serial.println("Event buffer full. Printing events...");
        for(uint8_t i=0; i<eventCount; i++){
            Serial.print("Event "); Serial.print(i);
            Serial.print(": S: "); Serial.print(events[i].selectLine); // Print the active select line index
            Serial.print(": Select Line: "); Serial.print(events[i].selectState,BIN); // Print the binary representation of the select line
            Serial.print(", Duration: "); Serial.print(events[i].duration);
            Serial.print(", Data State: "); Serial.println(events[i].dataState, BIN);
        }
        eventCount = 0; // Reset event count after printing
    }
}
void manageDebugInput() {
    Serial.println("Received: " + String(debugBuffer));
    // Add your command handling logic here
    if (strcmp(debugBuffer, "test") == 0) {
        Serial.println("Test command executed.");
    } else if (strcmp(debugBuffer, "status") == 0) {
        Serial.println("Status: All systems operational.");
    } else if (strcmp(debugBuffer, "lines") == 0) {
        selectAndDataLines();
    } else if (strcmp(debugBuffer, "scale") == 0) {
        playScale();
    } else {
        Serial.println("Unknown command.");
    }
}
void debugLoop() {
    while(Serial.available()) {
        char c = Serial.read();
        if(c == '\n' || c == '\r') { // End of line
            debugBuffer[debugBufferIndex] = '\0'; // Null-terminate the string
            manageDebugInput();
            debugBufferIndex = 0; // Reset index for next input
        }else{
            if (debugBufferIndex < sizeof(debugBuffer) - 1) {
                debugBuffer[debugBufferIndex++] = c;
            }
        }
    }
}