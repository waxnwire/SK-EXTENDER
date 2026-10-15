/*
 * ATMEGA128 V2.0
 * PORTS
 * PA0-7 = Data Lines (0-3 CC [read & write]/ 4-7 notes [read & write if keyboardDataLineActive is FALSE, read only if TRUE])
 * PB0 - RAM_Write Enables
 * PB1 = SCK
 * PB2-7 = RAM Address Lines (write only)
 * PC0-3 = Select Lines S8-11 (read only)
 * PC4-7 = Data Lines (TO CPU 4-7) OUT (write only if keyboardDataLineActive is TRUE)
 * PD0&1 = empty
 * PD2 = RX & PD3 = TX for MIDI
 * PD4 = empty
 * PD5-7 = Octave Control Lines
 * PE0 = RX & MOSI for programming
 * PE1 = TX * MIDO for programming
 * PE2 = DIS_CLK
 * PE3 = DIS_LOAD
 * PE4 = DIS_DIN
 * PE5 = Encoder SW
 * PE6 = Encoder_DT
 * PE7 = Encoder_CLK
 * PF0-7 = Select Lines S0-7
 * PG0 = Envelope Inhibit
 * PG1 = Envelope A
 * PG2 = Envelope B
*/
#include <SPI.h>
#include <Wire.h>
#include <Arduino.h>
#include "envelope.h"
#include "octave.h"
#include "segmentDisplay.h"
#include "controls.h"
#include "midiControl.h"
#include "ram.h"
#include "envelope.h"
#include "octave.h"
#include "debug.h"

void dataLineDuplication();
void diagPorts();

/* diagnostic*/
// Track last-seen values for each port
uint8_t lastA = 0xFF;
uint8_t lastC = 0xFF;
uint8_t lastF = 0xFF;
bool firstRun = true;

#define DISPLAY_NO_UPDATE 0
#define DISPLAY_UPDATE    1
#define DISPLAY_FLASH     2

// === Arduino Setup ===
void setup() {
  setCasioModel(5); // Set the Casio model (1=SK1, 5=SK5, 8=SK8)
  Serial.begin(115200);
  Serial.println("test 2");
  SPI.begin();
  setDefaultClock(0); //set default clock for octave control lines
  delay(100); // Wait for serial to initialize
  setupPorts();
  //delay(100); // Wait for ports to stabilize
  setupRAM();
  if(getCasioModel()==5 || getCasioModel()==8){
    setBankMode(true); //default to bank mode for SK5 & SK8
    setBank(1); //default to bank 1 for SK5 & SK8
    setInternalSample(0); //default to sample 1 for SK5 & SK8
  }
  setupEnvelope();
  enableEnvelope(false); //default envelope 0

  initDisplay();
  printMenu();
  printValue();
  initButtons();
  
  setWriteProtect(false); //enable RAM writing at start
  setupOctave();
  

}

void loop() {
  debugLoop();
  handleEncoder();
  handleEncoderSwitch();
  
  checkMIDI();
  //dataLineDuplication();
  //diagPorts();
  
  if(selectLinesChanged()){
    readDataLines();
    writeDataLines();
  }
  // Refresh display only if needed
  uint8_t flashState = getFlashState();
  if (menuChanged()==DISPLAY_UPDATE){
    printMenu();
    setMenuChanged(DISPLAY_NO_UPDATE);
    setValueChanged(DISPLAY_NO_UPDATE);
  }else if(menuChanged()==DISPLAY_FLASH){
    if(flashState==2)
      flashMenu();
    else if(flashState == 1)
      printMenu();
  }
  if(valueChanged()==DISPLAY_UPDATE){
    printValue();
    setValueChanged(DISPLAY_NO_UPDATE);
  }else if(valueChanged()==DISPLAY_FLASH){
    if(flashState== 2)
      flashValue();
    else if(flashState== 1)
      printValue();
  }
}

/* TEMP CODE*/
void dataLineDuplication(){
  // Step 1: Read bits PA4..PA7
  //Serial.print("PORTA: "); Serial.println(PINA,BIN);
  uint8_t pa_bits = PINA & (0b1111 << 4); // Mask out everything except bits 4-7
  /* !!!!IN THIS VERSION NO BIT SHIFTING NEEDED!!!!*/

  // Step 2: Clear PC4..PC7 before writing
  PORTC &= ~(0b1111 << 4);

  // Step 4: Write the shifted bits to PC4..PC7
  PORTC |= pa_bits;
  //Serial.print("PA bits: "); Serial.println(pa_bits,BIN);
}

void diagPorts() {
  uint8_t a = PINA;
  uint8_t c = PINC;
  uint8_t f = PINF;

  // On first run, print full state
  if (firstRun) {
    Serial.print("INIT A="); Serial.print(a, BIN);
    Serial.print(" C="); Serial.print(c, BIN);
    Serial.print(" F="); Serial.println(f, BIN);
    firstRun = false;
  }

  // Check PORTA changes
  if (a != lastA) {
    Serial.print("PORTA change: ");
    Serial.print(lastA, BIN);
    Serial.print(" -> ");
    Serial.println(a, BIN);
    lastA = a;
  }

  // Check PORTC changes
  if (c != lastC) {
    Serial.print("PORTC change: ");
    Serial.print(lastC, BIN);
    Serial.print(" -> ");
    Serial.println(c, BIN);
    lastC = c;
  }

  // Check PORTF changes
  if (f != lastF) {
    Serial.print("PORTF change: ");
    Serial.print(lastF, BIN);
    Serial.print(" -> ");
    Serial.println(f, BIN);
    lastF = f;
  }
}
