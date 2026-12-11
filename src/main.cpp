/*
 * ATMEGA128 V2.0
 * PORTS
 * PA0-7 = Data Lines (0-3 CC [read & write]/ 4-7 notes [read & write if keyboardDataLineActive is FALSE, read only if TRUE])
 * PB0 = RAM write protect (high = protected)
 * PB1 = unused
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
 * PE6 = Encoder_CLK
 * PE7 = Encoder_DT
 * PF0-7 = Select Lines S0-7
 * PG0 = Envelope Inhibit
 * PG1 = Envelope A
 * PG2 = Envelope B
*/
#include <Arduino.h>
#include "config.h"
#include "settings.h"
#include "envelope.h"
#include "octave.h"
#include "segmentDisplay.h"
#include "controls.h"
#include "midiControl.h"
#include "ram.h"
#include "debug.h"

void updateDisplay();

// === Arduino Setup ===
void setup() {
  setCasioModel(5); // Set the Casio model (1=SK1, 5=SK5, 8=SK8)
  Serial.begin(115200);
  setupEEPROM();         // gives a brand new chip sensible defaults (must happen before setupRAM)
  setupOctave();         // make the octave pins outputs FIRST...
  setOctaveBypass(true); // ...then set the octave circuit to "original octave" while turning on.
  delay(100); // let the power settle
  setupPorts();
  delay(100); // Wait for ports to stabilize
  setupRAM();
  if(getCasioModel()==5 || getCasioModel()==8){
    setBankMode(true); //default to bank mode for SK5 & SK8
    setBank(1); //default to bank 1 for SK5 & SK8
    setInternalSample(0); //default to sample 1 for SK5 & SK8
  }
  delay(100); // Wait for RAM to stabilize
  setupEnvelope();
  enableEnvelope(false); //default envelope 0

  setAutoPowerOff(1); //1 = keep the Casio awake (stops its auto power off)
  initDisplay();
  printMenu();
  printValue();
  initButtons();
  
  setWriteProtect(false); //allow RAM writing at start

  setOctaveBypass(false); // use the chosen octave now
  setOctaveDisplay(2); //set default octave for octave control lines  
  delay(1000);
}

void loop() {
  if(selectLinesChanged()){
    readDataLines();
    writeDataLines();
  }
  checkMIDI();

  handleEncoder();
  handleEncoderSwitch();
  
  //Refresh display only if needed
  updateDisplay();
  debugLoop();
}
void updateDisplay() {
  checkFlashState(); // first update the flash state timer.
  switch(menuChanged()){
    case DISPLAY_UPDATE:
      printMenu();
      setMenuChanged(DISPLAY_NO_UPDATE);
      printValue();
      setValueChanged(DISPLAY_NO_UPDATE);
      break;
    case DISPLAY_FLASH:
      printMenu();
      setMenuChanged(DISPLAY_FLASH_WAIT);
      break;
    case DISPLAY_BLANK:
      flashMenu();
      setMenuChanged(DISPLAY_BLANK_WAIT);
      break;
  }
  switch(valueChanged()){
    case DISPLAY_UPDATE:
      printValue();
      setValueChanged(DISPLAY_NO_UPDATE);
      break;
    case DISPLAY_FLASH:
      printValue();
      setValueChanged(DISPLAY_FLASH_WAIT);
      break;
    case DISPLAY_BLANK:
      flashValue();
      setValueChanged(DISPLAY_BLANK_WAIT);
      break;
  }
}
