#pragma once
// MG-521 live MIDI 1.0 short messages (Qt-free, OS-free). Decodes and packs the 32-bit form used by native MIDI
// interfaces: status in the lowest byte, then data 1 and data 2 (S601, S603). Only channel voice messages
// (0x80..0xEF) are represented; system messages (0xF0..0xFF: system exclusive, clock, active sensing) are dropped,
// as is anything with a malformed data byte. A note on with velocity 0 is a note off (S151 practice).
#include <cstdint>
#include <optional>
#include <string>

namespace mg::midi::live {

enum class MessageKind : std::uint8_t { NoteOff, NoteOn, PolyPressure, ControlChange, ProgramChange, ChannelPressure, PitchBend };

struct ShortMessage {
    MessageKind kind = MessageKind::NoteOff;
    int channel = 0;          // 0..15
    int data1 = 0;            // 0..127: pitch, controller, program; pitch bend LSB
    int data2 = 0;            // 0..127: velocity, value; pitch bend MSB; 0 for program change / channel pressure
    std::int64_t timeMs = 0;  // driver timestamp, ms since the device started
    bool operator==(const ShortMessage&) const = default;
};

// nullopt for system messages, a missing status byte or a data byte >= 0x80.
std::optional<ShortMessage> decodeShort(std::uint32_t packed, std::int64_t timeMs);
// status | data1 << 8 | data2 << 16 (each masked to its byte).
std::uint32_t packShort(int status, int data1, int data2);
// Packs a message; NoteOff packs as 0x8n.
std::uint32_t pack(const ShortMessage& m);
// Pitch bend as -8192..8191 (centre 0).
int pitchBendValue(const ShortMessage& m);
// "C4 (60)", "F#3 (54)", "C-1 (0)".
std::string noteName(int pitch);
// Human description, e.g. "Note on C4 (60) velocity 100, channel 4".
std::string describe(const ShortMessage& m);
// Number of data bytes of a channel voice status (1 for program change and channel pressure, else 2).
int dataBytes(int status);

}  // namespace mg::midi::live
