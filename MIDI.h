#ifndef MIDI_H
#define MIDI_H

#include "mock_arduino.h"
#include <vector>

namespace midi {
    enum MidiType {
        InvalidType = 0,
        NoteOn = 0x90,
        NoteOff = 0x80,
        ControlChange = 0xB0,
        // Add more as needed
    };
}

struct MidiMessage {
    midi::MidiType type;
    byte data1;
    byte data2;
    byte channel;
};

class MockMIDI {
public:
    std::vector<MidiMessage> inputQueue;
    std::vector<MidiMessage> outputQueue;
    MidiMessage currentMessage;

    void begin(int channel) {}

    bool read() {
        if (inputQueue.empty()) return false;
        currentMessage = inputQueue.front();
        inputQueue.erase(inputQueue.begin());
        return true;
    }

    byte getType() { return (byte)currentMessage.type; }
    byte getChannel() { return currentMessage.channel; }
    byte getData1() { return currentMessage.data1; }
    byte getData2() { return currentMessage.data2; }

    void send(byte type, byte data1, byte data2, byte channel) {
        outputQueue.push_back({(midi::MidiType)type, data1, data2, channel});
    }
};

extern MockMIDI MIDI;

#define MIDI_CREATE_DEFAULT_INSTANCE() MockMIDI MIDI

#endif
