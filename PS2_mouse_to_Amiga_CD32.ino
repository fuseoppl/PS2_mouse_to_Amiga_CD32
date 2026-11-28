//PS/2 to Amiga CD32 mouse translator v6.3
#include <avr/wdt.h>
#include <EEPROM.h>
#include "CD32PS2MouseHandler.h"

/*--------------------------------*/
//#define MOUSEDEBUGGER
//#define MOUSESCROLLWHELL
/*--------------------------------*/

#define xyDividerMax    4
#define xyDividerMin    1
#define mMax           20
#define scrollingPulsesMultiplier 8

#if defined(__AVR_ATmega32U4__)
  #define ATMEGA32
#endif

#if defined(ATMEGA32)
  #define Vpin         A0
  #define VQpin        A1
  #define Hpin          9
  #define HQpin        10
  #define ButtonL       2
  #define ButtonR      A2
  #define ButtonM       0
  #define MOUSE_DATA   11
  #define MOUSE_CLOCK   3
  #define LED          13
#else
  #define ButtonL       3
  #define Vpin          4
  #define Hpin          5
  #define VQpin         6
  #define HQpin         7
  #define ButtonM       8
  #define ButtonR       9
  #define MOUSE_CLOCK  11
  #define MOUSE_DATA   12
  #define LED          13
#endif

const char* firmwareRevision    = "6.3";
int _mouse_Init                 = 0;
volatile uint16_t pinStateDelay = 3;
volatile int16_t  m_max         = mMax;
bool speedState                 = false;
byte xyDivider                  = xyDividerMax;
volatile int16_t x_m            = 0;
volatile int16_t y_m            = 0;
volatile int16_t z_m            = 0;
int16_t x_acc                   = 0;
int16_t y_acc                   = 0;
uint8_t ledBlinksRemaining      = 0;
unsigned long ledBlinkTimer     = 0;
unsigned long _millis           = 0;

CD32PS2MouseHandler mouse(MOUSE_CLOCK, MOUSE_DATA);

void setup() {
  wdt_disable();

  pinMode(Vpin,    OUTPUT);
  pinMode(VQpin,   OUTPUT);
  pinMode(Hpin,    OUTPUT);
  pinMode(HQpin,   OUTPUT);
  pinMode(ButtonL, OUTPUT);
  pinMode(ButtonR, OUTPUT);
  pinMode(ButtonM, OUTPUT);
  pinMode(LED,     OUTPUT);
  digitalWrite(ButtonL, HIGH);
  digitalWrite(ButtonR, HIGH);
  digitalWrite(ButtonM, HIGH);
  digitalWrite(LED,     HIGH);

  #if defined(MOUSEDEBUGGER)
    Serial.begin(115200);
    unsigned long serialStart = millis();
    while (!Serial && (millis() - serialStart < 2000));
  #endif

  xyDivider = EEPROM.read(1);
  if (xyDivider > xyDividerMax || xyDivider < xyDividerMin) {
    xyDivider = xyDividerMax;
    EEPROM.write(1, xyDivider);
  }

  while (_mouse_Init != 0xFA) {
    _mouse_Init = mouse.try_initialise(0); //resolution from 0 (modern mouse) to 3 (old mouse)
    
    #if defined(MOUSEDEBUGGER)
      Serial.print("MOUSE_INIT:");
      Serial.print(_mouse_Init, HEX);
      Serial.print(";");
      Serial.println(mouse.mouse_timeout());
      Serial.flush();
    #endif
  }

  #if defined(MOUSEDEBUGGER)
    Serial.print("FIRMWARE:");
    Serial.println(firmwareRevision);
    Serial.print("TYPE:");
    Serial.println(mouse.get_device_id());
    Serial.print("STATUS:");
    Serial.println(mouse.get_status());
    Serial.print("RATE:");
    Serial.println(mouse.get_rate());
    Serial.print("RESOLUTION:");
    Serial.println(mouse.get_resolution());
    Serial.print("XY_DIVIDER:");
    Serial.println(xyDivider);
    Serial.flush();
  #endif

  digitalWrite(LED, LOW);
}

void loop() {
  if (mouse.mouse_timeout()) {
    wdt_enable(WDTO_15MS);
    while (1) { delayMicroseconds(2); }
  }

  mouse.get_data();

  digitalWrite(ButtonL, !mouse.button(0));
  digitalWrite(ButtonM, !mouse.button(1));
  digitalWrite(ButtonR, !mouse.button(2));

  // Changing DPI via the middle button (hold for > 800 ms)
  if (!mouse.button(1)) {
    _millis = millis();
    speedState = false;
  }

  if (mouse.button(1) && !speedState && ((millis() - _millis) > 800)) {
    speedState = true;
    if (xyDivider > xyDividerMin) {
      xyDivider -= 1;
    }
    else {
      xyDivider = xyDividerMax;
    }

    // Reset sub-pixel accumulators when changing gear
    x_acc = 0;
    y_acc = 0;

    // Trigger LED flashes (1 = fastest speed, 4 = slowest)
    digitalWrite(LED, LOW);
    ledBlinksRemaining = xyDivider * 2;
    ledBlinkTimer = millis();

    mouse.hold_incoming_data();
    EEPROM.write(1, xyDivider);
    mouse.release_incoming_data();

    #if defined(MOUSEDEBUGGER)
      Serial.print("RATE:");
      Serial.println(mouse.get_rate());
      Serial.print("RESOLUTION:");
      Serial.println(mouse.get_resolution());
      Serial.print("XY_DIVIDER:");
      Serial.println(xyDivider);
      Serial.flush();
    #endif
  }

  // Non-blocking LED blinking to indicate the current DPI setting
  if (ledBlinksRemaining > 0 && (millis() - ledBlinkTimer >= 120)) {
    ledBlinkTimer = millis();
    digitalWrite(LED, !digitalRead(LED));
    ledBlinksRemaining--;
  }

  int16_t raw_x = mouse.x_movement();
  int16_t raw_y = mouse.y_movement();

  // Reset the old remainder in the accumulator when the direction of motion changes
  if ((raw_x > 0 && x_acc < 0) || (raw_x < 0 && x_acc > 0)) x_acc = 0;
  if ((raw_y > 0 && y_acc < 0) || (raw_y < 0 && y_acc > 0)) y_acc = 0;

  // Sub-pixel accumulator: we accumulate movement and perform division without losing the remainder
  x_acc += raw_x;
  y_acc += raw_y;

  x_m = x_acc / xyDivider;
  y_m = y_acc / xyDivider;

  x_acc %= xyDivider;
  y_acc %= xyDivider;

  z_m = mouse.z_movement();

  #if defined(MOUSEDEBUGGER)
    if (x_m != 0 || y_m != 0 || z_m != 0) {
      Serial.print(x_m);
      Serial.print("*");
      Serial.print(y_m);
      Serial.print("*");
      Serial.print(z_m);
      Serial.print("*");
      Serial.print(mouse.button(0));
      Serial.print(mouse.button(1));
      Serial.println(mouse.button(2));
      Serial.flush();
    }
  #endif

  #if defined(MOUSESCROLLWHELL)
  if (z_m != 0) {
    // We calculate the number of scrolling pulses
    uint8_t scrollPulses = constrain(abs(z_m) * scrollingPulsesMultiplier, 1, m_max);
    bool scrollDown = (z_m < 0); // In PS/2, roll down is usually negative (check the opposite if necessary)

    // 1. Press the left button and wait 1 PAL frame (22 ms) until the Amiga catches the slider
    digitalWrite(ButtonL, LOW);
    delay(22);

    // 2. We move the slider vertically
    pulseGenerator(false, scrollDown, pinStateDelay, 0, scrollPulses);
    delay(22);

    // 3. Release the left button and wait 1 PAL frame until the Amiga releases the slider
    digitalWrite(ButtonL, HIGH);
    delay(22);

    // 4. We move the cursor back to the starting position so that it doesn't escape from the scroll bar!
    pulseGenerator(false, !scrollDown, pinStateDelay, 0, scrollPulses);

  }
  else 
  #endif  
  if (x_m != 0 || y_m != 0) {
    bool HcounterIsUp = (x_m >= 0);
    x_m = abs(x_m);
    if (x_m > m_max) x_m = m_max;

    bool VcounterIsUp = (y_m < 0);
    y_m = abs(y_m);
    if (y_m > m_max) y_m = m_max;

    pulseGenerator(HcounterIsUp, VcounterIsUp, pinStateDelay, x_m, y_m);
  }
}

void pulseGenerator(bool HcounterIsUp, bool VcounterIsUp, uint16_t _pinStateDelay, uint8_t HPulsesPerStep, uint8_t VPulsesPerStep) {

  uint8_t _maxPulsesPerStep = (HPulsesPerStep > VPulsesPerStep) ? HPulsesPerStep : VPulsesPerStep; 

  _pinStateDelay = (_pinStateDelay * mMax) / _maxPulsesPerStep;

  for (uint8_t pulses = 0; _maxPulsesPerStep > pulses; pulses++) {    

    delayMicroseconds(_pinStateDelay);

    if (HPulsesPerStep > pulses) {
      if (HcounterIsUp) digitalWrite(Hpin,  !digitalRead(Hpin));
      else              digitalWrite(HQpin, !digitalRead(HQpin));
    }

    if (VPulsesPerStep > pulses) {
      if (VcounterIsUp) digitalWrite(Vpin,  !digitalRead(Vpin));
      else              digitalWrite(VQpin, !digitalRead(VQpin));
    }

    delayMicroseconds(_pinStateDelay);

    if (HPulsesPerStep > pulses) {
      if (HcounterIsUp) digitalWrite(HQpin, !digitalRead(HQpin));
      else              digitalWrite(Hpin,  !digitalRead(Hpin));
    }

    if (VPulsesPerStep > pulses) {
      if (VcounterIsUp) digitalWrite(VQpin, !digitalRead(VQpin));
      else              digitalWrite(Vpin,  !digitalRead(Vpin));
    }
  }
}
