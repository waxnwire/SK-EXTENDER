#pragma once

#ifndef ENVELOPE_H 
#define ENVELOPE_H

#include <Arduino.h>

void setupEnvelope();
void enableEnvelope(bool enable);
void setEnvelope(int envelopeNumber); // 0 = envelope off, 1-4 = the four capacitor values
int getEnvelope();                    // same numbering as setEnvelope: 0 = off, 1-4

#endif
