#pragma once

#ifndef RAM_H
#define RAM_H

#include <Arduino.h>

void setupRAM();
void setRAMAddress(int address);
int getRAMAddress();
void setWriteProtect(bool writeProtect);
bool getWriteProtect();
void clearRAM();

void setRAMWritten(bool written);
int isRAMWritten(); // returns the binary
int isRAMWritten(int sample); // returns the binary
void setBankMode(bool mode);
bool getBankMode();
void setBank(int bank);
int getBank();
bool getRAMWritten(int sample);
bool getRAMWritten();

void setSampleActive(int sample, bool active);
bool getSampleActive(int sample);

#endif