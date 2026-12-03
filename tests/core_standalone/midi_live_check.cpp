// Qt-free MIDI short-message codec check (MG-521): links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/midi/live.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(midi_live_core_check) {
    using namespace mg::midi::live;
    // Note on: status 0x93 (channel 4), pitch 60, velocity 100; packed status | d1 << 8 | d2 << 16 (S601).
    auto on = decodeShort(0x00643C93u, 1234);
    CHECK(on && on->kind == MessageKind::NoteOn && on->channel == 3 && on->data1 == 60 && on->data2 == 100 && on->timeMs == 1234);
    // Note on with velocity 0 is a note off with velocity 0.
    auto zero = decodeShort(packShort(0x90, 64, 0), 5);
    CHECK(zero && zero->kind == MessageKind::NoteOff && zero->data1 == 64 && zero->data2 == 0);
    // System messages (0xF0..0xFF: sysex, clock, active sensing) yield nothing.
    for (unsigned s = 0xF0; s <= 0xFF; ++s) CHECK(!decodeShort(s, 0));
    // A data byte with the high bit set is invalid; a bare data byte (no status) is invalid.
    CHECK(!decodeShort(packShort(0x90, 0x80, 10), 0));
    CHECK(!decodeShort(packShort(0x90, 60, 0xFF), 0));
    CHECK(!decodeShort(0x0000003Cu, 0));
    // Round trip for all seven kinds and every channel.
    const int statuses[] = {0x80, 0x90, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0};
    for (int st : statuses)
        for (int ch = 0; ch < 16; ++ch) {
            const bool oneData = st == 0xC0 || st == 0xD0;
            const std::uint32_t p = packShort(st | ch, 12, oneData ? 0 : 99);
            auto m = decodeShort(p, 7);
            CHECK(m && m->channel == ch);
            CHECK(pack(*m) == p);
        }
    // Program change and channel pressure ignore a stray second data byte.
    auto pc = decodeShort(packShort(0xC2, 48, 0), 0);
    CHECK(pc && pc->kind == MessageKind::ProgramChange && pc->data1 == 48 && pc->data2 == 0);
    auto bend = decodeShort(packShort(0xE0, 0x00, 0x40), 0);
    CHECK(bend && bend->kind == MessageKind::PitchBend && pitchBendValue(*bend) == 0);
    CHECK(noteName(60) == "C4 (60)");
    CHECK(noteName(54) == "F#3 (54)");
    CHECK(noteName(0) == "C-1 (0)");
    CHECK(describe(*on) == "Note on C4 (60) velocity 100, channel 4");
    std::printf("midi_live_check: OK\n");
    return 0;
}
