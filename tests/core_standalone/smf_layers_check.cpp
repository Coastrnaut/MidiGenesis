// MG-3335 backlog.mg3335.<case>: two MIDI files compared in layers (metadata and notation are seen; notes, timing,
// programs and controllers are heard), so a change only a score reader sees never reads as a sound change and a sound
// change is never hidden. One case per source ask (specs/3335-mg-3335-full-review-group-draft-04b/spec.md, AC table);
// AC-6 (file times) is checked at the command line in cli.r7_smf. The files are built here as bytes, in memory, and read
// with the product reader (doc::read). Three more cases: note_length_velocity (FR-004: a note that keeps its channel,
// pitch and start and changes only its length or only its velocity is one "changed" note), edge_ppq (another PPQ; a tick
// that does not scale exactly has exact false) and edge_marks_sysex (every "mg:" text is notation, a SysEx is heard).
// Research's plants of 2026-12-25, each called identical (the mg:section one metadata_only) before: order_in_tick (FR-004b),
// note_off_order and sysex_order (ruling 452), order_unknown (one channel in two tracks at one tick), hanging_note (FR-004c) and edge_ppq_fraction (FR-004d). 
// Ruling 453: order_unknown, order_no_conflict and order_rules (one line per rule). Usage: smf_layers_check <case>; prints
// "smf_layers_check: OK <case>". smf_layers_check files <dir> writes the two files that cli.r7_smf compares through the program.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/midi/smf_doc.h"
#include "midigenesis/midi/smf_layers.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::midi;
using Bytes = std::vector<std::uint8_t>;
constexpr std::int64_t kBar = 1920;  // PPQ 480, 4/4

struct Ev {
    std::int64_t tick;
    Bytes data;  // status and data bytes, or FF type len payload
};
struct Trk {
    std::vector<Ev> events;
};

Bytes meta(int type, const std::string& text) {
    Bytes b{0xFF, static_cast<std::uint8_t>(type), static_cast<std::uint8_t>(text.size())};
    b.insert(b.end(), text.begin(), text.end());
    return b;
}
Bytes metaRaw(int type, Bytes payload) {
    Bytes b{0xFF, static_cast<std::uint8_t>(type), static_cast<std::uint8_t>(payload.size())};
    b.insert(b.end(), payload.begin(), payload.end());
    return b;
}
void putVar(Bytes& out, std::int64_t v) {
    Bytes tmp{static_cast<std::uint8_t>(v & 0x7F)};
    while (v >>= 7) tmp.push_back(static_cast<std::uint8_t>((v & 0x7F) | 0x80));
    out.insert(out.end(), tmp.rbegin(), tmp.rend());
}
void put32(Bytes& out, std::uint32_t v) { for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<std::uint8_t>(v >> s)); }

// A Standard MIDI File of `tracks` (each sorted stably by tick); `running` drops a repeated channel status byte.
Bytes smf(int format, const std::vector<Trk>& tracks, bool running = false, int ppq = 480) {
    Bytes out{'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, static_cast<std::uint8_t>(format), 0, static_cast<std::uint8_t>(tracks.size()),
              static_cast<std::uint8_t>(ppq >> 8), static_cast<std::uint8_t>(ppq & 0xFF)};
    for (Trk t : tracks) {
        std::stable_sort(t.events.begin(), t.events.end(), [](const Ev& x, const Ev& y) { return x.tick < y.tick; });
        Bytes body;
        std::int64_t at = 0;
        int status = -1;
        for (const Ev& e : t.events) {
            putVar(body, e.tick - at);
            at = e.tick;
            const bool channel = e.data[0] < 0xF0;
            if (channel && running && e.data[0] == status) body.insert(body.end(), e.data.begin() + 1, e.data.end());
            else body.insert(body.end(), e.data.begin(), e.data.end());
            status = channel ? e.data[0] : -1;
        }
        body.insert(body.end(), {0x00, 0xFF, 0x2F, 0x00});
        out.insert(out.end(), {'M', 'T', 'r', 'k'});
        put32(out, static_cast<std::uint32_t>(body.size()));
        out.insert(out.end(), body.begin(), body.end());
    }
    return out;
}

void note(Trk& t, int ch, int pitch, std::int64_t at, std::int64_t len, int vel = 90) {
    t.events.push_back({at, {static_cast<std::uint8_t>(0x90 | ch), static_cast<std::uint8_t>(pitch), static_cast<std::uint8_t>(vel)}});
    t.events.push_back({at + len, {static_cast<std::uint8_t>(0x80 | ch), static_cast<std::uint8_t>(pitch), 0}});
}

// The song every case starts from: a conductor (tempo, 4/4, C major, markers), "Piano" on channel 0 with a program, a
// sustain pedal at bar 5 and one note per bar for 8 bars, and "Bass" on channel 1 with a program and one note per bar.
struct Song {
    int format = 1;
    bool running = false;
    std::string pianoName = "Piano";
    bool bassFirst = false;
    bool markers = true;
    int keySharps = 0, metreNum = 4;
    int pitchShift = 0;  // added to the piano's bar-3 note only
    int transpose = 0;   // added to every piano note
    std::int64_t pedalAt = 4 * kBar;
    int bassProgram = 33;
    int tempo = 500000;
    std::string extraText;  // a plain text meta on the conductor (metadata)
};

Bytes build(const Song& s) {
    Trk conductor, piano, bass;
    conductor.events.push_back({0, metaRaw(0x51, {static_cast<std::uint8_t>(s.tempo >> 16), static_cast<std::uint8_t>(s.tempo >> 8), static_cast<std::uint8_t>(s.tempo)})});
    conductor.events.push_back({0, metaRaw(0x58, {static_cast<std::uint8_t>(s.metreNum), 2, 24, 8})});
    conductor.events.push_back({0, metaRaw(0x59, {static_cast<std::uint8_t>(s.keySharps), 0})});
    if (s.markers) {
        conductor.events.push_back({0, meta(0x06, "Verse")});
        conductor.events.push_back({4 * kBar, meta(0x06, "Chorus")});
    }
    if (!s.extraText.empty()) conductor.events.push_back({0, meta(0x01, s.extraText)});
    piano.events.push_back({0, meta(0x03, s.pianoName)});
    piano.events.push_back({0, {0xC0, 0}});
    piano.events.push_back({s.pedalAt, {0xB0, 64, 127}});
    piano.events.push_back({s.pedalAt + 960, {0xB0, 64, 0}});
    for (int b = 0; b < 8; ++b) note(piano, 0, 60 + b + s.transpose + (b == 2 ? s.pitchShift : 0), b * kBar, 960);
    bass.events.push_back({0, meta(0x03, "Bass")});
    bass.events.push_back({0, {0xC1, static_cast<std::uint8_t>(s.bassProgram)}});
    for (int b = 0; b < 8; ++b) note(bass, 1, 36, b * kBar, 1440, 100);
    if (s.format == 0) {
        Trk all;
        for (const Trk* t : {&conductor, s.bassFirst ? &bass : &piano, s.bassFirst ? &piano : &bass})
            all.events.insert(all.events.end(), t->events.begin(), t->events.end());
        // One track: the events of one tick now stand in another order than across the three tracks of format 1.
        std::stable_sort(all.events.begin(), all.events.end(), [](const Ev& x, const Ev& y) { return x.tick < y.tick; });
        return smf(0, {all}, s.running);
    }
    if (s.bassFirst) return smf(1, {conductor, bass, piano}, s.running);
    return smf(1, {conductor, piano, bass}, s.running);
}

doc::LayerReport compare(const Bytes& a, const Bytes& b) {
    auto da = doc::read(a);
    auto db = doc::read(b);
    if (!da || !db) {
        std::fprintf(stderr, "a fixture could not be read\n");
        return {};
    }
    return doc::layers(da.value(), db.value(), a == b);
}
std::size_t count(const doc::LayerReport& r, const char* layer) { return r.layer(layer).changes.size(); }
std::size_t heard(const doc::LayerReport& r) { return count(r, "notes") + count(r, "timing") + count(r, "programs") + count(r, "controllers"); }
void show(const doc::LayerReport& r) { std::printf("%s\n", doc::layersJson(r).dump().c_str()); }

int run(const std::string& c) {
    const Song base;
    const Bytes a = build(base);
    if (c == "ac01_rename") {  // CX007-0023: a rename and another track order, equal notes
        Song s;
        s.pianoName = "Keys";
        s.bassFirst = true;
        const auto r = compare(a, build(s));
        show(r);
        CHECK(r.layerOutcome == "metadata_only" && heard(r) == 0 && count(r, "notation") == 0);
        CHECK(count(r, "metadata") == 2);  // the rename Piano -> Keys and the order of the tracks
        for (const auto& ch : r.layer("metadata").changes) CHECK(ch.bar == 0 && ch.beat == 0);  // scope file
        CHECK(!r.bytesIdentical);
    } else if (c == "ac02_key_metre") {  // CX007-0221: key and metre changed in metadata, the same notes
        Song s;
        s.keySharps = 2;
        s.metreNum = 3;  // 3/4 from tick 0: the same note ticks
        const auto r = compare(a, build(s));
        show(r);
        CHECK(r.layerOutcome == "structure_only" && heard(r) == 0 && count(r, "notation") == 2);
        for (const auto& ch : r.layer("notation").changes) CHECK(ch.kind == "changed" && ch.bar == 1 && ch.beat == 1);
    } else if (c == "ac02_pitch") {  // the same comparison of one pitch change
        Song s;
        s.pitchShift = 1;
        const auto r = compare(a, build(s));
        CHECK(r.layerOutcome == "sounding" && count(r, "metadata") == 0 && count(r, "notation") == 0);
        CHECK(count(r, "notes") == 2);  // FR-004: a pitch change is one lost and one added note
        for (const auto& ch : r.layer("notes").changes) CHECK(ch.bar == 3 && ch.beat == 1);
    } else if (c == "ac03_markers_lost") {  // CX008-0107: a round trip that loses only the section markers
        Song s;
        s.markers = false;
        const auto r = compare(a, build(s));
        show(r);
        CHECK(r.layerOutcome == "structure_only" && heard(r) == 0 && count(r, "notation") == 2);
        for (const auto& ch : r.layer("notation").changes) CHECK(ch.kind == "lost");
        CHECK(r.layer("notation").changes[1].bar == 5);
    } else if (c == "ac03_program") {  // a program rewrite is a sound change that names the channel and both programs
        Song s;
        s.bassProgram = 34;
        const auto r = compare(a, build(s));
        show(r);
        CHECK(r.layerOutcome == "sounding" && count(r, "programs") == 1 && count(r, "notes") == 0);
        const auto& ch = r.layer("programs").changes[0];
        CHECK(ch.kind == "changed" && ch.channel == 1 && ch.a.dump() == "[0,\"ctl\",193,\"21\"]" && ch.b.dump() == "[0,\"ctl\",193,\"22\"]");
    } else if (c == "ac04_heard_seen") {  // CX011-0006: every layer named heard or seen, with bar and beat
        Song s;
        s.pianoName = "Keys";
        s.keySharps = 1;
        s.pitchShift = 2;
        s.tempo = 400000;
        s.bassProgram = 40;
        s.pedalAt = 5 * kBar;
        const auto r = compare(a, build(s));
        show(r);
        for (const char* seen : {"metadata", "notation"}) CHECK(!r.layer(seen).heard && count(r, seen) > 0);
        for (const char* h : {"notes", "timing", "programs", "controllers"}) CHECK(r.layer(h).heard && count(r, h) > 0);
        for (const char* l : {"notation", "notes", "timing", "programs", "controllers"})
            for (const auto& ch : r.layer(l).changes) CHECK(ch.bar >= 1 && ch.beat >= 1);
        const auto j = doc::layersJson(r);
        CHECK(j["schema"].asString() == doc::kSmfLayersSchema && j["layers"]["metadata"]["heard"].asBool(true) == false &&
              j["layers"]["controllers"]["heard"].asBool(false) && j["layers"]["notes"]["count"].asInt() == 2);
    } else if (c == "ac05_reencoded") {  // CX015-0046: changed bytes, no changed notes (format 0 with running status)
        Song s;
        s.format = 0;
        s.running = true;
        const Bytes b = build(s);
        const auto r = compare(a, b);
        show(r);
        CHECK(a != b && !r.bytesIdentical && r.layerOutcome == "identical");
        for (const char* l : {"metadata", "notation", "notes", "timing", "programs", "controllers"}) CHECK(count(r, l) == 0);
    } else if (c == "ac07_metadata_hash") {  // CX015-0155: a hash mismatch caused by a text meta is not a note change
        Song s;
        s.extraText = "exported again";
        const Bytes b = build(s);
        const auto r = compare(a, b);
        CHECK(a != b && r.layerOutcome == "metadata_only" && count(r, "notes") == 0 && count(r, "metadata") == 1);
    } else if (c == "ac08_pedal") {  // CX015-0417: only the sustain pedal moved from bar 5 to bar 6
        Song s;
        s.pedalAt = 5 * kBar;
        const auto r = compare(a, build(s));
        show(r);
        CHECK(r.layerOutcome == "sounding" && count(r, "notes") == 0 && count(r, "controllers") == 4);  // the move: pedal down and up lost at bar 5, added at bar 6
        std::vector<int> bars;
        for (const auto& ch : r.layer("controllers").changes) bars.push_back(ch.bar);
        CHECK(std::find(bars.begin(), bars.end(), 5) != bars.end() && std::find(bars.begin(), bars.end(), 6) != bars.end());
    } else if (c == "ac08_transpose") {  // the whole piano up 2 semitones
        Song s;
        s.transpose = 2;
        const auto r = compare(a, build(s));
        CHECK(r.layerOutcome == "sounding" && count(r, "controllers") == 0 && count(r, "notes") == 16);  // 8 lost, 8 added
    } else if (c == "ac09_reencoded_program") {  // CX016-0039: re-encoded equal files compare equal; a silent program change is shown
        Song s;
        s.format = 0;
        s.running = true;
        CHECK(compare(a, build(s)).layerOutcome == "identical");
        s.bassProgram = 0;
        const auto r = compare(a, build(s));
        CHECK(r.layerOutcome == "sounding" && count(r, "programs") == 1 && count(r, "notes") == 0);
    } else if (c == "ac10_separate") {  // CX016-0082: note, timing and program meaning counted apart
        Song s;
        s.pitchShift = 1;
        s.tempo = 600000;
        s.bassProgram = 35;
        const auto r = compare(a, build(s));
        show(r);
        CHECK(count(r, "notes") == 2 && count(r, "timing") == 1 && count(r, "programs") == 1 && count(r, "controllers") == 0);
    } else if (c == "note_length_velocity") {  // FR-004: length alone, velocity alone, both on different notes
        const auto song = [](std::int64_t length, int velocity) {
            Trk piano;
            note(piano, 0, 60, 0, 960);
            note(piano, 0, 62, 2 * kBar + 480, length);
            note(piano, 0, 64, 5 * kBar, 960, velocity);
            return smf(1, {piano});
        };
        const Bytes plain = song(960, 90);
        const auto shorter = compare(plain, song(480, 90));
        show(shorter);
        CHECK(shorter.layerOutcome == "sounding" && count(shorter, "notes") == 1 && heard(shorter) == 1);
        const auto& l = shorter.layer("notes").changes[0];
        CHECK(l.kind == "changed" && l.channel == 0 && l.tick == 2 * kBar + 480 && l.bar == 3 && l.beat == 2);
        CHECK(l.a.dump() == "[0,62,4320,960,90]" && l.b.dump() == "[0,62,4320,480,90]");  // channel, pitch, start, length, velocity
        const auto softer = compare(plain, song(960, 60));
        CHECK(softer.layerOutcome == "sounding" && count(softer, "notes") == 1 && heard(softer) == 1);
        const auto& v = softer.layer("notes").changes[0];
        CHECK(v.kind == "changed" && v.bar == 6 && v.beat == 1);
        CHECK(v.a.dump() == "[0,64,9600,960,90]" && v.b.dump() == "[0,64,9600,960,60]");
        const auto two = compare(plain, song(480, 60));
        CHECK(count(two, "notes") == 2 && two.layer("notes").changes[0].tick < two.layer("notes").changes[1].tick);  // in tick order
        for (const auto& ch : two.layer("notes").changes) CHECK(ch.kind == "changed");
    } else if (c == "edge_ppq") {  // B's ticks are scaled to A's PPQ
        const auto song = [](int ppq, std::int64_t at, std::int64_t length, int pitch) {
            Trk piano;
            note(piano, 0, pitch, at, length);
            return smf(1, {piano}, false, ppq);
        };
        CHECK(compare(song(480, 1920, 480, 60), song(960, 3840, 960, 60)).layerOutcome == "identical");
        const auto r = compare(song(480, 240, 480, 60), song(320, 161, 320, 62));  // 161 * 480 / 320 = 241.5
        show(r);
        CHECK(r.layerOutcome == "sounding" && count(r, "notes") == 2);
        for (const auto& ch : r.layer("notes").changes) {
            if (ch.kind == "lost") CHECK(ch.exact && ch.tick == 240);
            else CHECK(ch.kind == "added" && !ch.exact && ch.tick == 241);
        }
    } else if (c == "edge_marks_sysex") {  // song marks carry the plan (seen); a SysEx can change a synthesizer (heard)
        for (const char* mark : {"mg:chord 0 C major", "mg:role lead", "mg:key C major", "mg:section 0 4 verse", "mg:motif A", "mg:motif_note 1", "mg:declare x"}) {
            Song s;
            s.extraText = mark;
            const auto r = compare(a, build(s));
            CHECK(r.layerOutcome == "structure_only" && count(r, "notation") == 1 && count(r, "metadata") == 0 && heard(r) == 0);
        }
        const auto song = [](bool sysex) {
            Trk piano;
            if (sysex) piano.events.push_back({kBar, {0xF0, 5, 0x7E, 0x7F, 0x09, 0x01, 0xF7}});
            note(piano, 0, 60, 0, 960);
            return smf(1, {piano});
        };
        const auto r = compare(song(false), song(true));
        show(r);
        CHECK(r.layerOutcome == "sounding" && count(r, "controllers") == 1 && heard(r) == 1);
        const auto& ch = r.layer("controllers").changes[0];
        CHECK(ch.kind == "added" && ch.channel == -1 && ch.bar == 2 && ch.beat == 1);
        // A mark that only one file has: seen, never "metadata_only".
        Song marked;
        marked.extraText = "mg:section 0 4 verse";
        CHECK(compare(build(marked), a).layerOutcome == "structure_only");
        // What the report does not compare is said in the reply.
        const auto j = doc::layersJson(compare(a, a));
        CHECK(j["not_compared"].dump() == "[\"release_velocity\",\"end_of_track\",\"time_signature_clocks\",\"unmatched_note_off\",\"note_off_order\"]");
    } else if (c == "order_in_tick") {  // FR-004b: the order within one tick, one track and one channel
        // The channel events of one tick of one track in this order; a note at tick 0 and one in bar 2.
        const auto song = [](const std::vector<Bytes>& atTick, std::int64_t tick = kBar) {
            Trk piano;
            note(piano, 0, 60, 0, 960);
            for (const Bytes& b : atTick) piano.events.push_back({tick, b});
            piano.events.push_back({kBar + 960, {0x80, 62, 0}});
            return smf(1, {piano});
        };
        const Bytes on{0x90, 62, 90}, bank{0xB0, 0, 1}, program{0xC0, 5}, low{0xB0, 7, 0}, high{0xB0, 7, 100};
        const Bytes rpnHigh{0xB0, 101, 0}, rpnLow{0xB0, 100, 0}, tune{0xB0, 100, 1}, range{0xB0, 6, 12}, reset{0xB0, 121, 0}, bend{0xE0, 0, 80};
        struct Case { const char* name; std::vector<Bytes> a, b; const char* layer; };  // layer "": nothing in force differs
        const std::vector<Case> cases = {
            {"the bank after its program", {bank, program, on}, {program, bank, on}, "programs"},
            {"two volumes", {low, high, on}, {high, low, on}, "controllers"},
            {"the program after the note", {program, on}, {on, program}, "programs"},
            {"the volume after the note", {low, on}, {on, low}, "controllers"},
            {"a reset after the bend", {reset, bend, on}, {bend, reset, on}, "controllers"},
            {"a pitch bend range on another parameter", {rpnHigh, rpnLow, range, tune, on}, {rpnHigh, rpnLow, tune, range, on}, "controllers"},
            {"a program and a volume", {program, high, on}, {high, program, on}, ""},
            {"a selected parameter before the note", {rpnHigh, rpnLow, on}, {rpnHigh, on, rpnLow}, ""},
        };
        for (const Case& k : cases) {
            for (const bool swapped : {false, true}) {
                const auto r = swapped ? compare(song(k.b), song(k.a)) : compare(song(k.a), song(k.b));
                const std::string layer = k.layer;
                if (layer.empty() ? r.layerOutcome != "identical" : r.layerOutcome != "sounding" || heard(r) != 1 || count(r, k.layer) != 1) {
                    std::fprintf(stderr, "%s%s: %s\n", k.name, swapped ? " (swapped)" : "", doc::layersJson(r).dump().c_str());
                    return 1;
                }
                CHECK(r.orderUnknown.empty());
                if (layer.empty()) continue;
                const auto& ch = r.layer(k.layer).changes[0];
                CHECK(ch.kind == "changed" && ch.channel == 0 && ch.tick == kBar && ch.bar == 2 && ch.beat == 1);
                CHECK(ch.a.size() == k.a.size() && ch.b.size() == k.b.size() && ch.a.dump() != ch.b.dump());  // the tick in both orders
            }
        }
        // A bank after the last program waits for the next one: the value after the tick differs, with no note there.
        CHECK(compare(song({bank, program}), song({program, bank})).layerOutcome == "sounding");
        // An added event is listed as itself, and not once more as an order.
        const auto added = compare(song({program, on}), song({bank, program, on}));
        CHECK(count(added, "programs") == 1 && added.layer("programs").changes[0].kind == "added" && heard(added) == 1);
        // A note that only one file has does not hide the swapped bank.
        const auto both = compare(song({bank, program, on}), song({program, bank, on, {0x90, 65, 90}, {0x80, 65, 0}}));
        CHECK(count(both, "programs") == 1 && count(both, "notes") >= 1);
        // Two channels in one track: their order against each other is free.
        const auto two = [](bool pianoFirst) {
            Trk t;
            const Bytes piano{0xC0, 5}, bass{0xC1, 33};
            t.events.push_back({0, pianoFirst ? piano : bass});
            t.events.push_back({0, pianoFirst ? bass : piano});
            note(t, 0, 60, 0, 960);
            note(t, 1, 36, 0, 960);
            return smf(1, {t});
        };
        CHECK(compare(two(true), two(false)).layerOutcome == "identical");
        // Not compared, and named in the same answer: a note-off against a note-on of another key (heard on a mono sound only).
        const auto legato = [](bool offFirst) {
            Trk t;
            const Ev off{kBar, {0x80, 60, 0}}, next{kBar, {0x90, 62, 90}};
            t.events = {{0, {0x90, 60, 90}}, offFirst ? off : next, offFirst ? next : off, {2 * kBar, {0x80, 62, 0}}};
            return smf(1, {t});
        };
        CHECK(legato(true) != legato(false));
        const auto free = compare(legato(true), legato(false));
        CHECK(free.layerOutcome == "identical" && doc::layersJson(free)["not_compared"].dump().find("\"note_off_order\"") != std::string::npos);
    } else if (c == "note_off_order") {  // ruling 452: a note-off against the same key and against the pedals
        const auto song = [](const std::vector<Bytes>& atTick) {
            Trk t;
            t.events.push_back({0, {0x90, 60, 90}});
            for (const Bytes& b : atTick) t.events.push_back({480, b});
            t.events.push_back({960, {0x80, 60, 0}});
            return smf(1, {t});
        };
        const Bytes off{0x80, 60, 0}, again{0x90, 60, 90}, sustain{0xB0, 64, 127}, sostenuto{0xB0, 66, 127}, other{0xB0, 7, 100};
        struct Case { std::vector<Bytes> a, b; const char* layer; };
        for (const Case& k : {Case{{off, again}, {again, off}, "notes"}, Case{{sustain, off}, {off, sustain}, "controllers"},
                              Case{{sostenuto, off}, {off, sostenuto}, "controllers"}, Case{{other, off}, {off, other}, ""}}) {
            for (const bool swapped : {false, true}) {
                const auto r = swapped ? compare(song(k.b), song(k.a)) : compare(song(k.a), song(k.b));
                show(r);
                const std::string layer = k.layer;
                if (layer.empty()) {
                    CHECK(r.layerOutcome == "identical");
                    continue;
                }
                CHECK(r.layerOutcome == "sounding" && heard(r) == 1 && count(r, k.layer) == 1 && r.orderUnknown.empty());
                const auto& ch = r.layer(k.layer).changes[0];
                CHECK(ch.kind == "changed" && ch.tick == 480 && ch.a.size() == 2 && ch.b.size() == 2 && ch.a.dump() != ch.b.dump());
            }
        }
        // A note that only ends earlier, exactly where the same key starts again, is one changed note and no changed order.
        const auto two = [](std::int64_t end) {
            Trk t;
            t.events = {{0, {0x90, 60, 90}}, {end, {0x80, 60, 0}}, {480, {0x90, 60, 90}}, {960, {0x80, 60, 0}}};
            return smf(1, {t});
        };
        CHECK(count(compare(two(400), two(480)), "notes") == 1);
    } else if (c == "sysex_order") {  // ruling 452: another order of SysEx is noticed and never called identical
        const auto song = [](const std::vector<Bytes>& atTick) {
            Trk t;
            for (const Bytes& b : atTick) t.events.push_back({kBar, b});
            note(t, 0, 60, 2 * kBar, 960);
            return smf(1, {t});
        };
        const Bytes gmOn{0xF0, 5, 0x7E, 0x7F, 0x09, 0x01, 0xF7}, volume{0xF0, 7, 0x7F, 0x7F, 0x04, 0x01, 0x00, 0x40, 0xF7}, program{0xC0, 5};
        for (const auto& [x, y] : {std::pair{song({gmOn, volume}), song({volume, gmOn})}, std::pair{song({gmOn, program}), song({program, gmOn})}}) {
            const auto r = compare(x, y);
            show(r);
            CHECK(r.layerOutcome == "order_unknown" && heard(r) == 0 && r.orderUnknown.size() == 1);
            CHECK(r.orderUnknown[0].channel == -1 && r.orderUnknown[0].tick == kBar && r.orderUnknown[0].bar == 2);
        }
        CHECK(compare(song({gmOn, volume, program}), song({gmOn, volume, program})).layerOutcome == "identical");
        CHECK(compare(song({gmOn, gmOn, program}), song({gmOn, gmOn, program})).orderUnknown.empty());
        // SysEx in one track, a program in another (a GM reset before the programs): only the same tracks in the same order are identical.
        Trk first, second;
        first.events = {{0, gmOn}};
        second.events = {{0, program}};
        note(second, 0, 60, 0, 960);
        const Bytes apart = smf(1, {first, second});
        CHECK(compare(apart, smf(1, {first, second})).layerOutcome == "identical");
        for (const bool sysexFirst : {true, false}) {
            Trk one = sysexFirst ? first : second;
            const Trk& rest = sysexFirst ? second : first;
            one.events.insert(one.events.begin() + 1, rest.events.begin(), rest.events.begin() + 1);
            one.events.insert(one.events.end(), second.events.begin() + (sysexFirst ? 1 : static_cast<std::ptrdiff_t>(second.events.size())), second.events.end());
            const auto r = compare(apart, smf(0, {one}));
            show(r);
            CHECK(r.layerOutcome == "order_unknown" && r.orderUnknown.size() == 1 && r.orderUnknown[0].channel == -1);
        }
        CHECK(compare(apart, smf(1, {second, first})).layerOutcome == "order_unknown");
        // A heard change goes before an unknown order.
        CHECK(compare(song({gmOn, volume}), song({volume, gmOn, program})).layerOutcome == "sounding");
    } else if (c == "order_unknown") {  // FR-004b: one channel in two tracks on one tick has no defined order
        const auto song = [](bool programsFirst, int format) {
            Trk notes, programs;
            note(notes, 0, 60, kBar, 960);
            programs.events.push_back({kBar, {0xC0, 5}});
            if (format == 0) {
                Trk all = programsFirst ? programs : notes;
                const Trk& rest = programsFirst ? notes : programs;
                all.events.insert(all.events.end(), rest.events.begin(), rest.events.end());
                return smf(0, {all});
            }
            return programsFirst ? smf(1, {programs, notes}) : smf(1, {notes, programs});
        };
        const auto same = compare(song(true, 1), song(true, 1));
        CHECK(same.layerOutcome == "identical" && same.orderUnknown.empty());
        for (const auto& r : {compare(song(true, 1), song(false, 1)), compare(song(true, 1), song(false, 0)), compare(song(false, 0), song(true, 1))}) {
            show(r);
            CHECK(r.layerOutcome == "order_unknown" && heard(r) == 0 && r.orderUnknown.size() == 1);
            CHECK(r.orderUnknown[0].channel == 0 && r.orderUnknown[0].tick == kBar && r.orderUnknown[0].bar == 2 && r.orderUnknown[0].beat == 1);
            CHECK(doc::layersJson(r)["order_unknown"].size() == 1);
        }
        // Two tracks that set the same program: every order gives the same sound, so the copy in one track is identical.
        const auto twoHands = [](int format, int leftProgram) {
            Trk right, left;
            right.events.push_back({0, {0xC0, 5}});
            left.events.push_back({0, {0xC0, static_cast<std::uint8_t>(leftProgram)}});
            note(right, 0, 72, 0, 960);
            note(left, 0, 48, 0, 960);
            if (format == 1) return smf(1, {right, left});
            right.events.insert(right.events.end(), left.events.begin(), left.events.end());
            return smf(0, {right});
        };
        CHECK(compare(twoHands(1, 5), twoHands(0, 5)).layerOutcome == "identical");
        // Bank 1, program 5 in one track; bank 2, bank 1 in the other. Both orders of the tracks give program 5 of bank 1, a mixed
        // order gives bank 2: a copy in one track is never called identical, in whatever order it stands.
        {
            const Ev bank1{0, {0xB0, 0, 1}}, bank2{0, {0xB0, 0, 2}}, program{0, {0xC0, 5}};
            Trk x, y;
            x.events = {bank1, program};
            y.events = {bank2, bank1};
            const Bytes both = smf(1, {x, y});
            for (const std::vector<Ev>& order : {std::vector<Ev>{bank1, program, bank2, bank1}, {bank2, bank1, bank1, program}, {bank1, bank2, program, bank1}}) {
                Trk one;
                one.events = order;
                const auto r = compare(both, smf(0, {one}));
                show(r);
                CHECK(r.layerOutcome == "order_unknown" && r.orderUnknown.size() == 1);
            }
            CHECK(compare(both, smf(1, {x, y})).layerOutcome == "identical");
        }
        CHECK(compare(twoHands(1, 6), twoHands(0, 6)).layerOutcome == "order_unknown");  // the last program wins, and which is last is open
        // Both files of format 0: the order is defined, and it differs.
        const auto defined = compare(song(true, 0), song(false, 0));
        CHECK(defined.layerOutcome == "sounding" && count(defined, "programs") == 1 && defined.orderUnknown.empty());
    } else if (c == "order_no_conflict") {  // ruling 453: tracks that don't conflict on a tick have a free order
        // One track per part on one channel, and the same events in one track, the last part first.
        const auto agree = [](const std::vector<Trk>& parts) {
            Trk one;
            for (auto p = parts.rbegin(); p != parts.rend(); ++p) one.events.insert(one.events.end(), p->events.begin(), p->events.end());
            std::stable_sort(one.events.begin(), one.events.end(), [](const Ev& a, const Ev& b) { return a.tick < b.tick; });
            const auto r = compare(smf(1, parts), smf(0, {one}));
            show(r);
            return r.layerOutcome == "identical" && r.orderUnknown.empty() && compare(smf(0, {one}), smf(1, parts)).layerOutcome == "identical";
        };
        // Drums split over tracks: every hit ends where the next one starts.
        std::vector<Trk> drums(3);
        const int pitches[] = {36, 38, 42};
        for (int part = 0; part < 3; ++part)
            for (int hit = 0; hit < 8; ++hit) note(drums[static_cast<std::size_t>(part)], 9, pitches[part], hit * 240, 240);
        CHECK(agree(drums));
        // Six tracks that share a tick, a channel and nothing else.
        std::vector<Trk> six(6);
        for (int part = 0; part < 6; ++part) note(six[static_cast<std::size_t>(part)], 0, 48 + 3 * part, 0, 960);
        CHECK(agree(six));
        // One pedal in two tracks: the same value before the notes of each.
        std::vector<Trk> hands(2);
        for (int part = 0; part < 2; ++part) {
            hands[static_cast<std::size_t>(part)].events.push_back({0, {0xB0, 64, 127}});
            note(hands[static_cast<std::size_t>(part)], 0, 48 + 24 * part, 0, 960);
        }
        CHECK(agree(hands));
        // One conflict of each kind: the same parts are not called identical to the copy.
        const Ev on60{480, {0x90, 60, 90}}, off60{480, {0x80, 60, 0}}, on72{480, {0x90, 72, 90}}, pedal{480, {0xB0, 64, 127}}, soft{480, {0xB0, 7, 20}},
            loud{480, {0xB0, 7, 100}}, reset{480, {0xB0, 121, 0}}, entry{480, {0xB0, 6, 2}}, number{480, {0xB0, 100, 0}}, louder60{480, {0x90, 60, 99}};
        for (const auto& [x, y] : {std::pair{soft, loud}, std::pair{pedal, on72}, std::pair{pedal, off60}, std::pair{number, entry}, std::pair{on60, off60},
                                   std::pair{on60, louder60}, std::pair{reset, on72}}) {
            std::vector<Trk> two(2);
            two[0].events = {{0, {0x90, 60, 90}}, x};
            two[1].events = {{0, {0x90, 50, 90}}, y};
            Trk one;
            one.events = {two[1].events[0], two[0].events[0], y, x};
            const auto r = compare(smf(1, two), smf(0, {one}));
            show(r);
            CHECK(r.orderUnknown.size() == 1 && r.orderUnknown[0].channel == 0);
        }
    } else if (c == "order_rules") {  // ruling 453, the points that no other case tells apart: each line names its own rule
        int missed = 0;
        const auto say = [&](const std::string& what, bool ok) {
            std::printf("%s %s\n", ok ? "ok" : "MISSED", what.c_str());
            missed += ok ? 0 : 1;
        };
        // Two tracks with one event each on tick 480, against both orders in one track. In conflict neither copy is identical.
        const auto conflicts = [&](const std::string& what, const Bytes& x, const Bytes& y) {
            std::vector<Trk> two(2);
            two[0].events = {{0, {0x90, 50, 90}}, {480, x}};
            two[1].events = {{0, {0x90, 60, 90}}, {480, y}};  // the note that a note-off of 60 ends
            for (const bool swapped : {false, true}) {
                Trk one;
                one.events = {two[0].events[0], two[1].events[0], {480, swapped ? y : x}, {480, swapped ? x : y}};
                const auto r = compare(smf(1, two), smf(0, {one}));
                say(what + (swapped ? ", swapped" : ""), r.layerOutcome == "order_unknown" && r.orderUnknown.size() == 1 && r.orderUnknown[0].channel == 0);
            }
            say(what + ", same tracks", compare(smf(1, two), smf(1, two)).layerOutcome == "identical");
        };
        // b: no value is set twice here, so only the reading makes the conflict.
        conflicts("b: a program reads bank 0", {0xB0, 0, 1}, {0xC0, 5});
        conflicts("b: a program reads bank 32", {0xB0, 32, 1}, {0xC0, 5});
        conflicts("b: a note-off reads controller 66", {0xB0, 66, 127}, {0x80, 60, 0});
        // d: the other event is a volume, which no other rule ties to these controllers. 121 stands here too: against a note-on, rule b
        // would find it as well.
        for (const int number : {96, 97, 120, 121, 122, 123, 124, 125, 126, 127})
            conflicts("d: controller " + std::to_string(number), {0xB0, static_cast<std::uint8_t>(number), 0}, {0xB0, 7, 100});
        // c, the exception: equal note-ons, or note-offs only, are free.
        const auto free = [&](const std::string& what, const Trk& x, const Trk& y) {
            for (const bool swapped : {false, true}) {
                Trk one = swapped ? y : x;
                const Trk& rest = swapped ? x : y;
                one.events.insert(one.events.end(), rest.events.begin(), rest.events.end());
                const auto r = compare(smf(1, {x, y}), smf(0, {one}));
                say(what + (swapped ? ", swapped" : ""), r.layerOutcome == "identical" && r.orderUnknown.empty());
            }
        };
        Trk half, whole, late, louder;
        note(half, 0, 60, 0, 480);
        note(whole, 0, 60, 0, 960);
        note(late, 0, 60, 240, 720);
        note(louder, 0, 60, 0, 480, 99);
        free("c: two equal note-ons", half, whole);
        free("c: two note-offs", whole, late);
        {
            Trk one = louder;
            one.events.insert(one.events.end(), whole.events.begin(), whole.events.end());
            say("c: two note-ons of other velocities", !compare(smf(1, {louder, whole}), smf(0, {one})).orderUnknown.empty());
        }
        // SysEx against SysEx of another track, with no channel event on the tick.
        const Bytes gmOn{0xF0, 5, 0x7E, 0x7F, 0x09, 0x01, 0xF7}, volume{0xF0, 7, 0x7F, 0x7F, 0x04, 0x01, 0x00, 0x40, 0xF7};
        Trk resets, volumes;
        resets.events = {{0, gmOn}};
        volumes.events = {{0, volume}};
        note(volumes, 0, 60, kBar, 960);
        const Bytes apart = smf(1, {resets, volumes});
        for (const bool swapped : {false, true}) {
            Trk one;
            one.events = {{0, swapped ? volume : gmOn}, {0, swapped ? gmOn : volume}, volumes.events[1], volumes.events[2]};
            const auto r = compare(apart, smf(0, {one}));
            say(std::string("SysEx against SysEx of another track") + (swapped ? ", swapped" : ""),
                r.layerOutcome == "order_unknown" && r.orderUnknown.size() == 1 && r.orderUnknown[0].channel == -1);
        }
        say("SysEx against SysEx, same tracks", compare(apart, smf(1, {resets, volumes})).layerOutcome == "identical");
        // The SysEx and every event of its tick in one track: format 0 and format 1 are the same song (FR-004e).
        Trk conductor, part;
        conductor.events = {{0, metaRaw(0x51, {0x07, 0xA1, 0x20})}};
        part.events = {{0, gmOn}, {0, {0xC0, 5}}, {0, volume}};
        note(part, 0, 60, 0, 960);
        Trk joined = conductor;
        joined.events.insert(joined.events.end(), part.events.begin(), part.events.end());
        for (const bool swapped : {false, true}) {
            const Bytes one = smf(0, {joined}), two = smf(1, {conductor, part});
            const auto r = swapped ? compare(two, one) : compare(one, two);
            say("SysEx and its events in one track, format 0 against 1", r.layerOutcome == "identical" && r.orderUnknown.empty() && !r.bytesIdentical);
        }
        CHECK(missed == 0);
    } else if (c == "hanging_note") {  // FR-004c: a note-on without a note-off is heard
        const auto song = [](int open, int velocity = 80) {
            Trk piano;
            note(piano, 0, 60, 0, 960);
            for (int i = 0; i < open; ++i) piano.events.push_back({kBar, {0x90, 67, static_cast<std::uint8_t>(velocity)}});
            return smf(1, {piano});
        };
        const auto r = compare(song(0), song(1));
        show(r);
        CHECK(r.layerOutcome == "sounding" && count(r, "notes") == 1 && heard(r) == 1);
        const auto& ch = r.layer("notes").changes[0];
        CHECK(ch.kind == "added" && ch.bar == 2 && ch.beat == 1 && ch.b.dump() == "[0,67,1920,null,80]");
        CHECK(compare(song(1), song(0)).layer("notes").changes.at(0).kind == "lost");
        CHECK(compare(song(1), song(1)).layerOutcome == "identical" && compare(song(1), song(2)).layerOutcome == "sounding");
        CHECK(compare(song(1), song(1, 81)).layer("notes").changes.at(0).kind == "changed");
    } else if (c == "edge_ppq_fraction") {  // FR-004d: ticks as exact fractions, the same answer both ways
        const auto song = [](int ppq, std::int64_t at, std::int64_t length) {
            Trk piano;
            piano.events.push_back({at, {0xB0, 64, 127}});
            note(piano, 0, 60, at, length);
            return smf(1, {piano}, false, ppq);
        };
        for (const bool swapped : {false, true}) {
            const Bytes coarse = song(480, 1920, 480), fine = song(960, 3841, 960);
            const auto r = swapped ? compare(fine, coarse) : compare(coarse, fine);
            show(r);
            CHECK(r.layerOutcome == "sounding" && count(r, "notes") == 2 && count(r, "controllers") == 2);
            for (const char* l : {"notes", "controllers"}) {
                const auto& ch = r.layer(l).changes;
                CHECK(ch[0].kind != ch[1].kind && (ch[0].kind == "lost" || ch[1].kind == "lost"));
                for (const auto& x : ch) CHECK(x.exact == (swapped || x.kind == "lost"));  // half a tick only fits the finer file
            }
            // Half a tick more in the length alone is a changed note.
            const Bytes longer = song(960, 3840, 961);
            const auto len = swapped ? compare(longer, coarse) : compare(coarse, longer);
            CHECK(count(len, "notes") == 1 && heard(len) == 1 && len.layer("notes").changes[0].kind == "changed");
            CHECK(len.layer("notes").changes[0].exact == swapped);
            CHECK(compare(coarse, song(960, 3840, 960)).layerOutcome == "identical" && compare(song(960, 3840, 960), coarse).layerOutcome == "identical");
        }
    } else {
        std::fprintf(stderr, "unknown case %s\n", c.c_str());
        return 2;
    }
    // The same files compared with themselves are identical.
    const auto self = compare(a, a);
    CHECK(self.layerOutcome == "identical" && self.bytesIdentical);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(smf_layers_check, int argc, char** argv) {
    const std::string c = argc > 1 ? argv[1] : "";
    if (c == "files" && argc == 3) {  // cli.r7_smf L3: bank 1, program 5 beside bank 2, bank 1, in two tracks and in one
        const Ev bank1{0, {0xB0, 0, 1}}, bank2{0, {0xB0, 0, 2}}, program{0, {0xC0, 5}};
        Trk x, y, one;
        x.events = {bank1, program};
        y.events = {bank2, bank1};
        one.events = {bank1, program, bank2, bank1};
        note(y, 0, 60, 480, 480);
        note(one, 0, 60, 480, 480);
        for (const auto& [name, bytes] : {std::pair{"two-tracks.mid", smf(1, {x, y})}, std::pair{"one-track.mid", smf(0, {one})}}) {
            std::ofstream f(mg::pathFromUtf8(argv[2]) / name, std::ios::binary);
            f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            if (!f) return 1;
        }
        std::printf("smf_layers_check: OK files\n");
        return 0;
    }
    if (int rc = run(c)) return rc;
    std::printf("smf_layers_check: OK %s\n", c.c_str());
    return 0;
}
