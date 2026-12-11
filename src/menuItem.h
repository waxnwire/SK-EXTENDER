#ifndef MENUITEM_H
#define MENUITEM_H

#include <Arduino.h>

// Small types (uint8_t / int8_t) because the ATmega128 only has 4 KB of RAM.
struct MenuItem {
  uint8_t id;                 // position in the menuItems[] array
  byte menuChar;              // the letter shown on the display (7-segment bit pattern)
  int8_t menuOffset;          // instead of starting at 0, start at this number (can be negative)
  bool mainMenu;              // main Menu is Sample, Envelope, Octave & Write Protect. Sub Menu is MIDI IN, MIDI OUT, THRU, Auto Power Off & Clock
  uint8_t menuSize;           // number of values to choose from
  bool wrap;                  // if TRUE, the value wraps around at both ends (e.g. 0-4 becomes 4-0). If FALSE, it stops at the ends.
  uint8_t currentSelection;   // the value being shown/edited (0 to menuSize-1)
  uint8_t confirmedSelection; // the value that was last confirmed (this is the one that is actually in use)
};

#endif
