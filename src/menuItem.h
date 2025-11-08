#ifndef MENUITEM_H
#define MENUITEM_H

struct MenuItem {
  int id;
  byte menuChar;
  bool countFromZero;
  int menuSize;
  int currentSelection;
  int confirmedSelection;
  bool isCurrentConfirmed;
  bool isWriteProtected; //only for Samples and Synth
};

#endif