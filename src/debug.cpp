#include <Arduino.h>
#include "debug.h"

char debugBuffer[32];
uint8_t debugBufferIndex = 0;
// Previous state of the Select Lines

//Debugging variables
bool buttonPress, noteChange, midiIn, midiOut, selectLines, selectAndDataLines = false;

bool printButtonPress() {
    // Implement your button press printing logic here
    return buttonPress;
}
bool printNotes() {
    // Implement your note printing logic here
    return noteChange;
}
bool printMIDIout() {
    // Implement your MIDI output printing logic here
    return midiOut; // Placeholder return value
}
bool printMidiIn() {
    // Implement your MIDI input printing logic here
    return midiIn; // Placeholder return value
}
bool printSelectLines() {
    // Implement your select line printing logic here
    return selectLines; // Placeholder return value
}
bool printSelectAndDataLines() {
    // Implement your select and data line printing logic here
    return selectAndDataLines; // Placeholder return value
}

void manageDebugInput() {
    Serial.println("Received: " + String(debugBuffer));
    // Add your command handling logic here
    if (strcmp(debugBuffer, "test") == 0) {
        Serial.println("Test command executed.");
    } else if (strcmp(debugBuffer, "status") == 0) {
        Serial.println("Status: All systems operational.");
    } else if (strcmp(debugBuffer, "lines") == 0) {
        //selectAndDataLines();
    } else if (strcmp(debugBuffer, "scale") == 0) {
        //playScale();
    } else if(strcmp(debugBuffer, "button") == 0) {
        buttonPress = !buttonPress; // Toggle the button press debug flag
    } else if(strcmp(debugBuffer, "note") == 0) {
        noteChange = !noteChange; // Toggle the note change debug flag
    } else if(strcmp(debugBuffer, "midi") == 0) {
        midiIn = !midiIn; // Toggle the MIDI input debug flag
    }else {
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