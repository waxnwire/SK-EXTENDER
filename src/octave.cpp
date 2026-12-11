#include "octave.h"

/* 
* PD5-7 = Octave Control Lines
*
* CD4051B (switch controls the octaves)
* 0 = original octave (000)
* 1 = 2 x octave (100)
* 2 = 1 x octave (010)
* 3 = octave (110)
* 4 = -1 octave (001)
* 5 = -2 octave (101)
*
* setOctave(0-5) picks entry (5 - octave) from this list, then the three bits are
* reversed to match how they are wired to PD5-PD7.
*/
static int currentOctave = 3;

static uint8_t reverse3bits(uint8_t v) {
  return ((v & 0b001) << 2) |
         ((v & 0b010) << 0) |
         ((v & 0b100) >> 2);
}

void setupOctave() {
  // Initialize octave-related settings here
  DDRD |= 0b11100000; // Set PD5, PD6, PD7 as outputs for Octave control
}
void setOctaveBypass(bool bypass) {
  if(!bypass)
    setOctave(currentOctave);
  else
    PORTD &= ~0b11100000; // Clear PD5, PD6, PD7 to set default octave (000)
}
void setOctave(int octave){
  // Set the octave number using PD5, PD6, PD7
  if (octave < 0) octave = 0;   // keep it inside the 6 valid entries
  if (octave > 5) octave = 5;
  currentOctave = octave;
  uint8_t index = 5 - octave;   // invert so 5 = original octave (000), 0 = -2 octave (101)
  uint8_t v = reverse3bits(index) << 5; // rearrange bits to PD5-7
  PORTD = (PORTD & ~0b11100000) | v;
}
int getOctave() {
  return currentOctave;
}
