#include <Arduino.h>
#include "debug.h"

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
    uint16_t selectLine;
    uint32_t duration;
    uint8_t dataState; // Store the state of the data lines for this select line
};
MatrixEvent events[MAX_EVENTS];
uint8_t eventCount = 0;




void debugSetup() {
    Serial.begin(115200);
}
uint8_t getSelectLine() {
    // Read the state of the select lines from PORTF (Select 0-7) and PORTC (Select 8-11)
    // Returns the index of the active select line (0-11) or -1 if no change
    //  or -2 if invalid state (multiple lines high or no lines high)
    uint8_t selectStateF = PINF; // Read the state of PORTF (Select 0-7)
    uint8_t selectStateC = PINC & 0x0F; // Read the state of PORTC (Select 8-11) and mask out other bits
    uint16_t combinedSelectState = selectStateF | (selectStateC << 8); // Combine into a 12-bit number
    //Serial.print("Select State F: "); Serial.println(selectStateF, BIN); // Debugging output
    //Serial.print("Select State C: "); Serial.println(selectStateC, BIN); // Debug
    //Serial.print("Combined Select State: "); Serial.println(combinedSelectState, BIN); // Debugging output
    if (combinedSelectState == previousSelectState) {
        return -1; // No change in select lines
    }

    previousSelectState = combinedSelectState;

    if (combinedSelectState == 0 || (combinedSelectState & (combinedSelectState - 1)) != 0) {
        return -2; // Invalid state: either no select line is high or multiple lines are high
    }

    return __builtin_ctz(combinedSelectState); // Return the index of the lowest set bit (the active select line)
}
void storeSelectAndDataLines(){
    if(getSelectLine()!=-1){
        uint8_t dataState = PINA; // Read the state of the data lines (D0-D7)
        events[eventCount].selectLine = previousSelectState; // Store the current select line (binary representation)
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
            Serial.print(": S: "); Serial.print(__builtin_ctz(events[i].selectLine)); // Print the active select line index
            Serial.print(": Select Line: "); Serial.print(events[i].selectLine,BIN); // Print the binary representation of the select line
            Serial.print(", Duration: "); Serial.print(events[i].duration);
            Serial.print(", Data State: "); Serial.println(events[i].dataState, BIN);
        }
        eventCount = 0; // Reset event count after printing
    }
}
void playScale() {
    Serial.println("Playing scale...");
    for (uint8_t i = 0; i < 12; i++) {
        // Simulate pressing a key on the matrix
        Serial.print("Pressing key for select line "); Serial.println(i);
        // Here you would add the actual code to press the key
        delay(200); // Hold the key for 200ms
        Serial.print("Releasing key for select line "); Serial.println(i);
        // Here you would add the actual code to release the key
        delay(100); // Wait before pressing the next key
    }
    Serial.println("Scale playback complete.");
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