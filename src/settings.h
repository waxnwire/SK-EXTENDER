#pragma once

#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include <EEPROM.h>

void setupEEPROM();

void storeAutoPowerOff(bool value);
bool getAutoPowerOffSetting();
void storeKeyboardThrough(bool value);
bool getKeyboardThroughSetting();
void storeClock(bool value);
bool getClockSetting();
void storeWriteProtect(bool value);
bool getWriteProtectSetting();

void storeRAMWritten(int sample, bool written);
bool getRAMWrittenSetting(int sample);

void storeMIDIInChannel(int channel);
int getMIDIInChannelSetting();
void storeMIDIOutChannel(int channel);
int getMIDIOutChannelSetting();

#endif
