/*
 * ATMEGA128
 * PORTS
 * PA0-7 = Data Lines
 * PB0 has an LED
 * PB1 = SCK
 * PB4-7 = Select 8-11
 * PC1-6 = RAM Address Lines
 * PC7 = RAM Write Enables
 * PD0 = SCL & PD1 = SDA for OLED
 * PD2 = RX & PD3 = TX for MIDI
 * PD5 = ENV INH, PD6 = ENV B, PD 7= ENV A
 * PE0 = RX & MOSI for programming
 * PE1 = TX * MIDO for programming
 * PE2-7 = Data Keyboard 4-7
 * PE7 = Encoder SW
 * PF0-7 = Select Lines
 * PG3 = EN_CLK
 * PG4 = EN_DT
*/
#include <SPI.h>
#include <Wire.h>
#include <Arduino.h>
#include "segmentDisplay.h"
#include "controls.h"
#include "midiControl.h"

// === Arduino Setup ===
void setup() {
  Serial.begin(115200);
  Serial.println("test 2");
  SPI.begin();
  initDisplay();
  printMenu();
  printValue();
  initButtons();
  setupPorts();
}

void loop() {
  handleEncoder();
  handleEncoderSwitch();
  
  checkMIDI();
  //dataLineDuplication();
  
  if(selectLinesChanged()){
    readDataLines();
    writeDataLines();
  }
  // Refresh display only if needed
  if (menuChanged()){
    printMenu();
    printValue();
    setMenuChanged(false);
  }
  if(valueChanged()){
    printValue();
    setValueChanged(false);
  }
}

/* TEMP CODE*/
void dataLineDuplication(){
  // Step 1: Read bits PA4..PA7
  uint8_t pa_bits = PINA & (0b1111 << 4); // Mask out everything except bits 4-7
  // Step 2: Shift them so PA4 aligns with PE2
  /* !!!!IN NEXT VERSION NO BIT SHIFTING NEEDED!!!!*/
  // PA4(4) → PE2(2) → shift right by 2
  // PA5(5) → PE3(3)
  // PA6(6) → PE4(4)
  // PA7(7) → PE5(5)
  pa_bits >>= 2; // Moves bits 4-7 down to positions 2-5
  // Step 3: Clear PE2..PE5 before writing
  PORTE &= ~(0b1111 << 2);

  // Step 4: Write the shifted bits to PE2..PE5
  PORTE |= pa_bits;
}