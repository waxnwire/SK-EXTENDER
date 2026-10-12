#pragma once

#ifndef OCTAVE_H    
#define OCTAVE_H

#include <Arduino.h>

void setupOctave();
void setOctave(int octave);
void setDefaultClock(bool clock);
int getOctave();

#endif