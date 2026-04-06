#include <iostream>
#include <cassert>
#include <cmath>
#include "MIDI.h"

int mockAnalogValues[2] = {0, 0};

// Include the .ino file but replace #include <MIDI.h> and #include <math.h> since we already have them or mock them
// Actually, it's easier to just copy the logic or include it carefully.
// Let's use a trick to include the .ino file's functions.

#define setup arduino_setup
#define loop arduino_loop
#include "midi_transposer.ino"
#undef setup
#undef loop

void test_transposition() {
    std::cout << "Testing transposition..." << std::endl;

    // Case 1: No transposition (rawTranspose = 511-ish)
    // map(511, 0, 1023, -12, 12) = (511 * 24 / 1023) - 12 = 11.98 - 12 = -0.02 -> 0
    mockAnalogValues[A0] = 512;
    mockAnalogValues[A1] = 0; // No quantization

    MIDI.inputQueue.push_back({midi::NoteOn, 60, 100, 1});
    arduino_loop();

    assert(!MIDI.outputQueue.empty());
    assert(MIDI.outputQueue.back().data1 == 60);
    MIDI.outputQueue.clear();

    // Case 2: +12 semitones (rawTranspose = 1023)
    mockAnalogValues[A0] = 1023;
    MIDI.inputQueue.push_back({midi::NoteOn, 60, 100, 1});
    arduino_loop();
    assert(MIDI.outputQueue.back().data1 == 72);
    MIDI.outputQueue.clear();

    // Case 3: -12 semitones (rawTranspose = 0)
    mockAnalogValues[A0] = 0;
    MIDI.inputQueue.push_back({midi::NoteOn, 60, 100, 1});
    arduino_loop();
    assert(MIDI.outputQueue.back().data1 == 48);
    MIDI.outputQueue.clear();

    std::cout << "Transposition tests passed!" << std::endl;
}

void test_quantization() {
    std::cout << "Testing quantization..." << std::endl;

    mockAnalogValues[A0] = 512; // 0 transposition
    mockAnalogValues[A1] = 1023; // Max quantization (12 semitones)

    // Note 64 should snap to 60 (nearest multiple of 12)
    MIDI.inputQueue.push_back({midi::NoteOn, 64, 100, 1});
    arduino_loop();
    assert(MIDI.outputQueue.back().data1 == 60);
    MIDI.outputQueue.clear();

    // Note 67 should snap to 72
    MIDI.inputQueue.push_back({midi::NoteOn, 67, 100, 1});
    arduino_loop();
    assert(MIDI.outputQueue.back().data1 == 72);
    MIDI.outputQueue.clear();

    // Note 66 should snap to 72
    MIDI.inputQueue.push_back({midi::NoteOn, 66, 100, 1});
    arduino_loop();
    assert(MIDI.outputQueue.back().data1 == 72);
    MIDI.outputQueue.clear();

    std::cout << "Quantization tests passed!" << std::endl;
}

void test_combined() {
    std::cout << "Testing combined transposition and quantization..." << std::endl;

    // Transpose +7 (linear mapping: raw = (7+12)/24 * 1023 = 19/24 * 1023 = 809.875)
    mockAnalogValues[A0] = (int)(19.0 / 24.0 * 1023.0 + 0.5);
    // Quantize to 5 (raw = 5/12 * 1023 = 426.25).
    // Actually map(426, 0, 1023, 0, 12) = 426 * 12 / 1023 = 4.997 -> 4
    // We need 427: 427 * 12 / 1023 = 5.008 -> 5
    mockAnalogValues[A1] = 427;

    // Input 60 -> Transpose 7 to 67 -> Quantize 67 to nearest 5 is 65
    MIDI.inputQueue.push_back({midi::NoteOn, 60, 100, 1});
    arduino_loop();
    assert(MIDI.outputQueue.back().data1 == 65);
    MIDI.outputQueue.clear();

    std::cout << "Combined tests passed!" << std::endl;
}

void test_stuck_notes() {
    std::cout << "Testing stuck note protection..." << std::endl;

    // 1. Send NoteOn with +7 transposition
    mockAnalogValues[A0] = (int)(19.0 / 24.0 * 1023.0 + 0.5); // +7
    mockAnalogValues[A1] = 0; // No quantize
    MIDI.inputQueue.push_back({midi::NoteOn, 60, 100, 1});
    arduino_loop();
    assert(MIDI.outputQueue.back().data1 == 67);
    MIDI.outputQueue.clear();

    // 2. Move knob to +12 transposition while note is held
    mockAnalogValues[A0] = 1023; // +12

    // 3. Send NoteOff for the original note (60)
    MIDI.inputQueue.push_back({midi::NoteOff, 60, 0, 1});
    arduino_loop();

    // 4. Verify that the NoteOff is sent for the original transposed note (67), NOT the new transposition (72)
    assert(MIDI.outputQueue.back().type == midi::NoteOff);
    assert(MIDI.outputQueue.back().data1 == 67);
    MIDI.outputQueue.clear();

    std::cout << "Stuck note protection tests passed!" << std::endl;
}

void test_other_messages() {
    std::cout << "Testing other MIDI messages..." << std::endl;

    // Control Change should pass through unmodified
    MIDI.inputQueue.push_back({midi::ControlChange, 7, 127, 1});
    arduino_loop();
    assert(MIDI.outputQueue.back().type == midi::ControlChange);
    assert(MIDI.outputQueue.back().data1 == 7);
    assert(MIDI.outputQueue.back().data2 == 127);
    MIDI.outputQueue.clear();

    std::cout << "Other MIDI messages tests passed!" << std::endl;
}

int main() {
    arduino_setup();
    test_transposition();
    test_quantization();
    test_combined();
    test_stuck_notes();
    test_other_messages();
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
