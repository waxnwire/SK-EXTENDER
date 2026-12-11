#pragma once

#ifndef SEGMENTDISPLAY_H
#define SEGMENTDISPLAY_H

#include <Arduino.h>

// Display update states (used by menuChanged() / valueChanged() and the setters below)
#define DISPLAY_NO_UPDATE   0
#define DISPLAY_UPDATE      1
#define DISPLAY_FLASH       2
#define DISPLAY_BLANK       3
#define DISPLAY_FLASH_WAIT  4
#define DISPLAY_BLANK_WAIT  5

// Functions you want available:
void initDisplay();
void clearDisplay();

void printMenu();  // prints the menu letter
void printValue(); // prints the two digit value (plus the write-protect and sample-written dots)

void checkFlashState(); // moves flashing items between "wait" and "blank/show" when the flash time is up

void flashMenu();  // prints a blank in place of the menu letter
void flashValue(); // prints blanks in place of the value

uint8_t menuChanged();
uint8_t valueChanged();

void setMenuChanged(uint8_t v);  // one of the DISPLAY_ states above
void setValueChanged(uint8_t v); // one of the DISPLAY_ states above

void receiveEncoderChange(int encoderStep);
void receiveEncoderShortRelease();
void receiveEncoderMediumRelease();
void receiveEncoderLongRelease();
void receiveEncoderHold(); // holding the encoder down will flash value + menu faster to indicate changing between menu and sub menu

// These are for changes that come from outside the menu (MIDI or the Casio buttons).
void setSampleDisplay(int sample, bool fromMIDI); // in bank mode sample is 0-15 inside the current bank, otherwise 0-63
void setSampleDisplay(); // this one literally just updates the display to show the current sample (bank) without changing anything
void setEnvelopeDisplay(int envelope, bool sendCC = true); // 0 = off, 1-4
void setOctaveDisplay(int octave, bool sendCC = true);     // 0-4 (shown as -2 to 2)

void setFlashSpeed(uint16_t speed);

#endif
