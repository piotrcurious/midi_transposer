#include "MIDI.h"
#include <cmath>

MIDI_CREATE_DEFAULT_INSTANCE();

const int transposePin = A0;
const int quantizePin = A1;
const int minNote = 0;
const int maxNote = 127;

// Array to store the mapping of input note to output note to prevent stuck notes
byte noteMap[128];

void setup() {
  MIDI.begin(MIDI_CHANNEL_OMNI);
  pinMode(transposePin, INPUT);
  pinMode(quantizePin, INPUT);
  // Initialize noteMap with 255 to indicate no mapping exists
  for (int i = 0; i < 128; i++) {
    noteMap[i] = 255;
  }
}

void loop() {
  int rawTranspose = analogRead(transposePin);
  int rawQuantize = analogRead(quantizePin);

  // Map transposition value to semitones range (-12 to +12) linearly
  int transposeValue = map(rawTranspose, 0, 1023, -12, 12);

  // Map quantization strength (grid size) to 0-12 semitones
  int quantizeValue = map(rawQuantize, 0, 1023, 0, 12);

  if (MIDI.read()) {
    byte type = MIDI.getType();
    byte channel = MIDI.getChannel();
    byte data1 = MIDI.getData1();
    byte data2 = MIDI.getData2();

    if (type == midi::NoteOn && data2 > 0) {
      int note = data1 + transposeValue;

      if (quantizeValue > 1) {
        // Snap to nearest multiple of quantizeValue
        note = (int)round((float)note / quantizeValue) * quantizeValue;
      }

      note = constrain(note, minNote, maxNote);
      noteMap[data1] = (byte)note;
      MIDI.send(type, (byte)note, data2, channel);
    }
    else if (type == midi::NoteOff || (type == midi::NoteOn && data2 == 0)) {
      if (noteMap[data1] != 255) {
        MIDI.send(midi::NoteOff, noteMap[data1], data2, channel);
        noteMap[data1] = 255;
      }
    }
    else {
      MIDI.send(type, data1, data2, channel);
    }
  }
}
