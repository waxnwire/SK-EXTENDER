#pragma once

#ifndef SEGMENTDISPLAY_H
#define SEGMENTDISPLAY_H

#include <Arduino.h>

// Functions you want available:
void initDisplay();
void clearDisplay();

void printMenu(); // prints the actual value
void printValue(); // 

void checkFlashState(); // returns 0 if no change needed, 1 if print value, 2 if print blanks

void flashMenu(); // prints a blank
void flashValue();

uint8_t menuChanged();
uint8_t valueChanged();

void setMenuChanged(uint8_t v); // 0 = no change, 1 = update, 2 = flash
void setValueChanged(uint8_t v); // 0 = no change, 1 = update, 2 = flash

void receiveEncoderChange(int encoderStep);
void receiveEncoderShortRelease();
void receiveEncoderMediumRelease();
void receiveEncoderLongRelease();
void receiveEncoderRelease(bool encoderPressed);
void receiveEncoderHold(); // holding the encoder down will flash value + menu faster to indicate changing between menu and sub menu

void setSampleDisplay(int sample, bool fromMIDI);
void setSampleDisplay(); // this one literally just updates the display to show the current sample (bank) without changing anything
void setEnvelopeDisplay(int envelope);
void setOctaveDisplay(int octave);

void setFlashSpeed(int speed);

#endif