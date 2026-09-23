#ifndef MENUITEM_H
#define MENUITEM_H

struct MenuItem {
  int id;
  byte menuChar;
  bool countFromZero;
  int menuOffset; // instead of starting at 0, start at this number (can be negative)
  bool mainMenu; // main Menu is Sample,Envelope & Octave, Sub Menu is MIDI IN, MIDI OUT & MIDI THRU
  int menuSize;
  int currentSelection;
  int confirmedSelection;
  bool isCurrentConfirmed;
  bool isWriteProtected; //only for Samples and Synth
};

#endif