#include "ram.h"
#include "midiControl.h"
/*
 * PB0 - RAM_Write Enables
 * PB2-7 = RAM Address Lines for CASIO SK1
 * PB4-7 = RAM Address Lines for CASIO SK5 & SK8
*/

bool ramWritten[64] = {false}; // Track which RAM addresses have been written to
uint8_t currentRAMAddress = 0;
void setupRAM() {
  // Initialize RAM-related settings here
  DDRB |= 0b00000001; // Set PB0 as output for RAM_Write Enable
  // Set PB2-7 as outputs for RAM Address Lines
  DDRB |= 0b11111100; // Set PB2-PB7 as outputs
}
void setRAMWritten(bool written) {
  Serial.print("writing to RAM address: ");
  Serial.println(currentRAMAddress);
  ramWritten[currentRAMAddress] = written;
}
bool getRAMWritten(){
  return ramWritten[currentRAMAddress];
}
int isRAMWritten() {
  // if the current RAM being displayed has content written on it send back BIT 7 HIGH
  if(ramWritten[currentRAMAddress])
    return 0b10000000;
  else
   return 0b00000000;
}
int isRAMWritten(int v) {
  // if the current RAM being displayed has content written on it send back BIT 7 HIGH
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
void setAddress(int address) {
  Serial.print("setAddress in ram.cpp called with address: ");
  Serial.println(address);
  // Set the RAM address lines (PB2-PB7)
  currentRAMAddress = address; // Store the current RAM address
  int remainder;
  int whole;
  if(getCasioModel()==5 || getCasioModel()==8){
    //For SK5 & 8 you have to use the 4 built in sample buttons
    remainder = address % 4;
    whole = address / 4;
    //Serial.print("remainder: ");
    //Serial.println(remainder);
    //Serial.print("whole: ");
    //Serial.println(whole);
    address = whole;
    address = address << 2; //shift left 2 spots for SK5 & 8
    setInternalSample(remainder);
  }
  PORTB = (PORTB & 0b00000011) | ((address & 0b00111111) << 2);
  //Serial.print("RAM Address set to: ");
  //Serial.println(PORTB,BIN);
}
int getAddress() {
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