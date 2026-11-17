#include "ram.h"
#include "midiControl.h"
#include "settings.h"
/*
 * PB0 - RAM_Write Enables
 * PB2-7 = RAM Address Lines for CASIO SK1
 * PB4-7 = RAM Address Lines for CASIO SK5 & SK8
*/

bool ramWritten[64] = {false}; // Track which RAM addresses have been written to. For SK1, this is 64 samples. 

bool sampleIsActive[4] = {false}; // For SK5 & SK8, track which of the 4 sample pads are active. 
// A pad is only active once a sample is written (even if WRITE PROTECT)

uint8_t currentRAMAddress = 0; // value from 0-63 for SK1, 0-15 for SK5 & SK8
bool bankMode = false; // false = bank 0, true = bank 1 --> SK5&8 probably make sense with banks
int bank = 1; // current bank for SK5 & SK8 (1-4)
// For SK5 & SK8, this is currentRAMAddress x Bank to make 64 values

void setBank(int b) {
  if(b<1 || b>4){
    Serial.println("Error: Bank out of range (1-4)");
    return;
  }
  bank = b;
  Serial.print("Bank set to: ");
  Serial.println(bank);
}
int getBank() {
  return bank;
}
void setBankMode(bool mode) {
  bankMode = mode;
  Serial.print("Bank mode set to: ");
  Serial.println(bankMode);
}
bool getBankMode() {
  return bankMode;
}

void setupRAM() {
  // Initialize RAM-related settings here
  DDRB |= 0b00000001; // Set PB0 as output for RAM_Write Enable
  // Set PB2-7 as outputs for RAM Address Lines
  DDRB |= 0b11111100; // Set PB2-PB7 as outputs
  /*
   * Load the RAM written status from EEPROM or initialize it to false for all addresses
  */
  for (int i = 0; i < 64; i++) {
    ramWritten[i] = getRAMWritten(i); // Load from EEPROM or set to false
  }
}
void setRAMWritten(bool written) {
  Serial.print("writing to RAM address: ");
  Serial.println(currentRAMAddress);
  Serial.print("writing bank: ");
  Serial.println(bank);
  ramWritten[currentRAMAddress*bank] = written;
  storeRAMWritten(currentRAMAddress*bank, written); // Store the status in EEPROM
}
bool getRAMWritten(){
  return ramWritten[currentRAMAddress];
}
int isRAMWritten() {
  // if the current RAM being displayed has content written on it send back BIT 7 HIGH
  Serial.print("is sample:"); Serial.print(currentRAMAddress); Serial.println(" written?");
  Serial.println(ramWritten[currentRAMAddress]);
  if(ramWritten[currentRAMAddress])
    return 0b10000000;
  else
   return 0b00000000;
}
int isRAMWritten(int v) {
  // if the current RAM being displayed has content written on it send back BIT 7 HIGH

  v=v-1; //convert to 0-63
  //Serial.print("is sample:"); Serial.print(v); Serial.println(" written?");
  if(ramWritten[v])
    return 0b10000000;
  else
   return 0b00000000;
}
void clearRAM() {
  // Clear the RAM by writing zeros to all addresses
  PORTB = (PORTB & 0b00000011); // Clear address lines PB2-PB7
}
void setRAMAddress(int address) {
  Serial.print("setRAMAddress in ram.cpp called with address: ");
  Serial.println(address);
  // Set the RAM address lines (PB2-PB7)
  currentRAMAddress = address; // Store the current RAM address
  int remainder;
  int whole;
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
       * you don't know which bank you are in OR it could flash between bank and sample?
      */
      //convert 0-63 to 0-15 for the display
      remainder = address % 16;
      whole = (int)(address / 16);
      address = remainder; // this is the address to display
      address = address << 2; //shift left 2 spots for SK5 & 8
    }else{
      //For SK5 & 8 you have to use the 4 built in sample buttons
      remainder = address % 4;
      whole = address / 4;
      address = whole;
      address = address << 2; //shift left 2 spots for SK5 & 8
      setInternalSample(remainder);
    }
  }
  PORTB = (PORTB & 0b00000011) | ((address & 0b00111111) << 2);
  Serial.print("RAM Address set to: ");
  Serial.println(PORTB,BIN);
}
int getRAMAddress() {
  // Get the current RAM address from PB2-PB7
  return (PORTB >> 2) & 0b00111111;
}
void setWriteProtect(bool writeEnable) {
  if (writeEnable) {
    PORTB |= 0b00000001; // Set PB0 high to enable write
  } else {
    PORTB &= ~0b00000001; // Set PB0 low to disable write
  }
  Serial.print("RAM Write Enable set to: ");
  Serial.println(writeEnable);
}
bool getWriteProtect() {
  return (PORTB & 0b00000001) != 0; // Return true if PB0 is high
}