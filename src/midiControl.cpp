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
const unsigned long SELECT_DEBOUNCE_US = 10; // 70 µs debounce

bool noteOnOff[8][4]; // true if note is being played by the keyboard

bool keyboardDataLineActive = true;
bool sendKeyboardDataLineToCPU= true; // the Data Keyboard Line goes straight through to the data of the CPU (e.g. FALSE means keyboard sends midi, but doesn't make sound)

uint8_t polyphonyPriority = 0; // 0=last note, 1=first note, 2=highest note, 3=lowest note

uint16_t currentSelectByte; // the selectByte - 10bits
int currentSelectLine; // a number from 0-10 saying which select line is high
uint8_t currentDataByte; // the dataByte - 8bits for the Current Select Line
byte midiOutChannel = 0;
byte midiInChannel = 0;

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

void setupPorts(){
  for (int i=0;i<12;i++){
    activeDataMasks[i]=0;
  }
  /*
   * PORT SETUP - SELECT LINES (READ)
  */
  //PORT C 0-3 is input for select lines 8-11
  DDRC = 0x00; // PORT C as input
  PORTC = 0x00;  // no pull-ups

  setupPortF();
  /*
   * PORT SETUP - DATA LINES (READ & WRITE)
  */
  // PORTA is input for data lines
  DDRA = 0x00;
  PORTA = 0x00;  // no pull-ups

  if(keyboardDataLineActive){
    // DATA CPU LINES 
    // Configure PA4..PA7 as inputs
    DDRC |= 0b11110000;
  }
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
  static uint16_t currentSelectByte = 0;
  bool result;
  uint8_t currentPF = PINF;       // Select 0–7
  //Serial.print("PINF: "); Serial.println(currentPF,BIN);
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
    return false; // ignore bounce
  }
  lastSelectChangeTime = now;
  
  if (newSelectByte == 0b0 || (newSelectByte & (newSelectByte - 1)) != 0b0) {
    /* Select Line is 0 or is a pulse */
    // set any HIGH DATA Lines to LOW
    //DDRA = 0x0F;  // set PORTA0-3 (data) to output
    //PORTA = 0x00; // set all data lines low as this is a pulse/break
    //PORTE &= ~0b00111100;   // clears bits 2,3,4,5
    //Serial.println("select line error (pulse or zero)");
    return false;
  }

  currentSelectByte = newSelectByte;
  currentSelectLine = __builtin_ctz(currentSelectByte); // calculates the current Select Line that is high
  //Serial.print("selectLine: "); Serial.println(currentSelectLine);

  return true;
}

void readMatrix(int s, int d){
  Serial.print("d: ");  Serial.print(d);  Serial.print("  s: ");  Serial.println(s);
  // data and select lines
  switch(d){
    case 0: // data line 0
    if(s==0){
      Serial.println("portamento");
      writeMIDIProgram(PROGRAM_PORTAMENTO);
    }
    if(s==1){
      Serial.println("memory play");
      writeMIDIProgram(PROGRAM_MEMORY_PLAY);
    }
    if(s==2){
      Serial.println("tempo+");
      writeMIDIProgram(PROGRAM_TEMPO_UP);
    }
    if(s==3){
      Serial.println("sampling sound");
      writeMIDIProgram(PROGRAM_SAMPLING_SOUND);
    }
    if(s==4){
      Serial.println("NA4");
    }
    if(s==5){
      Serial.println("Jazz Organ");
      writeMIDIProgram(PROGRAM_JAZZ_ORGAN);
    }
    if(s==6){
      Serial.println("Synth Drums");
      writeMIDIProgram(PROGRAM_SYNTH_DRUMS);
    }
    if(s==7){
      Serial.println("Normal");
      writeMIDIProgram(PROGRAM_NORMAL);
    }
    if(s==8){
      Serial.println("Sampling");
      writeMIDIProgram(PROGRAM_SAMPLING_SOUND_SAMPLE);
    }
    if(s==9){
      Serial.println("Play");
      writeMIDIProgram(PROGRAM_POWER_ON);
    }
    break;
  case 1: // data line 1
    if(s==0){
      Serial.println("harmonic synth");
      writeMIDIProgram(PROGRAM_HARMONIC_SYNTH);
    }
    if(s==1){
      Serial.println("reset");
      writeMIDIProgram(PROGRAM_RESET);
    }
    if(s==2){
      Serial.println("tempo-");
      writeMIDIProgram(PROGRAM_TEMPO_DOWN);
    }
    if(s==3){
      Serial.println("harmoinic synth sound");
      writeMIDIProgram(PROGRAM_HARMONIC_SYNTH_TIMBRE);
    }
    if(s==4){
      Serial.println("NA1-4");
    }
    if(s==5){
      Serial.println("Pipe Organ");
      writeMIDIProgram(PROGRAM_PIPE_ORGAN);
    }
    if(s==6){
      Serial.println("Trumpet");
      writeMIDIProgram(PROGRAM_TRUMPET);
    }
    if(s==7){
      Serial.println("Solo1");
      writeMIDIProgram(PROGRAM_SOLO1);
    }
    if(s==8){
      Serial.println("Loop Set");
      writeMIDIProgram(PROGRAM_SAMPLING_SOUND_LOOP);
    }
    if(s==9){
      Serial.println("Record");
      writeMIDIProgram(PROGRAM_RECORD);
    }
    break;
  case 2: // data line 2
    if(s==0){
      Serial.println("Envelope Select");
      writeMIDIProgram(PROGRAM_ENVELOPE_SELECT);
    }
    if(s==1){
      Serial.println("Rhythm Select");
      writeMIDIProgram(PROGRAM_RHYTHM_SELECT);
      printPorts();
    }
    if(s==2){
      Serial.println("delete");
      writeMIDIProgram(PROGRAM_DELETE);
    }
    if(s==3){
      Serial.println("NA2-3");
    }
    if(s==4){
      Serial.println("NA2-4");
    }
    if(s==5){
      Serial.println("Flute");
      writeMIDIProgram(PROGRAM_FLUTE);
    }
    if(s==6){
      Serial.println("Brass Ens.");
      writeMIDIProgram(PROGRAM_BRASS_ENSEMBLE);
    }
    if(s==7){
      Serial.println("Solo2");
      writeMIDIProgram(PROGRAM_SOLO2);
    }
    if(s==8){
      Serial.println("NA2-8");
    }
    if(s==9){
      Serial.println("record-2");
      writeMIDIProgram(PROGRAM_RECORD);
    }
    break;
  case 3: // data line 3
    if(s==0){
      Serial.println("Vibrato");
      writeMIDIProgram(PROGRAM_VIBRATO);
    }
    if(s==1){
      Serial.println("Fill In");
      writeMIDIProgram(PROGRAM_FILL_IN);
    }
    if(s==2){
      Serial.println("clear");
      writeMIDIProgram(PROGRAM_CHORD);
    }
    if(s==3){
      Serial.println("NA3");
    }
    if(s==4){
      Serial.println("NA4");
    }
    if(s==5){
      Serial.println("Human Voice");
      writeMIDIProgram(PROGRAM_HUMAN_VOICE);
    }
    if(s==6){
      Serial.println("Piano");
      writeMIDIProgram(PROGRAM_PIANO);
    }
    if(s==7){
      Serial.println("chord");
      writeMIDIProgram(PROGRAM_CHORD);
      printPorts();
    }
    if(s==8){
      
      Serial.println("demo");
      writeMIDIProgram(PROGRAM_DEMO);
    }
    if(s==9){
      Serial.println("NA9");
    }
    break;
  case 4: // data line 4
    if(s==8){
      Serial.println("one key play R");
      writeMIDIProgram(PROGRAM_ONE_KEY_PLAY_R);
    }
    break;
  case 5: // data line 5
    if(s==8){
      Serial.println("one key play L");
      writeMIDIProgram(PROGRAM_ONE_KEY_PLAY_L);
    }
    break;
  case 7: // data line 7
    if(s==9){
      Serial.println("power off");
      writeMIDIProgram(PROGRAM_POWER_OFF);
    }
    break;
  }
}

void writeDataLines(){
  /* 
   * PORTA 0-3 is for CC
   * PORTA 4-7 is for Notes IF keyboardDataLineActive FALSE
   * PORTC 4-7 = Data CPU 4-7 (bit shifted) is for Notes IF keyboardDataLineActive is TRUE
  */
  if (activeDataMasks[currentSelectLine] & 0x0F) { // masked for bits 0-3
    Serial.println("writing CC");
    // true if any of the first 4 bits (0–3) are HIGH
    // these are CONTROL CHANGES not NOTES
    DDRA = activeDataMasks[currentSelectLine] & 0b00001111; // set PORT A 0-3 to output
    PORTA = activeDataMasks[currentSelectLine] & 0b00001111; // only write the CC data to port A
    
    // clear (set LOW) the first 4 bits
    activeDataMasks[currentSelectLine] &= 0xF0;   // 11110000b
    DDRA = 0x00; //set PORTA back to input
    PORTA = 0x00;  // no pull-ups
  }

  if (keyboardDataLineActive) { // masked for bits 4-7
    uint8_t pa_bits = activeDataMasks[currentSelectLine] & 0xF0; // Mask out everything except bits 4-7
    //Serial.println("writing NOTES");
    // true if any of the last 4 bits (4–7) are HIGH
    // IF using CPU & Keyboard data lines THEN use PORTC 4-7 for the data lines to CPU
    
    PORTC = pa_bits & 0b11110000; // Step 2: Write the upper nibble to PC4..PC7
    // IF only using combined CPU&KEY Data Lines then use PORTA and turn on those pins as outputs
  }
}

void storeDataBitOn(int selectLine, int dataLine){
  Serial.print("storeDataBitOn: s-"); Serial.print(selectLine); Serial.print(" d-"); Serial.println(dataLine);
  activeDataMasks[selectLine] |= (1 << dataLine); // sets this Data Line high for this select line
}
void storeDataBitOff(int selectLine, int dataLine){
  Serial.print("storeDataBitOff: s-"); Serial.print(selectLine); Serial.print(" d-"); Serial.println(dataLine);
  activeDataMasks[selectLine] &= ~(1 << dataLine); // sets this Data Line high for this select line
}

void readDataLines(){
  /* READ THE (KEYBOARD & BUTTON) DATA LINES*/
  DDRA = 0x00; // set PORT A [data] to input
  //PORTA = 0x00; //set PORT A [data lines] to no pull ups
  currentDataByte = PINA;
  //NEW WAY -- CHECK IF DATA BYTE HAS CHANGED
  if(currentDataByte != previousDataByte[currentSelectLine]){
    uint8_t diff = previousDataByte[currentSelectLine] ^ currentDataByte; // which bits have changed
    while (diff) {
        uint8_t bitIndex = __builtin_ctz(diff); // index of lowest changed bit
        bool wentHigh = (currentDataByte >> bitIndex) & 1;

        if (wentHigh) {
            // Bit went 0 -> 1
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
  Serial.print("MIDI message sent: ");
  Serial.print(command); Serial.print(" ");
  Serial.println(MIDInote); Serial.print(" ");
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
    case PROGRAM_SAMPLING_SOUND:
      Serial.println("Sampling Sound");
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
    case PROGRAM_NORMAL:
      Serial.println("Normal");
      storeDataBitOn(7,0); //Select 7, Data 0
      break;
    case PROGRAM_POWER_ON:
      Serial.println("Power On");
      storeDataBitOn(9,0  ); //Select 9, Data 0
      break;
    case PROGRAM_POWER_OFF:
      Serial.println("Power Off");
      storeDataBitOn(9,7  ); //Select 9, Data 7
      break;
    case PROGRAM_CHORD:
      Serial.println("Chord");
      storeDataBitOn(7,3); //Select 7, Data 3
      break;
    case PROGRAM_RECORD:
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
    case PROGRAM_DEMO:
      Serial.println("Demo");
      storeDataBitOn(8,3); //Select 8, Data 3
      break;
    case PROGRAM_SAMPLING_SOUND_LOOP:
      Serial.println("Sampling Sound Loop");
      storeDataBitOn(8,1); //Select 8, Data 1
      break;
    case PROGRAM_SAMPLING_SOUND_SAMPLE:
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