#include "ram.h"
#include "midiControl.h"
#include "settings.h"
#include "config.h"
/*
 * PB0 - RAM write protect (PB0 high = write protected, PB0 low = writing allowed)
 * PB2-7 = RAM Address Lines for CASIO SK1
 * PB4-7 = RAM Address Lines for CASIO SK5 & SK8
*/

bool ramWritten[64] = {false}; // Track which RAM addresses have been written to. For SK1, this is 64 samples.

uint8_t currentRAMAddress = 0; // value from 0-63 (the full sample number, bank included)
bool bankMode = false; // false = bank 0, true = bank 1 --> SK5&8 probably make sense with banks
int bank = 1; // current bank for SK5 & SK8 (1-4)

void setBank(int b) {
  if(b<1 || b>4){
    DBG_PRINTLN(F("Error: Bank out of range (1-4)"));
    return;
  }
  bank = b;
  DBG_PRINT(F("Bank set to: "));
  DBG_PRINTLN(bank);
}
int getBank() {
  return bank;
}
void setBankMode(bool mode) {
  bankMode = mode;
  DBG_PRINT(F("Bank mode set to: "));
  DBG_PRINTLN(bankMode);
}
bool getBankMode() {
  return bankMode;
}

void setupRAM() {
  // Initialize RAM-related settings here
  DDRB |= 0b00000001; // Set PB0 as output for RAM write protect
  // Set PB2-7 as outputs for RAM Address Lines
  DDRB |= 0b11111100; // Set PB2-PB7 as outputs
  /*
   * Load the RAM written status from EEPROM
  */
  for (int i = 0; i < 64; i++) {
    ramWritten[i] = getRAMWrittenSetting(i);
  }
}
void setRAMWritten(bool written) {
  // currentRAMAddress is already the full 0-63 sample number (bank included)
  if (currentRAMAddress >= 64) return;
  DBG_PRINT(F("writing to RAM address: "));
  DBG_PRINTLN(currentRAMAddress);
  ramWritten[currentRAMAddress] = written;
  storeRAMWritten(currentRAMAddress, written); // Store the status in EEPROM
}
bool getRAMWritten(){
  return currentRAMAddress < 64 && ramWritten[currentRAMAddress];
}
int isRAMWritten() {
  // if the current RAM being displayed has content written on it send back BIT 7 HIGH
  return getRAMWritten() ? 0b10000000 : 0b00000000;
}
int isRAMWritten(int v) {
  // if the sample being displayed has content written on it send back BIT 7 HIGH
  v = v - 1; // convert the 1-64 sample number to 0-63
  if (v < 0 || v >= 64) return 0;
  return ramWritten[v] ? 0b10000000 : 0b00000000;
}
void resetRAMAddress() {
  PORTB = (PORTB & 0b00000011); // Clear address lines PB2-PB7 (leave PB0 and PB1 alone)
}
void setRAMAddress(int address) {
  DBG_PRINT(F("setRAMAddress called with address: "));
  DBG_PRINTLN(address);
  // Set the RAM address lines (PB2-PB7)
  currentRAMAddress = address; // Store the current RAM address
  if(getCasioModel()==5 || getCasioModel()==8){
    if(bankMode){
      /*
       * Bank Mode: Sample Pads 1-4 are Banks 1-4
       * Each bank has 16 samples, so the address is calculated as follows:
       * Bank 1: Samples 0-15 (Address 0-15)
       * Bank 2: Samples 16-31 (Address 16-31)
       * Bank 3: Samples 32-47 (Address 32-47)
       * Bank 4: Samples 48-63 (Address 48-63)
       * Display only shows the numbers 1-16
      */
      address = address % 16;  // 0-15 within the bank
      address = address << 2;  // shift left 2 spots for SK5 & 8
    }else{
      //For SK5 & 8 you have to use the 4 built in sample buttons
      int remainder = address % 4;
      address = (address / 4) << 2; // shift left 2 spots for SK5 & 8
      setInternalSample(remainder);
    }
  }
  PORTB = (PORTB & 0b00000011) | ((address & 0b00111111) << 2);
  DBG_PRINT(F("RAM Address set to: "));
  DBG_PRINTLN(PORTB, BIN);
}
int getRAMAddress() {
  // Get the current RAM address from PB2-PB7
  return (PORTB >> 2) & 0b00111111;
}
void setWriteProtect(bool protect) {
  if (protect) {
    PORTB |= 0b00000001; // Set PB0 high = write protected
  } else {
    PORTB &= ~0b00000001; // Set PB0 low = writing allowed
  }
  DBG_PRINT(F("RAM write protect set to: "));
  DBG_PRINTLN(protect);
}
bool getWriteProtect() {
  return (PORTB & 0b00000001) != 0; // Return true if PB0 is high (write protected)
}
