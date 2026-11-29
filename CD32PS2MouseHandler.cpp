#include <Arduino.h>
#include "CD32PS2MouseHandler.h"

CD32PS2MouseHandler::CD32PS2MouseHandler(int clock_pin, int data_pin, bool stream_mode) {
  _stream_mode = stream_mode;
  _mouse_timeout = false;
  _clock_pin = clock_pin;
  _data_pin = data_pin;
  _device_id = 0x0;
  _x_movement = 0;
  _y_movement = 0;
  _z_movement = 0;
  _status = 0;
}

bool CD32PS2MouseHandler::mouse_timeout() {
  return _mouse_timeout;
}

int CD32PS2MouseHandler::clock_pin() {
  return _clock_pin;
}

int CD32PS2MouseHandler::data_pin() {
  return _data_pin;
}

int CD32PS2MouseHandler::status() {
  return _status;
}

int CD32PS2MouseHandler::x_movement() {
  return _x_movement;
}

int CD32PS2MouseHandler::y_movement() {
  return _y_movement;
}

int CD32PS2MouseHandler::z_movement() {
  return _z_movement;
}

bool CD32PS2MouseHandler::button(int button_num) {
  return (bool)(_status & get_button_mask(button_num));
}

uint8_t CD32PS2MouseHandler::get_button_mask(int button) {
  uint8_t mask = 0;
  switch (button) {
    case 0: // left
      mask = 0x01;
      break;
    case 1: // middle
      mask = 0x04;
      break;
    case 2: // right
      mask = 0x02;
      break;
    default:
      mask = 0;
      break;
  }
  return mask;
}

int CD32PS2MouseHandler::try_initialise(uint8_t resolution) {
  uint8_t dummy;

  pull_high(_clock_pin);
  pull_high(_data_pin);

  delay(600);
  while (read_byte(dummy, 5000)) {
    //1. Clear any welcome bytes sent by the mouse upon power-up
  }

  // 2. Send a full reset (0xFF) - the mouse responds with: 0xFA (ACK), then after ~300ms with 0xAA (BAT), followed by 0x00 (ID)
  if (reset_mode()               != _ACK_) return _NOACK_;
  // Wait up to 600 ms for the BAT (0xAA) self-test to complete
  if (!read_byte(dummy, 600000) || dummy != _BAT_) return _NOACK_;

  // We receive the ID byte after a reset (usually 0x00)
  if (!read_byte(dummy, 50000)) return _NOACK_;

  // 3. Scroll wheel unlock sequence (IntelliMouse)
  if (set_sample_rate(200)       != _ACK_) return _NOACK_;
  if (set_sample_rate(100)       != _ACK_) return _NOACK_;
  if (set_sample_rate(80)        != _ACK_) return _NOACK_;
  _device_id = get_device_id();

  if (resolution > 3) resolution = 3;
  if (set_resolution(resolution) != _ACK_) return _NOACK_;
  if (set_scaling_1_1()          != _ACK_) return _NOACK_;
  if (set_sample_rate(200)       != _ACK_) return _NOACK_;
  
  if(_stream_mode) {
    if (set_stream_mode()        != _ACK_) return _NOACK_;
    if (enable_data_reporting()  != _ACK_) return _NOACK_;
  }
  else
    if (set_remote_mode()        != _ACK_) return _NOACK_;

  return _ACK_;
}

uint8_t CD32PS2MouseHandler::reset_mode() {
  write(0xff);
  if (read_byte(ack))
    return ack;
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::read_data() {
  write(0xeb);
  if (read_byte(ack))
    return ack;
  else
    return _NOACK_;  
}

uint8_t CD32PS2MouseHandler::get_device_id() {
  write(0xf2);
  if (read_byte(ack)) {
    if (read_byte(id))
      return id;
    else
      return _NOACK_;   
  }
  else
    return _NOACK_; 
}

uint8_t CD32PS2MouseHandler::set_remote_mode() {
  write(0xf0);
  if (read_byte(ack))
    return ack;
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::set_stream_mode() {
  write(0xea);
  if (read_byte(ack))
    return ack;
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::set_sample_rate(uint8_t rate) {
  if (rate != 10 & rate != 20 & rate != 40 & rate != 60 & rate != 80 & rate != 100 & rate != 200) rate = 200;
  write(0xf3);
  if (read_byte(ack)) {
    write(rate);
    if (read_byte(ack))
      return ack;
    else
      return _NOACK_;
  }
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::set_scaling_2_1() {
  write(0xe7);
  if (read_byte(ack))
    return ack;
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::set_scaling_1_1() {
  write(0xe6);
  if (read_byte(ack))
    return ack;
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::enable_data_reporting() {
  write(0xf4);
  if (read_byte(ack))
    return ack;
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::disable_data_reporting() {
  write(0xf5);
  if (read_byte(ack))
    return ack;
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::set_resolution(uint8_t resolution) {
  if (resolution > 3) resolution = 3;
  write(0xe8);
  if (read_byte(ack)) {
    write(resolution);
    if (read_byte(ack))
      return ack;
    else
      return _NOACK_;
  }
  else
    return _NOACK_;
}

void CD32PS2MouseHandler::hold_incoming_data() {
  pull_low(_clock_pin);
}

void CD32PS2MouseHandler::release_incoming_data() {
  pull_high(_clock_pin);
}

uint8_t CD32PS2MouseHandler::get_status() {
  write(0xe9);
  if (read_byte(ack)) {
    read_byte(_statusRequested);
    read_byte(_resolutionRequested);
    read_byte(_rateRequested);
    return _statusRequested;
  }
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::get_resolution() {
  write(0xe9);
  if (read_byte(ack)) {
    read_byte(_statusRequested);
    read_byte(_resolutionRequested);
    read_byte(_rateRequested);
    return _resolutionRequested;
  }
  else
    return _NOACK_;
}

uint8_t CD32PS2MouseHandler::get_rate() {
  write(0xe9);
  if (read_byte(ack)) {
    read_byte(_statusRequested);
    read_byte(_resolutionRequested);
    read_byte(_rateRequested);
    return _rateRequested;
  }
  else
    return _NOACK_;
}

void CD32PS2MouseHandler::get_data() {

  if(_stream_mode) {
    enable_data_reporting();
  }
  else {
    // We send 0xEB (Read Data) and wait for 0xFA (ACK)
    if (read_data() != _ACK_) {
      _x_movement = 0;
      _y_movement = 0;
      _z_movement = 0;
      return;
    }
  }

  uint8_t new_status;
  if (!read_byte(new_status)) {
    _x_movement = 0;
    _y_movement = 0;
    _z_movement = 0;
    return;
  }

  _status = new_status;
  _x_movement = read_movement_xy(bitRead(_status, 4));
  _y_movement = read_movement_xy(bitRead(_status, 5));

  if (_device_id > 0) {
    _z_movement = read_movement_z();
  }
  else {
    _z_movement = 0;
  }
}

int16_t CD32PS2MouseHandler::read_movement_xy(bool sign_bit) {
  int16_t value16;
  uint8_t value;
  read_byte(value);

  value16 = value;
  if (sign_bit) {
    value16 |= 0xFF00;
  }

  return value16;
}

int8_t CD32PS2MouseHandler::read_movement_z() {
  uint8_t value;
  read_byte(value);

  if (bitRead(value, 3)) {
    value |= 0xF0;
  }
  else {
    value &= 0x0F;
  }

  return value;
}

void CD32PS2MouseHandler::write(int data) {
  char i;
  char parity = 1;
  _mouse_timeout = false;
  
  pull_high(_data_pin);
  pull_high(_clock_pin);
  delayMicroseconds(50);
  pull_low(_clock_pin);
  delayMicroseconds(150);
  pull_low(_data_pin);
  delayMicroseconds(20);
  pull_high(_clock_pin);

  unsigned long start_time = millis();

  while (digitalRead(_clock_pin)) {  //DOWN
    if (millis() - start_time > 100) {
      pull_high(_data_pin);
      _mouse_timeout = true;
      return;
    }
    delayMicroseconds(2);
  }

//write data & calculate parity--------------------------------------
  for (i = 0; i < 8; i++) {
    if (data & 0x01) {
      pull_high(_data_pin);
    }
    else {
      pull_low(_data_pin);
    }

    while (!digitalRead(_clock_pin)) { delayMicroseconds(2); } //UP
    //mouse reads the data
    while (digitalRead(_clock_pin))  { delayMicroseconds(2); } //DOWN
    //we can change the data
    parity = parity ^ (data & 0x01);
    data = data >> 1;
  }
//end write data & calculate parity-----------------------------------

//write parity--------------------------------------------------------
  if (parity) {
    pull_high(_data_pin);
  }
  else {
    pull_low(_data_pin);
  }
  while (!digitalRead(_clock_pin)) { delayMicroseconds(2); } //UP
  //mouse reads the data
  while (digitalRead(_clock_pin))  { delayMicroseconds(2); } //DOWN
  //we can change the data
//end write parity-----------------------------------------------------

//stop bit-------------------------------------------------------------
  pull_high(_data_pin);
  delayMicroseconds(2);
  while (digitalRead(_data_pin))   { delayMicroseconds(2); } //DOWN (MOUSE ACK)
//end stop bit---------------------------------------------------------

  while ((!digitalRead(_clock_pin)) || (!digitalRead(_data_pin))) { delayMicroseconds(2); } // CLOCK UP & DATA UP - END OF TRANSMISSION

  _mouse_timeout = false;
}

bool CD32PS2MouseHandler::waitClock(int state, unsigned long timeout_us) {
  unsigned long start = micros();

  while (digitalRead(_clock_pin) != state) {
    if (micros() - start > timeout_us) {
      return false;
    }
    delayMicroseconds(2);
  }
  return true;
}

bool CD32PS2MouseHandler::read_byte(uint8_t &data, unsigned long timeout_us) {
  pull_high(_clock_pin);
  pull_high(_data_pin);
  delayMicroseconds(20);

  uint8_t temp_data = 0;
  uint8_t parityCheck = 0;

  // We wait for the first start bit for a specified timeout_us (10 ms in the loop, 600 ms after a reset)
  if (!waitClock(LOW, timeout_us)) {
    return false;
  }
  
  if (digitalRead(_data_pin) != LOW) {
    _mouse_timeout = true;
    return false;
  }
  if (!waitClock(HIGH)) { _mouse_timeout = true; return false; }

  for (int i = 0; i < 8; i++) {
    if (!waitClock(LOW)) { _mouse_timeout = true; return false; }
    
    if (digitalRead(_data_pin) == HIGH) {
      temp_data |= (1 << i);
      parityCheck++;
    }
    
    if (!waitClock(HIGH)) { _mouse_timeout = true; return false; }
  }

  if (!waitClock(LOW)) { _mouse_timeout = true; return false; }
  int parityBit = digitalRead(_data_pin);
  if (((parityCheck + parityBit) % 2) == 0) {
    _mouse_timeout = true;
    return false;
  }
  if (!waitClock(HIGH)) { _mouse_timeout = true; return false; }

  if (!waitClock(LOW)) { _mouse_timeout = true; return false; }
  if (digitalRead(_data_pin) != HIGH) {
    _mouse_timeout = true;
    return false;
  }
  if (!waitClock(HIGH)) { _mouse_timeout = true; return false; }

  data = temp_data;
  _mouse_timeout = false;
  return true;
}


void CD32PS2MouseHandler::pull_low(int pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
}

void CD32PS2MouseHandler::pull_high(int pin) {
  pinMode(pin, INPUT_PULLUP);
  digitalWrite(pin, HIGH);
}
