// midiControl.cpp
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
#include "config.h"

uint8_t casioModel = 1; // 1=SK1, 5=SK5, 8=SK8 --> this is for mapping the buttons

/*
 * Some Select Lines "ghost" (show up high at the same time as the real line) on certain models.
 * The mask says which lines to ignore when more than one is high. It only depends on the model,
 * so it is worked out once here instead of every time through loop().
 */
static uint16_t ghostMaskFor(uint8_t model){
  if(model==5 || model==8) return (1 << 9) | (1 << 11); // known ghosting issue on SK5/8 with Select Lines 9 and 11
  if(model==1)             return (1 << 7) | (1 << 9);  // known ghosting issue on SK1 with Select Lines 7 and 9
  return 0;                                              // default: no ghosting
}
uint16_t ghostMask = ghostMaskFor(1);

void setCasioModel(uint8_t model){
  casioModel = model;
  ghostMask = ghostMaskFor(model);
}

int getCasioModel(){
  return casioModel;
}

// A log of what the Select Lines did. It is only filled in while the debug console's "select" command is on.
struct matrixEvent {
  int8_t selectLine;   // -1 = no line high, -2 = more than one line high, otherwise the line (0-11)
  uint8_t dataByte;
  uint16_t selectByte;
  uint32_t duration;   // in microseconds
};
const uint8_t NUMBER_OF_EVENTS = 50;
matrixEvent eventBuffer[NUMBER_OF_EVENTS];
uint8_t eventBufferIndex = 0;

/*
 * KEYBOARD NOTES
 * The 32 keys are spread over Select Lines 0-7, 4 keys on each line, on Data Lines 4-7.
 * Note 0 is MIDI note 53. So for note n (0-31):  select line = n / 4,  data line = 4 + (n % 4)
 * (These used to be three big lookup tables - the sums give exactly the same answers and use no RAM.)
 */
const uint8_t FIRST_NOTE = 53;
const uint8_t NUMBER_OF_NOTES = 32;
static inline uint8_t noteSelectLine(uint8_t note) { return note >> 2; }
static inline uint8_t noteDataLine(uint8_t note)   { return 4 + (note & 3); }
static inline uint8_t noteToMidi(uint8_t selectLine, uint8_t dataLine) { return FIRST_NOTE + (selectLine << 2) + (dataLine - 4); }

byte activeDataMasks[12]; // the data bits to hold high for each select line (0-11) - they are written out when the Casio scans that line
byte previousDataByte[12];
unsigned long lastSelectChangeTime = 0;  // only used by the debug log

//bool keyboardDataLineActive = true;
bool sendKeyboardDataLineToCPU= true; // the Data Keyboard Line goes straight through to the data of the CPU (e.g. FALSE means keyboard sends midi, but doesn't make sound)

uint16_t currentSelectByte; // the selectByte - 12 bits (Select 0-7 from PF, Select 8-11 from PC0-3)
int currentSelectLine; // a number from 0-11 saying which select line is high
byte midiOutChannel = 0;
byte midiInChannel = 0;
bool midiInFilter = false; // false = use messages on every channel until a MIDI IN channel is chosen from the menu
uint8_t autoPowerOffValue = 0; // 0 = leave the Casio alone, 1 = keep the Casio awake (stops its auto power off)
unsigned long autoPowerOffTimer = 100000UL; // in milliseconds
unsigned long lastAutoPowerOffTime = 0; // in milliseconds

bool portCRead = false; // PortC is Read for Select Lines > 7 and Write for keyboard notes (Select Line < 7)

void storeDataBitOn(int selectLine, int dataLine);
void storeDataBitOff(int selectLine, int dataLine);
void setupPortF();
void writeMIDImessage(int command, int MIDInote, int MIDIvelocity);
void handleCC(byte ccNumber, byte ccValue);
void handlePC(byte programNumber);
void printPorts();
static void logSelectEvent(int8_t line, uint16_t selectByte, uint8_t dataByte, unsigned long now);
void sampleButtonPressed(int buttonNumber);
void sampleRecordPressed(bool longPress);

void printEventBuffer(){
  Serial.println(F("=== EVENT BUFFER ==="));
  for(int i=0;i<NUMBER_OF_EVENTS;i++){
    Serial.print(F("Event ")); Serial.print(i); Serial.print(F(": "));
    Serial.print(F("Select Line: ")); Serial.print(eventBuffer[i].selectLine); Serial.print(F(", "));
    Serial.print(F("Select Byte: ")); Serial.print(eventBuffer[i].selectByte, BIN); Serial.print(F(", "));
    Serial.print(F("Data Byte: ")); Serial.print(eventBuffer[i].dataByte, BIN); Serial.print(F(", "));
    Serial.print(F("Duration: ")); Serial.println(eventBuffer[i].duration);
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
  autoPowerOffValue = value; // 1 = keep the Casio awake, 0 = off
}
void setMIDIOutChannel(byte channel){
  midiOutChannel = channel & 0x0F;
}
void setMIDIInChannel(byte channel){
  midiInChannel = channel & 0x0F;
  midiInFilter = true; // from now on ignore messages on other channels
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
  //Serial.println(F("MIDI Serial started"));
}
void setupPortF() {
  /*
  * PF4-PF7 are shared with the JTAG port, and the chip comes out of reset with JTAG switched ON.
  * That has to be turned off so PF4-7 work as normal inputs (Select Lines 4-7).
  *
  * BEST FIX = THE FUSE: un-programme the JTAGEN fuse (high fuse byte, bit 6 -> 1) with your programmer.
  * Then JTAG is off from the very first instruction after reset. The code below is a back-up for a
  * chip that still has the fuse set (it only takes effect once this function runs).
  *
  * The JTD bit must be written TWICE within 4 clock cycles. A "|=" on each line is a separate
  * read-modify-write, which can be too slow depending on how the compiler builds it. Working out the
  * value first means the two writes sit back to back.
  */
  uint8_t sreg = SREG;
  cli();
  uint8_t mcucsr = MCUCSR | (1 << JTD);
  MCUCSR = mcucsr;
  MCUCSR = mcucsr;
  SREG = sreg;

  // Configure PF as input with no pull-ups
  DDRF = 0x00;
  PORTF = 0x00;

  delay(50); // let lines settle
  //Serial.println(F("--- PORTF & system status ---"));
  //Serial.print(F("MCUCSR = "));
  //Serial.println(MCUCSR, BIN);


  //Serial.print(F("DDRF = ")); Serial.println(DDRF, BIN);
  //Serial.print(F("PORTF = ")); Serial.println(PORTF, BIN);
  //Serial.print(F("PINF = ")); Serial.println(PINF, BIN);
  //Serial.println(F("=== SINGLE PIN DEBUG START ==="));
  //Serial.print(F("ASSR="));
  //Serial.println(ASSR, BIN);

  //Serial.print(F("TCCR2="));
  //Serial.println(TCCR2, BIN);

}
void setInternalSample(int sample){
  DBG_PRINT(F("Set Internal Sample to "));
  DBG_PRINTLN(sample);
  if(sample<0 || sample>3){
    DBG_PRINTLN(F("Error: Sample out of range (0-3)"));
    return;
  }
  // Select 3: Data 0-3 are Sample 1-4
  storeDataBitOn(3, sample);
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
// Add one entry to the debug log (only used while the "select" debug command is on).
static void logSelectEvent(int8_t line, uint16_t selectByte, uint8_t dataByte, unsigned long now){
  eventBuffer[eventBufferIndex].selectLine = line;
  eventBuffer[eventBufferIndex].selectByte = selectByte;
  eventBuffer[eventBufferIndex].dataByte = dataByte;
  eventBuffer[eventBufferIndex].duration = now - lastSelectChangeTime;
  eventBufferIndex++;
  if(eventBufferIndex >= NUMBER_OF_EVENTS){
    eventBufferIndex = 0;
    printEventBuffer();
  }
}

bool selectLinesChanged() {
  /* returns TRUE and changes currentSelectByte */
  uint8_t currentPF = PINF; // Select 0–7
  uint8_t currentPC = PINC & 0b00001111; // PC0-3 = Select 8-11
  uint16_t newSelectByte = currentPF | ((uint16_t)currentPC << 8); // combine into 12-bit number

  if (newSelectByte == currentSelectByte) {
    /* Select Line hasn't changed */
    return false;
  }
  // Only ask for the time if the debug log is on (micros() is not needed for anything else)
  bool logging = printSelectLines();
  unsigned long now = logging ? micros() : 0;

  uint16_t effective = newSelectByte;
  if ((newSelectByte & (newSelectByte - 1)) != 0) { // more than one line high
    uint16_t real = newSelectByte & ~ghostMask;
    if (real && !(real & (real - 1))) effective = real; // exactly one non-ghost line: use it
  }
  if (effective == 0) {
    /* No Select Line is high */
    if(logging){
      DDRA = 0x00; // set port A to input
      logSelectEvent(-1, newSelectByte, PINA, now);
    }
    currentSelectByte = newSelectByte;
    return false;
  }
  if ((effective & (effective-1)) != 0) {
    /* Multiple High Select Lines (not counting the known ghosting lines) */
    if(logging) logSelectEvent(-2, newSelectByte, PINA, now);
    currentSelectByte = newSelectByte;
    return false;
  }

  currentSelectByte = newSelectByte;
  currentSelectLine = __builtin_ctz(effective); // which Select Line is high (counts from 0)
  if(logging){
    logSelectEvent(currentSelectLine, newSelectByte, PINA, now);
    lastSelectChangeTime = now;
  }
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
    Serial.print(F("d: "));  Serial.print(d);  Serial.print(F("  s: "));  Serial.println(s);
  }
  // data and select lines
  switch(d){
    case 0: // data line 0
    if(s==0){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: portamento"));
        }
        writeMIDIProgram(PROGRAM_PORTAMENTO);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: nil"));
        }
      }
    }
    if(s==1){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: memory play"));
        }
        writeMIDIProgram(PROGRAM_MEMORY_PLAY);
      }
      if(casioModel==5 || casioModel==8){
          if(printButtonPress()){
            Serial.println(F("SK5/8: piano"));
          }
        writeMIDIProgram(PROGRAM_PIANO);
      }
    }
    if(s==2){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: tempo+"));
        }
        writeMIDIProgram(PROGRAM_TEMPO_UP);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5: trumpet"));
        }
        writeMIDIProgram(PROGRAM_TRUMPET);
      }
    }
    if(s==3){
      if(casioModel==1 || casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("sampling sound"));
        }
        writeMIDIProgram(PROGRAM_SAMPLE_SOUND_1);
        sampleButtonPressed(1); // sample 1
      }
    }
    if(s==4){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: NA1-4"));
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Memory Stop"));
        }
        writeMIDIProgram(PROGRAM_MEMORY_STOP);
      }
    }
    if(s==5){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("Jazz Organ"));
        }
        writeMIDIProgram(PROGRAM_JAZZ_ORGAN);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("S5/8: Sample Normal"));
        }
        sampleRecordPressed(false); // normal length record
        //setRAMWritten(true); // mark the current RAM address as written
        writeMIDIProgram(PROGRAM_SAMPLING_NORMAL);
      }
    }
    if(s==6){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Synth Drums"));
        }
        writeMIDIProgram(PROGRAM_SYNTH_DRUMS);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: Rock 1"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_ROCK1);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK8: Rock 1"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_ROCK1);
      }
    }
    if(s==7){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("Normal"));
        }
        writeMIDIProgram(MODE_NORMAL);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: 16Beat"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_16BEAT);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK8: 16Beat"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_16BEAT);
      }
    }
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("Sampling"));
        }
        writeMIDIProgram(PROGRAM_SAMPLING_NORMAL);
        sampleRecordPressed(false); // normal length record
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: SLOW ROCK"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_SLOWROCK);
      }
      if(casioModel==8){  
        if(printButtonPress()){
          Serial.println(F("SK8: SLOW ROCK"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_SLOWROCK);
      }
    }
    if(s==9){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("Play"));
        }
        //writeMIDIProgram(MODE_POWER_ON);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: Play"));
        }
        //writeMIDIProgram(MODE_POWER_ON);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK8: Play"));
        }
        //writeMIDIProgram(MODE_POWER_ON);
      }
    }
    break;
  case 1: // data line 1
    if(s==0){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Harmonic Synth"));
        }
        writeMIDIProgram(PROGRAM_HARMONIC_SYNTH);
      }
    }
    if(s==1){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Reset"));
        }
        writeMIDIProgram(PROGRAM_RESET);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: vibes"));
        }
        writeMIDIProgram(PROGRAM_VIBRAPHONE);
      }
    }
    if(s==2){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("tempo-"));
        }
        writeMIDIProgram(PROGRAM_TEMPO_DOWN);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: Pipe Organ"));
        }
        writeMIDIProgram(PROGRAM_PIPE_ORGAN);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK8: Violin"));
        }
        writeMIDIProgram(PROGRAM_VIOLIN);
      }
    }
    if(s==3){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Harmonic Synth Timbre"));
        }
        writeMIDIProgram(PROGRAM_HARMONIC_SYNTH_TIMBRE);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Sample 2"));
        }
        sampleButtonPressed(2); // sample 2
        writeMIDIProgram(PROGRAM_SAMPLE_SOUND_2);
      }
    }
    if(s==4){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: NA4"));
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Memory Start"));
        }
        writeMIDIProgram(PROGRAM_MEMORY_START);
      }
    }
    if(s==5){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Pipe Organ"));
        }
        writeMIDIProgram(PROGRAM_PIPE_ORGAN);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Sample Long"));
        }
        sampleRecordPressed(true); // long length record
        writeMIDIProgram(PROGRAM_SAMPLING_LONG);
      }
    }
    if(s==6){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Trumpet"));
        }
        writeMIDIProgram(PROGRAM_TRUMPET);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Rock2"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_ROCK2);
      }
    }
    if(s==7){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Solo1"));
        }
        writeMIDIProgram(MODE_SOLO1);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: March"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_MARCH);
      }
    }
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Sampling Loop"));
        }
        writeMIDIProgram(PROGRAM_SAMPLING_LOOP);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Waltz"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_WALTZ);
      }
      
    }
    if(s==9){
      if(casioModel==1 || casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK1/5/8: Record"));
        }
        writeMIDIProgram(MODE_RECORD);
      }
    }
    if(s==10){
      if(printButtonPress()){
        Serial.println(F("SK1/5/8: NA1-10"));
      }
    }
    if(s==11){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK1/5/8: Accomp"));
        }
        writeMIDIProgram(MODE_ACCOMP);
      }
    }
    break;
  case 2: // data line 2
    if(s==0){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Envelope Select"));
        }
        writeMIDIProgram(PROGRAM_ENVELOPE_SELECT);
      }
    }
    if(s==1){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Rhythm Select"));
          //printPorts();
        }
        writeMIDIProgram(PROGRAM_RHYTHM_SELECT);
      }
      if(casioModel==5 ){
        if(printButtonPress()){
          Serial.println(F("SK5: Dog Bark"));
        }
        writeMIDIProgram(PROGRAM_DOG_BARK);
      }
      if(casioModel==8 ){
        if(printButtonPress()){
          Serial.println(F("SK8: Guitar"));
        }
        writeMIDIProgram(PROGRAM_GUITAR);
      }
      
    }
    if(s==2){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("delete"));
        }
        writeMIDIProgram(PROGRAM_DELETE);
      }
      if(casioModel==5 ){
        if(printButtonPress()){
          Serial.println(F("SK5: Chorus"));
        }
        writeMIDIProgram(PROGRAM_CHORUS);
      }
      if(casioModel==8 ){
        if(printButtonPress()){
          Serial.println(F("SK8: Flute"));
        }
        writeMIDIProgram(PROGRAM_FLUTE);
      }
    }
    if(s==3){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("NA2-3"));
        }
      }
      if(casioModel==5 || casioModel==8 ){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Sample 3"));
        }
        sampleButtonPressed(3); // sample 3
        writeMIDIProgram(PROGRAM_SAMPLE_SOUND_3);
      }
    }
    if(s==4){
      if(casioModel==1 || casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("NA2-4"));
        }
      }
    }
    if(s==5){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("Flute"));
        }
        writeMIDIProgram(PROGRAM_FLUTE);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: NA2-5"));
        }
      }
    }
    if(s==6){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("Brass Ens."));
        }
        writeMIDIProgram(PROGRAM_BRASS_ENSEMBLE);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Disco1"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_DISCO1);
      }
    }
    if(s==7){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Solo2"));
        }
        writeMIDIProgram(MODE_SOLO2);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Bossa Nova"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_BOSSA);
      }
    }
    if(s==8){
      if(printButtonPress()){
        Serial.println(F("SK1/5/8: NA2-8"));
      }
    }
    if(s==9){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Record"));
        }
        writeMIDIProgram(MODE_RECORD);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Demo"));
        }
        writeMIDIProgram(MODE_DEMO);
      }
    }
    if(s==10){
      if(printButtonPress()){
        Serial.println(F("SK1/5/8: NA2-10"));
      }
    }
    if(s==11){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Obligato"));
        }
        writeMIDIProgram(MODE_OBLIGATO);
      }
    }
    break;
  case 3: // data line 3
    if(s==0){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("Vibrato"));
        }
        writeMIDIProgram(PROGRAM_VIBRATO);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: NA3-0"));
        }
      }
    }
    if(s==1){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Fill In"));
        }
        writeMIDIProgram(PROGRAM_FILL_IN);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: Surf"));
        }
        writeMIDIProgram(PROGRAM_SURF);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK8: Pipe Organ"));
        }
        writeMIDIProgram(PROGRAM_PIPE_ORGAN);
      }
    }
    if(s==2){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("clear"));
        }
        writeMIDIProgram(PROGRAM_CLEAR);
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: Flute"));
        }
        writeMIDIProgram(PROGRAM_FLUTE);
      }
      if(casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK8: Clarinet"));
        }
        writeMIDIProgram(PROGRAM_CLARINET);
      }
    }
    if(s==3){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: NA3"));
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Sample 4"));
        }
        sampleButtonPressed(4); // sample 4
        writeMIDIProgram(PROGRAM_SAMPLE_SOUND_4);
      }
    }
    if(s==4){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: NA4"));
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: EDIT"));
        }
        writeMIDIProgram(PROGRAM_EDIT);
      }
    }
    if(s==5){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Human Voice"));
        }
        writeMIDIProgram(PROGRAM_HUMAN_VOICE);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: NA3-5"));
        }
      }
    }
    if(s==6){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Piano"));
        }
        writeMIDIProgram(PROGRAM_PIANO);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Disco2"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_DISCO2);
      }
    }
    if(s==7){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Chord"));
          printPorts();
        }
        writeMIDIProgram(MODE_CHORD);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Samba"));
        }
        writeMIDIProgram(PROGRAM_RHYTHM_SAMBA);
      }
    }
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: Demo"));
        }
        writeMIDIProgram(MODE_DEMO);
      }
    }
    if(s==9){
      if(printButtonPress()){
        Serial.println(F("SK1/5/8: NA3-9"));
      }
    }
    if(s==10){
      if(printButtonPress()){
        Serial.println(F("SK1/5/8: NA3-10"));
      }
    }
    if(s==11){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Melody"));
        }
        writeMIDIProgram(MODE_MELODY);
      }
    }
    break;
  case 4: // data line 4
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: one key play R"));
        }
        writeMIDIProgram(PROGRAM_ONE_KEY_PLAY_R);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Sample Pad 1"));
        }
        writeMIDIProgram(PLAY_SAMPLE_PAD_1);
      }
    }
    if(s==10){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: NA4-10"));
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Tempo Down"));
        }
        writeMIDIProgram(PROGRAM_TEMPO_DOWN);
      }
    }
    if(s==11){
      if(casioModel==1 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK1: NA4-11"));
        }
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: Hi-Bongo"));
        }
        writeMIDIProgram(PLAY_PERCUSSION_PAD_1);
      }
    }
    break;
  case 5: // data line 5
    if(s==8){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: one key play L"));
        }
        writeMIDIProgram(PROGRAM_ONE_KEY_PLAY_L);
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Sample Pad 2"));
        }
        writeMIDIProgram(PLAY_SAMPLE_PAD_2);
      }
    }
    if(s==10){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: NA5-10"));
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Tempo Up"));
        }
        writeMIDIProgram(PROGRAM_TEMPO_UP);
      }
    }
    if(s==11){
      if(casioModel==1 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK1: NA5-11"));
        }
      }
      if(casioModel==5){
        if(printButtonPress()){
          Serial.println(F("SK5: Low-Bongo"));
        }
        writeMIDIProgram(PLAY_PERCUSSION_PAD_2);
      }
    }
    break;
  case 6: // data line 6
    if(s==8){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Sample Pad 3"));
        }
        writeMIDIProgram(PLAY_SAMPLE_PAD_3);
      }
    }
    if(s==10){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: NA6-10"));
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Tune down"));
        }
        writeMIDIProgram(PROGRAM_SAMPLE_TUNE_DOWN);
      }
    }
    break;
  case 7: // data line 7
    if(s==8){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Sample Pad 4"));
        }
        writeMIDIProgram(PLAY_SAMPLE_PAD_4);
      }
    }
    if(s==9){
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: power off"));
        }
        writeMIDIProgram(MODE_POWER_OFF);
      }
    }
    if(s==10){
      if(casioModel==1){
        if(printButtonPress()){
          Serial.println(F("SK1: NA7-10"));
        }
      }
      if(casioModel==5 || casioModel==8){
        if(printButtonPress()){
          Serial.println(F("SK5/8: Tune Up"));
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
  if(!getWriteProtect()){
    setRAMWritten(true); // mark the current RAM address as written
    setSampleDisplay(); // update the display to show a dot 
  }
}

void writeDataLines(){

    // CC data
    if (activeDataMasks[currentSelectLine] & 0x0F) { // if any of the lower 4 bits are set
        //Serial.print(F("Writing CC data for select line ")); Serial.println(currentSelectLine);
        //Serial.print(F("Data mask: ")); Serial.println(activeDataMasks[currentSelectLine], BIN);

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
  //Serial.print(F("storeDataBitOn: s-")); Serial.print(selectLine); Serial.print(F(" d-")); Serial.println(dataLine);
  activeDataMasks[selectLine] |= (1 << dataLine); // sets this Data Line high for this select line
}
void storeDataBitOff(int selectLine, int dataLine){
  //Serial.print(F("storeDataBitOff: s-")); Serial.print(selectLine); Serial.print(F(" d-")); Serial.println(dataLine);
  activeDataMasks[selectLine] &= ~(1 << dataLine); // sets this Data Line high for this select line
}

void readDataLines(){
  /* READ THE (KEYBOARD & BUTTON) DATA LINES*/
  //DDRA = 0x00; // set PORT A [data] to input
  //PORTA = 0x00; //set PORT A [data lines] to no pull ups
  uint8_t a = PINA;
  uint8_t currentDataByte; // the data byte for the current Select Line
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
            //Serial.print(F("select line:")); Serial.print(currentSelectLine); Serial.print(F(" data line:")); Serial.println(bitIndex);
            if(currentSelectLine <= 7 && bitIndex>3){
              // BIT HAS GONE HIGH, and it is a NOTE
              if(sendKeyboardDataLineToCPU)
                storeDataBitOn(currentSelectLine,bitIndex);
              writeMIDImessage(MIDI_NOTE_ON, noteToMidi(currentSelectLine, bitIndex), 127);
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
              writeMIDImessage(MIDI_NOTE_OFF, noteToMidi(currentSelectLine, bitIndex), 0);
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
  byte status = (command & 0xF0) | (midiOutChannel & 0x0F); // Message type and channel
  Serial1.write(status);//send note on or note off command 
  Serial1.write(MIDInote);//send pitch data
  Serial1.write(MIDIvelocity);//send velocity data
  if(printMIDIout()){
    Serial.print(F("MIDI message sent: "));
    Serial.print(F("Status: ")); Serial.print(status, HEX); Serial.print(F(" "));
    Serial.print(F("Note: "));
    Serial.println(MIDInote);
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
    Serial.print(F("MIDI Program Change sent: "));
    Serial.print(F("Status: ")); Serial.print(status, HEX); Serial.print(F(" "));
    Serial.print(F("Program: "));
    Serial.println(programNumber);
  }
}

// ---------------------------------------------------------------------------
// MIDI IN parser - NON-BLOCKING state machine
//
// checkMIDI() is called every pass of loop(). It only consumes bytes that have
// ALREADY arrived, remembers where it is in the current message, and returns.
// It never waits for a byte, so the select-line scanning can't be starved by a
// half-sent message or a noisy cable.
//
// Also handles:
//  - Running status (data bytes sent again without repeating the status byte)
//  - Real-time bytes (0xF8-0xFF: clock, active sensing...) - ignored, and they
//    don't disturb a message that is part-way through
//  - Stray data bytes with no status - ignored
// ---------------------------------------------------------------------------
static uint8_t midiRunStatus = 0;   // last channel-message status byte (0 = none)
static uint8_t midiNeeded    = 0;   // how many data bytes that status takes (1 or 2)
static uint8_t midiCount     = 0;   // data bytes collected so far
static uint8_t midiData[2];         // the data bytes collected

static uint8_t dataBytesFor(uint8_t status) {
  switch (status & 0xF0) {
    case 0xC0:            // Program Change
    case 0xD0: return 1;  // Channel Pressure
    default:   return 2;  // Note Off/On, Poly Pressure, Control Change, Pitch Bend
  }
}

// A complete message has arrived - act on it.
static void handleMIDIMessage(uint8_t status, uint8_t d1, uint8_t d2) {
  // Only use this message if it is on the chosen MIDI IN channel (everything is accepted until a channel is chosen in the menu)
  if (midiInFilter && (status & 0x0F) != midiInChannel) return;
  switch (status & 0xF0) {
    case MIDI_NOTE_ON:
    case MIDI_NOTE_OFF: {
      bool on = ((status & 0xF0) == MIDI_NOTE_ON) && (d2 > 0);  // Note On vel 0 = Note Off
      playNote(d1 - FIRST_NOTE, on); // playNote ignores anything outside the keyboard's 32 notes
      break;
    }
    case MIDI_CONTROL_CHANGE:
      handleCC(d1, d2);
      break;
    case MIDI_PROGRAM_CHANGE:
      handlePC(d1);
      break;
  }
}

void checkMIDI() {
  while (Serial1.available() > 0) {
    uint8_t b = Serial1.read();

    if (b >= 0xF8) continue;               // real-time byte: ignore, keep state

    if (b & 0x80) {                        // a status byte starts a new message
      midiCount = 0;
      if (b >= 0xF0) {                     // system common / SysEx: not used here,
        midiRunStatus = 0;                 // and it cancels running status
        midiNeeded = 0;
      } else {
        midiRunStatus = b;
        midiNeeded = dataBytesFor(b);
      }
      continue;
    }

    if (midiRunStatus == 0) continue;      // data byte with no status: ignore

    midiData[midiCount++] = b;
    if (midiCount >= midiNeeded) {         // message complete
      handleMIDIMessage(midiRunStatus, midiData[0], midiData[1]);
      midiCount = 0;                       // keep midiRunStatus for running status
    }
  }
}
void handleCC(byte ccNumber, byte ccValue) {
  if(printMIDIin()){
    Serial.print(F("CC received: "));
    Serial.print(ccNumber);
    Serial.print(F(" Value: "));
    Serial.println(ccValue);
  }
  switch(ccNumber) {
    case SAMPLE_CC:
      //scale the ccValue to 0-127 range to either 0-15 (inside the current bank) or 0-63 (no banks)
      if(getBankMode()){
        ccValue = ccValue / 8;  // scale to 0-15
      }else{
        ccValue = ccValue / 2;  // scale to 0-63
      }
      setSampleDisplay(ccValue, true);
    break;
    case BANK_CC:
      if(printMIDIin()){
        Serial.print(F("Set Bank to "));
      }
      //scale the ccValue to 0-127 range to banks 1-4 if not CasioSK1 (setBank() takes 1-4, not 0-3)
      if(casioModel!=1)
        ccValue = (ccValue >> 5) + 1;
      setBank(ccValue);
    break;
    case ENVELOPE_CC:
      if(printMIDIin()){
        Serial.print(F("Set Envelope to "));
        Serial.println(ccValue);
      }
      ccValue = ccValue / 25; // scale to 0-5
      if(ccValue > 4) ccValue = 4; // the envelope only has 0-4 (5 used to wrap round to envelope 1)
      setEnvelopeDisplay(ccValue, false); // updates the display too. false = don't send the CC straight back out
    break;
    case OCTAVE_CC:
      if(printMIDIin()){
        Serial.print(F("Set Octave to "));
        Serial.println(ccValue);
      }
      ccValue = ccValue / 25; // scale to 0-5
      if(ccValue <= 4)
        setOctaveDisplay(ccValue, false); // the menu range (-2 to 2) - updates the display too
      else
        setOctave(ccValue); // 5 is the original octave, which is not in the menu
    break;
  }
}

void handlePC(byte programNumber) {
  // Change instrument / patch here
  if(printMIDIin()){
    Serial.print(F("Program Change received: "));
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
          storeDataBitOn(2,2); //Select 2, Data 2
        }
        break;
      case PROGRAM_HUMAN_VOICE:
        if(casioModel==1)
          storeDataBitOn(5,3); //Select 5, Data 3
        break;
      case PROGRAM_HARMONIC_SYNTH:
        if(casioModel==1)
          storeDataBitOn(0,1); //Select 0, Data 1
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
          storeDataBitOn(2,0); //Select 2, Data 0
        }
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(10,5); //Select 10, Data 5
        break;
      case PROGRAM_TEMPO_DOWN:
        if(casioModel==1){
          storeDataBitOn(2,1); //Select 2, Data 1
        }
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(10,4); //Select 10, Data 4
        break;

      case PROGRAM_MEMORY_PLAY:
        if(casioModel==1)
          storeDataBitOn(1,0); //Select 1, Data 0
        break;
      case PROGRAM_RESET:
        if(casioModel==1)
          storeDataBitOn(1,1); //Select 1, Data 1
        break;
      case MODE_NORMAL:
        if(casioModel==1)
          storeDataBitOn(7,0); //Select 7, Data 0
        break;
      case MODE_POWER_ON:
        storeDataBitOn(9,0  ); //Select 9, Data 0
        break;
      case MODE_POWER_OFF:
        if(casioModel==5 || casioModel==8)
          storeDataBitOn(9,7); //Select 9, Data 7
        break;
      case MODE_CHORD:
        if(casioModel==1)
          storeDataBitOn(7,3); //Select 7, Data 3
        break;
      case MODE_RECORD:
        storeDataBitOn(9,1); //Select 9, Data 1
        break;
      case PROGRAM_ONE_KEY_PLAY_L:
        if(casioModel==1)
          storeDataBitOn(8,5); //Select 8, Data 5
        break;
      case PROGRAM_ONE_KEY_PLAY_R:
        if(casioModel==1)
          storeDataBitOn(8,4); //Select 8, Data 4
        break;
      case MODE_DEMO:
        if(casioModel==1){
          storeDataBitOn(8,3); //Select 8, Data 3
        }else{
          storeDataBitOn(9,2); //Select 9, Data 2
        }
        break;
      case PROGRAM_SAMPLING_LOOP:
        if(casioModel==1)
          storeDataBitOn(8,1); //Select 8, Data 1
        break;
      case PROGRAM_SAMPLING_NORMAL:
        if(casioModel==1)
          storeDataBitOn(8,0); //Select 8, Data 0
        break;
      case PROGRAM_HARMONIC_SYNTH_TIMBRE:
        if(casioModel==1)
          storeDataBitOn(3,1); //Select 3, Data 1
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
  Serial.println(F("--- PORT STATUS ---"));
  Serial.println(F("PINA = ")); Serial.println(PINA, BIN);
  //Serial.print(F("PINB = ")); Serial.println(PINB, BIN);
  Serial.println(F("PINC = ")); Serial.println(PINC, BIN);
  //Serial.print(F("PIND = ")); Serial.println(PIND, BIN);
  //Serial.print(F("PINE = ")); Serial.println(PINE, BIN);
  Serial.println(F("PINF = ")); Serial.println(PINF, BIN);
  //Serial.print(F("PING = ")); Serial.println(PING, BIN);
  Serial.println(F("-------------------"));
}

void playNote(int note, bool onOff){
  if(note < 0 || note >= NUMBER_OF_NOTES) return; // not one of the keyboard's 32 notes
  if(onOff)
    storeDataBitOn(noteSelectLine(note), noteDataLine(note));
  else
    storeDataBitOff(noteSelectLine(note), noteDataLine(note));
}
