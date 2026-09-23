// display.cpp
/*
 * ATMEGA128
 * PORTS
 * PE3 = LOAD
 * PE2 = CLK
 * PE4 = DIN
*/

#define LOAD 3   // PE3
#define CLK  2   // PE2
#define DIN  4   // PE4

#include "segmentDisplay.h"
#include "MenuItem.h"
#include "ram.h"
#include "envelope.h"
#include "octave.h"
#include "midiControl.h"

// Now create an array of MenuItem structs
MenuItem menuItems[8];
int menuSize = sizeof(menuItems) / sizeof(menuItems[0]);
int menuMainSize = 4; //number of main menu items
int currentMenuItem=0;

bool updateMenu=true;
bool updateValue=true;
bool menuValue=1; // 0=menu 1=value
bool menuIsActive=false;
bool valueIsActive=false;
int activeMenu=1; //0-none,1-main menu, 2-main value 3 -sub menu 4-sub value
int flashLength=200; //milliseconds
unsigned long lastFlashTime=0;
bool flashState=false; //false=off,true=on
bool flashEnabled=true; //true=flash, false=steady

byte digits[10]={0b01111110, 0b00110000, 0b01101101, 0b01111001, 0b00110011, 0b01011011, 0b01011111, 0b01110000,0b01111111, 0b01110011};

void setupDisplay();
void setupMenu();
void sendCommand(byte reg, byte data);
void sendByte(byte data);
void confirmValue(int menuItem, int value);

void initDisplay() {

  setupDisplay();

  sendCommand(0x09, 0x00); // no decode mode
  sendCommand(0x0A, 0x0F); // max brightness
  sendCommand(0x0B, 0x03); // scan limit 4 digits
  sendCommand(0x0C, 0x01); // normal operation
  sendCommand(0x0F, 0x00); // no test
  clearDisplay();
  setupMenu();
  //Serial.println("initDisplay");
}
void setupMenu(){
  for(int i=0;i<menuSize; i++){
    menuItems[i].id=i;
    menuItems[i].currentSelection=0;
    menuItems[i].confirmedSelection=0;
    menuItems[i].countFromZero=false;
    menuItems[i].mainMenu=true;
  }
  //Sample/Synth Change (0-63)
  menuItems[0].menuChar=0b01011011; // S
  menuItems[0].menuSize=64;
  menuItems[0].menuOffset=1; //start at 1 instead of 0
  //Envelope (0-4)
  menuItems[1].menuChar=0b01001111; // E
  menuItems[1].menuSize=5;
  menuItems[1].countFromZero=true;
  //Octave (0-7)
  menuItems[2].menuChar=0b01111111; // 8 
  menuItems[2].menuSize=8;
  menuItems[2].menuOffset=-2; //start at -2 instead of 0
  //Write Protection (0-1)
  menuItems[3].menuChar=0b01100111; //P
  menuItems[3].menuSize=2;

  //MIDI IN (0-15)
  menuItems[4].menuChar=0b00000110; // I
  menuItems[4].menuSize=16;
  menuItems[4].mainMenu=false; //sub menu
  //MIDI OUT (0-15)
  menuItems[5].menuChar=0b01111110; // O
  menuItems[5].menuSize=16;
  menuItems[5].mainMenu=false; //sub menu
  //MIDI THRU
  menuItems[6].menuChar=0b00001111; // t
  menuItems[6].menuSize=2;
  menuItems[6].mainMenu=false; //sub menu
  menuItems[6].currentSelection=1; //default to enabled
  menuItems[6].confirmedSelection=1; //default to enabled
  setKeyboardThroughToCPU(true); //default to enabled
  //Auto Power Off
  menuItems[7].menuChar=0b01110111; // A
  menuItems[7].menuSize=2;
  menuItems[7].mainMenu=false; //sub menu
  menuItems[7].currentSelection=1; //default to enabled
  menuItems[7].confirmedSelection=1; //default to enabled
  setAutoPowerOff(1); //default to enabled
}
void setupDisplay() {
  // ---- Configure pins as outputs ----
  DDRE |= (1 << LOAD) | (1 << CLK);  // PE0, PE1 as outputs
  DDRE |= (1 << DIN);                // PE4 as output

  // ---- Set default pin states ----
  PORTE |= (1 << LOAD);              // LOAD (CS) idle HIGH
  PORTE &= ~(1 << CLK);              // CLK idle LOW
  PORTE &= ~(1 << DIN);              // DIN idle LOW

  // ---- Optional: initialize serial for debugging ----
  //Serial.println("MAX7219 pins configured (LOAD, CLK, DIN)");
}
// Clear all digits
void clearDisplay() {
  for (byte i = 1; i <= 4; i++) sendCommand(i, 0x00);
}
// Send a 16-bit command to MAX7219
void sendCommand(byte reg, byte data) {
  PORTE &= ~(1 << LOAD); // CS low
  sendByte(reg);
  sendByte(data);
  PORTE |= (1 << LOAD);  // CS high to latch
}
// Send 1 byte via SPI-like bit-banging
void sendByte(byte data) {
  for (byte i = 0; i < 8; i++) {
    if (data & 0x80) PORTE |= (1 << DIN);
    else PORTE &= ~(1 << DIN);
    PORTE |= (1 << CLK);
    PORTE &= ~(1 << CLK);
    data <<= 1;
  }
}
void printMenu(){
  if(activeMenu==1 && flashState && flashEnabled){
    //flash menu item
    sendCommand(1,0b00000000); //blank
    updateMenu=true;
  }else{
    //normal display
    sendCommand(1,menuItems[currentMenuItem].menuChar);
    //sendCommand(4,0x6D);//C
    sendCommand(2,0b00000001); // a dash
    updateMenu=true;
  }
}
void printValue(){
  if(activeMenu==2 && flashState && flashEnabled){
    //flash value
    sendCommand(3,0b00000000); //blank
    sendCommand(4,0b00000000); //blank
    updateValue=true;
  }else{
    //normal display
    //print ones digit
    int value = menuItems[currentMenuItem].currentSelection+menuItems[currentMenuItem].menuOffset;
    if(value<0){
      //negative value, display a dash and the positive value
      sendCommand(3,0b00000001); // a dash
      value=abs(value);
      sendCommand(4,digits[value]);
    }else{
      int ones = value %10;
      int tens = value/10;
      sendCommand(3,digits[tens]);
      sendCommand(4,digits[ones]);
    }
    updateValue=true;
  }
}

bool menuChanged(){
  if(millis()-lastFlashTime >= flashLength){
    flashState= !flashState;
    lastFlashTime=millis();
    updateMenu=true;
  }
  return updateMenu;
}
bool valueChanged(){
  if(millis()-lastFlashTime >= flashLength){
    flashState= !flashState;
    lastFlashTime=millis();
    updateValue=true;
  }
  return updateValue;
}

void setMenuChanged(bool v){
  updateMenu = v;
}
void setValueChanged(bool v){
  updateValue=v;
}

void receiveEncoderChange(int encoderStep){
  Serial.print("Active Menu: ");
  Serial.println(activeMenu);
  flashEnabled=true; //enable flashing when encoder is moved
  switch (activeMenu) {
    case 0: //no active menu, start editing menu
      Serial.println("no active menu, encoder ignored");
      activeMenu = 1;
      break;
    case 2: // editing main value
      menuItems[currentMenuItem].currentSelection = menuItems[currentMenuItem].currentSelection+encoderStep;
      if(menuItems[currentMenuItem].currentSelection >= menuItems[currentMenuItem].menuSize){
        menuItems[currentMenuItem].currentSelection=0;
      }else if(menuItems[currentMenuItem].currentSelection <= 0){
        menuItems[currentMenuItem].currentSelection=menuItems[currentMenuItem].menuSize-1;
      }
      Serial.print("current value: ");
      Serial.println(menuItems[currentMenuItem].currentSelection);
      updateValue=true;
      flashState=false; //reset flash state
      lastFlashTime=millis();
      break;
    case 1://navigating mainmenu
      //Serial.println("navigating menu");
      currentMenuItem++;
      if(currentMenuItem >= menuMainSize){
        currentMenuItem=0;
      }
      Serial.print("current menu item: ");
      Serial.println(currentMenuItem);
      flashState=false; //reset flash state
      lastFlashTime=millis();
      updateMenu=true;
      break;
    case 3://navigating sub menu
      Serial.println("navigating sub menu");
      currentMenuItem++;
      if(currentMenuItem >= menuSize){
        currentMenuItem=menuMainSize; //go back to first sub menu item
      }
      Serial.print("current menu item: ");
      Serial.println(currentMenuItem);
      flashState=false; //reset flash state
      lastFlashTime=millis();
      updateMenu=true;
      break;
    case 4: // editing sub value
      menuItems[currentMenuItem].currentSelection = menuItems[currentMenuItem].currentSelection+encoderStep;
      if(menuItems[currentMenuItem].currentSelection >= menuItems[currentMenuItem].menuSize){
        menuItems[currentMenuItem].currentSelection=0; //go back to first sub menu item
      }else if(menuItems[currentMenuItem].currentSelection <= 0){
        menuItems[currentMenuItem].currentSelection=menuItems[currentMenuItem].menuSize-1;
      }
      Serial.print("current value: ");
      Serial.println(menuItems[currentMenuItem].currentSelection);
      updateValue=true;
      flashState=false; //reset flash state
      lastFlashTime=millis();
      break;
  }
}


void receiveEncoderShortRelease(){
  switch(activeMenu){
    case 0://no active menu, switch to menu
      activeMenu=1;
      Serial.println("switch to menu");
      break;
    case 1://currently in menu, switch to value
      activeMenu=2;
      flashState=true; //reset flash state
      lastFlashTime=millis();
      Serial.println("switch to value");
      break;
    case 2://currently editing value, confirm value, allow you to continue editing value
      //activeMenu=0;
      flashState=true; //reset flash state
      lastFlashTime=millis();
      menuItems[currentMenuItem].confirmedSelection=menuItems[currentMenuItem].currentSelection;
      Serial.println("confirm value and exit");
      flashEnabled=false; //disable flashing for a moment
      confirmValue(currentMenuItem, menuItems[currentMenuItem].confirmedSelection);
      break;
    case 3://currently in sub menu, switch to value
      activeMenu=4;
      flashState=true; //reset flash state
      lastFlashTime=millis();
      Serial.println("switch to sub value");
      break;
    case 4://currently editing sub value, confirm value, allow you to continue editing value
      //activeMenu=0;
      flashState=true; //reset flash state
      lastFlashTime=millis();
      menuItems[currentMenuItem].confirmedSelection=menuItems[currentMenuItem].currentSelection;
      Serial.println("confirm sub value and exit");
      confirmValue(currentMenuItem, menuItems[currentMenuItem].confirmedSelection);
      break;
  }
  setMenuChanged(true);
  setValueChanged(true);
}
void receiveEncoderLongRelease(){
  //long press switches between main menu and sub menu
  Serial.println("l");
  //Serial.println("long press - switch between main and sub menu");
  //Serial.print("activeMenu: ");
  //Serial.println(activeMenu);

  if(activeMenu==1 || activeMenu==2){
    activeMenu=3;
    currentMenuItem=menuMainSize; //go to first sub menu item
    //Serial.println("long press - switch to sub menu");
  }else if(activeMenu==3 || activeMenu==4){
    activeMenu=1;
    currentMenuItem=0; //go to first main menu item
    //Serial.println("long press - switch to main menu");
  }
  setMenuChanged(true);
  setValueChanged(true);
}
void receiveEncoderMediumRelease(){
  Serial.println("m");
  //medium press switches between menu and value
  if(activeMenu==1 || activeMenu==3){
    activeMenu++;
    //Serial.println("medium press - switch to value");
  }else if(activeMenu==2 || activeMenu==4){
    activeMenu--;
    //Serial.println("medium press - switch to menu");
  }
  setMenuChanged(true);
  setValueChanged(true);
}
void setSample(int sample){
  menuItems[0].currentSelection=sample;
  menuItems[0].confirmedSelection=sample;
  clearRAM();
}

void confirmValue(int m, int v){
  switch(m){
    case 0:
      //Sample/Synth Change
      Serial.print("Set Sample/Synth to ");
      Serial.println(v);
      setAddress(v);
      break;
    case 1:
      //Envelope
      Serial.print("Set Envelope to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      setEnvelope(v);
      break;
    case 2:
      //Octave
      Serial.print("Set Octave to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      setOctave(v);
      break;
    case 3:
      //Write Protection
      Serial.print("Set Write Protection to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      setWriteProtect(v);
      break;
    case 4:
      //MIDI IN
      Serial.print("Set MIDI IN Channel to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      break;
    case 5:
      //MIDI OUT
      Serial.print("Set MIDI OUT Channel to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      break;
    case 6:
      //MIDI THRU
      Serial.print("Set MIDI THRU to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      setKeyboardThroughToCPU(v);
      break;
    case 7:
      //Auto Power Off
      Serial.print("Set Auto Power Off to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      setAutoPowerOff(v);
      break;
  }
}
