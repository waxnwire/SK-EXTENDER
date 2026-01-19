#pragma once

#ifndef ENVELOPE_H 
#define ENVELOPE_H

#include <Arduino.h>

void setupEnvelope();
void enableEnvelope(bool enable);
void setEnvelope(int envelopeNumber);
int getEnvelope();

#endif