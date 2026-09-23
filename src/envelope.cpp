#include "envelope.h"
/*
 * PG0 = Envelope Inhibit
 * PG1 = Envelope A
 * PG2 = Envelope B
 */
void setupEnvelope() {
  //Serial.println("envelope PORTG set");
  DDRG |= 0b00000111; // Set PG0, PG1, PG2 as outputs for Envelope control
  PORTG &= ~0b00000111; // start LOW
}
void enableEnvelope(bool enable) {
  if (enable) {
    PORTG &= ~0b00000001; // Set PG0 low to enable envelope
  } else {
    PORTG |= 0b00000001; // Set PG0 high to disable envelope
  }
  //Serial.print("Envelope Enable set to: ");
  //Serial.println(enable);
}
int getEnvelope() {
  // Read the current envelope setting from PG1 and PG2
  int envelopeNumber = (PORTG >> 1) & 0b00000011; // Get bits PG1 and PG2
  Serial.print("Current Envelope Number: ");
  Serial.println(envelopeNumber);
  return envelopeNumber;
}
void setEnvelope(int envelopeNumber) {
  // Set the envelope number using PG1 and PG2
  if(envelopeNumber == 0){
    enableEnvelope(false); // Disable envelope
    return;
  }
  enableEnvelope(true); // Enable envelope
  PORTG = (PORTG & ~0b00000110) | ((envelopeNumber & 0b00000011) << 1);
  Serial.print("Envelope Number set to: ");
  Serial.println(envelopeNumber);
}
