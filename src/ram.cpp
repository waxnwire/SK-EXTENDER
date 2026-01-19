#include "ram.h"
/*
 * PB0 - RAM_Write Enables
 * PB2-7 = RAM Address Lines
*/
void setupRAM() {
  // Initialize RAM-related settings here
  DDRB |= 0b00000001; // Set PB0 as output for RAM_Write Enable
  // Set PB2-7 as outputs for RAM Address Lines
  DDRB |= 0b11111100; // Set PB2-PB7 as outputs
}
void setAddress(int address) {
  // Set the RAM address lines (PB2-PB7)
  PORTB = (PORTB & 0b00000011) | ((address & 0b00111111) << 2);
  Serial.print("RAM Address set to: ");
  Serial.println(PORTB,BIN);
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