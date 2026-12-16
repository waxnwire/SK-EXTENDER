# SK-EXTENDER
Extender mod for Casio SK keyboards - Adds 64xRAM, MIDI IO, Octave, Vibratro and Envelope mods.

Across 4 PCBs, connected with ribbon cables, this is the the most advanced MOD/Circuit Bend that is out there for the Casio SK1 SK5 SK8 (and probably works with other related Keyboards).

At the moment this is a 100% DIY project, but if there is enough interest I'll make programmed boards available. Creating this has taken a number of years and hours of time. If you appreciate it, buy me a coffee below

[Donate with PayPal](https://www.paypal.com/donate/?business=BCT8AZTJR24HW&no_recurring=1&currency_code=AUD)


## Features

### RAM Expansion + Sample Retention:
64 Samples - an increase from 1 (on the SK1) or 4 (SK5/8) to 64! On the 5 and 8 think of it like 4 banks of 16 samples
Sample Retention (turn off the Casio, remove the batteries/power supply and the samples stay)

### CLOCK Mod:
+/- 1 or 2 octaves from the standard pitch
CV input - add an LFO or Step Sequencer to create musical vibrato, detuning or weirdness
+2 octaves can cause issues as the casios CPU struggles at that speed

### MIDI IOI (in/out/insert):
Full MIDI input and output over the keyboard, mods and program buttons
Ability to simultaneously send and receive MIDI
Ability to **insert** an arpegiator (or whatever) between the keyboard and the sound chip!

### Envelope Mod:
4 levels of envelope stretching - perfect for shaping timbres and creating ambient pads

### Circuit Bending dupont style patch bay:
Access to all the bend points in a simple, compact spot

## DIY SKILL LIST
This is not an entry level DIY project - but it is all inclusive! Some skills you'd need
* SMD soldering
* Through hole soldering
* Desoldering
* Programming ATMega chips
* Drilling/cutting/mounting
* 3D Printing

## Install
### Programming
Programming your Master Board - 

1 --> Burning the Bootload

1. You need 6 of the 8 programming pins to write the bootloader
Arduino Pin D13 -> Casio SK  Mega Mod SCK
Arduino Pin D12 -> Casio SK  Mega Mod MISO
Arduino Pin D11 -> Casio SK  Mega Mod MOSI
Arduino Pin D10 -> Casio SK  Mega Mod RST

5V and GND too of course.

Turn your Arduino into an ISP programmer
2. Open Arduino IDE
3. Open the Example: Arduino as ISP
4. Upload the Arduino as ISP script to your Arduino

Burn the Bootloader
5. Set the Board to "ATMega128" (you need to install the MegaCore extension
6. Set the Programmer to "Arduino as ISP"
7. Look for "Done burning Bootloader"

Troubleshooting: If you get the error: ATmega128 is 1E 97 02 it means you have the pins incorrect. Double check your wiring
