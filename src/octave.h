#pragma once

#ifndef OCTAVE_H    
#define OCTAVE_H

#include <Arduino.h>

void setupOctave();
void setOctave(int octave);        // 0-5, see octave.cpp
void setOctaveBypass(bool bypass); // true = octave circuit set to "original octave" (000), false = use the chosen octave
int getOctave();

#endif
