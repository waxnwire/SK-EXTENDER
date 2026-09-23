#pragma once

#ifndef RAM_H
#define RAM_H

#include <Arduino.h>

void setupRAM();
void setAddress(int address);
int getAddress();
void setWriteProtect(bool writeProtect);
bool getWriteProtect();
void clearRAM();

#endif