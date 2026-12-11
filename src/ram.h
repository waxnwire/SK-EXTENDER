#pragma once

#ifndef RAM_H
#define RAM_H

#include <Arduino.h>

void setupRAM();
void setRAMAddress(int address);
int getRAMAddress();
void setWriteProtect(bool protect);   // true = write protected (PB0 high), false = writing allowed (PB0 low)
bool getWriteProtect();               // true = write protected
void resetRAMAddress();               // set all the RAM address lines (PB2-PB7) back to 0

void setRAMWritten(bool written);
int isRAMWritten();           // returns 0b10000000 (the "dot" bit) if the current address has been written, else 0
int isRAMWritten(int sample); // same, for a 1-based sample number (1-64)
void setBankMode(bool mode);
bool getBankMode();
void setBank(int bank);
int getBank();
bool getRAMWritten();         // has the current address been written?

#endif
