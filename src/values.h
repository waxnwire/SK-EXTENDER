#pragma once

#ifndef VALUES_H
#define VALUES_H

#include <Arduino.h>

void valueChange(int step,int currentMenu);
void confirmValue(int currentMenu);
bool currentValueConfimed(int currentMenu);
char* getValue(int currentMenu);

// Functions you want available:
void setMemoryPos(int s);
void changeMemoryPos(int s);
void increaseMemoryPos();
void decreaseMemoryPos();
void selectCurrentMemoryPos();
int getMemoryPos();
char* getMemoryPosChar();

void setSynthPos(int s);
void changeSynthPos(int s);
void increaseSynthPos();
void decreaseSynthPos();
void selectCurrentSynthPos();
int getSynthPos();
char* getSynthPosChar();

void setProgramPos(int s);
void changeProgramPos(int s);
void increaseProgramPos();
void decreaseProgramPos();
void selectCurrentProgramPos();
int getProgramPos();
char* getProgramPosChar();

void setEnvPos(int s);
void changeEnvPos(int s);
void increaseEnvPos();
void decreaseEnvPos();
void selectCurrentEnvPos();
int getEnvPos();
char* getEnvPosChar();

void setOctavePos(int s);
void changeOctavePos(int s);
void increaseOctavePos();
void decreaseOctavePos();
void selectCurrentOctavePos();
int getOctavePos();
char* getOctavePosChar();

void changeMidiChPos(int s);
int getMidiChPos();
char* getMidiChPosChar();

void changeMidiIOPos(int s);
int getMidiIOPos();
char* getMidiIOPosChar();

bool isWriteProtected();
void writeProtectOn();
void writeProtectOff();
char* getWriteProtectChar();


#endif