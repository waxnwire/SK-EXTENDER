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

// Now create an array of MenuItem structs
MenuItem menuItems[6];
int menuSize = sizeof(menuItems) / sizeof(menuItems[0]);
int currentMenuItem=0;

bool updateMenu=true;
bool updateValue=true;
bool menuValue=1; // 0=menu 1=value
bool menuIsActive=false;
bool valueIsActive=false;
int activeMenuItem=0; //0-none,1-menu,2-value
int flashLength=500; //milliseconds
unsigned long lastFlashTime=0;
bool flashState=false; //false=off,true=on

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
  }
  //Sample/Synth Change (0-63)
  menuItems[0].menuChar=0b01011011; // S
  menuItems[0].menuSize=64;
  //Envelope (0-4)
  menuItems[1].menuChar=0b01001111; // E
  menuItems[1].menuSize=5;
  menuItems[1].countFromZero=true;
  //Octave (0-7) --- IGNORE ---
  menuItems[2].menuChar=0b01111111; // 8 
  menuItems[2].menuSize=8;
  //MIDI IN (0-15)
  menuItems[3].menuChar=0b00000110; // I
  menuItems[3].menuSize=16;
  //MIDI OUT (0-15)
  menuItems[4].menuChar=0b01111110; // O
  menuItems[4].menuSize=16;
  //MIDI THRU
  menuItems[5].menuChar=0b00001111; // t
  menuItems[5].menuSize=2;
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
  if(activeMenuItem==1 && flashState){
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
  if(activeMenuItem==2 && flashState){
    //flash value
    sendCommand(3,0b00000000); //blank
    sendCommand(4,0b00000000); //blank
    updateValue=true;
  }else{
    //normal display
    //print ones digit
    int value = menuItems[currentMenuItem].currentSelection;
    int ones = value %10;
    int tens = value/10;
    sendCommand(3,digits[tens]);
    sendCommand(4,digits[ones]);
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
  Serial.print("Active Menu Item: ");
  Serial.println(activeMenuItem);
  switch (activeMenuItem) {
    case 0: //no active menu, start editing menu
      Serial.println("no active menu, encoder ignored");
      activeMenuItem = 1;
      break;
    case 2: // editing value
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
    case 1://navigating menu
      Serial.println("navigating menu");
      currentMenuItem++;
      if(currentMenuItem >= menuSize){
        currentMenuItem=0;
      }
      Serial.print("current menu item: ");
      Serial.println(currentMenuItem);
      flashState=false; //reset flash state
      lastFlashTime=millis();
      updateMenu=true;
      break;
  }
}


void receiveEncoderShortRelease(){
  switch(activeMenuItem){
    case 0://no active menu, switch to menu
      activeMenuItem=1;
      Serial.println("switch to menu");
      break;
    case 1://currently in menu, switch to value
      activeMenuItem=2;
      flashState=true; //reset flash state
      lastFlashTime=millis();
      Serial.println("switch to value");
      break;
    case 2://currently editing value, confirm value, allow you to continue editing value
      //activeMenuItem=0;
      flashState=true; //reset flash state
      lastFlashTime=millis();
      menuItems[currentMenuItem].confirmedSelection=menuItems[currentMenuItem].currentSelection;
      Serial.println("confirm value and exit");
      confirmValue(currentMenuItem, menuItems[currentMenuItem].confirmedSelection);
      break;
  }
  setMenuChanged(true);
  setValueChanged(true);
}
void receiveEncoderLongRelease(){
  //long press always exits to no active menu
  activeMenuItem=0;
  Serial.println("long press - exit to no active menu");
  setMenuChanged(true);
  setValueChanged(true);
}

void setSample(int sample){
  //Serial.print("segemntDisplay.cpp: setSample called with sample: ");
  //Serial.println(".");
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
      //MIDI IN
      Serial.print("Set MIDI IN Channel to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      break;
    case 4:
      //MIDI OUT
      Serial.print("Set MIDI OUT Channel to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      break;
    case 5:
      //MIDI THRU
      Serial.print("Set MIDI THRU to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      break;
  }
}
