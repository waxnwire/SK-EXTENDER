#pragma once

#ifndef SEGMENTDISPLAY_H
#define SEGMENTDISPLAY_H

#include <Arduino.h>

// Functions you want available:
void initDisplay();
void clearDisplay();

void printMenu();
void printValue();

bool menuChanged();
bool valueChanged();

void setMenuChanged(bool v);
void setValueChanged(bool v);

void receiveEncoderChange(int encoderStep);
void receiveEncoderShortRelease();
void receiveEncoderMediumRelease();
void receiveEncoderLongRelease();
void receiveEncoderRelease(bool encoderPressed);

void setSample(int sample);

#endif