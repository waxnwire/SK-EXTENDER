#include "octave.h"

/* 
* PD5-7 = Octave Control Lines
*/
uint8_t reverse3bits(uint8_t v);
void setupOctave() {
  // Initialize octave-related settings here
  DDRD |= 0b11100000; // Set PD5, PD6, PD7 as outputs for Octave control
}
void setOctave(int octave){
  // Set the octave number using PD5, PD6, PD7
  Serial.print("Octave set to: ");
  Serial.println(octave);
  octave = (abs)(octave-6); //invert the octave so that 0=octave 4, 1=octave 3, 2=octave 2, 3=octave 1, 4=octave 0, 5=octave -1, 6=octave -2, 7=octave -3
  Serial.print("Inverted Octave: ");
  Serial.println(octave);
  // rearrange bits to PD5-7 (bit 5=7, bit6=6, bit7=5)

  uint8_t v = reverse3bits(octave);
  v = v << 5;
  Serial.print("Inverted Binary Octave: ");
  Serial.println(v,BIN);
  PORTD = (PORTD & ~0b11100000) | v;
  Serial.print("PORTD: ");
  Serial.println(PORTD,BIN);
}

uint8_t reverse3bits(uint8_t v) {
  return ((v & 0b001) << 2) |
         ((v & 0b010) << 0) |
         ((v & 0b100) >> 2);
}
