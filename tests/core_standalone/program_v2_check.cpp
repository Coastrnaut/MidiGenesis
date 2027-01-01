// MG-4724 program reading v2 (specs/4724-mg-4724-import-program-in-force): the import reads each part's program from the whole file
// (the program in force at the part's own first note) when the caller asks for program_v2; program_v1 and names_v2 read as
// before, byte for byte.
//   pin        prints today's SHA-256 values (exported MIDI, whole import report with every part) per planted file under
//              program_v1 and names_v2; they were pasted into kPinned on the unchanged base, before any product change
//   v1_pinned  the same values compared with kPinned
//   causes, edges, warning  the program_v2 rule on causes a-d and g, the edges e1-e12 and the register-guess text
//   write_case <id> <file>  writes one planted file (cli.role_reading_flag)
// Every planted file is made here, event by event (synthetic only). Channels in the comments count from 1, programs from 0.
// Qt-free, offline; links only mg_core.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define EXPECT(x) do { if (!(x)) { std::fprintf(stderr, "EXPECT failed: %s (line %d)\n", #x, __LINE__); bad = 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::midi;
using Bytes = std::vector<std::uint8_t>;

constexpr Tick kQuarter = 480;
const std::vector<int> kLow = {36, 38, 40, 41, 43, 41, 40, 38};  // one low voice: the middle pitch is below C3

// ---- file builders (channel numbers from 1) ----
RawEvent meta(Tick tick, int type, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = static_cast<std::uint8_t>(type);
    e.data = std::move(data);
    return e;
}
RawEvent textMeta(Tick tick, int type, const std::string& s) { return meta(tick, type, std::vector<std::uint8_t>(s.begin(), s.end())); }
RawEvent chan(Tick tick, int status, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = tick;
    e.status = static_cast<std::uint8_t>(status);
    e.data = std::move(data);
    return e;
}
struct T {
    RawTrack raw;
    T& name(const std::string& s) { raw.events.push_back(textMeta(0, 0x03, s)); return *this; }
    T& port(int p) { raw.events.push_back(meta(0, 0x21, {static_cast<std::uint8_t>(p)})); return *this; }
    T& mark(int ch, const std::string& role) { raw.events.push_back(textMeta(0, 0x01, "mg:role " + std::to_string(ch) + " " + role)); return *this; }
    T& program(Tick tick, int ch, int p) { raw.events.push_back(chan(tick, 0xC0 | (ch - 1), {static_cast<std::uint8_t>(p)})); return *this; }
    T& volume(Tick tick, int ch, int v) { raw.events.push_back(chan(tick, 0xB0 | (ch - 1), {7, static_cast<std::uint8_t>(v)})); return *this; }
    T& note(Tick tick, int ch, int pitch, Tick length = 400) {
        raw.events.push_back(chan(tick, 0x90 | (ch - 1), {static_cast<std::uint8_t>(pitch), 90}));
        raw.events.push_back(chan(tick + length, 0x80 | (ch - 1), {static_cast<std::uint8_t>(pitch), 0}));
        return *this;
    }
    T& line(Tick from, int ch, const std::vector<int>& pitches = kLow) {
        for (std::size_t i = 0; i < pitches.size(); ++i) note(from + static_cast<Tick>(i) * kQuarter, ch, pitches[i]);
        return *this;
    }
};
// A format 1 file: a conductor track (tempo and meter only), then the given tracks.
Bytes format1(std::vector<T> tracks) {
    SmfFile f;
    f.format = 1;
    f.division = static_cast<int>(kQuarter);
    RawTrack conductor;
    conductor.events.push_back(meta(0, 0x51, {0x07, 0xA1, 0x20}));
    conductor.events.push_back(meta(0, 0x58, {4, 2, 24, 8}));
    f.tracks.push_back(conductor);
    for (T& t : tracks) {
        std::stable_sort(t.raw.events.begin(), t.raw.events.end(), [](const RawEvent& a, const RawEvent& b) { return a.tick < b.tick; });
        f.tracks.push_back(std::move(t.raw));
    }
    return writeSmf(f);
}

// A file written event by event in the given order (writeSmf puts a program change before a note-on at the same tick).
void putVlq(Bytes& out, std::uint32_t v) {
    std::uint8_t buf[5];
    int n = 0;
    buf[n++] = static_cast<std::uint8_t>(v & 0x7F);
    while (v >>= 7) buf[n++] = static_cast<std::uint8_t>(0x80 | (v & 0x7F));
    while (n > 0) out.push_back(buf[--n]);
}
Bytes inOrder(const std::vector<RawTrack>& tracks) {
    Bytes out = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, static_cast<std::uint8_t>(tracks.size()), 0x01, 0xE0};
    for (const RawTrack& t : tracks) {
        Bytes body;
        Tick last = 0;
        for (const RawEvent& e : t.events) {
            putVlq(body, static_cast<std::uint32_t>(e.tick - last));
            last = e.tick;
            body.push_back(e.status);
            if (e.isMeta()) {
                body.push_back(e.metaType);
                putVlq(body, static_cast<std::uint32_t>(e.data.size()));
            }
            body.insert(body.end(), e.data.begin(), e.data.end());
        }
        body.insert(body.end(), {0x00, 0xFF, 0x2F, 0x00});
        const auto n = static_cast<std::uint32_t>(body.size());
        out.insert(out.end(), {'M', 'T', 'r', 'k', static_cast<std::uint8_t>(n >> 24), static_cast<std::uint8_t>(n >> 16), static_cast<std::uint8_t>(n >> 8),
                               static_cast<std::uint8_t>(n)});
        out.insert(out.end(), body.begin(), body.end());
    }
    return out;
}
// (e9b, not pinned: added after the pin for J4724 D3) one bass track on channel 2: its first note-on at 480, then program 33
// at 480 in the same track, then the rest of the line.
Bytes ownTrackSameTick() {
    RawTrack conductor;
    conductor.events.push_back(meta(0, 0x51, {0x07, 0xA1, 0x20}));
    T t;
    t.name("Low line");
    t.raw.events.push_back(chan(480, 0x91, {36, 90}));
    t.raw.events.push_back(chan(480, 0xC1, {33}));
    t.raw.events.push_back(chan(880, 0x81, {36, 0}));
    for (int i = 1; i < static_cast<int>(kLow.size()); ++i) {
        t.raw.events.push_back(chan(480 + i * kQuarter, 0x91, {static_cast<std::uint8_t>(kLow[i]), 90}));
        t.raw.events.push_back(chan(480 + i * kQuarter + 400, 0x81, {static_cast<std::uint8_t>(kLow[i]), 0}));
    }
    return inOrder({conductor, t.raw});
}

// ---- the planted files (tasks.md T002) ----
struct Planted {
    std::string id;
    Bytes bytes;
};
std::vector<Planted> planted() {
    std::vector<Planted> out;
    // (a) the bass track sets program 33 on channel 2 at tick 240; its first note is at 480
    out.push_back({"a", format1({T().name("Low line").program(240, 2, 33).line(480, 2)})});
    // (b) a set-up track holds only program 33 on channel 2 at tick 0; the bass track has no program change
    out.push_back({"b", format1({T().name("Setup").program(0, 2, 33), T().name("Low line").line(480, 2)})});
    // (c) one track: program 0 at tick 0, program 33 at tick 120, first note at 480
    out.push_back({"c", format1({T().name("Low line").program(0, 2, 0).program(120, 2, 33).line(480, 2)})});
    // (d) two set-up tracks set channel 2 to 0, then to 33, both at tick 0; the notes track has no program change
    out.push_back({"d", format1({T().name("Setup 1").program(0, 2, 0), T().name("Setup 2").program(0, 2, 33), T().name("Low line").line(480, 2)})});
    // (g) guard, own track first: the bass track sets 33 at tick 0; a later track sets channel 2 to 0 at ticks 0 and 240
    out.push_back({"g", format1({T().name("Low line").program(0, 2, 33).line(480, 2), T().name("Setup").program(0, 2, 0).program(240, 2, 0)})});
    // (n) no bass program anywhere: one low one-voice melodic part on channel 3, no program change
    out.push_back({"n", format1({T().name("Low synth").line(0, 3)})});
    // (e1) channel 10 is the lowest part, its own track has no program; a set-up track sets program 25 on channel 10
    out.push_back({"e1", format1({T().name("Setup").program(0, 10, 25), T().name("Kit").line(0, 10, {35, 35, 36, 35, 35, 36, 35, 35})})});
    // (e2), (e3) a set-up track sets channel 2 to 47 / 112; the channel 2 part is the only low one-voice part
    out.push_back({"e2", format1({T().name("Setup").program(0, 2, 47), T().name("Low line").line(480, 2)})});
    out.push_back({"e3", format1({T().name("Setup").program(0, 2, 112), T().name("Low line").line(480, 2)})});
    // (e4) shared channel 2: track A sets 33 at tick 0, track B sets 0 at tick 0; both play notes
    out.push_back({"e4", format1({T().name("Part A").program(0, 2, 33).line(0, 2), T().name("Part B").program(0, 2, 0).line(0, 2, {60, 62, 64, 65})})});
    // (e5) a set-up track with program 33 and CC7 on channel 2 at tick 0, and a bass track with notes
    out.push_back({"e5", format1({T().name("Setup").program(0, 2, 33).volume(0, 2, 100), T().name("Low line").line(480, 2)})});
    // (e6) two ports: the set-up track on port 1 sets 33 on channel 2; the bass track on port 0 plays channel 2
    out.push_back({"e6", format1({T().name("Setup").port(1).program(0, 2, 33), T().name("Low line").port(0).line(480, 2)})});
    // (e7) a pickup note on channel 2 at tick 0 before program 33 at tick 240 in the same track
    out.push_back({"e7", format1({T().name("Low line").note(0, 2, 36, 200).program(240, 2, 33).line(480, 2)})});
    // (e8) format 0 holding the events of (a)
    {
        SmfFile f;
        f.format = 0;
        f.division = static_cast<int>(kQuarter);
        T t;
        t.raw.events.push_back(meta(0, 0x51, {0x07, 0xA1, 0x20}));
        t.name("Low line").program(240, 2, 33).line(480, 2);
        std::stable_sort(t.raw.events.begin(), t.raw.events.end(), [](const RawEvent& a, const RawEvent& b) { return a.tick < b.tick; });
        f.tracks.push_back(std::move(t.raw));
        out.push_back({"e8", writeSmf(f)});
    }
    // (e9) the part's first note at 480; program 33 on channel 2 at 480 on a later set-up track (after the note in merged order)
    out.push_back({"e9", format1({T().name("Low line").line(480, 2), T().name("Setup").program(0, 2, 0).program(480, 2, 33)})});
    // (e10) track A plays channel 2 from tick 0 with its own 33; track C sets channel 2 to 0 at 1000; track B plays channel 2
    // from 2000 with no program of its own
    out.push_back({"e10", format1({T().name("Part A").program(0, 2, 33).line(0, 2, {36, 38}), T().name("Part B").line(2000, 2, {60, 62, 64, 65}),
                                   T().name("Part C").program(1000, 2, 0)})});
    // (e11) a note-less set-up part with program 33 and CC7 on channel 2 that carries a bass role mark (MG-1532), and a
    // notes part on channel 2
    out.push_back({"e11", format1({T().name("Setup").mark(2, "bass").program(0, 2, 33).volume(0, 2, 100), T().name("Low line").line(480, 2)})});
    // (e12) like (e5) with the set-up track unnamed
    out.push_back({"e12", format1({T().program(0, 2, 33).volume(0, 2, 100), T().name("Low line").line(480, 2)})});
    return out;
}
const Bytes* plantedFile(const std::vector<Planted>& all, const std::string& id) {
    for (const Planted& p : all)
        if (p.id == id) return &p.bytes;
    return nullptr;
}

// ---- opening and canonical texts ----
struct Opened {
    bool ok = false;
    Composition song;
    ImportReport report;
};
Opened openWith(const Bytes& bytes, RoleReading reading) {
    OpenOptions o;
    o.roleReading = reading;
    auto r = openSong(bytes, "planted.mid", o);
    Opened out;
    if (!r) {
        std::fprintf(stderr, "not opened: %s\n", r.error().message.c_str());
        return out;
    }
    out.ok = true;
    out.song = r->song;
    out.report = r->report;
    return out;
}
std::string reportText(const Opened& o) {
    std::string s = "ok " + std::to_string(o.ok) + "\n";
    for (const ImportWarning& w : o.report.warnings)
        s += "warning " + w.code + "|" + w.message + "|" + std::to_string(w.track) + "|" + std::to_string(w.tick) + "|" + w.value + "\n";
    s += "counts " + std::to_string(o.report.unmatchedNoteOffs) + " " + std::to_string(o.report.danglingNoteOns) + " " +
         std::to_string(o.report.droppedSysEx) + " " + std::to_string(o.report.droppedMeta) + " " + std::to_string(o.report.releaseVelocities) + "\n";
    s += "without_program";
    for (StableId id : o.report.tracksWithoutProgram) s += " " + std::to_string(id);
    s += "\nsource";
    for (const ImportSourceTrack& t : o.report.sourceTracks) s += " " + std::to_string(t.part) + ":" + std::to_string(t.smfTrack) + ":" + t.name;
    s += "\nnamed";
    for (StableId id : o.report.namedRoles) s += " " + std::to_string(id);
    s += "\ndrum_names_off_10";
    for (StableId id : o.report.drumNamesOffChannel10) s += " " + std::to_string(id);
    s += "\n";
    for (const Track& t : o.song.tracks)
        s += "part " + std::to_string(t.id) + "|" + roleName(t.role) + "|" + std::to_string(t.program) + "|" + std::to_string(t.channel) + "|" + t.name + "\n";
    return s;
}
std::string midiSha(const Opened& o) { return o.ok ? sha256Hex(writeSmf(compositionToSmf(o.song))) : "none"; }

// ---- pinned v1 output (printed by `pin` on the unchanged base 688a4c637a, integ/rolling 9161f275ec merged) ----
struct Pin {
    const char* id;
    const char* reading;
    const char* midi;
    const char* report;
};
const std::vector<Pin> kPinned = {
    // PINNED-BEGIN
    {"a", "program_v1", "1e56381a31514c0d0deb184c82c53e39dd37aeb4d0b1ecb787749d7d8dad6b9b", "5efaa72a689398cb3d3c17d7f75f6c5bcbc5dbfda8b5c0e78e46a45cb94a9200"},
    {"a", "names_v2", "1e56381a31514c0d0deb184c82c53e39dd37aeb4d0b1ecb787749d7d8dad6b9b", "5efaa72a689398cb3d3c17d7f75f6c5bcbc5dbfda8b5c0e78e46a45cb94a9200"},
    {"b", "program_v1", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "8ec2673ef6d7b90b7f1cb1ae89a7491412c12350543f41e9f2f94b967d90e72d"},
    {"b", "names_v2", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "8ec2673ef6d7b90b7f1cb1ae89a7491412c12350543f41e9f2f94b967d90e72d"},
    {"c", "program_v1", "8382188f3cf66d48448bb799fc5a059abaa8a2e3e0949a09bf52cafd921eb0e9", "5efaa72a689398cb3d3c17d7f75f6c5bcbc5dbfda8b5c0e78e46a45cb94a9200"},
    {"c", "names_v2", "8382188f3cf66d48448bb799fc5a059abaa8a2e3e0949a09bf52cafd921eb0e9", "5efaa72a689398cb3d3c17d7f75f6c5bcbc5dbfda8b5c0e78e46a45cb94a9200"},
    {"d", "program_v1", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "99efc860222d5cab67cc64a66784cef724c265a9529fa211ba6ef957af7d081e"},
    {"d", "names_v2", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "99efc860222d5cab67cc64a66784cef724c265a9529fa211ba6ef957af7d081e"},
    {"g", "program_v1", "fd66fadc85a3872c16cfd9e4bc164d2a44305bc7d0015aa8c4005e8d2507d462", "91f63e3bc61cc5f5bcdc9223250b311f857036690fa5c880efbdf96d860524f0"},
    {"g", "names_v2", "fd66fadc85a3872c16cfd9e4bc164d2a44305bc7d0015aa8c4005e8d2507d462", "91f63e3bc61cc5f5bcdc9223250b311f857036690fa5c880efbdf96d860524f0"},
    {"n", "program_v1", "1d23f04fd3b58f0d6f93d453419ea076a4cd7583ba90557dde94c0d78c211c3c", "d1f8a1d0b9aeb24b8cc3b25aadd946bc8560949a79e7fc0842a2134f40fea157"},
    {"n", "names_v2", "1d23f04fd3b58f0d6f93d453419ea076a4cd7583ba90557dde94c0d78c211c3c", "d1f8a1d0b9aeb24b8cc3b25aadd946bc8560949a79e7fc0842a2134f40fea157"},
    {"e1", "program_v1", "f24a06d4cabfaec0145a328261f2d12f91239521c8ef1983b10ffb9b20dc6c94", "109578f649c5d60f3b4779d32fe743dcd8b9666f863b80ff09a7b1ae41027899"},
    {"e1", "names_v2", "f24a06d4cabfaec0145a328261f2d12f91239521c8ef1983b10ffb9b20dc6c94", "109578f649c5d60f3b4779d32fe743dcd8b9666f863b80ff09a7b1ae41027899"},
    {"e2", "program_v1", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "8ec2673ef6d7b90b7f1cb1ae89a7491412c12350543f41e9f2f94b967d90e72d"},
    {"e2", "names_v2", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "8ec2673ef6d7b90b7f1cb1ae89a7491412c12350543f41e9f2f94b967d90e72d"},
    {"e3", "program_v1", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "8ec2673ef6d7b90b7f1cb1ae89a7491412c12350543f41e9f2f94b967d90e72d"},
    {"e3", "names_v2", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "8ec2673ef6d7b90b7f1cb1ae89a7491412c12350543f41e9f2f94b967d90e72d"},
    {"e4", "program_v1", "faa3cbbd608ac13b245dac1717b2661d132f83540d67efe30eb83dd2c45108b5", "1740b5acb40ed5345d8aac664d7b5c2e462e443c5e61989c3b24db57b56cb45a"},
    {"e4", "names_v2", "faa3cbbd608ac13b245dac1717b2661d132f83540d67efe30eb83dd2c45108b5", "1740b5acb40ed5345d8aac664d7b5c2e462e443c5e61989c3b24db57b56cb45a"},
    {"e5", "program_v1", "75d64c4204fc2b56cad246f7a30f7fa42d38e16a09514aac1bde36fe76107dbd", "aa81ce2e106faaf28ab0b260d95b77c585d21540581eca9d88573d8f63865a47"},
    {"e5", "names_v2", "75d64c4204fc2b56cad246f7a30f7fa42d38e16a09514aac1bde36fe76107dbd", "aa81ce2e106faaf28ab0b260d95b77c585d21540581eca9d88573d8f63865a47"},
    {"e6", "program_v1", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "8ec2673ef6d7b90b7f1cb1ae89a7491412c12350543f41e9f2f94b967d90e72d"},
    {"e6", "names_v2", "08b081381672f7829ccce46cd036a6b9690ed1d188bcc944714b6decc481a05c", "8ec2673ef6d7b90b7f1cb1ae89a7491412c12350543f41e9f2f94b967d90e72d"},
    {"e7", "program_v1", "0f9671e765f6327fe21a35ed8b131ceb890c7ba66c6f204608fdf68e001724f2", "db05f1afe50b69339a509d04e80684227f1f86d148292a1ec5db0e5beb816712"},  // MG-1606 warning (ruling 617)
    {"e7", "names_v2", "0f9671e765f6327fe21a35ed8b131ceb890c7ba66c6f204608fdf68e001724f2", "db05f1afe50b69339a509d04e80684227f1f86d148292a1ec5db0e5beb816712"},  // MG-1606 warning (ruling 617)
    {"e8", "program_v1", "2e4e0a767899e456a1c89688d031a57237caf89d12fb70371c8dbc92b8766103", "4a605abef6aef587784b6adca36941a71bf648a441ec62ca8c54f10814cf9292"},
    {"e8", "names_v2", "2e4e0a767899e456a1c89688d031a57237caf89d12fb70371c8dbc92b8766103", "4a605abef6aef587784b6adca36941a71bf648a441ec62ca8c54f10814cf9292"},
    {"e9", "program_v1", "649b210390e7122d97e6397bdd96e2f8701c0ae82192de92fc10fb983983d0a5", "65817bd442c29f73cd5b91266f79a0ea8cb1ef390d93d6be0266793cbbaf400a"},
    {"e9", "names_v2", "649b210390e7122d97e6397bdd96e2f8701c0ae82192de92fc10fb983983d0a5", "65817bd442c29f73cd5b91266f79a0ea8cb1ef390d93d6be0266793cbbaf400a"},
    {"e10", "program_v1", "c6c1aeb49374e6e789eb343665310a35f4687a62b41725dc74078273d82ff4e0", "2fd49edae6222727e9e5d93140d500d0ebb1ebfa8ae49eb484a58064776de73b"},
    {"e10", "names_v2", "c6c1aeb49374e6e789eb343665310a35f4687a62b41725dc74078273d82ff4e0", "2fd49edae6222727e9e5d93140d500d0ebb1ebfa8ae49eb484a58064776de73b"},
    {"e11", "program_v1", "75d64c4204fc2b56cad246f7a30f7fa42d38e16a09514aac1bde36fe76107dbd", "d4b685f682f9af4c211f028b39f9000620938cd39d265b1fc4b86db1de01d404"},
    {"e11", "names_v2", "75d64c4204fc2b56cad246f7a30f7fa42d38e16a09514aac1bde36fe76107dbd", "d4b685f682f9af4c211f028b39f9000620938cd39d265b1fc4b86db1de01d404"},
    {"e12", "program_v1", "490dc18c1e3870612392b9ca934372d634b41a8eb0a81c0b0dd93696f49f2f0d", "a5ad762b21e1a316ea843141112b12e4cbc8cf462451a5a19ee2bfc2a9904298"},
    {"e12", "names_v2", "490dc18c1e3870612392b9ca934372d634b41a8eb0a81c0b0dd93696f49f2f0d", "a5ad762b21e1a316ea843141112b12e4cbc8cf462451a5a19ee2bfc2a9904298"},
    // PINNED-END
};

const std::vector<std::pair<const char*, RoleReading>> kOldReadings = {{"program_v1", RoleReading::ProgramV1}, {"names_v2", RoleReading::NamesV2}};

int pin() {
    for (const Planted& p : planted())
        for (const auto& [name, reading] : kOldReadings) {
            const Opened o = openWith(p.bytes, reading);
            std::printf("    {\"%s\", \"%s\", \"%s\", \"%s\"},\n", p.id.c_str(), name, midiSha(o).c_str(), sha256Hex(reportText(o)).c_str());
            std::fprintf(stderr, "-- %s %s\n%s", p.id.c_str(), name, reportText(o).c_str());
        }
    return 0;
}

int v1Pinned() {
    const auto all = planted();
    CHECK(kPinned.size() == all.size() * kOldReadings.size());
    for (const Pin& pin : kPinned) {
        const Bytes* bytes = plantedFile(all, pin.id);
        CHECK(bytes != nullptr);
        const RoleReading reading = std::string(pin.reading) == "program_v1" ? RoleReading::ProgramV1 : RoleReading::NamesV2;
        const Opened o = openWith(*bytes, reading);
        if (midiSha(o) != pin.midi || sha256Hex(reportText(o)) != pin.report) {
            std::fprintf(stderr, "file %s under %s differs from the pinned output:\n%s", pin.id, pin.reading, reportText(o).c_str());
            return 1;
        }
    }
    return 0;
}

// ---- program_v2 cases (tasks.md T008, T009, T021) ----
const Track* partNamed(const Composition& c, const std::string& name) {
    for (const Track& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}
bool listedWithoutProgram(const Opened& o, const Track* t) {
    return t && std::find(o.report.tracksWithoutProgram.begin(), o.report.tracksWithoutProgram.end(), t->id) != o.report.tracksWithoutProgram.end();
}
bool hasControlProgram(const Track* t, Tick tick, int program) {
    if (!t) return false;
    for (const ControlEvent& ce : t->controls)
        if (ce.type == ControlType::ProgramChange && ce.tick == tick && ce.a == program) return true;
    return false;
}
int bassCount(const Composition& c) {
    return static_cast<int>(std::count_if(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.role == TrackRole::Bass; }));
}
std::string registerText(const Opened& o) {
    for (const ImportWarning& w : o.report.warnings)
        if (w.code == kBassFromRegister) return w.message;
    return {};
}
// In the exported file, a program change to `program` on channel byte `ch` comes before the channel's first note-on.
bool exportSetsProgramFirst(const Composition& song, int ch, int program) {
    auto smf = readSmf(writeSmf(compositionToSmf(song)));
    if (!smf) return false;
    for (const RawTrack& t : smf->tracks) {
        bool sawProgram = false;
        for (const RawEvent& e : t.events) {
            if (e.isMeta() || e.isSysEx() || e.channel() != ch) continue;
            if (e.kind() == 0xC0 && e.data[0] == program) sawProgram = true;
            if (e.kind() == 0x90 && e.data[1] > 0) return sawProgram;
        }
    }
    return false;
}
Bytes exported(const Opened& o) { return writeSmf(compositionToSmf(o.song)); }

int causes() {
    int bad = 0;  // every failing expectation is printed (the plant shows each red file)
    const auto all = planted();
    for (const char* id : {"a", "b", "c", "d"}) {
        const Opened v2 = openWith(*plantedFile(all, id), RoleReading::ProgramV2);
        const Opened v1 = openWith(*plantedFile(all, id), RoleReading::ProgramV1);
        EXPECT(v2.ok && v1.ok);
        const Track* b2 = partNamed(v2.song, "Low line");
        const Track* b1 = partNamed(v1.song, "Low line");
        EXPECT(b2 && b2->channel == 1 && b2->program == 33 && b2->role == TrackRole::Bass);
        EXPECT(!v2.report.hasWarning(kBassFromRegister));
        EXPECT(b1 && b1->program == 0 && v1.report.hasWarning(kBassFromRegister));  // the guess took it, not its program
        if (std::string(id) == "a" || std::string(id) == "c") EXPECT(exportSetsProgramFirst(v2.song, 1, 33));
        if (std::string(id) == "b") EXPECT(listedWithoutProgram(v1, b1) && !listedWithoutProgram(v2, b2));  // FR-005
        if (std::string(id) == "c") EXPECT(hasControlProgram(b1, 120, 33) && hasControlProgram(b2, 120, 33));
    }
    // (g) the own track's program wins over a later track's (merged order alone would give 0)
    for (RoleReading r : {RoleReading::ProgramV1, RoleReading::ProgramV2}) {
        const Opened o = openWith(*plantedFile(all, "g"), r);
        const Track* b = partNamed(o.song, "Low line");
        EXPECT(o.ok && b && b->program == 33 && b->role == TrackRole::Bass);
    }
    return bad;
}

int edges() {
    int bad = 0;
    const auto all = planted();
    const auto open2 = [&](const char* id) { return openWith(*plantedFile(all, id), RoleReading::ProgramV2); };
    const auto open1 = [&](const char* id) { return openWith(*plantedFile(all, id), RoleReading::ProgramV1); };
    {  // (e1) channel 10 stays drums with its program_v1 program; the export writes the same; no register guess
        const Opened v2 = open2("e1"), v1 = open1("e1");
        const Track* k = partNamed(v2.song, "Kit");
        EXPECT(k && k->role == TrackRole::Drums && k->program == 0 && exported(v2) == exported(v1));
        EXPECT(!v2.report.hasWarning(kBassFromRegister) && bassCount(v2.song) == 0);
    }
    for (const auto& [id, program] : std::vector<std::pair<const char*, int>>{{"e2", 47}, {"e3", 112}}) {  // (e2), (e3)
        const Opened v2 = open2(id), v1 = open1(id);
        const Track* p = partNamed(v2.song, "Low line");
        EXPECT(p && p->program == program && !v2.report.hasWarning(kBassFromRegister) && bassCount(v2.song) == 0);
        const Track* q = partNamed(v1.song, "Low line");
        EXPECT(q && q->program == 0 && q->role == TrackRole::Bass && v1.report.hasWarning(kBassFromRegister));
    }
    {  // (e4) shared channel: each track keeps its own program; no bass lost
        const Opened v2 = open2("e4");
        const Track *a = partNamed(v2.song, "Part A"), *b = partNamed(v2.song, "Part B");
        EXPECT(a && a->program == 33 && a->role == TrackRole::Bass && b && b->program == 0);
    }
    for (RoleReading r : {RoleReading::ProgramV1, RoleReading::ProgramV2}) {  // (e10)
        const Opened o = openWith(*plantedFile(all, "e10"), r);
        const Track *a = partNamed(o.song, "Part A"), *b = partNamed(o.song, "Part B");
        EXPECT(a && a->program == 33 && a->role == TrackRole::Bass && b && b->program == 0 && b->role != TrackRole::Bass);
    }
    {  // (e5) the note-less set-up part keeps its program, is other under v2; exactly one bass
        const Opened v2 = open2("e5"), v1 = open1("e5");
        const Track *s2 = partNamed(v2.song, "Setup"), *s1 = partNamed(v1.song, "Setup"), *l2 = partNamed(v2.song, "Low line");
        EXPECT(s2 && s2->notes.empty() && s2->program == 33 && s2->role == TrackRole::Other);
        EXPECT(s1 && s1->role == TrackRole::Bass);  // program_v1 as pinned
        EXPECT(l2 && l2->program == 33 && l2->role == TrackRole::Bass && bassCount(v2.song) == 1);
        EXPECT(!v2.report.hasWarning(kBassFromRegister));  // J4724 D2: the notes part is a bass by its program, not by register
    }
    {  // (e11) a role mark wins under both readings; the notes part is a bass by program only under v2
        const Opened v2 = open2("e11"), v1 = open1("e11");
        const Track *s2 = partNamed(v2.song, "Setup"), *s1 = partNamed(v1.song, "Setup");
        EXPECT(s2 && s2->role == TrackRole::Bass && s1 && s1->role == TrackRole::Bass);
        const Track *l2 = partNamed(v2.song, "Low line"), *l1 = partNamed(v1.song, "Low line");
        EXPECT(l2 && l2->program == 33 && l2->role == TrackRole::Bass && l1 && l1->program == 0 && l1->role != TrackRole::Bass);
        EXPECT(bassCount(v2.song) == 2 && bassCount(v1.song) == 1);
        EXPECT(!v2.report.hasWarning(kBassFromRegister) && !v1.report.hasWarning(kBassFromRegister));
    }
    {  // (e12) the unnamed note-less part is named after its final role
        const Opened v2 = open2("e12");
        EXPECT(v2.ok && v2.song.tracks.size() == 2 && v2.song.tracks[0].notes.empty() && v2.song.tracks[0].name == "other");
        EXPECT(v2.song.tracks.size() == 2 && v2.song.tracks[0].role == TrackRole::Other && bassCount(v2.song) == 1);
    }
    {  // (e6) a port 1 set-up track sets nothing for the port 0 part
        const Track* p = partNamed(open2("e6").song, "Low line");
        EXPECT(p && p->program == 0);
    }
    {  // (e7) a pickup note before the program change: the program is not taken; the change stays a control
        const Opened v2 = open2("e7");
        const Track* p = partNamed(v2.song, "Low line");
        EXPECT(p && p->program == 0 && hasControlProgram(p, 240, 33));
    }
    {  // (e8) format 0 reads as (a)
        const Opened v2 = open2("e8");
        const Track* p = partNamed(v2.song, "Low line");
        EXPECT(p && p->program == 33 && p->role == TrackRole::Bass && !v2.report.hasWarning(kBassFromRegister));
    }
    {  // (e9) a change at the first note's tick counts whatever its order against the note-on
        const Track* p = partNamed(open2("e9").song, "Low line");
        EXPECT(p && p->program == 33 && p->role == TrackRole::Bass);
    }
    {  // (e9b, J4724 D3) the same rule in the part's own track: a change at the first note's tick, written after the note-on
        const Opened v2 = openWith(ownTrackSameTick(), RoleReading::ProgramV2), v1 = openWith(ownTrackSameTick(), RoleReading::ProgramV1);
        const Track *p2 = partNamed(v2.song, "Low line"), *p1 = partNamed(v1.song, "Low line");
        EXPECT(p2 && p2->program == 33 && p2->role == TrackRole::Bass && !v2.report.hasWarning(kBassFromRegister));
        EXPECT(p1 && p1->program == 0 && hasControlProgram(p1, 480, 33) && hasControlProgram(p2, 480, 33));
    }
    {  // a channel with no program anywhere: program 0, listed as without program
        const Opened v2 = open2("n");
        const Track* p = partNamed(v2.song, "Low synth");
        EXPECT(p && p->program == 0 && listedWithoutProgram(v2, p));
    }
    return bad;
}

int warning() {
    const auto all = planted();
    const Bytes& n = *plantedFile(all, "n");
    const std::string today = "track 'Low synth' plays one low note at a time, and no track has a bass program; it is imported as the bass";
    const std::string v2text = "track 'Low synth' plays one low note at a time, and no track is a bass by its program under program_v2 (the program in force "
                               "at each part's first note); it is imported as the bass by register";
    CHECK(registerText(openWith(n, RoleReading::ProgramV1)) == today);
    CHECK(registerText(openWith(n, RoleReading::NamesV2)) == today);
    CHECK(registerText(openWith(n, RoleReading::ProgramV2)) == v2text);
    CHECK(roleReadingName(RoleReading::ProgramV2) == "program_v2" && parseRoleReading("program_v2") == RoleReading::ProgramV2);
    CHECK(parseRoleReading("program_v1") == RoleReading::ProgramV1 && !parseRoleReading("names_v2") && !parseRoleReading("x"));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(program_v2_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (name == "pin") failed = pin();
    else if (name == "v1_pinned") failed = v1Pinned();
    else if (name == "causes") failed = causes();
    else if (name == "edges") failed = edges();
    else if (name == "warning") failed = warning();
    else if (name == "write_case" && argc > 3) {  // for cli.role_reading_flag: write_case <id> <file>
        const auto all = planted();
        const Bytes* bytes = plantedFile(all, argv[2]);
        failed = bytes && writeFileAtomic(argv[3], *bytes) ? 0 : 1;
    }
    else std::fprintf(stderr, "unknown case '%s'\n", name.c_str());
    if (failed == 0) std::printf("program_v2_check: %s OK\n", name.c_str());
    return failed;
}
