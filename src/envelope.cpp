#include "envelope.h"
/*
 * PG0 = Envelope Inhibit
 * PG1 = Envelope A
 * PG2 = Envelope B
 * binary 00 is 10uF
 * binary 01 is 47uF
 * binary 10 is 100uF
 * binary 11 is 220uF
 */
void setupEnvelope() {
  DDRG |= 0b00000111; // Set PG0, PG1, PG2 as outputs for Envelope control
  // Start with the envelope DISABLED (PG0 high) and the smallest capacitor (00),
  // so there is no moment at power-up where the envelope is switched on by accident.
  PORTG = (PORTG & ~0b00000111) | 0b00000001;
}
void enableEnvelope(bool enable) {
  if (enable) {
    PORTG &= ~0b00000001; // Set PG0 low to enable envelope
  } else {
    PORTG |= 0b00000001; // Set PG0 high to disable envelope
  }
}
int getEnvelope() {
  // Same numbering as setEnvelope(): 0 = off, 1-4 = capacitor 1-4
  if (PORTG & 0b00000001) return 0;       // inhibited
  return ((PORTG >> 1) & 0b00000011) + 1; // PG1 and PG2
}
void setEnvelope(int envelopeNumber) {
  // 0 = envelope off, 1-4 = capacitor choice (stored on PG1/PG2 as 0-3)
  if(envelopeNumber <= 0){
    enableEnvelope(false); // Disable envelope
    return;
  }
  if(envelopeNumber > 4) envelopeNumber = 4; // ignore out-of-range values instead of wrapping round
  envelopeNumber = envelopeNumber - 1; // adjust for 0-based indexing (because 0 is "no envelope")
  // set the capacitor bits FIRST, then switch the envelope on, so it never briefly uses the old capacitor
  PORTG = (PORTG & ~0b00000110) | ((envelopeNumber & 0b00000011) << 1);
  enableEnvelope(true);
}
