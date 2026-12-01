#include "midigenesis/midi/live.h"

namespace mg::midi::live {

int dataBytes(int status) {
    const int hi = status & 0xF0;
    return hi == 0xC0 || hi == 0xD0 ? 1 : 2;
}

std::optional<ShortMessage> decodeShort(std::uint32_t packed, std::int64_t timeMs) {
    const int status = static_cast<int>(packed & 0xFFu);
    const int d1 = static_cast<int>((packed >> 8) & 0xFFu);
    const int d2 = static_cast<int>((packed >> 16) & 0xFFu);
    if (status < 0x80 || status >= 0xF0) return std::nullopt;  // no status byte, or a system message
    const int n = dataBytes(status);
    if (d1 >= 0x80 || (n == 2 && d2 >= 0x80)) return std::nullopt;
    ShortMessage m;
    m.channel = status & 0x0F;
    m.data1 = d1;
    m.data2 = n == 2 ? d2 : 0;
    m.timeMs = timeMs;
    switch (status & 0xF0) {
        case 0x80: m.kind = MessageKind::NoteOff; break;
        case 0x90: m.kind = m.data2 == 0 ? MessageKind::NoteOff : MessageKind::NoteOn; break;
        case 0xA0: m.kind = MessageKind::PolyPressure; break;
        case 0xB0: m.kind = MessageKind::ControlChange; break;
        case 0xC0: m.kind = MessageKind::ProgramChange; break;
        case 0xD0: m.kind = MessageKind::ChannelPressure; break;
        default: m.kind = MessageKind::PitchBend; break;
    }
    return m;
}

std::uint32_t packShort(int status, int data1, int data2) {
    return static_cast<std::uint32_t>(status & 0xFF) | (static_cast<std::uint32_t>(data1 & 0xFF) << 8) |
           (static_cast<std::uint32_t>(data2 & 0xFF) << 16);
}

std::uint32_t pack(const ShortMessage& m) {
    int hi = 0x80;
    switch (m.kind) {
        case MessageKind::NoteOff: hi = 0x80; break;
        case MessageKind::NoteOn: hi = 0x90; break;
        case MessageKind::PolyPressure: hi = 0xA0; break;
        case MessageKind::ControlChange: hi = 0xB0; break;
        case MessageKind::ProgramChange: hi = 0xC0; break;
        case MessageKind::ChannelPressure: hi = 0xD0; break;
        case MessageKind::PitchBend: hi = 0xE0; break;
    }
    const int status = hi | (m.channel & 0x0F);
    return packShort(status, m.data1 & 0x7F, dataBytes(status) == 2 ? (m.data2 & 0x7F) : 0);
}

int pitchBendValue(const ShortMessage& m) { return ((m.data2 & 0x7F) << 7 | (m.data1 & 0x7F)) - 8192; }

std::string noteName(int pitch) {
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (pitch < 0 || pitch > 127) return "? (" + std::to_string(pitch) + ")";
    return std::string(names[pitch % 12]) + std::to_string(pitch / 12 - 1) + " (" + std::to_string(pitch) + ")";
}

std::string describe(const ShortMessage& m) {
    const std::string ch = ", channel " + std::to_string(m.channel + 1);
    switch (m.kind) {
        case MessageKind::NoteOn: return "Note on " + noteName(m.data1) + " velocity " + std::to_string(m.data2) + ch;
        case MessageKind::NoteOff: return "Note off " + noteName(m.data1) + ch;
        case MessageKind::PolyPressure: return "Key pressure " + noteName(m.data1) + " " + std::to_string(m.data2) + ch;
        case MessageKind::ControlChange: return "Controller " + std::to_string(m.data1) + " = " + std::to_string(m.data2) + ch;
        case MessageKind::ProgramChange: return "Program " + std::to_string(m.data1 + 1) + ch;
        case MessageKind::ChannelPressure: return "Channel pressure " + std::to_string(m.data1) + ch;
        case MessageKind::PitchBend: return "Pitch bend " + std::to_string(pitchBendValue(m)) + ch;
    }
    return "MIDI message" + ch;
}

}  // namespace mg::midi::live
