#include "octave.h"
/* 
* PD5-7 = Octave Control Lines
*/

void setupOctave() {
  // Initialize octave-related settings here
  DDRD |= 0b11100000; // Set PD5, PD6, PD7 as outputs for Octave control
}
void setOctave(int octave){
  // Set the octave number using PD5, PD6, PD7
  PORTD = (PORTD & ~0b11100000) | ((octave & 0b00000111) << 5);
  Serial.print("Octave set to: ");
  Serial.println(octave);
  Serial.print("PORTD: ");
  Serial.println(PORTD,BIN);
}