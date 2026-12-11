#include <Arduino.h>
#include "debug.h"
#include "envelope.h"
#include "midiControl.h"
#include "octave.h"
#include "ram.h"
/*
 * ATMEGA128
 * PORTS
 * PA0-7 = Data Lines (0-3 CC [read & write]/ 4-7 notes [read & write if keyboardDataLineActive is FALSE, read only if TRUE])
 * PC0-3 = Select 8-11 (read only )
 * PF0-7 = Select 0-7 (read only)
 * PC4-7 = Data CPU 4-7 (write only if keyboardDataLineActive is TRUE )
*/

char debugBuffer[32];
uint8_t debugBufferIndex = 0;
// Scale player (type "scale" in the serial monitor). millis() is an unsigned long, so these must be too -
// an int is only 16 bits on the ATmega and would overflow after 32 seconds.
unsigned long scaleTimer = 0;
const unsigned long scaleDuration = 500; // milliseconds per note
uint8_t scaleCounter=0;
// Previous state of the Select Lines

//Debugging variables
// (In C++ "bool a, b, c = false;" only sets the LAST one - so each one is set on its own line.)
bool noteChange = false;
bool midiIn = false;
bool midiOut = false;
bool selectLines = false;
bool selectAndDataLines = false;
bool playScale = false;
bool printPORTA = false;
bool printPORTC = false;
bool printPORTF = false;
bool buttonPress = false;

void print8Bits(uint8_t value){
    for (int8_t i = 7; i >= 0; i--)
    {
        Serial.print((value >> i) & 1);
    }
}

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
bool printMIDIin() {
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

void setPrintButtonPress(bool value) {
    buttonPress = value;
}
void setPrintNotes(bool value) {
    noteChange = value;
}
void setPrintMIDIin(bool value) {
    midiIn = value;
}
void setPrintMIDIout(bool value) {
    midiOut = value;
}
void setPrintSelectLines(bool value) {
    selectLines = value;
}
void setPrintSelectAndDataLines(bool value) {
    selectAndDataLines = value;
}
void manageDebugInput() {
    //Serial.println("Received: " + String(debugBuffer));
    // Add your command handling logic here
    if (strcmp(debugBuffer, "test") == 0) {
        Serial.println(F("Test command executed."));
    } else if (strcmp(debugBuffer, "status") == 0) {
        Serial.println(F("Status: All systems operational."));
    } else if(strcmp(debugBuffer, "portc") == 0){
        Serial.print(F("PORTC: "));
        print8Bits(PINC);
    }else if(strcmp(debugBuffer, "portf") == 0){
        Serial.print(F("PORTF: "));
        print8Bits(PINF);
    }else if(strcmp(debugBuffer, "porta") == 0){
        Serial.print(F("PORTA: "));
        print8Bits(PINA);
    }else if(strcmp(debugBuffer, "portcl") == 0){
        printPORTC = !printPORTC;
    }else if(strcmp(debugBuffer, "portfl") == 0){
        printPORTF = !printPORTF;
    }else if(strcmp(debugBuffer, "portal") == 0){
        printPORTA = !printPORTA;
    }else if (strcmp(debugBuffer, "select") == 0) {
        selectLines = !selectLines; // Toggle the select line debug flag
    } else if (strcmp(debugBuffer, "selectdata") == 0) {
        selectAndDataLines = !selectAndDataLines; // Toggle the select and data line debug flag
    } else if (strcmp(debugBuffer, "scale") == 0) {
        playScale = !playScale;
        if(playScale){
            Serial.println(F("starting a scale"));
            scaleCounter = 0;
            playNote(scaleCounter, true); // first note
            scaleTimer = millis();
        }else{
            playNote(scaleCounter, false); // stop the note that is sounding
        }
    } else if(strcmp(debugBuffer, "button") == 0) {
        buttonPress = !buttonPress; // Toggle the button press debug flag
    } else if(strcmp(debugBuffer, "note") == 0) {
        noteChange = !noteChange; // Toggle the note change debug flag
    } else if(strcmp(debugBuffer, "midi") == 0) {
        midiIn = !midiIn; // Toggle the MIDI input debug flag
        midiOut = !midiOut; // Toggle the MIDI output debug flag
    }else if(strcmp(debugBuffer, "env0") == 0) {
        setEnvelope(0); // envelope off
    }else if(strcmp(debugBuffer, "env1") == 0) {
        setEnvelope(1);
    }else if(strcmp(debugBuffer, "env2") == 0) {
        setEnvelope(2);
    }else if(strcmp(debugBuffer, "env3") == 0) {
        setEnvelope(3);
    }else if(strcmp(debugBuffer, "env4") == 0) {
        setEnvelope(4);
    }else if(strcmp(debugBuffer, "env") == 0) {
        enableEnvelope(true);
    }else if(strcmp(debugBuffer, "ram") == 0) {
        setWriteProtect(true);
        setRAMAddress(4);
    }else if(strcmp(debugBuffer, "oct0") == 0) {
        setOctave(0);
    }else if(strcmp(debugBuffer, "oct3") == 0) {
        setOctave(3);
    }else {
        Serial.println(F("Unknown command."));
    }
}
void debugLoop() {
    while(Serial.available()) {
        char c = Serial.read();
        if(c == '\n' || c == '\r') { // End of line
            if(debugBufferIndex == 0) continue; // empty line (e.g. the \n of a \r\n pair) - ignore
            debugBuffer[debugBufferIndex] = '\0'; // Null-terminate the string
            manageDebugInput();
            debugBufferIndex = 0; // Reset index for next input
        }else{
            if (debugBufferIndex < sizeof(debugBuffer) - 1) {
                debugBuffer[debugBufferIndex++] = c;
            }
        }
    }
    if(printPORTA){
        Serial.print(F("port A: "));
        print8Bits(PINA);
        Serial.println();
    }
    if(printPORTC){
        Serial.print(F("port C:"));
        print8Bits(PINC);
        Serial.println();
    }
    if(printPORTF){
        Serial.print(F("port F:"));
        print8Bits(PINF);
        Serial.println();
    }
    if(playScale){
        if(millis() - scaleTimer >= scaleDuration){
            // turn the last note off and move on to the next one
            playNote(scaleCounter, false);
            scaleCounter++;
            if(scaleCounter >= 32){ // the keyboard has 32 notes (0-31)
                playScale = false;
                scaleCounter = 0;
                Serial.println(F("scale finished"));
            }else{
                Serial.print(F("playing note: "));
                Serial.println(scaleCounter);
                playNote(scaleCounter, true);
                scaleTimer = millis();
            }
        }
    }

}