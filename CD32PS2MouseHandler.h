#ifndef CD32PS2MouseHandler_h
#define CD32PS2MouseHandler_h

#include <Arduino.h>

#define _ACK_   0xFA
#define _NOACK_ 0xFC
#define _BAT_   0xAA

class CD32PS2MouseHandler
{
  private:
    uint8_t id;
    uint8_t ack;
    uint8_t _statusRequested;
    uint8_t _resolutionRequested;
    uint8_t _rateRequested;
    bool _mouse_timeout;
    bool _stream_mode;
    int _clock_pin;
    int _data_pin;
    uint8_t _last_status;
    uint8_t _status;
    int16_t _x_movement;
    int16_t _y_movement;
    int8_t _z_movement;
    uint8_t _device_id;
    uint8_t read_data();
    bool read_byte(uint8_t &data, unsigned long timeout_us = 10000);
    bool waitClock(int state, unsigned long timeout_us = 10000);
    int16_t read_movement_xy(bool sign_bit);
    int8_t read_movement_z();
    uint8_t get_button_mask(int button);
    void pull_high(int pin);
    void pull_low(int pin);
    void write(int data);

  public:
    CD32PS2MouseHandler(int clock_pin, int data_pin, bool stream_mode);
    int try_initialise(uint8_t resolution);
    bool mouse_timeout();
    int clock_pin();
    int data_pin();
    uint8_t reset_mode();
    uint8_t get_device_id();
    uint8_t get_status();
    uint8_t get_resolution();
    uint8_t get_rate();
    int status();
    int x_movement();
    int y_movement();
    int z_movement();
    bool button(int button_num);
    void get_data();
    uint8_t enable_data_reporting();
    uint8_t disable_data_reporting();
    void hold_incoming_data();
    void release_incoming_data();
    uint8_t set_remote_mode();
    uint8_t set_stream_mode();
    uint8_t set_resolution(uint8_t resolution);
    uint8_t set_scaling_2_1();
    uint8_t set_scaling_1_1();
    uint8_t set_sample_rate(uint8_t rate);
};

#endif
