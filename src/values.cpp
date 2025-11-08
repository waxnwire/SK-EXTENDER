// memenv.cpp
/*
 * ATMEGA128
 * PORTS
 * PC1-6 = RAM Address Lines
 * PC7 = RAM Write Enables
 * PD5 = ENV INH, PD6 = ENV B, PD 7= ENV A
*/
#include "values.h"
#include "midiControl.h"

int memoryPos=0; // this is what is display
int memoryPosCurrent=-1; // this is what is set
const int memoryPosSize=127;
int synthPos=0; // this is what is displaying
int synthPosCurrent=-1; // this is what is set
const int synthPosSize=127;
int programPos=0;
int programPosCurrent=-1;
int envPos=0;
int envPosCurrent=0;
int octavePos=2;
int octavePosCurrent=2;
bool writeProtect;

int midiIOPos=0;
int midiChPos=0;

// Special Labels for Non-Numeric Values
const char* envelopeStrings[] = {"Off", "1", "2", "3", "4"};
const int envelopeStringsSize = sizeof(envelopeStrings) / sizeof(envelopeStrings[0]);
const char* octaveStrings[] = {"-2", "-1", "0","+1", "+2"};
const int octaveStringsSize = sizeof(octaveStrings) / sizeof(octaveStrings[0]);
const char* midiIOOptions[] = {"OFF", "IN", "OUT"};
const int midiIOOptionsSize = sizeof(midiIOOptions) / sizeof(midiIOOptions[0]);
const char* programStrings[] = {"piano", "brass", "tpt", "flute", "voice", "drums", "p.organ", "j.organ"};
const int programStringsSize = sizeof(programStrings) / sizeof(programStrings[0]);

char memoryChar[4];
char synthChar[4];
char midiChar[3];

const byte envelopeOptionBytes[] ={0b00000001, 0b00000000, 0b00000010, 0b00000100, 0b00000110};

void confirmValue(int currentMenu){
  Serial.println("confirm value");
  switch(currentMenu){
    case 0:
      //sample
      memoryPosCurrent = memoryPos;
      
      storePressedKey(3, 0b0); // trigger Data 0 When Select 3
      // TO DO :: set RAM chip to memoryPosCurrent
      // TO DO :: send a Midi PC
      synthPosCurrent = -1; // synth not selected
      programPosCurrent = -1; // program not selected
      break;
    case 1:
      //synth
      synthPosCurrent = synthPos;
      storePressedKey(3, 0b00000001); // trigger Data 1 When Select 3
      // TO DO :: set RAM chip to synthPosCurrent
      // TO DO :: send a Midi PC
      memoryPosCurrent = -1; // sample not selected
      programPosCurrent = -1; // program not selected
      break;
    case 2:
      //program
      programPosCurrent = programPos;
      // trigger corresponding data @ select lines
      // Select 5 : D0-j.organ, D1-p.organ, D2-flute,D3-voice
      // Select 6 : D0-drums, D1-trumpet, D2-Brass,D3-Piano
      switch(programPosCurrent){
        case 0:
          storePressedKey(5, 0b00000000); //Jazz Organ
        case 1:
          storePressedKey(5, 0b00000010); //Pipe Organ
        case 2:
          storePressedKey(5, 0b00000100); //Flute
        case 3:
          storePressedKey(5, 0b00001000); //Voice
        case 4:
          storePressedKey(6, 0b00000000); //drums
        case 5:
          storePressedKey(6, 0b00000010); //trumpet
        case 6:
          storePressedKey(6, 0b00000100); //Brass
        case 7:
          storePressedKey(6, 0b00001000); //Piano
      }
      // TO DO :: set RAM chip to 0 (not necessary though)
      // TO DO :: send midi PC
      memoryPosCurrent = -1; // sample not selected
      synthPosCurrent = -1; // synth not selected
      break;
    case 3:
      //envelope
      selectCurrentEnvPos();
      break;
    case 4:
      //octave
      selectCurrentOctavePos();
      break;
    case 5:
      //midi ch
      break;
    case 6:
      //midi io
      break;
  }
}

bool currentValueConfimed(int currentMenu){
  //Serial.println("is current value confirmed");
  switch(currentMenu){
    case 0:
      //sample
      return memoryPos==memoryPosCurrent;
    case 1:
      //synth
      return synthPos==synthPosCurrent;
    case 2:
      //program
      return programPos==programPosCurrent;
    case 3:
      //envelope
      return envPos==envPosCurrent;
    case 4:
      //octave
      return octavePos==octavePosCurrent;
    case 5:
      //midi ch
      return false;
    case 6:
      //midi io
      return false;
  }
}

char* getValue(int currentMenu){
  /*
   "Sample", "Synth", "Program", "Envelope",
    "Octave", "MIDI Ch", "MIDI IO"
  */
  switch(currentMenu){
    case 0:
      //sample
      return getMemoryPosChar();
      break;
    case 1:
      //synth
      return getSynthPosChar();
      break;
    case 2:
      //program
      return getProgramPosChar();
      break;
    case 3:
      //envelope
      return getEnvPosChar();
      break;
    case 4:
      //octave
      return getOctavePosChar();
      break;
    case 5:
      //midi ch
      break;
    case 6:
      //midi io
      break;
  }
}
void valueChange(int step, int currentMenu){
  switch(currentMenu){
    case 0:
      //sample
      changeMemoryPos(step);
    case 1:
      //synth
      changeSynthPos(step);
      break;
    case 2:
      //program
      changeProgramPos(step);
      break;
    case 3:
      //envelope
      changeEnvPos(step);
      break;
    case 4:
      //octave
      changeOctavePos(step);
      break;
    case 5:
      //midi ch
      changeMidiChPos(step);
      break;
    case 6:
      //midi io
      changeMidiIOPos(step);
      break;
  }
}

void setMemoryPos(int s){
  memoryPos=s;
  if(memoryPos>=memoryPosSize)
    memoryPos=0;
  if(memoryPos<0)
    memoryPos=memoryPosSize-1;
}
void changeMemoryPos(int s){
  memoryPos = memoryPos+s;
  if(memoryPos>=memoryPosSize)
    memoryPos=0;
  if(memoryPos<0)
    memoryPos=memoryPosSize-1;
}

void increaseMemoryPos(){
  memoryPos++;
  if(memoryPos>=memoryPosSize)
    memoryPos=0;
}
void decreaseMemoryPos(){
  memoryPos--;
  if(memoryPos<0)
    memoryPos=memoryPosSize-1;
}
void selectCurrentMemoryPos(){
  memoryPosCurrent=memoryPos;
}
int getMemoryPos(){
  return memoryPos;
}
char* getMemoryPosChar(){
  snprintf(memoryChar, sizeof(memoryChar), "%d", memoryPos);
  return memoryChar;
}

void setSynthPos(int s){
  synthPos=s;
  if(synthPos>synthPosSize)
    synthPos=0;
  if(synthPos<0)
    synthPos=synthPosSize-1;
}
void changeSynthPos(int s){
  synthPos = synthPos+s;
  if(synthPos>=synthPosSize)
    synthPos=0;
  if(synthPos<0)
    synthPos=synthPosSize-1;
}
void increaseSynthPos(){
  synthPos++;
  if(synthPos>=synthPosSize)
    synthPos=0;
}
void decreaseSynthPos(){
  synthPos--;
  if(synthPos<0)
    synthPos=synthPosSize-1;
}
void selectCurrentSynthPos(){
  synthPosCurrent=synthPos;
}
int getSynthPos(){
  return synthPos;
}
char* getSynthPosChar(){
  snprintf(synthChar, sizeof(synthChar), "%d", synthPos);
  return synthChar;
}

void setProgramPos(int s){
  programPos = s;
}
void changeProgramPos(int s){
  programPos = programPos+s;
  if(programPos>=programStringsSize)
    programPos=0;
  if(programPos<0)
    programPos=programStringsSize-1;
}
void increaseProgramPos(){
  programPos++;
  if(programPos>programStringsSize)
    programPos=programStringsSize-1;
}
void decreaseProgramPos(){
  programPos--;
  if(programPos<0)
    programPos=0;
}
void selectCurrentProgramPos(){
  programPosCurrent=programPos;
}
int getProgramPos(){
  return programPos;
}
char* getProgramPosChar(){
  return programStrings[programPos];
}

void setEnvPos(int s){
  envPos = s;
}
void changeEnvPos(int s){
  envPos = envPos+s;
  if(envPos>=envelopeStringsSize)
    envPos=0;
  if(envPos<0)
    envPos=envelopeStringsSize-1;
}
void increaseEnvPos(){
  envPos++;
  if(envPos>envelopeStringsSize)
    envPos=envelopeStringsSize-1;
}
void decreaseEnvPos(){
  envPos--;
  if(envPos<0)
    envPos=0;
}
void selectCurrentEnvPos(){
  envPosCurrent=envPos;
}
int getEnvPos(){
  return envPos;
}
char* getEnvPosChar(){
  return envelopeStrings[envPos];
}

void setOctavePos(int s){
  octavePos=s;
}
void changeOctavePos(int s){
  octavePos = octavePos+s;
  if(octavePos>=octaveStringsSize)
    octavePos=0;
  if(octavePos<0)
    octavePos=octaveStringsSize-1;
}
void increaseOctavePos(){
  octavePos++;
  if(octavePos>=octaveStringsSize)
    octavePos=0;
}
void decreaseOctavePos(){
  octavePos--;
  if(octavePos<0)
    octavePos=octaveStringsSize-1;
}
void selectCurrentOctavePos(){
  octavePosCurrent=octavePos;
}
int getOctavePos(){
  return octavePos;
}
char* getOctavePosChar(){
  Serial.print("octavePos: ");
  Serial.print(octavePos);
  Serial.print(" char: ");
  Serial.println(octaveStrings[octavePos]);
  return octaveStrings[octavePos];
}

void changeMidiChPos(int s){
  midiChPos=midiChPos+s;
  if(midiChPos>15)
    midiChPos=0;
  if(midiChPos<0)
    midiChPos=15;
}
int getMidiChPos(){
  return midiChPos;
}
char* getMidiChPosChar(){
  snprintf(midiChar, sizeof(midiChar), "%d", midiChPos);
  return midiChar;
}

void changeMidiIOPos(int s){
  midiIOPos=midiIOPos+s;
  if(midiChPos>2)
    midiChPos=0;
  if(midiChPos<0)
    midiChPos=2;
}
int getMidiIOPos(){
  return midiChPos;
}
char* getMidiIOPosChar(){
  return midiIOOptions[midiChPos];
}


bool isWriteProtected(){
  return writeProtect;
}
void writeProtectOn(){
  writeProtect=true;
}
void writeProtectOff(){
  writeProtect=false;
}