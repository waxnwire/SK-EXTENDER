#pragma once

#ifndef MIDICONTROL_H
#define MIDICONTROL_H

#include <Arduino.h>

// Functions you want available:

void setCasioModel(uint8_t model);
int getCasioModel();

void checkMIDI();
void readDataLines();
void writeDataLines();
void storePressedKey(int selectLine, byte dataLine);
void setupPorts();
void playNote(int note, bool onOff);
void setInternalSample(int sample);
bool selectLinesChanged();
void setKeyboardThroughToCPU(bool enable);
bool getKeyboardThroughToCPU();
void setAutoPowerOff(int value); // 1 = keep the Casio awake (stop its auto power off), 0 = off
void setMIDIInChannel(byte channel);  // 0-15. From now on only messages on this channel are used
void setMIDIOutChannel(byte channel); // 0-15

void writeMIDICC(int ccNumber, int ccValue);
void writeMIDIProgram(int programNumber);

#endif
