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
int scaleTimer = 0;
int scaleDuration = 1000;
uint8_t scaleCounter=0;
// Previous state of the Select Lines

//Debugging variables
bool noteChange, midiIn, midiOut, selectLines, selectAndDataLines, playScale = false;
bool printPORTA, printPORTC, printPORTF = false;
bool buttonPress = false;

void print12Bits(uint16_t value)
{
    for (int8_t i = 11; i >= 0; i--)
    {
        Serial.print((value >> i) & 1);
    }
}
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

void setPrintButtonPress(bool value) {
    buttonPress = value;
}
void setPrintNotes(bool value) {
    noteChange = value;
}
void setPrintMidiIn(bool value) {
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
        Serial.println("Test command executed.");
    } else if (strcmp(debugBuffer, "status") == 0) {
        Serial.println("Status: All systems operational.");
    } else if(strcmp(debugBuffer, "portc") == 0){
        Serial.print("PORTC: ");
        print8Bits(PINC);
    }else if(strcmp(debugBuffer, "portf") == 0){
        Serial.print("PORTF: ");
        print8Bits(PINF);
    }else if(strcmp(debugBuffer, "porta") == 0){
        Serial.print("PORTA: ");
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
        Serial.println("starting a scale");
        scaleTimer = micros();
        playScale = !playScale;
    } else if(strcmp(debugBuffer, "button") == 0) {
        buttonPress = !buttonPress; // Toggle the button press debug flag
    } else if(strcmp(debugBuffer, "note") == 0) {
        noteChange = !noteChange; // Toggle the note change debug flag
    } else if(strcmp(debugBuffer, "midi") == 0) {
        midiIn = !midiIn; // Toggle the MIDI input debug flag
        midiOut = !midiOut; // Toggle the MIDI output debug flag
    }else if(strcmp(debugBuffer, "env1") == 0) {
        setEnvelope(0);
    }else if(strcmp(debugBuffer, "env2") == 0) {
        setEnvelope(1);
    }else if(strcmp(debugBuffer, "env3") == 0) {
        setEnvelope(2);
    }else if(strcmp(debugBuffer, "env4") == 0) {
        setEnvelope(3);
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
    if(printPORTA){
        Serial.print("port A: ");
        print8Bits(PINA);
        Serial.println();
    }
    if(printPORTC){
        Serial.print("port C:");
        print8Bits(PINC);
        Serial.println();
    }
    if(printPORTF){
        Serial.print("port F:");
        print8Bits(PINF);
        Serial.println();
    }
    if(playScale){
        int timeNow = micros() - scaleTimer;
        if(scaleTimer>scaleDuration){
            //set not to off and progress to the next tone
            playNote(scaleCounter,false);
            scaleCounter++;
            Serial.print("playing note: ");
            Serial.println(scaleCounter);   
            playNote(scaleCounter, true);
            scaleTimer=timeNow;
        }
    }

}