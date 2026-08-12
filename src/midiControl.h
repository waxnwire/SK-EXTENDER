#pragma once

#ifndef MIDI_H
#define MIDI_H

#include <Arduino.h>

// Functions you want available:

void setCasioModel(uint8_t model);

void storeNoteOn(int note, byte select, byte data);
void storeNoteOff(int note, byte select, byte data);

void checkMIDI();
void checkNoteOff();
void readDataLines();
void writeDataLines();
void storePressedKey(int selectLine, byte dataLine);
void removePressedKey(int selectLine, byte dataLine);
void readSelectLines();
int getCurrentSelectLine();
void storeVoiceOff(int voice);
void setupPorts();
void initLookup();
void playNote(int note, bool onOff);
bool selectLinesChanged();

#endif