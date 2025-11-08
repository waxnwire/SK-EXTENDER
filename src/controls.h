#pragma once

#ifndef CONTROLS_H
#define CONTROLS_H

#include <Arduino.h>

// Functions you want available:

void initButtons();
void handleEncoder();
int encoderMoved();
void handleEncoderSwitch();
bool switchPressed();
bool switchReleased();
bool switchLongRelease();

#endif