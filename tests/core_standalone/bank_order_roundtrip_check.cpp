// MG-3921 (part b of MG-2119, CAP-0502 AC-3) backlog.cap_0502.ac03_bank_select_before_program: the MIDI export (V3) writes
// bank select MSB (controller 0), then LSB (controller 32), then the program change at tick 0, also when the song stores the
// LSB first; reading the file back and exporting it again gives the same bytes and the same part roles. Planted fault
// program-first: an event list with the program before the bank is refused by the order check. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

namespace {

int fail(const std::string& what) {
    std::fprintf(stderr, "bank_order_roundtrip_check: %s\n", what.c_str());
    return 1;
}

ControlEvent cc(int number, int value) { return {0, ControlType::ControlChange, number, value}; }

// The control and program events at `tick` of the file track that carries `channel`, in file order, as "cc0=1", "cc32=2", "pc=49".
std::vector<std::string> eventsAt(const midi::SmfFile& f, int channel, Tick tick) {
    for (const auto& tr : f.tracks) {
        std::vector<std::string> out;
        bool onChannel = false;
        for (const auto& e : tr.events) {
            if (e.isMeta() || e.isSysEx() || e.channel() != channel) continue;
            onChannel = true;
            if (e.tick != tick) continue;
            if (e.kind() == 0xB0) out.push_back("cc" + std::to_string(e.data[0]) + "=" + std::to_string(e.data[1]));
            if (e.kind() == 0xC0) out.push_back("pc=" + std::to_string(e.data[0]));
        }
        if (onChannel) return out;
    }
    return {};
}

std::vector<std::string> tickZero(const midi::SmfFile& f, int channel) { return eventsAt(f, channel, 0); }

std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : " ") + x;
    return s;
}

// Empty when the first three tick-0 events are MSB, LSB, program with the expected values.
std::string orderMiss(const std::vector<std::string>& got, int msb, int lsb, int program) {
    const std::vector<std::string> want = {"cc0=" + std::to_string(msb), "cc32=" + std::to_string(lsb), "pc=" + std::to_string(program)};
    if (got.size() < 3 || std::vector<std::string>(got.begin(), got.begin() + 3) != want) return "got " + joined(got) + ", want " + joined(want) + " first";
    return {};
}

Composition fixture() {
    Composition c;
    c.title = "Bank order";
    c.timeMap.setTempo(0, 110);
    c.timeMap.setMeter(0, 4, 4);
    Track a;
    a.id = c.allocateId();
    a.name = "Strings";
    a.role = TrackRole::Strings;
    a.channel = 0;
    a.program = 49;
    a.controls = {{0, ControlType::ProgramChange, 49, 0}, cc(32, 2), cc(0, 1), cc(7, 100)};  // stored: program, LSB, MSB
    for (int i = 0; i < 4; ++i) a.notes.push_back({c.allocateId(), i * 1920, 1920, 60 + i, 80});
    c.tracks.push_back(a);
    Track d;
    d.id = c.allocateId();
    d.name = "Kit";
    d.role = TrackRole::Drums;
    d.channel = kPercussionChannel;
    d.program = 25;
    d.controls = {cc(0, 0), cc(32, 1)};  // stored: MSB, LSB
    for (int i = 0; i < 8; ++i) d.notes.push_back({c.allocateId(), i * 480, 120, i % 2 ? 38 : 36, 100});
    c.tracks.push_back(d);
    return c;
}

}  // namespace

MG_TEST_MAIN(bank_order_roundtrip_check) {
    const Composition song = fixture();
    const midi::SmfFile first = midi::compositionToSmf(song, midi::SmfExportVersion::V3);
    const std::vector<std::string> strings = tickZero(first, 0);
    const std::vector<std::string> kit = tickZero(first, kPercussionChannel);
    if (const auto m = orderMiss(strings, 1, 2, 49); !m.empty()) return fail("strings part: " + m);
    if (const auto m = orderMiss(kit, 0, 1, 25); !m.empty()) return fail("drum part: " + m);
    std::printf("strings: %s\nkit: %s\n", joined(strings).c_str(), joined(kit).c_str());

    // The edge cases of the spec: one bank byte alone, two MSB values (stored order kept), a bank change after tick 0 (stays put).
    struct Edge {
        const char* what;
        std::vector<ControlEvent> stored;
        const char* atZero;
        const char* atBar2;
    };
    for (const Edge& edge : {Edge{"only an MSB", {cc(0, 1)}, "cc0=1 pc=49", ""}, Edge{"only an LSB", {cc(32, 2)}, "cc32=2 pc=49", ""},
                             Edge{"two MSB values", {cc(0, 5), cc(32, 2), cc(0, 1)}, "cc0=5 cc0=1 cc32=2 pc=49", ""},
                             Edge{"a later bank change", {cc(32, 2), cc(0, 1), {1920, ControlType::ControlChange, 32, 7}, {1920, ControlType::ControlChange, 0, 3}},
                                  "cc0=1 cc32=2 pc=49", "cc32=7 cc0=3"}}) {
        Composition other = song;
        other.tracks[0].controls = edge.stored;
        const midi::SmfFile file = midi::compositionToSmf(other, midi::SmfExportVersion::V3);
        const std::string zero = joined(eventsAt(file, 0, 0)), bar2 = joined(eventsAt(file, 0, 1920));
        if (zero != edge.atZero || bar2 != edge.atBar2) return fail(std::string(edge.what) + ": tick 0 has " + zero + "; bar 2 has " + bar2);
    }

    // Planted fault program-first: the order check refuses a list with the program before the bank.
    std::vector<std::string> planted = strings;
    planted.insert(planted.begin(), planted[2]);
    planted.erase(planted.begin() + 3);
    if (orderMiss(planted, 1, 2, 49).empty()) return fail("planted fault program-first not caught");

    // Import (no role marks in the file) and export again: the same bytes and the same roles.
    const std::vector<std::uint8_t> bytes = midi::writeSmf(first);
    const auto read = midi::readSmf(bytes);
    if (!read.ok()) return fail("the written file does not read back");
    midi::ImportReport report;
    const auto back = midi::smfToComposition(read.value(), report);
    if (!back.ok()) return fail("the file does not import");
    const Composition& imported = back.value();
    if (imported.tracks.size() != 2) return fail(std::to_string(imported.tracks.size()) + " parts imported, not 2");
    for (const auto& t : imported.tracks) {
        const Track& source = t.channel == kPercussionChannel ? song.tracks[1] : song.tracks[0];
        if (t.role != source.role) return fail("part '" + t.name + "' came back with another role");
    }
    const std::vector<std::uint8_t> again = midi::writeSmf(midi::compositionToSmf(imported, midi::SmfExportVersion::V3));
    if (again != bytes) return fail("the re-export differs (" + std::to_string(again.size()) + " bytes against " + std::to_string(bytes.size()) + ")");
    std::printf("round trip: %zu bytes equal, roles kept\n", bytes.size());
    std::printf("bank_order_roundtrip_check: OK\n");
    return 0;
}
