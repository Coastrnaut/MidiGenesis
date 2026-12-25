// MG-2722 (backlog.r8_449.ac03..ac06, extends MG-830): ac05 builds two import warnings, import.key_untrusted (a C major
// signature at tick 0 the notes do not bear out, often a DAW default) and import.duplicate_note, beside the existing
// zero-length and unmatched-note reports; the song is imported as before. ac03, ac04 and ac06 prove what exists: the
// song.mid export report names a mode written as its parent signature (MG-648/MG-830), the bundle MIDI and score carry
// the AI provenance mark (MG-1225, read back with MG-2723's reader), and plan marks keep the plan fields (MG-2723). Each
// case has a planted contrast. ac01 and ac02 (lock identity on reimport, merge report) are in the proposed split.
// Qt-free (mg_core only), offline, synthetic fixtures. Usage: mg2722_import_trust_check ac03|ac04|ac05|ac06.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

constexpr Tick B = 1920;

std::vector<std::uint8_t> readBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
fs::path freshWork(const char* name) {
    const fs::path w = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(w, ec);
    fs::create_directories(w);
    return w;
}
exporter::BundleOptions quiet() {
    exporter::BundleOptions o;
    o.renderAudio = false;
    o.includeVariations = false;
    return o;
}

midi::RawEvent channel(Tick tick, std::uint8_t status, std::uint8_t a, std::uint8_t b) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = status;
    e.data = {a, b};
    return e;
}
midi::RawEvent meta(Tick tick, std::uint8_t type, std::vector<std::uint8_t> data) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = type;
    e.data = std::move(data);
    return e;
}
midi::RawEvent textEvent(Tick tick, const std::string& s) { return meta(tick, 0x01, std::vector<std::uint8_t>(s.begin(), s.end())); }

// A one-track file: optional C major signature and optional extra meta at tick 0, then the events in the order given.
midi::SmfFile file(bool cMajorSignature, const std::vector<midi::RawEvent>& extraMeta, std::vector<midi::RawEvent> events) {
    midi::SmfFile f;
    f.format = 1;
    f.division = 480;
    midi::RawTrack t;
    if (cMajorSignature) t.events.push_back(meta(0, 0x59, {0, 0}));
    for (const auto& e : extraMeta) t.events.push_back(e);
    std::stable_sort(events.begin(), events.end(), [](const midi::RawEvent& a, const midi::RawEvent& b) { return a.tick < b.tick; });
    Tick end = 0;
    for (const auto& e : events) {
        t.events.push_back(e);
        end = std::max(end, e.tick);
    }
    t.events.push_back(meta(end, 0x2F, {}));
    f.tracks.push_back(t);
    return f;
}

// `count` quarter notes cycling through the pitches, each note-off before the next note-on.
std::vector<midi::RawEvent> tune(const std::vector<int>& pitches, int count) {
    std::vector<midi::RawEvent> ev;
    for (int i = 0; i < count; ++i) {
        const auto p = static_cast<std::uint8_t>(pitches[static_cast<std::size_t>(i) % pitches.size()]);
        ev.push_back(channel(i * 480, 0x90, p, 90));
        ev.push_back(channel(i * 480 + 479, 0x80, p, 0));
    }
    return ev;
}

struct Imported {
    Composition c;
    midi::ImportReport rep;
    bool ok = false;
};
Imported import(const midi::SmfFile& f) {
    Imported out;
    auto back = midi::readSmf(midi::writeSmf(f));
    if (!back) return out;
    auto c = midi::smfToComposition(back.value(), out.rep);
    if (!c) return out;
    out.c = c.value();
    out.ok = true;
    return out;
}
std::vector<midi::ImportWarning> withCode(const midi::ImportReport& r, const std::string& code) {
    std::vector<midi::ImportWarning> out;
    for (const auto& w : r.warnings)
        if (w.code == code) out.push_back(w);
    return out;
}
std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

const std::vector<int> kEMajor = {64, 66, 68, 69, 71, 73, 75};  // 3 of 7 pitch classes in C major
const std::vector<int> kCMajor = {60, 62, 64, 65, 67, 69, 71};

int ac05() {
    // Positive: an E major tune under a C major signature; 9 of 21 onsets are in C major (42%).
    const auto e = import(file(true, {}, tune(kEMajor, 21)));
    CHECK(e.ok && e.c.keyDeclared && e.c.key == KeySignature{});  // the key is kept as read
    const auto untrusted = withCode(e.rep, "import.key_untrusted");
    CHECK(untrusted.size() == 1 && untrusted[0].value == "42" && untrusted[0].tick == 0 && untrusted[0].track == -1);
    CHECK(noteCount(e.c) == 21);
    // Second positive (SC-001): the same tune cut to the minimum of 16 notes; 7 of 16 onsets are in C major (43%).
    const auto e16 = import(file(true, {}, tune(kEMajor, 16)));
    const auto untrusted16 = withCode(e16.rep, "import.key_untrusted");
    CHECK(e16.ok && untrusted16.size() == 1 && untrusted16[0].value == "43");
    // Negatives: a C major tune; the same E major tune with MidiGenesis's own mg:key text; 15 notes; no signature at all.
    const auto c = import(file(true, {}, tune(kCMajor, 21)));
    CHECK(c.ok && withCode(c.rep, "import.key_untrusted").empty());
    const auto texted = import(file(true, {textEvent(0, "mg:key C major")}, tune(kEMajor, 21)));
    CHECK(texted.ok && withCode(texted.rep, "import.key_untrusted").empty());
    const auto few = import(file(true, {}, tune(kEMajor, 15)));
    CHECK(few.ok && withCode(few.rep, "import.key_untrusted").empty());
    const auto unsigned_ = import(file(false, {}, tune(kEMajor, 21)));
    CHECK(unsigned_.ok && !unsigned_.c.keyDeclared && withCode(unsigned_.rep, "import.key_untrusted").empty());
    // Drums do not count: 21 off-key drum hits beside 16 C major notes leave the share at 100%.
    std::vector<midi::RawEvent> mixed = tune(kCMajor, 16);
    for (auto ev : tune(kEMajor, 21)) {
        ev.status = static_cast<std::uint8_t>((ev.status & 0xF0) | 9);
        mixed.push_back(ev);
    }
    const auto drums = import(file(true, {}, mixed));
    CHECK(drums.ok && withCode(drums.rep, "import.key_untrusted").empty());

    // Duplicated notes: pitch 60 struck again while sounding, and two identical notes of pitch 62. Not duplicates: the
    // same pitch on another channel, and pitch 64 struck again right after its note-off.
    const std::vector<midi::RawEvent> dup = {
        channel(0, 0x90, 60, 90),    channel(100, 0x90, 60, 90),  channel(480, 0x80, 60, 0),   channel(480, 0x80, 60, 0),
        channel(960, 0x90, 62, 90),  channel(960, 0x90, 62, 90),  channel(1440, 0x80, 62, 0), channel(1440, 0x80, 62, 0),
        channel(0, 0x91, 60, 90),    channel(480, 0x81, 60, 0),   channel(1920, 0x90, 64, 90), channel(2400, 0x80, 64, 0),
        channel(2400, 0x90, 64, 90), channel(2880, 0x80, 64, 0)};
    const auto d = import(file(false, {}, dup));
    CHECK(d.ok);
    const auto dups = withCode(d.rep, "import.duplicate_note");
    CHECK(dups.size() == 2);
    CHECK(dups[0].tick == 100 && dups[0].value == "60" && dups[0].track == 0);
    CHECK(dups[1].tick == 960 && dups[1].value == "62");
    CHECK(noteCount(d.c) == 7);  // every note is still imported
    CHECK(withCode(d.rep, "import.unmatched_note_off").empty() && withCode(d.rep, "import.dangling_note_on").empty());
    // A file with only the non-duplicates (SC-001): one pitch on two channels, and struck again after its note-off.
    const std::vector<midi::RawEvent> clean = {
        channel(0, 0x90, 60, 90), channel(0, 0x91, 60, 90), channel(480, 0x80, 60, 0), channel(480, 0x81, 60, 0),
        channel(500, 0x90, 60, 90), channel(960, 0x80, 60, 0)};
    const auto noDup = import(file(false, {}, clean));
    CHECK(noDup.ok && withCode(noDup.rep, "import.duplicate_note").empty() && noteCount(noDup.c) == 3);
    // A clean tune has no duplicate warning.
    CHECK(withCode(c.rep, "import.duplicate_note").empty());

    // Existing reports (MG-830/MG-879): a zero-length note and a note-off without note-on.
    // Read without a write round trip: the writer puts a note-off before a note-on at the same tick.
    Imported bad;
    {
        const auto raw = file(false, {}, {channel(0, 0x90, 70, 90), channel(0, 0x80, 70, 0), channel(100, 0x80, 72, 0)});
        auto got = midi::smfToComposition(raw, bad.rep);
        bad.ok = got.ok();
    }
    for (const auto& w : bad.rep.warnings) std::fprintf(stderr, "warning: %s at %lld\n", w.code.c_str(), static_cast<long long>(w.tick));
    CHECK(bad.ok && withCode(bad.rep, "import.zero_length").size() == 1 && withCode(bad.rep, "import.unmatched_note_off").size() == 1);
    CHECK(bad.rep.unmatchedNoteOffs == 1);
    return 0;
}

Composition song(const KeySignature& key) {
    Composition c;
    c.title = "trust fixture";
    c.key = key;
    c.keyDeclared = true;
    Track tr;
    tr.id = c.allocateId();
    tr.name = "keys";
    tr.channel = 0;
    for (int bar = 0; bar < 4; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * B;
        n.duration = B / 2;
        n.pitch = 62 + bar;
        tr.notes.push_back(n);
    }
    c.tracks.push_back(tr);
    Section s;
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    s.energy = 0.9;
    s.tension = 0.2;
    c.sections = {s};
    return c;
}

int ac03() {
    const fs::path w = freshWork("mg2722_ac03");
    exporter::ProductionOptions p;
    p.name = "dorian";
    auto dorian = exporter::exportProductionMidi(song({2, "dorian"}), w.string(), p);
    CHECK(dorian.ok());
    const auto& approx = dorian.value().midiReport.keyApprox;
    for (const auto& a : approx)
        std::fprintf(stderr, "approx: tick %lld key %d %s minor %d sf %d text %d\n", static_cast<long long>(a.tick), a.key.tonic, a.key.scale.c_str(),
                     a.writtenMinor ? 1 : 0, a.sharpsFlats, a.modeText ? 1 : 0);
    // D dorian is written as the signature with no sharps or flats, read as its minor (B minor).
    CHECK(approx.size() == 1 && approx[0].key == (KeySignature{2, "dorian"}) && approx[0].writtenMinor && approx[0].sharpsFlats == 0);
    CHECK(approx[0].modeText);  // V3 keeps the exact mode in an mg:key text beside the signature
    // The printed report (as the CLI shows it) names the approximation.
    bool named = false;
    for (const auto& line : exporter::midiExportReportLines(dorian.value().midiReport))
        named = named || line.rfind("midi_key_approximated: ", 0) == 0;
    CHECK(named);
    // Planted contrast: D major is written exactly, so the report holds no approximation.
    p.name = "major";
    auto major = exporter::exportProductionMidi(song({2, "major"}), w.string(), p);
    CHECK(major.ok() && major.value().midiReport.keyApprox.empty());
    for (const auto& line : exporter::midiExportReportLines(major.value().midiReport)) CHECK(line.rfind("midi_key_approximated: ", 0) != 0);
    return 0;
}

int ac04() {
    const fs::path w = freshWork("mg2722_ac04");
    exporter::BundleOptions o = quiet();
    exporter::AiProvenanceMark m;
    m.models = {"model-a"};
    m.roles = {"composer"};
    m.appVersion = "test";
    m.revisionToken = "r1";
    o.aiProvenance = m;
    const Composition c = song({0, "major"});
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "marked", o).ok());
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "plain", quiet()).ok());
    auto marked = midi::readSmf(readBytes(w / "marked" / "full_composition.mid"));
    CHECK(marked.ok());
    const auto mr = exporter::readAiProvenance(marked.value());
    CHECK(mr.marked && mr.models == std::vector<std::string>{"model-a"} && mr.revision == "r1");
    CHECK(exporter::readAiProvenanceXml(readText(w / "marked" / "score.musicxml")).marked);
    // Planted contrast: the unmarked bundle reads unmarked on both files.
    auto plain = midi::readSmf(readBytes(w / "plain" / "full_composition.mid"));
    CHECK(plain.ok() && !exporter::readAiProvenance(plain.value()).marked);
    CHECK(!exporter::readAiProvenanceXml(readText(w / "plain" / "score.musicxml")).marked);
    return 0;
}

int ac06() {
    const fs::path w = freshWork("mg2722_ac06");
    const Composition c = song({0, "major"});
    exporter::BundleOptions o = quiet();
    o.planMarks = true;
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "plan", o).ok());
    CHECK(exporter::exportBundle(c, nullptr, w.string(), "plain", quiet()).ok());
    auto rd = [](const fs::path& p, Imported& out) {
        auto f = midi::readSmf(readBytes(p));
        if (!f) return false;
        auto got = midi::smfToComposition(f.value(), out.rep);
        if (!got) return false;
        out.c = got.value();
        return true;
    };
    Imported plan, plain;
    CHECK(rd(w / "plan" / "full_composition.mid", plan) && rd(w / "plain" / "full_composition.mid", plain));
    CHECK(plan.c.sections.size() == 1 && plan.c.sections[0].energy == 0.9 && plan.c.sections[0].tension == 0.2 && plan.c.sections[0].type == "verse");
    // Planted contrast: without plan marks the section comes back with the 0.5 defaults.
    CHECK(plain.c.sections.size() == 1 && plain.c.sections[0].energy == 0.5 && plain.c.sections[0].tension == 0.5);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2722_import_trust_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac03") rc = ac03();
    else if (which == "ac04") rc = ac04();
    else if (which == "ac05") rc = ac05();
    else if (which == "ac06") rc = ac06();
    else std::fprintf(stderr, "usage: mg2722_import_trust_check ac03|ac04|ac05|ac06\n");
    if (rc == 0) std::printf("mg2722_import_trust_check %s: OK\n", which.c_str());
    return rc;
}
