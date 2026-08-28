// controls.cpp
/*
 * ATMEGA128
 * PORTS
 * PA0-7 = Data Lines (0-3 CC [read & write]/ 4-7 notes [read & write if keyboardDataLineActive is FALSE, read only if TRUE])
 * PC0-3 = Select 8-11 (read only )
 * PF0-7 = Select 0-7 (read only)
 * PC4-7 = Data CPU 4-7 (write only if keyboardDataLineActive is TRUE )
*/
#include "midiControl.h"
#include "midiDefinitions.h"
#include "ram.h"
#include "debug.h"

struct matrixEvent {
  int selectLine;
  uint8_t dataByte;
  uint16_t selectByte;
  uint32_t duration; // in microseconds
};
int numberOfEvents = 50;
matrixEvent eventBuffer[50];
uint8_t eventBufferIndex = 0;

int noteSelectListInt[32] = {
  0,0,0,0,
  1,1,1,1,
  2,2,2,2,
  3,3,3,3,
  4,4,4,4,
  5,5,5,5,
  6,6,6,6,
  7,7,7,7
};
int noteDataListInt[32] = {
  4,5,6,7,
  4,5,6,7,
  4,5,6,7,
  4,5,6,7,
  4,5,6,7,
  4,5,6,7,
  4,5,6,7,
  4,5,6,7
};

byte activeDataMasks[12]; // if there is a byte here, then it needs to be written for the select line (0-11); //CURRENTLY NOT USED???
byte previousDataByte[12];
unsigned long lastSelectChangeTime = 0;  // global or static
const unsigned long SELECT_DEBOUNCE_US = 1; // 70 µs debounce

bool noteOnOff[8][4]; // true if note is being played by the keyboard

//bool keyboardDataLineActive = true;
bool sendKeyboardDataLineToCPU= true; // the Data Keyboard Line goes straight through to the data of the CPU (e.g. FALSE means keyboard sends midi, but doesn't make sound)

uint8_t polyphonyPriority = 0; // 0=last note, 1=first note, 2=highest note, 3=lowest note

uint16_t currentSelectByte; // the selectByte - 10bits
int currentSelectLine; // a number from 0-10 saying which select line is high
uint8_t currentDataByte; // the dataByte - 8bits for the Current Select Line
byte midiOutChannel = 0;
byte midiInChannel = 0;

bool portCRead = false; // PortC is Read for Select Lines > 7 and Write for keyboard notes (Select Line < 7)

int noteIntArray[8][4] = {
    {53, 54, 55, 56},
    {57, 58, 59, 60},
    {61, 62, 63, 64},
    {65, 66, 67, 68},
    {69, 70, 71, 72},
    {73, 74, 75, 76},
    {77, 78, 79, 80},
    {81, 82, 83, 84}
};

void storeDataBitOn(int selectLine, int dataLine);
void storeDataBitOff(int selectLine, int dataLine);
void setupPortF();
void writeMIDImessage(int command, int MIDInote, int MIDIvelocity);
void writeMIDICC(int ccNumber, int ccValue);
void writeMIDIProgram(int programNumber);
void handleCC(byte ccNumber, byte ccValue);
void handlePC(byte programNumber);
void printPorts();

void printEventBuffer(){
  Serial.println("=== EVENT BUFFER ===");
  for(int i=0;i<numberOfEvents;i++){
    Serial.print("Event "); Serial.print(i); Serial.print(": ");
    Serial.print("Select Line: "); Serial.print(eventBuffer[i].selectLine); Serial.print(", ");
    Serial.print("Select Byte: "); Serial.print(eventBuffer[i].selectByte, BIN); Serial.print(", ");
    Serial.print("Data Byte: "); Serial.print(eventBuffer[i].dataByte, BIN); Serial.print(", ");
    Serial.print("Duration: "); Serial.println(eventBuffer[i].duration);
  }
  eventBufferIndex = 0; // reset index after printing
  setPrintSelectAndDataLines(false);
  setPrintSelectLines(false);
}

void setPortCRead() {
    // PC4-7 -> INPUT (high impedance)
    DDRC &= 0x0F;
    // PC4-7 -> no pull-ups
    PORTC &= 0x0F;
    portCRead = true;
}
void setPortCWrite() {
    // PC4-7 -> OUTPUT
    PORTC &= 0x0F; // first clear the bits
    DDRC |= 0xF0;
    portCRead = false;
}

void setupPorts(){
  for (int i=0;i<12;i++){
    activeDataMasks[i]=0;
  }
  /*
   * PORT SETUP - SELECT LINES (READ)
  */
  setupPortF(); // SELECT LINES 0-7
  // Configure PC0-PC3 as inputs (SELECT LINES 8-11)
  DDRC &= 0b00001111;
  // Disable pullups on PC0-PC3
  PORTC &= 0b00001111;

  /*
   * PORT SETUP - DATA LINES (READ & WRITE)
  */
  // PORTA is input for data lines
  DDRA = 0x00;
  PORTA = 0x00;  // no pull-ups
  setPortCWrite();
  
  /*
   * MIDI SETUP
  */
  DDRD |= (1 << PD3); // Set PD3 (TX) as output
  DDRD &= ~(1 << PD2); // Set PD2 (RX) as input
  //PORTD |= (1 << PD2); // Enable pull-up resistor on PD2 (RX)
  //PORTD &= ~(1 << PD3); // Ensure PD3 (TX) is low
  //UCSR1B = (1 << RXEN1) | (1 << TXEN1);  // Enable RX, TX

  Serial1.begin(31250);
  Serial.println("MIDI Serial started");
}
void setupPortF() {
  // Disable interrupts to ensure the two writes are consecutive
  uint8_t sreg = SREG;
  cli();
  MCUCSR |= (1 << JTD);
  MCUCSR |= (1 << JTD);  // must write twice within 4 cycles
  SREG = sreg;

  // Configure PF as input with no pull-ups
  DDRF = 0x00;
  PORTF = 0x00;

  delay(50); // let lines settle
  Serial.println("--- PORTF & system status ---");
  Serial.print("MCUCR = ");
  Serial.println(MCUCR, BIN);


  Serial.print("DDRF = "); Serial.println(DDRF, BIN);
  Serial.print("PORTF = "); Serial.println(PORTF, BIN);
  Serial.print("PINF = "); Serial.println(PINF, BIN);
  Serial.println("=== SINGLE PIN DEBUG START ===");
  Serial.print("ASSR=");
  Serial.println(ASSR, BIN);

  Serial.print("TCCR2=");
  Serial.println(TCCR2, BIN);

}

bool selectLinesChanged() {
  /* returns TRUE and changes currentSelectByte */
  //static uint16_t currentSelectByte = 0;
  uint8_t currentPF = PINF;       // Select 0–7  
  uint8_t currentPC = PINC;          // read PORTC 0-3 for Select 8-11
  currentPC = currentPC & 0b00001111; // mask
  uint16_t newSelectByte = currentPF | (currentPC << 8); // combine into 12-bit number
  
  if (newSelectByte == currentSelectByte) {
    /* Select Line hasn't changed */
    return false;
  }
  //Debounce: ignore if change happened too soon after last one
  unsigned long now = micros();
  if (now - lastSelectChangeTime < SELECT_DEBOUNCE_US) {
    Serial.println("bounce: ");
    Serial.println(newSelectByte,BIN);
    return false; // ignore bounce
  }
  if (newSelectByte == 0b0) {
    /* Select Line is 0 */
    // set any HIGH DATA Lines to LOW
    //DDRA = 0x0F;  // set PORTA0-3 (data) to output
    //PORTA = 0x00; // set all data lines low as this is a pulse/break
    //Serial.println("select line error (zero)");
    if(printSelectLines()){
      eventBuffer[eventBufferIndex].selectLine = -1; // error
      eventBuffer[eventBufferIndex].selectByte = newSelectByte;
      DDRA = 0x00; // set port A to input
      eventBuffer[eventBufferIndex].dataByte = PINA;
      eventBuffer[eventBufferIndex].duration = now - lastSelectChangeTime;
      eventBufferIndex++;
      if(eventBufferIndex >= numberOfEvents){
        eventBufferIndex = 0;
        printEventBuffer();
      }
    }
    currentSelectByte = newSelectByte;
    return false;
  }
  if ((newSelectByte & (newSelectByte-1)) != 0b0) {
    /* Multiple High Select Lines */
    // set any HIGH DATA Lines to LOW
    //DDRA = 0x0F;  // set PORTA0-3 (data) to output
    //PORTA = 0x00; // set all data lines low as this is a pulse/break
    //Serial.print("select line error (pulse):");
    //Serial.println(PINF);
    if(printSelectLines()){
      eventBuffer[eventBufferIndex].selectLine = -2; // error
      eventBuffer[eventBufferIndex].selectByte = newSelectByte;
      eventBuffer[eventBufferIndex].dataByte = PINA;
      eventBuffer[eventBufferIndex].duration = now - lastSelectChangeTime;
      eventBufferIndex++;
      if(eventBufferIndex >= numberOfEvents){
        eventBufferIndex = 0;
        printEventBuffer();
      }
    }
    currentSelectByte = newSelectByte;
    return false;
  }

  currentSelectByte = newSelectByte;
  currentSelectLine = __builtin_ctz(currentSelectByte); // calculates the current Select Line that is high - counts from 1
  //Serial.print("selectLine: "); Serial.println(currentSelectLine);
  if(printSelectLines()){
    eventBuffer[eventBufferIndex].selectLine = currentSelectLine;
    eventBuffer[eventBufferIndex].selectByte = newSelectByte;
    eventBuffer[eventBufferIndex].dataByte = PINA;
    eventBuffer[eventBufferIndex].duration = now - lastSelectChangeTime;
    eventBufferIndex++;
    if(eventBufferIndex >= numberOfEvents){
      eventBufferIndex = 0;
      printEventBuffer();
    }
  }
  lastSelectChangeTime = now;
  if(currentSelectLine>7){
    // we are dealing with buttons
    if(!portCRead){
      setPortCRead();
    }
  }else{
    // we are dealing with notes
    if(portCRead){
      setPortCWrite();
    }
  }
  return true;
}

void readMatrix(int select, int data){
    int8_t modelIndex =
        casioModelToLookupIndex(casioModel);

    if (modelIndex < 0)
        return;

    if (select < 0 || select >= 12)
        return;

    if (data < 0 || data >= 8)
        return;


    int16_t buttonIndex =
        buttonLookup[modelIndex][select][data];

    if (buttonIndex < 0)
        return;


    MatrixButton& button =
        matrixButtons[buttonIndex];

    if (printButtonPress()){
        Serial.print(button.name);
        Serial.print(" | MIDI PC ");
        Serial.println(button.midiProgram);
    }
    writeMIDIProgram(button.midiProgram);
}

void writeDataLines(){

    // CC data
    if (activeDataMasks[currentSelectLine] & 0x0F) {

        DDRA = activeDataMasks[currentSelectLine] & 0x0F;
        PORTA = activeDataMasks[currentSelectLine] & 0x0F;

        activeDataMasks[currentSelectLine] &= 0xF0;

        DDRA = 0x00;
        PORTA = 0x00;
    }

    // Notes
    if (currentSelectLine <= 7) {

        uint8_t pa_bits =
            activeDataMasks[currentSelectLine] & 0xF0;

        if (portCRead) {
            setPortCWrite();
        }

        // Always write the current select line's complete
        // upper nibble, INCLUDING zero.
        PORTC = (PORTC & 0x0F) | pa_bits;

    } else {

        // Select 8-11: PC4-7 are normally inputs.
        if (!portCRead) {
            setPortCRead();
        }
    }
}

void storeDataBitOn(int selectLine, int dataLine){
  //Serial.print("storeDataBitOn: s-"); Serial.print(selectLine); Serial.print(" d-"); Serial.println(dataLine);
  activeDataMasks[selectLine] |= (1 << dataLine); // sets this Data Line high for this select line
}
void storeDataBitOff(int selectLine, int dataLine){
  //Serial.print("storeDataBitOff: s-"); Serial.print(selectLine); Serial.print(" d-"); Serial.println(dataLine);
  activeDataMasks[selectLine] &= ~(1 << dataLine); // sets this Data Line high for this select line
}

void readDataLines(){
  /* READ THE (KEYBOARD & BUTTON) DATA LINES*/
  DDRA = 0x00; // set PORT A [data] to input
  //PORTA = 0x00; //set PORT A [data lines] to no pull ups
  uint8_t a = PINA;
  // IF the current selectline is greater than 7 switch PORT C to input and read PORTC bits 4-7
  if(currentSelectLine>7){
    if(!portCRead){
      setPortCRead();
    }
    uint8_t c = PINC & 0b11110000; // mask so I only read pins 4-7 (Data Lines4-7)
    currentDataByte = a | c; // combine Data Lines
  }else{
    currentDataByte = a;
  }
  //NEW WAY -- CHECK IF DATA BYTE HAS CHANGED
  if(currentDataByte != previousDataByte[currentSelectLine]){
    uint8_t diff = previousDataByte[currentSelectLine] ^ currentDataByte; // which bits have changed
    while (diff) {
        uint8_t bitIndex = __builtin_ctz(diff); // index of lowest changed bit
        bool wentHigh = (currentDataByte >> bitIndex) & 1;
        if (wentHigh) {
            // Bit went 0 -> 1
            //Serial.print("select line:"); Serial.print(currentSelectLine); Serial.print(" data line:"); Serial.println(bitIndex);
            if(currentSelectLine <= 7 && bitIndex>3){
              // BIT HAS GONE HIGH, and it is a NOTE
              if(sendKeyboardDataLineToCPU)
                storeDataBitOn(currentSelectLine,bitIndex);
              writeMIDImessage(MIDI_NOTE_ON, noteIntArray[currentSelectLine][bitIndex-4], 127);
            }else{
              /* BIT HAS GONE HIGH and it is a CC
               * No need to store this data bit as it is momentary
               * Read & process
              */
              readMatrix(currentSelectLine, bitIndex);
            }
        } else {
            // Bit went 1 -> 0
            if(currentSelectLine <= 7 && bitIndex>3){
              // BIT HAS GONE LOW and it is a NOTE
              if(sendKeyboardDataLineToCPU)
                storeDataBitOff(currentSelectLine,bitIndex);
              writeMIDImessage(MIDI_NOTE_OFF, noteIntArray[currentSelectLine][bitIndex-4], 127);
            }
        }

        diff &= (diff - 1); // clear the lowest set bit
    }
    previousDataByte[currentSelectLine] = currentDataByte;
  }
}

void storePressedKey(int selectLine, byte dataByte){
  //This is for CC messages from MIDI or ATMEGA interface
  activeDataMasks[selectLine] = activeDataMasks[selectLine] | dataByte; // OR (add the two binaries)
}

void writeMIDImessage(int command, int MIDInote, int MIDIvelocity) {
  byte status = (command ? 0x90 : 0x80) | (midiOutChannel & 0x0F); // Note On or Note Off
  Serial1.write(command);//send note on or note off command 
  Serial1.write(MIDInote);//send pitch data
  Serial1.write(MIDIvelocity);//send velocity data
  if(printMIDIout()){
    Serial.print("MIDI message sent: ");
    Serial.print(command); Serial.print(" ");
    Serial.println(MIDInote); Serial.print(" ");
  }
}

// Control Change
void writeMIDICC(int ccNumber, int ccValue) {
  byte status = 0xB0 | (midiOutChannel & 0x0F);
  Serial1.write(status);
  Serial1.write(ccNumber & 0x7F);
  Serial1.write(ccValue & 0x7F);
}

// Program Change (only 2 bytes!)
void writeMIDIProgram(int programNumber) {
  byte status = 0xC0 | (midiOutChannel & 0x0F);
  Serial1.write(status);
  Serial1.write(programNumber & 0x7F);
  Serial.print("MIDI Program Change sent: ");
  Serial.println(programNumber);
}


void checkMIDI() {
  while (Serial1.available() > 0) {
    //Serial.print("MIDI data received: ");
    byte commandByte = Serial1.read();
    
    byte status = commandByte & 0xF0;   // upper nibble = message type
    byte channel = commandByte & 0x0F;  // lower nibble = channel

    //if(channel != midiInChannel)
      //continue; // ignore this midi data - wrong channel

    switch (status) {
      case MIDI_NOTE_ON: { // Note On
        while (Serial1.available() < 2); 
        byte noteByte = Serial1.read(); 
        byte velocityByte = Serial1.read();
        int noteInt = noteByte - 53;
        if (velocityByte > 0) {
          storeDataBitOn(noteSelectListInt[noteInt], noteDataListInt[noteInt]);
        } else {
          storeDataBitOff(noteSelectListInt[noteInt], noteDataListInt[noteInt]);
        }
        break;
      }

      case MIDI_NOTE_OFF: { // Note Off
        while (Serial1.available() < 2); 
        byte noteByte = Serial1.read(); 
        byte velocityByte = Serial1.read(); // usually ignored for Note Off
        int noteInt = noteByte - 53;
        storeDataBitOff(noteSelectListInt[noteInt], noteDataListInt[noteInt]);
        break;
      }

      case MIDI_CONTROL_CHANGE: { // Control Change
        while (Serial1.available() < 2); 
        byte ccNumber = Serial1.read(); 
        byte ccValue  = Serial1.read();
        handleCC(ccNumber, ccValue);
        break;
      }

      case MIDI_PROGRAM_CHANGE: { // Program Change
        while (Serial1.available() < 1); 
        byte programNumber = Serial1.read();
        handlePC(programNumber);
        break;
      }
    }
  }
}
void handleCC(byte ccNumber, byte ccValue) {
  Serial.print("CC received: ");
  Serial.print(ccNumber);
  Serial.print(" Value: ");
  Serial.println(ccValue);
  if(ccNumber == SAMPLE_CC) {
    Serial.print("Set Sample/Synth to ");
    Serial.println(ccValue);
    if(ccValue < 64){
      setAddress(ccValue);
      //update menu 
    }
  }
}

void handlePC(byte programNumber) {
  // Change instrument / patch here
  Serial.print("Program Change received: ");
  Serial.println(programNumber);
  switch(programNumber){
    case PROGRAM_PIANO:
      Serial.println("Piano");
      storeDataBitOn(6,3); //Select 6, Data 3
      break;
    case PROGRAM_BRASS_ENSEMBLE:
      storeDataBitOn(6,2); //Select 6, Data 2
      break;
    case PROGRAM_TRUMPET:
      Serial.println("Trumpet");
      storeDataBitOn(6,1); //Select 6, Data 1
      break;
    case PROGRAM_SYNTH_DRUMS:
      Serial.println("Synth Drums");
      storeDataBitOn(6,0); //Select 6, Data 0
      break;
    case PROGRAM_JAZZ_ORGAN:
      Serial.println("Jazz Organ");
      storeDataBitOn(5,0); //Select 5, Data 0
      break;
    case PROGRAM_PIPE_ORGAN:
      Serial.println("Pipe Organ");
      storeDataBitOn(5,1); //Select 5, Data 1
      break;
    case PROGRAM_FLUTE:
      Serial.println("Flute");
      storeDataBitOn(5,2); //Select 5, Data 2
      break;
    case PROGRAM_HUMAN_VOICE:
      Serial.println("Human Voice");
      storeDataBitOn(5,3); //Select 5, Data 3
      break;
    case PROGRAM_SAMPLE_SOUND_1:
      Serial.println("Sampling Sound 1");
      storeDataBitOn(3,0); //Select 3, Data 0
      break;
    case PROGRAM_HARMONIC_SYNTH:
      Serial.println("Harmonic Synth");
      storeDataBitOn(3,1); //Select 3, Data 1
      break;
    case PROGRAM_MEMORY_PLAY:
      Serial.println("Memory Play");
      storeDataBitOn(1,0); //Select 1, Data 0
      break;
    case PROGRAM_TEMPO_UP:
      Serial.println("Tempo Up");
      storeDataBitOn(2,0); //Select 2, Data 0
      break;
    case PROGRAM_TEMPO_DOWN:
      Serial.println("Tempo Down");
      storeDataBitOn(2,1); //Select 2, Data 1
      break;
    case PROGRAM_RESET:
      Serial.println("Reset");
      storeDataBitOn(1,1 ); //Select 1, Data 1
      break;
    case MODE_NORMAL:
      Serial.println("Normal");
      storeDataBitOn(7,0); //Select 7, Data 0
      break;
    case MODE_POWER_ON:
      Serial.println("Power On");
      storeDataBitOn(9,0  ); //Select 9, Data 0
      break;
    case MODE_POWER_OFF:
      Serial.println("Power Off");
      storeDataBitOn(9,7  ); //Select 9, Data 7
      break;
    case MODE_CHORD:
      Serial.println("Chord");
      storeDataBitOn(7,3); //Select 7, Data 3
      break;
    case MODE_RECORD:
      Serial.println("Record");
      storeDataBitOn(9,1); //Select 9, Data 1
      break;
    case PROGRAM_ONE_KEY_PLAY_L:
      Serial.println("One Key Play L");
      storeDataBitOn(8,4); //Select 8, Data 4
      break;
    case PROGRAM_ONE_KEY_PLAY_R:
      Serial.println("One Key Play R");
      storeDataBitOn(8,5); //Select 8, Data 5
      break;
    case MODE_DEMO:
      Serial.println("Demo");
      storeDataBitOn(8,3); //Select 8, Data 3
      break;
    case PROGRAM_SAMPLING_LOOP:
      Serial.println("Sampling Sound Loop");
      storeDataBitOn(8,1); //Select 8, Data 1
      break;
    case PROGRAM_SAMPLING_NORMAL:
      Serial.println("Sampling Sound Sample");
      storeDataBitOn(8,0); //Select 8, Data 0
      break;
    case PROGRAM_HARMONIC_SYNTH_TIMBRE :
      Serial.println("Harmonic Synth Timbre");
      storeDataBitOn(0,1); //Select 0, Data 1
      break;
    case PROGRAM_ENVELOPE_SELECT:
      Serial.println("Envelope Select");
      storeDataBitOn(0,2); //Select 0, Data 2
      break;
    case PROGRAM_RHYTHM_SELECT:
      Serial.println("Rhythm Select");
      storeDataBitOn(1,2); //Select 1, Data 2
      break;
    case PROGRAM_FILL_IN:
      Serial.println("Fill In");
      storeDataBitOn(1,3); //Select 1, Data 3
      break;
    case PROGRAM_VIBRATO:
      Serial.println("Vibrato");
      storeDataBitOn(0,3); //Select 0, Data 3
      break;
    case PROGRAM_DELETE:
      Serial.println("Delete");
      storeDataBitOn(2,2); //Select 2, Data 2
      break;
    case PROGRAM_CLEAR:
      Serial.println("Clear");
      storeDataBitOn(2,3); //Select 2, Data 3
      break;
  }
}

void printPorts() {
  Serial.println("--- PORT STATUS ---");
  Serial.println("PINA = "); Serial.println(PINA, BIN);
  //Serial.print("PINB = "); Serial.println(PINB, BIN);
  Serial.println("PINC = "); Serial.println(PINC, BIN);
  //Serial.print("PIND = "); Serial.println(PIND, BIN);
  //Serial.print("PINE = "); Serial.println(PINE, BIN);
  Serial.println("PINF = "); Serial.println(PINF, BIN);
  //Serial.print("PING = "); Serial.println(PING, BIN);
  Serial.println("-------------------");
}

void playNote(int note, bool onOff){
  if(onOff)
    storeDataBitOn(noteSelectListInt[note],noteDataListInt[note]);
  if(!onOff)
      storeDataBitOff(noteSelectListInt[note],noteDataListInt[note]);
}