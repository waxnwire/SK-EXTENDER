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

#define DISPLAY_NO_UPDATE   0
#define DISPLAY_UPDATE      1
#define DISPLAY_FLASH       2
#define DISPLAY_BLANK       3
#define DISPLAY_FLASH_WAIT  4
#define DISPLAY_BLANK_WAIT  5

#include "segmentDisplay.h"
#include "MenuItem.h"
#include "ram.h"
#include "envelope.h"
#include "octave.h"
#include "midiControl.h"
#include "midiDefinitions.h"

// Now create an array of MenuItem structs
MenuItem menuItems[9];
int menuSize = sizeof(menuItems) / sizeof(menuItems[0]);
int menuMainSize = 4; //number of main menu items
int currentMenuItem=0;

// 1 is update, 0 is not update, 2 is flash ON, 3 is flash OFF
uint8_t updateMenu=1;
uint8_t updateValue=1;

bool menuValue=1; // 0=menu 1=value
bool menuIsActive=false;
bool valueIsActive=false;
int activeMenu=1; //0-none,1-main menu, 2-main value 3 -sub menu 4-sub value
int flashLength=200; //milliseconds
unsigned long lastFlashTime=0;
bool menuFlash, valueFlash;

byte digits[10]={0b01111110, 0b00110000, 0b01101101, 0b01111001, 0b00110011, 0b01011011, 0b01011111, 0b01110000,0b01111111, 0b01110011};

void setupDisplay();
void setupMenu();
void printDash(); // just the 2nd digit is a dash
void sendCommand(byte reg, byte data);
void sendByte(byte data);
void confirmValue(int menuItem, int value);
void printActualValue();

void initDisplay() {

  setupDisplay();

  sendCommand(0x09, 0x00); // no decode mode
  sendCommand(0x0A, 0x03); // brightness - 3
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
  //Sample/Synth Change (0-63) - id is 0
  menuItems[0].menuChar=0b01011011; // S
  if(getBankMode())
    menuItems[0].menuSize=16; // 4 banks of 16 samples each
  else
    menuItems[0].menuSize=64;
  menuItems[0].menuOffset=1; //start at 1 instead of 0
  //Envelope (0-4)
  menuItems[1].menuChar=0b01001111; // E
  menuItems[1].menuSize=5;
  menuItems[1].countFromZero=true;
  //Octave (-2 -- 2)
  menuItems[2].menuChar=0b01111111; // 8 
  menuItems[2].menuSize=5; // -2 -- 2
  menuItems[2].menuOffset=-2; //start at -2 instead of 0
  menuItems[2].currentSelection=3;
  menuItems[2].confirmedSelection=3;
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
  //Auto Power Off
  menuItems[7].menuChar=0b01110111; // A
  menuItems[7].menuSize=2;
  menuItems[7].mainMenu=false; //sub menu
  menuItems[7].currentSelection=1; //default to enabled
  menuItems[7].confirmedSelection=1; //default to enabled
  // Clock
  menuItems[8].menuChar=0b01001110; // C
  menuItems[8].menuSize=2;
  menuItems[8].mainMenu=false; // sub menu
  menuItems[8].currentSelection=1; //default to internal clock
  menuItems[8].confirmedSelection=1; //default to internal clock
  printDash();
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
void checkFlashState() {
  /* Check if it's time to toggle the flash state */
  /* IF something is on "wait" and the time is up, switch to the next state*/
  int now = millis();
  if(now - lastFlashTime >= flashLength) {
    lastFlashTime = now;
    if(menuChanged() == DISPLAY_FLASH_WAIT) {
      setMenuChanged(DISPLAY_BLANK);
    } else if(menuChanged() == DISPLAY_BLANK_WAIT) {
      setMenuChanged(DISPLAY_FLASH);
    }
    if(valueChanged() == DISPLAY_FLASH_WAIT) {
      setValueChanged(DISPLAY_BLANK);
    } else if(valueChanged() == DISPLAY_BLANK_WAIT) {
      setValueChanged(DISPLAY_FLASH);
    }
  }
}
void printMenu() {
  sendCommand(1, menuItems[currentMenuItem].menuChar);    
}
void printDash(){
  sendCommand(2, 0b00000001);
}
void setFlashSpeed(int speed){
  /* normal flash speed is 180
  but if holding for LONG press make it fast flash??
  */
  flashLength = speed;
}
void flashMenu(){
  //Serial.println("flash menu");
  sendCommand(1,0b00000000); //blank
}
void flashValue(){
  //Serial.println("flash value");
  sendCommand(3,0b00000000); //blank
  sendCommand(4,0b00000000); //blank
}
void printActualValue(){
  /* prints the two digit value
   * for OCTAVE this includes negative numbers
   * for SAMPLES this includes the decimal points
   * one dot shows WRITE PROTECT
   * dot two shows if SAMPLE is already written
   */
  int value = menuItems[currentMenuItem].currentSelection+menuItems[currentMenuItem].menuOffset;

  if(value<0){
    Serial.print("Printing - value: ");
    Serial.println(value);
    //negative value, display a dash and the positive value
    sendCommand(3,0b00000001); // a dash
    value=abs(value);
    sendCommand(4,digits[value]);
  }else{
    int ones = value %10;
    int tens = value/10;
    // convert alphanumeric to the binary representation for the MAX7219 using a matrix
    ones = digits[ones]; 
    tens = digits[tens];
    // If it is SAMPLE/SYNTH change, add a dot below the ones if the sample is already written
    if(menuItems[currentMenuItem].id == 0){
      // if displaying sample add a dot below the ones IF the samples is currently recorded
      int sample = value; //convert to 0-63
      if(getBankMode()){
        sample = (getBank()-1)*16 + sample; //convert to 0-63
      }
      ones = ones | isRAMWritten(sample);
      // if displaying sample add a dot below the tens IF write protect is on
      if(getWriteProtect()){
        //Write Protect is true. Decimal is ON
        tens = tens | 0b10000000;
      }
    }
    sendCommand(3,tens);
    sendCommand(4,ones);
  }
}
void printValue() {
  printActualValue();
}

uint8_t menuChanged(){
  return updateMenu;
}
uint8_t valueChanged(){
  return updateValue;
}

void setMenuChanged(uint8_t v){
  updateMenu = v;
}
void setValueChanged(uint8_t v){
  updateValue=v;
}

void receiveEncoderChange(int encoderStep){
  lastFlashTime=millis();
  //Serial.print("Active Menu: "); Serial.println(activeMenu);
  /*
   * THE ENCODER HAS CHANGED
   */
  switch (activeMenu) {
    case 0: //no active menu, start editing menu
      Serial.println("no active menu, encoder ignored");
      activeMenu = 1;
      break;
    case 2: // editing main VALUE
      menuItems[currentMenuItem].currentSelection = menuItems[currentMenuItem].currentSelection+encoderStep;
      if(menuItems[currentMenuItem].currentSelection >= menuItems[currentMenuItem].menuSize){
        menuItems[currentMenuItem].currentSelection=0;
      }else if(menuItems[currentMenuItem].currentSelection <= 0){
        menuItems[currentMenuItem].currentSelection=menuItems[currentMenuItem].menuSize-1;
      }
      Serial.print("current value: ");
      Serial.println(menuItems[currentMenuItem].currentSelection);
      /*
       * if the value being displayed is the confirmed value, don't flash.
       * if it isn't, then flash
      */
      if(menuItems[currentMenuItem].currentSelection == menuItems[currentMenuItem].confirmedSelection){
        updateValue=DISPLAY_UPDATE;
      }else{
        updateValue=DISPLAY_FLASH;
      }
      break;
    case 1://navigating mainmenu
      //Serial.println("navigating menu");
      currentMenuItem++;
      if(currentMenuItem >= menuMainSize){
        currentMenuItem=0;
      }
      updateMenu=DISPLAY_FLASH;
      updateValue=DISPLAY_UPDATE;
      break;
    case 3://navigating sub menu
      Serial.println("navigating sub menu");
      currentMenuItem++;
      if(currentMenuItem >= menuSize){
        currentMenuItem=menuMainSize; //go back to first sub menu item
      }
      updateMenu=DISPLAY_FLASH;
      updateValue=DISPLAY_UPDATE;
      break;
    case 4: // editing sub value
      menuItems[currentMenuItem].currentSelection = menuItems[currentMenuItem].currentSelection+encoderStep;
      if(menuItems[currentMenuItem].currentSelection >= menuItems[currentMenuItem].menuSize){
        menuItems[currentMenuItem].currentSelection=0; //go back to first sub menu item
      }else if(menuItems[currentMenuItem].currentSelection <= 0){
        menuItems[currentMenuItem].currentSelection=menuItems[currentMenuItem].menuSize-1;
      }
      //Serial.print("current sub value: ");
      //Serial.println(menuItems[currentMenuItem].currentSelection);
      if(menuItems[currentMenuItem].currentSelection == menuItems[currentMenuItem].confirmedSelection){
        updateValue=DISPLAY_UPDATE;
      }else{
        updateValue=DISPLAY_FLASH;
        //change flash time?
      }
      break;
  }
}

void receiveEncoderShortRelease(){
  lastFlashTime=millis();
  switch(activeMenu){
    case 0://no active menu, switch to menu
      activeMenu=1;
      //Serial.println("switch to menu");
      updateMenu=DISPLAY_FLASH;
      updateValue=DISPLAY_UPDATE;
      break;
    case 1://currently in menu, switch to value
      activeMenu=2;
      updateMenu=DISPLAY_UPDATE;
      updateValue=DISPLAY_FLASH;
      //Serial.println("switch to value");
      break;
    case 2://currently editing value, confirm value, allow you to continue editing value
      menuItems[currentMenuItem].confirmedSelection=menuItems[currentMenuItem].currentSelection;
      //Serial.println("confirm value and exit");
      updateValue=DISPLAY_UPDATE;
      updateMenu=DISPLAY_UPDATE;
      confirmValue(currentMenuItem, menuItems[currentMenuItem].confirmedSelection);
      break;
    case 3://currently in sub menu, switch to value
      activeMenu=4;
      //Serial.println("switch to sub value");
      updateMenu=DISPLAY_UPDATE;
      updateValue=DISPLAY_FLASH;
      break;
    case 4://currently editing sub value, confirm value, allow you to continue editing value
      menuItems[currentMenuItem].confirmedSelection=menuItems[currentMenuItem].currentSelection;
      //Serial.println("confirm sub value and exit");
      updateValue=DISPLAY_UPDATE;
      updateMenu=DISPLAY_UPDATE;
      confirmValue(currentMenuItem, menuItems[currentMenuItem].confirmedSelection);
      break;
  }
}
void receiveEncoderLongRelease(){
  //long press switches between main menu and sub menu
  setFlashSpeed(200); //reset flash speed to normal
  //Serial.println("long press - switch between main and sub menu");
  //Serial.print("activeMenu: ");
  //Serial.println(activeMenu);

  if(activeMenu==1 || activeMenu==2){
    activeMenu=3;
    currentMenuItem=menuMainSize; //go to first sub menu item
    Serial.println("long press - switch to sub menu");
  }else if(activeMenu==3 || activeMenu==4){
    activeMenu=1;
    currentMenuItem=0; //go to first main menu item
    Serial.println("long press - switch to main menu");
  }
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
}
void receiveEncoderMediumRelease(){
  Serial.println("m");
  setFlashSpeed(200); //reset flash speed to normal
  //medium press switches between menu and value
  if(activeMenu==1 || activeMenu==3){
    activeMenu++;
    //Serial.println("medium press - switch to value");
  }else if(activeMenu==2 || activeMenu==4){
    activeMenu--;
    //Serial.println("medium press - switch to menu");
  }
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
}

void receiveEncoderHold(){
  Serial.println("hold");
  setFlashSpeed(100); //make it flash faster
  menuFlash=true;
  valueFlash=true;
  updateMenu=DISPLAY_FLASH;
  updateValue=DISPLAY_FLASH;
}

void confirmValue(int m, int v){
  switch(m){
    case 0:
      //Sample/Synth Change
      Serial.print("Set Sample/Synth to ");
      Serial.println(v);
      if(getBankMode()){
        v = (getBank()-1)*16 + v; //convert to 0-63
      }
      setRAMAddress(v);
      writeMIDICC(SAMPLE_CC, v); //send CC 32 to set sample/synth
      break;
    case 1:
      //Envelope
      Serial.print("Set Envelope to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      writeMIDICC(ENVELOPE_CC, v); //send CC 33 to set envelope
      setEnvelope(v);
      break;
    case 2:
      //Octave
      Serial.print("Set Octave to ");
      Serial.println(menuItems[currentMenuItem].confirmedSelection);
      writeMIDICC(OCTAVE_CC, v); //send CC 34 to set octave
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
    case 8:
      // Clock
      setDefaultClock(v);
      break;
  }
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
}

/*
 * The functions below are for setting values via MIDI PC/CC
 * The display should immediately change to Main Menu and the corresponding menu & value
 * Display is set to update the menu and value, but not to flash
 * The menu then updates the value by calling the function
*/
void setSampleDisplay(){
  //CALL this if the sample button is pressed so we can see what sample (bank) is currently selected
  activeMenu=1; //switch to main menu
  currentMenuItem=0; //switch to Sample/Synth menu item
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
}
void setSampleDisplay(int sample, bool fromMIDI){
  /* 
   * only confirm value if it is from MIDI
   * if from the buttons it is already confirmed
   * but clear the RAM address and set the sample to the new value
  */
  menuItems[0].currentSelection=sample;
  menuItems[0].confirmedSelection=sample;
  activeMenu=1; //switch to main menu
  currentMenuItem=0; //switch to Sample/Synth menu item
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
  Serial.print("Set Sample/Synth (from MIDI) to ");
  Serial.println(sample);
  if(getBankMode()){
    int bank = (sample / 16) + 1; //convert to 1-4
    setBank(bank);
    sample = sample % 16; //convert to 0-15
  }
  if(fromMIDI)
    confirmValue(0, sample);
  else
    clearRAM(); //clear the RAM address and set the sample to the new value
}
void setEnvelopeDisplay(int envelope){
  menuItems[1].currentSelection=envelope;
  menuItems[1].confirmedSelection=envelope;
  activeMenu=1; //switch to main menu
  currentMenuItem=1; //switch to Envelope menu item
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
  confirmValue(1, envelope);
}
void setOctaveDisplay(int octave){
  //OCTAVE is a special case because the display shows -2 to 2, but the actual value is 0-4
  menuItems[2].currentSelection=octave;
  menuItems[2].confirmedSelection=octave;
  activeMenu=1; //switch to main menu
  currentMenuItem=2; //switch to Octave menu item
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
  confirmValue(2, octave);
}