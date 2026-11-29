# PS/2 mouse to Amiga CD32

four levels of mouse speed:

* Speed stored in EEPROM memory.
* Speed change: hold down the middle mouse button for at least 1 seconds

Tested on PS/2 mouses:

* Perixx PERIMICE-201 - set resolution 0
* NEW3P - set resolution 0
* Genius DX-110 - set resolution 0, uncomment GENIUS
* Logitech M-SBF96 - set resolution 3

DFRobot Beetle Board <-> Amiga DB9

* '+' <- pin 7 \& pin 4 (Mouse mini DIN plug)
* '-' <-> pin 8 \& pin 3 (Mouse mini DIN plug)
* D11 -> pin 1 (Mouse mini DIN plug)
* SCL -> pin 5 (Mouse mini DIN plug)

* A0 -> pin 1
* A1 -> pin 3
* D9 -> pin 2
* D10 -> pin 4
* A2 -> pin 6
* SDA -> pin 9
* RX -> pin 5

* Arduino Nano V3.0, china clone https://pl.aliexpress.com/item/1005007492500542.html
In the Arduino IDE, please select: Arduino Nano (old boot-loader, unless you update)
To avoid watchdog issues, you need to flash a new bootloader!

* 5V <-  pin 7 \& pin 4 (Mouse mini DIN plug)
* gnd <-> pin 8 \& pin 3 (Mouse mini DIN plug)
* D12 -> pin 1 (Mouse mini DIN plug)
* D11 -> pin 5 (Mouse mini DIN plug)

* D3  -> pin 6
* D4  -> pin 1
* D5  -> pin 2 
* D6  -> pin 3
* D7  -> pin 4
* D8  -> pin 5
* D9  -> pin 9
