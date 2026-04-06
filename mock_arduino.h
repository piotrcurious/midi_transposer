#ifndef MOCK_ARDUINO_H
#define MOCK_ARDUINO_H

#include <cmath>
#include <algorithm>
#include <cstdint>

typedef uint8_t byte;

#define A0 0
#define A1 1
#define INPUT 0
#define MIDI_CHANNEL_OMNI 0

extern int mockAnalogValues[2];

inline int analogRead(int pin) {
    return mockAnalogValues[pin];
}

inline void pinMode(int pin, int mode) {}

inline int map(int x, int in_min, int in_max, int out_min, int out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

template <typename T>
inline T constrain(T x, T a, T b) {
    return std::max(a, std::min(x, b));
}

#endif
