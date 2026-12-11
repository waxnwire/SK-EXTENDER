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
#include "menuItem.h"
#include "ram.h"
#include "envelope.h"
#include "octave.h"
#include "midiControl.h"
#include "midiDefinitions.h"
#include "config.h"

// The menu items. The numbers match the position in menuItems[].
enum MenuIndex : uint8_t {
  MENU_SAMPLE = 0,
  MENU_ENVELOPE,
  MENU_OCTAVE,
  MENU_WRITE_PROTECT,
  MENU_MIDI_IN,
  MENU_MIDI_OUT,
  MENU_MIDI_THRU,
  MENU_AUTO_POWER_OFF,
  MENU_CLOCK,
  MENU_COUNT
};
// What the encoder is doing right now (activeMenu)
enum ActiveMenu : uint8_t {
  ACTIVE_MAIN_MENU = 1,   // turning the encoder moves between main menu items
  ACTIVE_MAIN_VALUE = 2,  // turning the encoder changes the value of a main menu item
  ACTIVE_SUB_MENU = 3,    // turning the encoder moves between sub menu items
  ACTIVE_SUB_VALUE = 4    // turning the encoder changes the value of a sub menu item
};

// Now create an array of MenuItem structs
MenuItem menuItems[MENU_COUNT];
const int menuSize = MENU_COUNT;
const int menuMainSize = 4; // number of main menu items (the first 4: Sample, Envelope, Octave, Write Protect)
int currentMenuItem = MENU_SAMPLE;

// DISPLAY_NO_UPDATE / DISPLAY_UPDATE / DISPLAY_FLASH / DISPLAY_BLANK / ...WAIT (see segmentDisplay.h)
uint8_t updateMenu = DISPLAY_UPDATE;
uint8_t updateValue = DISPLAY_UPDATE;

uint8_t activeMenu = ACTIVE_MAIN_MENU;
uint16_t flashLength = 200; // milliseconds
unsigned long lastFlashTime = 0;

// 7-segment patterns for the digits 0-9 (kept in flash memory to save RAM)
static const byte digits[10] PROGMEM = {0b01111110, 0b00110000, 0b01101101, 0b01111001, 0b00110011, 0b01011011, 0b01011111, 0b01110000, 0b01111111, 0b01110011};
static byte digitPattern(uint8_t n) {
  return pgm_read_byte(&digits[n]);
}

void setupDisplay();
void setupMenu();
void printDash(); // just the 2nd digit is a dash
void sendCommand(byte reg, byte data);
void sendByte(byte data);
static void applyValue(int menuItem, int value, bool sendCC);

void initDisplay() {
  setupDisplay();
  // MAX7219 setup
  sendCommand(0x09, 0x00); // no decode mode
  sendCommand(0x0A, 0x03); // brightness - 3
  sendCommand(0x0B, 0x03); // scan limit 4 digits
  sendCommand(0x0C, 0x01); // normal operation
  sendCommand(0x0F, 0x00); // no test
  clearDisplay();
  setupMenu();
}
void setupMenu(){
  for(int i=0;i<menuSize; i++){
    menuItems[i].id=i;
    menuItems[i].currentSelection=0;
    menuItems[i].confirmedSelection=0;
    menuItems[i].menuOffset=0;
    menuItems[i].mainMenu=true;
    menuItems[i].wrap=false;
  }
  //Sample/Synth Change (0-63) - id is 0
  menuItems[MENU_SAMPLE].menuChar=0b01011011; // S
  if(getBankMode())
    menuItems[MENU_SAMPLE].menuSize=16; // 4 banks of 16 samples each
  else
    menuItems[MENU_SAMPLE].menuSize=64;
  menuItems[MENU_SAMPLE].menuOffset=1; //start at 1 instead of 0
  menuItems[MENU_SAMPLE].wrap=true; //wrap around at both ends
  //Envelope (0-4)
  menuItems[MENU_ENVELOPE].menuChar=0b01001111; // E
  menuItems[MENU_ENVELOPE].menuSize=5;
  //Octave (-2 -- 2)
  menuItems[MENU_OCTAVE].menuChar=0b01111111; // 8 
  menuItems[MENU_OCTAVE].menuSize=5; // -2 -- 2
  menuItems[MENU_OCTAVE].menuOffset=-2; //start at -2 instead of 0
  menuItems[MENU_OCTAVE].currentSelection=2; // 2 is "0" on the display (main.cpp sets the same value at start up)
  menuItems[MENU_OCTAVE].confirmedSelection=2;
  //Write Protection (0-1)
  menuItems[MENU_WRITE_PROTECT].menuChar=0b01100111; //P
  menuItems[MENU_WRITE_PROTECT].menuSize=2;
  //MIDI IN (0-15)
  menuItems[MENU_MIDI_IN].menuChar=0b00000110; // I
  menuItems[MENU_MIDI_IN].menuSize=16;
  menuItems[MENU_MIDI_IN].mainMenu=false; //sub menu
  menuItems[MENU_MIDI_IN].wrap=true; //wrap around at both ends
  //MIDI OUT (0-15)
  menuItems[MENU_MIDI_OUT].menuChar=0b01111110; // O
  menuItems[MENU_MIDI_OUT].menuSize=16;
  menuItems[MENU_MIDI_OUT].mainMenu=false; //sub menu
  menuItems[MENU_MIDI_OUT].wrap=true; //wrap around at both ends
  //MIDI THRU
  menuItems[MENU_MIDI_THRU].menuChar=0b00001111; // t
  menuItems[MENU_MIDI_THRU].menuSize=2;
  menuItems[MENU_MIDI_THRU].mainMenu=false; //sub menu
  menuItems[MENU_MIDI_THRU].currentSelection=1; //default to enabled
  menuItems[MENU_MIDI_THRU].confirmedSelection=1; //default to enabled
  //Auto Power Off (1 = keep the Casio awake)
  menuItems[MENU_AUTO_POWER_OFF].menuChar=0b01110111; // A
  menuItems[MENU_AUTO_POWER_OFF].menuSize=2;
  menuItems[MENU_AUTO_POWER_OFF].mainMenu=false; //sub menu
  menuItems[MENU_AUTO_POWER_OFF].currentSelection=1; //default to enabled
  menuItems[MENU_AUTO_POWER_OFF].confirmedSelection=1; //default to enabled
  // Clock
  menuItems[MENU_CLOCK].menuChar=0b01001110; // C
  menuItems[MENU_CLOCK].menuSize=2;
  menuItems[MENU_CLOCK].mainMenu=false; // sub menu
  menuItems[MENU_CLOCK].currentSelection=1; //default to internal clock
  menuItems[MENU_CLOCK].confirmedSelection=1; //default to internal clock
  printDash();
}
void setupDisplay() {
  // ---- Configure pins as outputs ----
  DDRE |= (1 << LOAD) | (1 << CLK);  // PE3 (LOAD) and PE2 (CLK) as outputs
  DDRE |= (1 << DIN);                // PE4 (DIN) as output

  // ---- Set default pin states ----
  PORTE |= (1 << LOAD);              // LOAD (CS) idle HIGH
  PORTE &= ~(1 << CLK);              // CLK idle LOW
  PORTE &= ~(1 << DIN);              // DIN idle LOW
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
  unsigned long now = millis(); // (an int would overflow after 32 seconds on this chip)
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
void setFlashSpeed(uint16_t speed){
  /* normal flash speed is 200 ms, holding the button makes it flash faster (100 ms) */
  flashLength = speed;
}
void flashMenu(){
  sendCommand(1,0b00000000); //blank
}
void flashValue(){
  sendCommand(3,0b00000000); //blank
  sendCommand(4,0b00000000); //blank
}
void printValue(){
  /* prints the two digit value
   * for OCTAVE this includes negative numbers
   * for SAMPLES this includes the decimal points
   * one dot shows WRITE PROTECT
   * dot two shows if SAMPLE is already written
   */
  int value = menuItems[currentMenuItem].currentSelection+menuItems[currentMenuItem].menuOffset;

  if(value<0){
    //negative value, display a dash and the positive value
    sendCommand(3,0b00000001); // a dash
    value=abs(value);
    sendCommand(4,digitPattern(value));
  }else{
    int ones = value %10;
    int tens = value/10;
    // convert the numbers to the binary representation for the MAX7219
    ones = digitPattern(ones); 
    tens = digitPattern(tens);
    // If it is SAMPLE/SYNTH change, add a dot below the ones if the sample is already written
    if(menuItems[currentMenuItem].id == MENU_SAMPLE){
      // value is 1-based here (1-64 or 1-16)
      int sample = value;
      if(getBankMode()){
        sample = (getBank()-1)*16 + sample; // add the bank to make 1-64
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

// Add a step to a selection and wrap round at both ends (so a fast spin or a step of more than 1 still works).
static int moveSelection(int selection, int step, int size, bool wrap){
  selection += step;
  if(wrap){
    selection %= size;
    if(selection < 0) selection += size;
  }else{
    if(selection < 0) selection = 0;
    if(selection >= size) selection = size - 1;
  }
  return selection;
}
// If the user was part way through changing a value and leaves without confirming it, put the old value back
// so what is on the display always matches what is really in use.
static void revertUnconfirmed(){
  if(activeMenu == ACTIVE_MAIN_VALUE || activeMenu == ACTIVE_SUB_VALUE){
    menuItems[currentMenuItem].currentSelection = menuItems[currentMenuItem].confirmedSelection;
  }
}

void receiveEncoderChange(int encoderStep){
  lastFlashTime=millis();
  /*
   * THE ENCODER HAS CHANGED
   * encoderStep is positive for clockwise and negative for counter-clockwise
   */
  switch (activeMenu) {
    case ACTIVE_MAIN_VALUE: // editing main VALUE
    case ACTIVE_SUB_VALUE:  // editing sub VALUE
      menuItems[currentMenuItem].currentSelection = moveSelection(menuItems[currentMenuItem].currentSelection, encoderStep, menuItems[currentMenuItem].menuSize, menuItems[currentMenuItem].wrap);
      DBG_PRINT(F("current value: "));
      DBG_PRINTLN(menuItems[currentMenuItem].currentSelection);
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
    case ACTIVE_MAIN_MENU: // navigating main menu (clockwise = next, counter-clockwise = previous)
      currentMenuItem += (encoderStep > 0) ? 1 : -1;
      if(currentMenuItem >= menuMainSize){
        currentMenuItem=0;
      }else if(currentMenuItem < 0){
        currentMenuItem=menuMainSize-1;
      }
      updateMenu=DISPLAY_FLASH;
      updateValue=DISPLAY_UPDATE;
      break;
    case ACTIVE_SUB_MENU: // navigating sub menu
      currentMenuItem += (encoderStep > 0) ? 1 : -1;
      if(currentMenuItem >= menuSize){
        currentMenuItem=menuMainSize; // go back to first sub menu item
      }else if(currentMenuItem < menuMainSize){
        currentMenuItem=menuSize-1;   // go to last sub menu item
      }
      updateMenu=DISPLAY_FLASH;
      updateValue=DISPLAY_UPDATE;
      break;
  }
}

void receiveEncoderShortRelease(){
  lastFlashTime=millis();
  switch(activeMenu){
    case ACTIVE_MAIN_MENU: // currently in menu, switch to value
      activeMenu=ACTIVE_MAIN_VALUE;
      updateMenu=DISPLAY_UPDATE;
      updateValue=DISPLAY_FLASH;
      break;
    case ACTIVE_SUB_MENU: // currently in sub menu, switch to value
      activeMenu=ACTIVE_SUB_VALUE;
      updateMenu=DISPLAY_UPDATE;
      updateValue=DISPLAY_FLASH;
      break;
    case ACTIVE_MAIN_VALUE: // currently editing value, confirm value, allow you to continue editing value
    case ACTIVE_SUB_VALUE:
      menuItems[currentMenuItem].confirmedSelection=menuItems[currentMenuItem].currentSelection;
      updateValue=DISPLAY_UPDATE;
      updateMenu=DISPLAY_UPDATE;
      applyValue(currentMenuItem, menuItems[currentMenuItem].confirmedSelection, true);
      break;
  }
}
void receiveEncoderLongRelease(){
  //long press switches between main menu and sub menu
  setFlashSpeed(200); //reset flash speed to normal
  revertUnconfirmed(); // leaving a value without confirming it? put the old value back
  if(activeMenu==ACTIVE_MAIN_MENU || activeMenu==ACTIVE_MAIN_VALUE){
    activeMenu=ACTIVE_SUB_MENU;
    currentMenuItem=menuMainSize; //go to first sub menu item
  }else if(activeMenu==ACTIVE_SUB_MENU || activeMenu==ACTIVE_SUB_VALUE){
    activeMenu=ACTIVE_MAIN_MENU;
    currentMenuItem=0; //go to first main menu item
  }
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
}
void receiveEncoderMediumRelease(){
  setFlashSpeed(200); //reset flash speed to normal
  //medium press switches between menu and value
  if(activeMenu==ACTIVE_MAIN_MENU || activeMenu==ACTIVE_SUB_MENU){
    activeMenu++;
  }else if(activeMenu==ACTIVE_MAIN_VALUE || activeMenu==ACTIVE_SUB_VALUE){
    revertUnconfirmed(); // leaving the value without confirming it? put the old value back
    activeMenu--;
  }
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
}

void receiveEncoderHold(){
  setFlashSpeed(100); //make it flash faster
  updateMenu=DISPLAY_FLASH;
  updateValue=DISPLAY_FLASH;
}

/*
 * Make a value take effect (set the hardware).
 * sendCC = true  -> also tell the MIDI OUT what changed (used when the value is changed from the menu)
 * sendCC = false -> don't (used when the value CAME from MIDI, otherwise we would echo it straight back)
 */
static void applyValue(int m, int v, bool sendCC){
  switch(m){
    case MENU_SAMPLE:
      //Sample/Synth Change
      DBG_PRINT(F("Set Sample/Synth to "));
      DBG_PRINTLN(v);
      if(getBankMode()){
        v = (getBank()-1)*16 + v; //convert to 0-63
      }
      setRAMAddress(v);
      if(sendCC) writeMIDICC(SAMPLE_CC, v); //send the sample/synth CC
      break;
    case MENU_ENVELOPE:
      //Envelope
      DBG_PRINT(F("Set Envelope to "));
      DBG_PRINTLN(v);
      if(sendCC) writeMIDICC(ENVELOPE_CC, v);
      setEnvelope(v);
      break;
    case MENU_OCTAVE:
      //Octave
      DBG_PRINT(F("Set Octave to "));
      DBG_PRINTLN(v);
      if(sendCC) writeMIDICC(OCTAVE_CC, v);
      setOctave(v);
      break;
    case MENU_WRITE_PROTECT:
      //Write Protection
      DBG_PRINT(F("Set Write Protection to "));
      DBG_PRINTLN(v);
      setWriteProtect(v);
      break;
    case MENU_MIDI_IN:
      //MIDI IN - from now on only messages on this channel are used
      DBG_PRINT(F("Set MIDI IN Channel to "));
      DBG_PRINTLN(v);
      setMIDIInChannel(v);
      break;
    case MENU_MIDI_OUT:
      //MIDI OUT
      DBG_PRINT(F("Set MIDI OUT Channel to "));
      DBG_PRINTLN(v);
      setMIDIOutChannel(v);
      break;
    case MENU_MIDI_THRU:
      //MIDI THRU
      DBG_PRINT(F("Set MIDI THRU to "));
      DBG_PRINTLN(v);
      setKeyboardThroughToCPU(v);
      break;
    case MENU_AUTO_POWER_OFF:
      //Auto Power Off (1 = keep the Casio awake)
      DBG_PRINT(F("Set Auto Power Off to "));
      DBG_PRINTLN(v);
      setAutoPowerOff(v);
      break;
    case MENU_CLOCK:
      // Clock: 1 = internal (octave circuit bypassed), 0 = octave circuit in use
      setOctaveBypass(v);
      break;
  }
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
}

/*
 * The functions below are for setting values via MIDI PC/CC (or the Casio buttons)
 * The display should immediately change to Main Menu and the corresponding menu & value
 * Display is set to update the menu and value, but not to flash
*/
void setSampleDisplay(){
  //CALL this if the sample button is pressed so we can see what sample (bank) is currently selected
  revertUnconfirmed();
  activeMenu=ACTIVE_MAIN_MENU; //switch to main menu
  currentMenuItem=MENU_SAMPLE; //switch to Sample/Synth menu item
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
}
void setSampleDisplay(int sample, bool fromMIDI){
  /* 
   * In bank mode 'sample' is 0-15 inside the current bank (the bank is set separately with setBank()),
   * otherwise it is 0-63.
   * only confirm value if it is from MIDI
   * if from the buttons it is already confirmed
   * but clear the RAM address and set the sample to the new value
  */
  if(sample < 0) sample = 0;
  if(sample >= menuItems[MENU_SAMPLE].menuSize) sample = menuItems[MENU_SAMPLE].menuSize-1;
  revertUnconfirmed();
  menuItems[MENU_SAMPLE].currentSelection=sample;
  menuItems[MENU_SAMPLE].confirmedSelection=sample;
  activeMenu=ACTIVE_MAIN_MENU; //switch to main menu
  currentMenuItem=MENU_SAMPLE; //switch to Sample/Synth menu item
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
  DBG_PRINT(F("Set Sample/Synth (from MIDI) to "));
  DBG_PRINTLN(sample);
  if(fromMIDI)
    applyValue(MENU_SAMPLE, sample, false); // came from MIDI, so don't send it back out
  else
    resetRAMAddress(); //clear the RAM address lines
}
void setEnvelopeDisplay(int envelope, bool sendCC){
  if(envelope < 0) envelope = 0;
  if(envelope >= menuItems[MENU_ENVELOPE].menuSize) envelope = menuItems[MENU_ENVELOPE].menuSize-1;
  revertUnconfirmed();
  menuItems[MENU_ENVELOPE].currentSelection=envelope;
  menuItems[MENU_ENVELOPE].confirmedSelection=envelope;
  activeMenu=ACTIVE_MAIN_MENU; //switch to main menu
  currentMenuItem=MENU_ENVELOPE; //switch to Envelope menu item
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
  applyValue(MENU_ENVELOPE, envelope, sendCC);
}
void setOctaveDisplay(int octave, bool sendCC){
  //OCTAVE is a special case because the display shows -2 to 2, but the actual value is 0-4
  if(octave < 0) octave = 0;
  if(octave >= menuItems[MENU_OCTAVE].menuSize) octave = menuItems[MENU_OCTAVE].menuSize-1;
  revertUnconfirmed();
  menuItems[MENU_OCTAVE].currentSelection=octave;
  menuItems[MENU_OCTAVE].confirmedSelection=octave;
  activeMenu=ACTIVE_MAIN_MENU; //switch to main menu
  currentMenuItem=MENU_OCTAVE; //switch to Octave menu item
  updateMenu=DISPLAY_UPDATE;
  updateValue=DISPLAY_UPDATE;
  applyValue(MENU_OCTAVE, octave, sendCC);
}
