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
#include "segmentDisplay.h"
#include "envelope.h"
#include "octave.h"

uint8_t casioModel = 1; // 1=SK1, 5=SK5, 8=SK8 --> this is for mapping the buttons
void setCasioModel(uint8_t model){
  casioModel = model;
}

int getCasioModel(){
  return casioModel;
}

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
uint8_t autoPowerOffValue = 0; // 0-off, 1-clear
long autoPowerOffTimer = 100000; // in milliseconds
long lastAutoPowerOffTime = 0; // in milliseconds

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
void handleCC(byte ccNumber, byte ccValue);
void handlePC(byte programNumber);
void printPorts();
void sampleButtonPressed(int buttonNumber);
void sampleRecordPressed(bool longPress);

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
void setKeyboardThroughToCPU(bool enable){
  sendKeyboardDataLineToCPU = enable;
}
bool getKeyboardThroughToCPU(){
  return sendKeyboardDataLineToCPU;
}
void setAutoPowerOff(int value){
  autoPowerOffValue = value;
}
void setPortCRead() {
  /*
   * PORT C 0-3 = Select Lines 8-11 (read only)
   * PORT C 4-7 = Data Lines (TO CPU 4-7) OUT (write only if keyboardDataLineActive is TRUE)
  */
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
  //Serial.println("MIDI Serial started");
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
  //Serial.println("--- PORTF & system status ---");
  //Serial.print("MCUCSR = ");
  //Serial.println(MCUCSR, BIN);


  //Serial.print("DDRF = "); Serial.println(DDRF, BIN);
  //Serial.print("PORTF = "); Serial.println(PORTF, BIN);
  //Serial.print("PINF = "); Serial.println(PINF, BIN);
  //Serial.println("=== SINGLE PIN DEBUG START ===");
  //Serial.print("ASSR=");
  //Serial.println(ASSR, BIN);

  //Serial.print("TCCR2=");
  //Serial.println(TCCR2, BIN);

}
void setInternalSample(int sample){
  Serial.print("Set Internal Sample to ");
  Serial.println(sample);
  if(sample<0 || sample>3){
    Serial.println("Error: Sample out of range (0-3)");
    return;
  }
  if(sample==0){
    //Sample 1
    storeDataBitOn(3, 0);
  }
  if(sample==1){
    //Sample 2
    storeDataBitOn(3, 1);
  }
  if(sample==2){
    //Sample 3
    storeDataBitOn(3, 2);
  }
  if(sample==3){
    //Sample 4
    storeDataBitOn(3, 3);
  }
}
void updateAutoPowerOff(){
  if(autoPowerOffValue==0){
    return; // feature is off
  }
  unsigned long now = millis();
  if(now - lastAutoPowerOffTime > autoPowerOffTimer){
    // it's time to send the auto power off signal
    if(casioModel==1){
      storeDataBitOn(2,3); //Select 2, Data 3 (Clear)
    }else{
      storeDataBitOn(4,0); //Select 4, Data 0 (MemoryStop)
    }
    lastAutoPowerOffTime = now;
  }
}
bool selectLinesChanged() {
  /* returns TRUE and changes currentSelectByte */
  //static uint16_t currentSelectByte = 0;
  uint16_t GHOST_MASK = 0b000000000; // default no ghosting
  if(casioModel==5 || casioModel==8){
    GHOST_MASK = (1 << 9) | (1 << 11); // MASK for known ghosting issue on SK5/8 with Select Lines 9 and 11
  }
  if(casioModel==1){
    GHOST_MASK = (1<< 7) | (1 << 9); // MASK for known ghosting issue on SK1 with Select Lines 7 and 9
  }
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
  /*
  if (now - lastSelectChangeTime < SELECT_DEBOUNCE_US) {
    //Serial.println("bounce: ");
    //Serial.println(newSelectByte,BIN);
    return false; // ignore bounce
  }
  */
  // near the top, after the "hasn't changed" early return and the debounce check:
  uint16_t effective = newSelectByte;
  if ((newSelectByte & (newSelectByte - 1)) != 0) {            // more than one line high
    uint16_t real = newSelectByte & ~GHOST_MASK;
    if (real && !(real & (real - 1))) effective = real;        // exactly one non-ghost line: use it
  }
  if (effective == 0b0) {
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
  if ((effective & (effective-1)) != 0b0) {
    /* Multiple High Select Lines */
    //BUT NOT INCLUDING the known ghosting issue on SK5/8 with Select Lines 9 and 11
    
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
  currentSelectLine = __builtin_ctz(effective); // calculates the current Select Line that is high - counts from 1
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

void readMatrix(int s, int d){
  if(printButtonPress()){
    Serial.print("d: ");  Serial.print(d);  Serial.print("  s: ");  Serial.println(s);
  }
  // data and select lines
  switch(d){
    case 0: // data line 0
    if(s==0){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: portamento");
        }
        writeMIDIProgram(PROGRAM_PORTAMENTO);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: nil");
        }
      }
    }
    if(s==1){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: memory play");
        }
        writeMIDIProgram(PROGRAM_MEMORY_PLAY);
      }
      if(casioModel==5 || casioModel==8){
          if(printButtonPress()){
            Serial.println("SK5/8: piano");
          }
        writeMIDIProgram(PROGRAM_PIANO);
      }
    }
    if(s==2){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: tempo+");
        }
        writeMIDIProgram(PROGRAM_TEMPO_UP);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5: trumpet");
        }
        writeMIDIProgram(PROGRAM_TRUMPET);
      }
    }
    if(s==3){
      if(casioModel==1 || casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("sampling sound");
        }
        writeMIDIProgram(PROGRAM_SAMPLE_SOUND_1);
        sampleButtonPressed(1); // sample 1
      }
    }
    if(s==4){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: NA1-4");
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Memory Stop");
        }
        writeMIDIProgram(PROGRAM_MEMORY_STOP);
      }
    }
    if(s==5){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("Jazz Organ");
        }
        writeMIDIProgram(PROGRAM_JAZZ_ORGAN);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("S5/8: Sample Normal");
        }
        sampleRecordPressed(false); // normal length record
        //setRAMWritten(true); // mark the current RAM address as written
        writeMIDIProgram(PROGRAM_SAMPLING_NORMAL);
      }
    }
    if(s==6){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Synth Drums");
        }
        writeMIDIProgram(PROGRAM_SYNTH_DRUMS);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: Rock 1");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_ROCK1);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println("SK8: Rock 1");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_ROCK1);
      }
    }
    if(s==7){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("Normal");
        }
        writeMIDIProgram(MODE_NORMAL);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: 16Beat");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_16BEAT);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println("SK8: 16Beat");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_16BEAT);
      }
    }
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("Sampling");
        }
        writeMIDIProgram(PROGRAM_SAMPLING_NORMAL);
        sampleRecordPressed(false); // normal length record
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: SLOW ROCK");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_SLOWROCK);
      }
      if(casioModel==8){  
        if(printButtonPress()){
          Serial.println("SK8: SLOW ROCK");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_SLOWROCK);
      }
    }
    if(s==9){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("Play");
        }
        //writeMIDIProgram(MODE_POWER_ON);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: Play");
        }
        //writeMIDIProgram(MODE_POWER_ON);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println("SK8: Play");
        }
        //writeMIDIProgram(MODE_POWER_ON);
      }
    }
    break;
  case 1: // data line 1
    if(s==0){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Harmonic Synth");
        }
        writeMIDIProgram(PROGRAM_HARMONIC_SYNTH);
      }
    }
    if(s==1){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Reset");
        }
        writeMIDIProgram(PROGRAM_RESET);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: vibes");
        }
        writeMIDIProgram(PROGRAM_VIBRAPHONE);
      }
    }
    if(s==2){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("tempo-");
        }
        writeMIDIProgram(PROGRAM_TEMPO_DOWN);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: Pipe Organ");
        }
        writeMIDIProgram(PROGRAM_PIPE_ORGAN);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println("SK8: Violin");
        }
        writeMIDIProgram(PROGRAM_VIOLIN);
      }
    }
    if(s==3){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Harmonic Synth Timbre");
        }
        writeMIDIProgram(PROGRAM_HARMONIC_SYNTH_TIMBRE);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Sample 2");
        }
        sampleButtonPressed(2); // sample 2
        writeMIDIProgram(PROGRAM_SAMPLE_SOUND_2);
      }
    }
    if(s==4){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: NA4");
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Memory Start");
        }
        writeMIDIProgram(PROGRAM_MEMORY_START);
      }
    }
    if(s==5){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Pipe Organ");
        }
        writeMIDIProgram(PROGRAM_PIPE_ORGAN);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Sample Long");
        }
        sampleRecordPressed(true); // long length record
        writeMIDIProgram(PROGRAM_SAMPLING_LONG);
      }
    }
    if(s==6){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Trumpet");
        }
        writeMIDIProgram(PROGRAM_TRUMPET);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Rock2");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_ROCK2);
      }
    }
    if(s==7){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Solo1");
        }
        writeMIDIProgram(MODE_SOLO1);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: March");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_MARCH);
      }
    }
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Sampling Loop");
        }
        writeMIDIProgram(PROGRAM_SAMPLING_LOOP);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Waltz");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_WALTZ);
      }
      
    }
    if(s==9){
      if(casioModel==1 || casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK1/5/8: Record");
        }
        writeMIDIProgram(MODE_RECORD);
      }
    }
    if(s==10){
      if(printButtonPress()){
        Serial.println("SK1/5/8: NA1-10");
      }
    }
    if(s==11){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK1/5/8: Accomp");
        }
        writeMIDIProgram(MODE_ACCOMP);
      }
    }
    break;
  case 2: // data line 2
    if(s==0){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Envelope Select");
        }
        writeMIDIProgram(PROGRAM_ENVELOPE_SELECT);
      }
    }
    if(s==1){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Rhythm Select");
          //printPorts();
        }
        writeMIDIProgram(PROGRAM_RHYTHM_SELECT);
      }
      if(casioModel==5 ){
        if(printButtonPress()){
          Serial.println("SK5: Dog Bark");
        }
        writeMIDIProgram(PROGRAM_DOG_BARK);
      }
      if(casioModel==8 ){
        if(printButtonPress()){
          Serial.println("SK8: Guitar");
        }
        writeMIDIProgram(PROGRAM_GUITAR);
      }
      
    }
    if(s==2){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("delete");
        }
        writeMIDIProgram(PROGRAM_DELETE);
      }
      if(casioModel==5 ){
        if(printButtonPress()){
          Serial.println("SK5: Chorus");
        }
        writeMIDIProgram(PROGRAM_CHORUS);
      }
      if(casioModel==8 ){
        if(printButtonPress()){
          Serial.println("SK8: Flute");
        }
        writeMIDIProgram(PROGRAM_FLUTE);
      }
    }
    if(s==3){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("NA2-3");
        }
      }
      if(casioModel==5 || casioModel==8 ){
        if(printButtonPress()){
          Serial.println("SK5/8: Sample 3");
        }
        sampleButtonPressed(3); // sample 3
        writeMIDIProgram(PROGRAM_SAMPLE_SOUND_3);
      }
    }
    if(s==4){
      if(casioModel==1 || casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("NA2-4");
        }
      }
    }
    if(s==5){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("Flute");
        }
        writeMIDIProgram(PROGRAM_FLUTE);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: NA2-5");
        }
      }
    }
    if(s==6){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("Brass Ens.");
        }
        writeMIDIProgram(PROGRAM_BRASS_ENSEMBLE);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Disco1");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_DISCO1);
      }
    }
    if(s==7){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Solo2");
        }
        writeMIDIProgram(MODE_SOLO2);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Bossa Nova");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_BOSSA);
      }
    }
    if(s==8){
      if(printButtonPress()){
        Serial.println("SK1/5/8: NA2-8");
      }
    }
    if(s==9){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Record");
        }
        writeMIDIProgram(MODE_RECORD);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Demo");
        }
        writeMIDIProgram(MODE_DEMO);
      }
    }
    if(s==10){
      if(printButtonPress()){
        Serial.println("SK1/5/8: NA2-10");
      }
    }
    if(s==11){
      if(printButtonPress()){
        Serial.println("SK5/8: Obligato");
      }
      writeMIDIProgram(MODE_OBLIGATO);
    }
    break;
  case 3: // data line 3
    if(s==0){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("Vibrato");
        }
        writeMIDIProgram(PROGRAM_VIBRATO);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: NA3-0");
        }
      }
    }
    if(s==1){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Fill In");
        }
        writeMIDIProgram(PROGRAM_FILL_IN);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: Surf");
        }
        writeMIDIProgram(PROGRAM_SURF);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println("SK8: Pipe Organ");
        }
        writeMIDIProgram(PROGRAM_PIPE_ORGAN);
      }
    }
    if(s==2){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("clear");
        }
        writeMIDIProgram(PROGRAM_CLEAR);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: Flute");
        }
        writeMIDIProgram(PROGRAM_FLUTE);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println("SK8: Flute");
        }
        writeMIDIProgram(PROGRAM_FLUTE);
      }
    }
    if(s==3){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: NA3");
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Sample 4");
        }
        sampleButtonPressed(4); // sample 4
        writeMIDIProgram(PROGRAM_SAMPLE_SOUND_4);
      }
    }
    if(s==4){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: NA4");
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: EDIT");
        }
        writeMIDIProgram(PROGRAM_EDIT);
      }
    }
    if(s==5){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Human Voice");
        }
        writeMIDIProgram(PROGRAM_HUMAN_VOICE);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: NA3-5");
        }
      }
    }
    if(s==6){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Piano");
        }
        writeMIDIProgram(PROGRAM_PIANO);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Disco2");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_DISCO2);
      }
    }
    if(s==7){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Chord");
          printPorts();
        }
        writeMIDIProgram(MODE_CHORD);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Samba");
        }
        writeMIDIProgram(PROGRAM_RHYTHM_SAMBA);
      }
    }
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: Demo");
        }
        writeMIDIProgram(MODE_DEMO);
      }
    }
    if(s==9){
      if(printButtonPress()){
        Serial.println("SK1/5/8: NA3-9");
      }
    }
    if(s==10){
      if(printButtonPress()){
        Serial.println("SK1/5/8: NA3-10");
      }
    }
    if(s==11){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Melody");
        }
        writeMIDIProgram(MODE_MELODY);
      }
    }
    break;
  case 4: // data line 4
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: one key play R");
        }
        writeMIDIProgram(PROGRAM_ONE_KEY_PLAY_R);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Sample Pad 1");
        }
        writeMIDIProgram(PLAY_SAMPLE_PAD_1);
      }
    }
    if(s==10){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: NA4-10");
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Tempo Down");
        }
        writeMIDIProgram(PROGRAM_TEMPO_DOWN);
      }
    }
    if(s==11){
      if(casioModel==1 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK1: NA4-11");
        }
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: Hi-Bongo");
        }
        writeMIDIProgram(PLAY_PERCUSSION_PAD_1);
      }
    }
    break;
  case 5: // data line 5
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: one key play L");
        }
        writeMIDIProgram(PROGRAM_ONE_KEY_PLAY_L);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Sample Pad 2");
        }
        writeMIDIProgram(PLAY_SAMPLE_PAD_2);
      }
    }
    if(s==10){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: NA5-10");
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Tempo Up");
        }
        writeMIDIProgram(PROGRAM_TEMPO_UP);
      }
    }
    if(s==11){
      if(casioModel==1 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK1: NA5-11");
        }
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println("SK5: Low-Bongo");
        }
        writeMIDIProgram(PLAY_PERCUSSION_PAD_2);
      }
    }
    break;
  case 6: // data line 6
    if(s==8){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Sample Pad 3");
        }
        writeMIDIProgram(PLAY_SAMPLE_PAD_3);
      }
    }
    if(s==10){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: NA6-10");
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Tune down");
        }
        writeMIDIProgram(PROGRAM_SAMPLE_TUNE_DOWN);
      }
    }
    break;
  case 7: // data line 7
    if(s==8){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Sample Pad 4");
        }
        writeMIDIProgram(PLAY_SAMPLE_PAD_4);
      }
    }
    if(s==9){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: power off");
        }
        writeMIDIProgram(MODE_POWER_OFF);
      }
    }
    if(s==10){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println("SK1: NA7-10");
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println("SK5/8: Tune Up");
        }
        writeMIDIProgram(PROGRAM_SAMPLE_TUNE_UP);
      }
    }
    break;
  }
}

void sampleButtonPressed(int buttonNumber){
  /* This manages any sample button presses on the SK1/5/8 keyboards
   * NOTE pressing a button does not automatically trigger a sample, it just sets the sample pad to be triggered on the next note press
  */
  if(casioModel==1){
    //SK 1 only 1 sample pad, so ignore buttonNumber
  }else{
    if(!getBankMode()){
      //setSampleDisplay(0, false);
    }else{
      setBank(buttonNumber); // set the bank to the sample number pressed
      setSampleDisplay(); // update the display to show the current sample bank
    }
  }
}
void sampleRecordPressed(bool longRecord){
  /* This manages any sample record button presses on the SK1/5/8 keyboards
   * SK5 & 8 have a long and normal mode. Long means Sample 1+2 or 3+4 are joined together to make a longer sample. Normal means they are separate.
   * SK1 only has a normal mode, so longRecord is ignored.
  */
  setRAMWritten(true); // mark the current RAM address as written
}

void writeDataLines(){

    // CC data
    if (activeDataMasks[currentSelectLine] & 0x0F) { // if any of the lower 4 bits are set
        //Serial.print("Writing CC data for select line "); Serial.println(currentSelectLine);
        //Serial.print("Data mask: "); Serial.println(activeDataMasks[currentSelectLine], BIN);

        DDRA = 0b00001111; // set PORTA0-3 (data) for the lower 4 bits to output
        PORTA = activeDataMasks[currentSelectLine] & 0x0F; // set PORTA0-3 (data) to the bits that are set

        activeDataMasks[currentSelectLine] &= 0xF0; // clear the lower 4 bits after writing
        DDRA = 0x00; // set PORTA0-3 (data) back to input
        PORTA = 0x00; // set PORTA0-3 (data) back to no pull-ups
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
    updateAutoPowerOff();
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
  //DDRA = 0x00; // set PORT A [data] to input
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
              writeMIDImessage(MIDI_NOTE_OFF, noteIntArray[currentSelectLine][bitIndex-4], 0);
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

void autoPowerOff(int value) {
  //Disable the auto power off feature of the Casio keyboard 
  // by sending a select and data line combination that keeps the keyboard awake
  // VALUE determines which button to mimic being pressed to keep the keyboard awake
  autoPowerOffValue = value;
}
void writeMIDImessage(int command, int MIDInote, int MIDIvelocity) {
  byte status = (command & 0xF0) | (midiOutChannel & 0x0F); // Message type and channel
  Serial1.write(status);//send note on or note off command 
  Serial1.write(MIDInote);//send pitch data
  Serial1.write(MIDIvelocity);//send velocity data
  if(printMIDIout()){
    Serial.print("MIDI message sent: ");
    Serial.print("Status: "); Serial.print(status, HEX); Serial.print(" ");
    Serial.print("Note: ");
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
  if(printMIDIout()){
    Serial.print("MIDI Program Change sent: ");
    Serial.print("Status: "); Serial.print(status, HEX); Serial.print(" ");
    Serial.print("Program: ");
    Serial.println(programNumber); Serial.print(" ");
  }
}

void checkMIDI() {
  while (Serial1.available() > 0) {
    //if(printMIDIin())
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
        if(noteInt < 0 || noteInt >= 32)
          break;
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
        if(noteInt < 0 || noteInt >= 32)
          break;
        storeDataBitOff(noteSelectListInt[noteInt], noteDataListInt[noteInt]);
        break;
      }

      case MIDI_CONTROL_CHANGE: { // Control Change
        while (Serial1.available() < 2); 
        byte ccNumber = Serial1.read(); 
        byte ccValue  = Serial1.read();
        //Serial.print("MIDI CC: "); Serial.print(ccNumber); Serial.print(" Value: "); Serial.println(ccValue);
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
  if(printMIDIin()){
    Serial.print("CC received: ");
    Serial.print(ccNumber);
    Serial.print(" Value: ");
    Serial.println(ccValue);
  }
  switch(ccNumber) {
    case SAMPLE_CC:
      //scale the ccValue to 0-127 range to either 0-63 or 0-15 depending on the keyboard model
      if(casioModel==1){
        ccValue = ccValue / 2; // scale to 0-63
      }else{
        ccValue = ccValue / 8; // scale to 0-15
      }
      setSampleDisplay(ccValue, true);
    break;
    case BANK_CC:
      if(printMIDIin()){
        Serial.print("Set Bank to ");
      }
      //scale the ccValue to 0-127 range to either 0-3 if not CasioSK1
      if(casioModel!=1)
        ccValue = ccValue / 32; // scale to 0-3
      setBank(ccValue);
    break;
    case ENVELOPE_CC:
      if(printMIDIin()){
        Serial.print("Set Envelope to ");
        //scale the ccValue to 0-127 range to either 0-4
        Serial.println(ccValue);
      }
      ccValue = ccValue / 25; // scale to 0-4
      setEnvelope(ccValue);
    break;
    case OCTAVE_CC:
      if(printMIDIin()){
        Serial.print("Set Octave to ");
        //scale the ccValue to 0-127 range to either 0-5
        Serial.println(ccValue);
      }
      ccValue = ccValue / 25; // scale to 0-5
      setOctave(ccValue);
    break;
  }
}

void handlePC(byte programNumber) {
  // Change instrument / patch here
  if(printMIDIin()){
    Serial.print("Program Change received: ");
    Serial.println(programNumber);
  }
    switch(programNumber){
      // INSTRUMENTS
      case PROGRAM_PIANO: 
        if(casioModel==1){
          storeDataBitOn(6,3); //Select 6, Data 3
        }else{
          storeDataBitOn(1,0); //Select 1, Data 0
        }
        break;
      case PROGRAM_BRASS_ENSEMBLE:
        if(casioModel==1)
          storeDataBitOn(6,2); //Select 6, Data 2
        break;
      case PROGRAM_TRUMPET:
        if(casioModel==1){
          storeDataBitOn(6,1); //Select 6, Data 1
        }else{
          storeDataBitOn(2,0); //Select 2, Data 0
        }
        break;
      case PROGRAM_SYNTH_DRUMS:
        if(casioModel==1)
          storeDataBitOn(6,0); //Select 6, Data 0
        break;
      case PROGRAM_JAZZ_ORGAN:
        if(casioModel==1)
          storeDataBitOn(5,0); //Select 5, Data 0
        break;
      case PROGRAM_PIPE_ORGAN:
        if(casioModel==1){
          storeDataBitOn(5,1); //Select 5, Data 1
        }else if(casioModel==5){
          storeDataBitOn(2,1); //Select 2, Data 1
        }else if(casioModel==8){
          storeDataBitOn(1,3); //Select 1, Data 3
        }
        break;
      case PROGRAM_FLUTE:
        if(casioModel==1){
          storeDataBitOn(5,2); //Select 5, Data 2
        }else if(casioModel==5){
          storeDataBitOn(2,3); //Select 2, Data 3
        }else if(casioModel==8){
          storeDataBitOn(2,2); //Select 5, Data 1
        }
        break;
      case PROGRAM_HUMAN_VOICE:
        if(casioModel==1)
          storeDataBitOn(5,3); //Select 5, Data 3
        break;
      case PROGRAM_HARMONIC_SYNTH:
        if(casioModel==1)
          storeDataBitOn(3,1); //Select 3, Data 1
        break;

      case PROGRAM_DOG_BARK:
        if(casioModel==5){
          storeDataBitOn(1,2); //Select 1, Data 2
        }
        break;
      case PROGRAM_SURF:
        if(casioModel==5){
          storeDataBitOn(1,3); //Select 1, Data 3
        }
        break;
      case PROGRAM_CHORUS:
        if(casioModel==5){
          storeDataBitOn(2,2); //Select 2, Data 2
        }
        break;
      case PROGRAM_GUITAR:
        if(casioModel==8){
          storeDataBitOn(1,2); //Select 1, Data 2
        }
        break;
      case PROGRAM_VIOLIN:  
        if(casioModel==8){
          storeDataBitOn(2,1); //Select 2, Data 1
        }
        break;
      case PROGRAM_CLARINET:
        if(casioModel==8){
          storeDataBitOn(2,3); //Select 2, Data 3
        }
        break;
      case PROGRAM_VIBRAPHONE:
        if(casioModel==5 || casioModel==8){
          storeDataBitOn(1,1); //Select 1, Data 1
        }
        break;
      case PROGRAM_SAMPLE_SOUND_1:
        storeDataBitOn(3,0); //Select 3, Data 0
        break;
      case PROGRAM_SAMPLE_SOUND_2:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(3,1); //Select 3, Data 1
        break;
      case PROGRAM_SAMPLE_SOUND_3:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(3,2); //Select 3, Data 2
        break;
      case PROGRAM_SAMPLE_SOUND_4:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(3,3); //Select 3, Data 3
        break;
      case PROGRAM_SAMPLE_TUNE_UP: 
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(10,7); //Select 10, Data 7
        break;
      case PROGRAM_SAMPLE_TUNE_DOWN:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(10,6); //Select 10, Data 6
        break;
      //RHYTHMS (SK5/SK8 only)
      case PROGRAM_RHYTHM_ROCK1:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(6,0); //Select 6, Data 0
        break;
      case PROGRAM_RHYTHM_ROCK2:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(6,1); //Select 6, Data 1
        break;
      case PROGRAM_RHYTHM_DISCO1:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(6,2); //Select 6, Data 2
        break;
      case PROGRAM_RHYTHM_DISCO2:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(6,3); //Select 6, Data 3
        break;
      case PROGRAM_RHYTHM_16BEAT:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(7,0); //Select 7, Data 0
        break;
      case PROGRAM_RHYTHM_MARCH:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(7,1); //Select 7, Data 1
        break;
      case PROGRAM_RHYTHM_BOSSA:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(7,2); //Select 7, Data 2
        break;
      case PROGRAM_RHYTHM_SAMBA:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(7,3); //Select 7, Data 3
        break;
      case PROGRAM_RHYTHM_SLOWROCK:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(8,0); //Select 8, Data 0
        break;
      case PROGRAM_RHYTHM_WALTZ:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(8,1); //Select 8, Data 1
        break;
      case PROGRAM_TEMPO_UP:
        if(casioModel==1){
          storeDataBitOn(2,0); //Select 2, Data 1
        }
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(10,5); //Select 10, Data 5
        break;
      case PROGRAM_TEMPO_DOWN:
        if(casioModel==1){
          storeDataBitOn(2,1); //Select 2, Data 0
        }
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(10,4); //Select 10, Data 4
        break;

      case PROGRAM_MEMORY_PLAY:
        storeDataBitOn(1,0); //Select 1, Data 0
        break;
      case PROGRAM_RESET:
        storeDataBitOn(1,1 ); //Select 1, Data 1
        break;
      case MODE_NORMAL:
        storeDataBitOn(7,0); //Select 7, Data 0
        break;
      case MODE_POWER_ON:
        storeDataBitOn(9,0  ); //Select 9, Data 0
        break;
      case MODE_POWER_OFF:
        storeDataBitOn(9,7  ); //Select 9, Data 7
        break;
      case MODE_CHORD:
        storeDataBitOn(7,3); //Select 7, Data 3
        break;
      case MODE_RECORD:
        storeDataBitOn(9,1); //Select 9, Data 1
        break;
      case PROGRAM_ONE_KEY_PLAY_L:
        storeDataBitOn(8,4); //Select 8, Data 4
        break;
      case PROGRAM_ONE_KEY_PLAY_R:
        storeDataBitOn(8,5); //Select 8, Data 5
        break;
      case MODE_DEMO:
        storeDataBitOn(8,3); //Select 8, Data 3
        break;
      case PROGRAM_SAMPLING_LOOP:
        if(casioModel==1)
          storeDataBitOn(8,1); //Select 8, Data 1
        break;
      case PROGRAM_SAMPLING_NORMAL:
        if(casioModel==1)
          storeDataBitOn(8,0); //Select 8, Data 0
        break;
      case PROGRAM_HARMONIC_SYNTH_TIMBRE :
        if(casioModel==1)
          storeDataBitOn(0,1); //Select 0, Data 1
        break;
      case PROGRAM_ENVELOPE_SELECT:
        if(casioModel==1)
          storeDataBitOn(0,2); //Select 0, Data 2
        break;
      case PROGRAM_RHYTHM_SELECT:
        if(casioModel==1)
          storeDataBitOn(1,2); //Select 1, Data 2
        break;
      case PROGRAM_FILL_IN:
        if(casioModel==1)
          storeDataBitOn(1,3); //Select 1, Data 3
        break;
      case PROGRAM_VIBRATO:
        if(casioModel==1)
          storeDataBitOn(0,3); //Select 0, Data 3
        break;
      case PROGRAM_DELETE:
        if(casioModel==1)
          storeDataBitOn(2,2); //Select 2, Data 2
        break;
      case PROGRAM_CLEAR:
        if(casioModel==1)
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