// controls.cpp
/*
 * ATMEGA128
 * PORTS
 * PA0-7 = Data Lines (0-3 CC / 4-7 note) coming from keyboard
 * PC0-3 = Select 8-11
 * PF0-7 = Select 0-7
 * PC4-7 = Data CPU 4-7 
*/
#include "midiControl.h"

const byte noteON    = 0b10010000;//144 = 10010000 in binary, note on command
const byte noteOFF   = 0b10000000;//128 = 10000000 in binary, note off command
const byte controlChange = 0xB0; //
const byte programChange = 0xC0; //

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

void setupPorts(){
  for (int i=0;i<12;i++){
    activeDataMasks[i]=0;
  }
  // PORTA is input for data lines
  DDRA = 0x00;
  PORTA = 0x00;  // no pull-ups
  //PORTB is input for select lines
  //DDRB = 0x00;
  //PORTB = 0b11110000;
  //PORTB is output for RAM Chip
  DDRB = 0xFF; // PORT C as output

  //PORT C 4-7 is output
  DDRC |= (0b1111 << 4);

  setupPortF();

  //SELECT LINES
  setupPortF();

  if(keyboardDataLineActive){
    // DATA CPU LINES 
    // Configure PA4..PA7 as inputs
    DDRA &= ~(0b1111 << 4); // Clear bits 4,5,6,7 to set as input
    // Configure PE2..PE5 as outputs
    DDRE |= (0b1111 << 2);  // Set bits 2,3,4,5 as output
  }
  Serial1.begin(31250);
}
void setupPortF() {
  // Disable JTAG (must write JTD twice within 4 cycles)
  MCUCSR |= (1 << JTD);
  MCUCSR |= (1 << JTD);

  // Disable ADC (so PF pins are digital I/O)
  ADCSRA &= ~(1 << ADEN);

  // Configure PF as inputs with no pull-ups
  DDRF = 0x00;
  PORTF = 0x00;

  delay(50); // let lines settle
  Serial.println("--- PORTF & system status ---");
}

bool selectLinesChanged() {
  /* returns TRUE and changes currentSelectByte */
  static uint16_t currentSelectByte = 0;
  bool result;
  uint8_t currentPF = PINF;       // Select 0–7
  uint8_t currentPB = (PINB >> 4) & 0x0F; // Select 8–11
  uint16_t newSelectByte = currentPF | (currentPB << 8); // combine into 12-bit number

  if (newSelectByte == currentSelectByte) {
    /* Select Line hasn't changed */
    return false;
  }
  /* Debounce: ignore if change happened too soon after last one
  unsigned long now = micros();
  if (now - lastSelectChangeTime < SELECT_DEBOUNCE_US) {
    return false; // ignore bounce
  }
  lastSelectChangeTime = now;
  */
  if (newSelectByte == 0b0 || (newSelectByte & (newSelectByte - 1)) != 0b0) {
    /* Select Line is 0 or is a pulse */
    // set any HIGH DATA Lines to LOW
    //DDRA = 0x0F;  // set PORTA0-3 (data) to output
    //PORTA = 0x00; // set all data lines low as this is a pulse/break
    PORTE &= ~0b00111100;   // clears bits 2,3,4,5
    return false;
  }

  currentSelectByte = newSelectByte;
  currentSelectLine = __builtin_ctz(currentSelectByte); // calculates the current Select Line that is high
  //Serial.print("selectLine: "); Serial.println(currentSelectLine);

  return true;
}

void readMatrix(int s, int d){
  //Serial.print("d: ");
  //Serial.print(d);
  //Serial.print("  s: ");
  //Serial.println(s);
  // data and select lines
  switch(d){
    case 0:
    if(s==0){
      Serial.println("portamento");
      writeMIDICC(65,64);
    }
    if(s==1){
      Serial.println("memory play");
    }
    if(s==2){
      Serial.println("tempo+");
    }
    if(s==3){
      Serial.println("sampling sound");
    }
    if(s==4){
      Serial.println("NA4");
    }
    if(s==5){
      Serial.println("Jazz Organ");
    }
    if(s==6){
      Serial.println("Synth Drums");
    }
    if(s==7){
      Serial.println("Normal");
    }
    if(s==8){
      Serial.println("Sampling");
    }
    if(s==9){
      Serial.println("Play");
    }
    break;
  case 1:
    if(s==0){
      Serial.println("harmonic synth");
    }
    if(s==1){
      Serial.println("reset");
    }
    if(s==2){
      Serial.println("tempo-");
    }
    if(s==3){
      Serial.println("harmoinic synth sound");
    }
    if(s==4){
      Serial.println("NA1-4");
    }
    if(s==5){
      Serial.println("Pipe Organ");
    }
    if(s==6){
      Serial.println("Trumpet");
    }
    if(s==7){
      Serial.println("Solo1");
    }
    if(s==8){
      Serial.println("Loop Set");
    }
    if(s==9){
      Serial.println("Record");
    }
    break;
  case 2:
    if(s==0){
      Serial.println("Envelope Select");
    }
    if(s==1){
      Serial.println("Rhythm Select");
    }
    if(s==2){
      Serial.println("delete");
    }
    if(s==3){
      Serial.println("NA2-3");
    }
    if(s==4){
      Serial.println("NA2-4");
    }
    if(s==5){
      Serial.println("Flute");
    }
    if(s==6){
      Serial.println("Brass Ens.");
    }
    if(s==7){
      Serial.println("Solo2");
    }
    if(s==8){
      Serial.println("NA2-8");
    }
    if(s==9){
      Serial.println("record-2");
    }
    break;
  case 3:
    if(s==0){
      Serial.println("Vibrato");
    }
    if(s==1){
      Serial.println("Fill In");
    }
    if(s==2){
      Serial.println("clear");
    }
    if(s==3){
      Serial.println("NA3");
    }
    if(s==4){
      Serial.println("NA4");
    }
    if(s==5){
      Serial.println("Human Voice");
    }
    if(s==6){
      Serial.println("Piano");
    }
    if(s==7){
      Serial.println("chord");
    }
    if(s==8){
      Serial.println("NA8");
    }
    if(s==9){
      Serial.println("demo");
    }
    break;
  case 4:
    if(s==8){
      Serial.println("one key play R");
    }
    break;
  case 5:
    if(s==8){
      Serial.println("one key play L");
    }
    break;
  case 7:
    if(s==8){
      Serial.println("power off");
    }
    break;
  }
}

void writeDataLines(){
  /* 
   * PORTA 0-3 is for CC
   * PORTA 4-7 is for Notes IF keyboardDataLineActive FALSE
   * PE2-7 = Data CPU 4-7 (bit shifted) is for Notes IF keyboardDataLineActive is TRUE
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

  if (true) { // masked for bits 4-7
    uint8_t pa_bits = activeDataMasks[currentSelectLine] & 0xF0; // Mask out everything except bits 4-7
    //Serial.println("writing NOTES");
    // true if any of the last 4 bits (4–7) are HIGH
    // IF using CPU & Keyboard data lines THEN use PORTE (in current version bits need to be shifted)
    
    pa_bits >>= 2; // Moves bits 4-7 down to positions 2-5
    //Serial.print("PORT E: ");
    //Serial.println(pa_bits,BIN);
    PORTE &= ~(0b1111 << 2); // Step 3: Clear PE2..PE5 before writing 
    PORTE |= pa_bits; // Step 4: Write the shifted bits to PE2..PE5
    // IF only using combined CPU&KEY Data Lines then use PORTA and turn on those pins as outputs
  }
}

void storeDataBitOn(int selectLine, int dataLine){
  //CURRENTLY NOT USED???
  //Serial.print("storeDataBitOn: s-"); Serial.print(selectLine); Serial.print(" d-"); Serial.println(dataLine);
  activeDataMasks[selectLine] |= (1 << dataLine); // sets this Data Line high for this select line
}
void storeDataBitOff(int selectLine, int dataLine){
  //Serial.println("storeDataBitOff");
  activeDataMasks[selectLine] &= ~(1 << dataLine); // sets this Data Line high for this select line
}

void readDataLines(){
  /* READ THE (KEYBOARD & BUTTON) DATA LINES*/
  DDRA = 0x00; // set PORT A [data] to input
  PORTA = 0x00; //set PORT A [data lines] to no pull ups
  currentDataByte = PINA;
  //NEW WAY -- CHECK IF DATA BYTE HAS CHANGED
  if(currentDataByte != previousDataByte[currentSelectLine]){
    uint8_t diff = previousDataByte[currentSelectLine] ^ currentDataByte; // which bits have changed
    while (diff) {
        uint8_t bitIndex = __builtin_ctz(diff); // index of lowest changed bit
        bool wentHigh = (currentDataByte >> bitIndex) & 1;

        if (wentHigh) {
            // Bit went 0 -> 1
            if(currentSelectLine > 7 || bitIndex>3){
              // BIT HAS GONE HIGH, and it is a NOTE
              if(sendKeyboardDataLineToCPU)
                storeDataBitOn(currentSelectLine,bitIndex);
              writeMIDImessage(noteON, noteIntArray[currentSelectLine][bitIndex-4], 127);
            }else{
              // BIT HAS GONE HIGH and it is a CC
              readMatrix(currentSelectLine, bitIndex);
            }
        } else {
            // Bit went 1 -> 0
            if(currentSelectLine > 7 || bitIndex>3){
              // BIT HAS GONE LOW and it is a NOTE
              if(sendKeyboardDataLineToCPU)
                storeDataBitOff(currentSelectLine,bitIndex);
              writeMIDImessage(noteOFF, noteIntArray[currentSelectLine][bitIndex-4], 127);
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
  byte status = (command ? 0x90 : 0x80) | (midiOutChannel & 0x0F);
  Serial1.write(command);//send note on or note off command 
  Serial1.write(MIDInote);//send pitch data
  Serial1.write(MIDIvelocity);//send velocity data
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
}


void checkMIDI() {
  while (Serial1.available() > 0) { 
    byte commandByte = Serial1.read();
    
    byte status = commandByte & 0xF0;   // upper nibble = message type
    byte channel = commandByte & 0x0F;  // lower nibble = channel

    if(channel != midiInChannel)
      continue; // ignore this midi data - wrong channel

    switch (status) {
      case 0x90: { // Note On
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

      case 0x80: { // Note Off
        while (Serial1.available() < 2); 
        byte noteByte = Serial1.read(); 
        byte velocityByte = Serial1.read(); // usually ignored for Note Off
        int noteInt = noteByte - 53;
        storeDataBitOff(noteSelectListInt[noteInt], noteDataListInt[noteInt]);
        break;
      }

      case 0xB0: { // Control Change
        while (Serial1.available() < 2); 
        byte ccNumber = Serial1.read(); 
        byte ccValue  = Serial1.read();
        handleCC(ccNumber, ccValue);
        break;
      }

      case 0xC0: { // Program Change
        while (Serial1.available() < 1); 
        byte programNumber = Serial1.read();
        handlePC(programNumber);
        break;
      }
    }
  }
}
void handleCC(byte ccNumber, byte ccValue) {
  // Example: CC 65 = Portamento On/Off, CC 5 = Portamento Time
  if (ccNumber == 65) {
    if (ccValue >= 64) {
      // Portamento ON
      Serial.println("portamento on");
    } else {
      // Portamento OFF
      Serial.println("portamento off");
    }
  } else if (ccNumber == 5) {
    // Portamento time value = ccValue
  }
}

void handlePC(byte programNumber) {
  // Change instrument / patch here
}