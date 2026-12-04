// Chore RP-178 (bug audit F3-03, F3-05, opportunity OPP-14) Qt-free SMF export fidelity checks, written before the fix.
//   modal_key      core.smf_modal_key_signature: a mode is written with its parent scale's key signature (D dorian:
//                  0 sharps/flats, minor flag) plus an "mg:key" text event, and export -> import keeps D dorian.
//   bank_select    core.smf_bank_select_order: bank select CC0/CC32 precede the program change at tick 0, no spurious
//                  program 0 is added, and the imported track keeps its program (role bass).
//   declared_meta  core.smf_declared_meta: an SMF without key and tempo events re-exports with no 0x59 and no 0x51 and
//                  the same channel events; a declared D minor key and 96 qpm round-trip exactly; a later-only tempo
//                  is not joined by an invented tick-0 tempo; songs that declare key and tempo keep both events; the
//                  undeclared flags survive the project JSON and are absent from declared documents.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
using midi::RawEvent;
using midi::RawTrack;
using midi::SmfFile;

RawEvent meta(Tick t, std::uint8_t type, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = t; e.status = 0xFF; e.metaType = type; e.data = std::move(data);
    return e;
}
RawEvent chan(Tick t, std::uint8_t status, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = t; e.status = status; e.data = std::move(data);
    return e;
}
std::vector<std::uint8_t> text(const std::string& s) { return {s.begin(), s.end()}; }

Composition song(KeySignature key) {
    Composition c;
    c.title = "fidelity";
    c.key = key;
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    t.role = TrackRole::Lead;
    t.channel = 0;
    t.program = 80;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 62 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// Written file -> parsed file -> composition (the full byte path).
Result<Composition> roundTrip(const Composition& c, midi::ImportReport& rep) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    auto f = midi::readSmf(bytes);
    if (!f) return f.error();
    return midi::smfToComposition(f.value(), rep);
}

std::vector<RawEvent> metaOf(const SmfFile& f, std::uint8_t type) {
    std::vector<RawEvent> out;
    for (const auto& tr : f.tracks)
        for (const auto& e : tr.events)
            if (e.isMeta() && e.metaType == type) out.push_back(e);
    return out;
}
// Parsed (sorted, written) events of a file.
SmfFile written(const SmfFile& f) { return midi::readSmf(midi::writeSmf(f)).value(); }

std::string hex(const RawEvent& e) {
    static const char* d = "0123456789ABCDEF";
    std::string s;
    auto put = [&](std::uint8_t b) { if (!s.empty()) s += ' '; s += d[b >> 4]; s += d[b & 15]; };
    put(e.status);
    for (auto b : e.data) put(b);
    return s;
}

// ---------------- F3-03 ----------------
void modalKey() {
    struct Case { int tonic; const char* scale; int sf; int mi; bool text; };
    const Case cases[] = {
        {2, "dorian", 0, 1, true},       // D dorian: parent C major, written as A minor's 0 accidentals
        {4, "phrygian", 0, 1, true},     // E phrygian: parent C major
        {5, "lydian", 0, 0, true},       // F lydian: parent C major
        {7, "mixolydian", 0, 0, true},   // G mixolydian: parent C major
        {11, "locrian", 0, 1, true},     // B locrian: parent C major
        {9, "dorian", 1, 1, true},       // A dorian: parent G major, 1 sharp
        {0, "mixolydian", -1, 0, true},  // C mixolydian: parent F major, 1 flat
        {2, "major", 2, 0, false},       // unchanged: D major, 2 sharps
        {9, "minor", 0, 1, false},       // unchanged: A minor
        {2, "minor", -1, 1, false},      // unchanged: D minor, 1 flat
    };
    for (const auto& k : cases) {
        const std::string name = std::to_string(k.tonic) + " " + k.scale;
        const SmfFile f = written(midi::compositionToSmf(song({k.tonic, k.scale})));
        const auto keys = metaOf(f, 0x59);
        check(keys.size() == 1 && keys[0].tick == 0, name + ": one key signature at tick 0");
        if (keys.size() == 1)
            check(keys[0].data.size() == 2 && static_cast<std::int8_t>(keys[0].data[0]) == k.sf && keys[0].data[1] == k.mi,
                  name + ": key signature sf=" + std::to_string(k.sf) + " mi=" + std::to_string(k.mi) + " (got " +
                      (keys[0].data.size() == 2 ? std::to_string(static_cast<std::int8_t>(keys[0].data[0])) + "/" + std::to_string(keys[0].data[1]) : "?") + ")");
        const auto texts = metaOf(f, 0x01);
        check(k.text ? texts.size() == 1 : texts.empty(), name + ": mg:key text event only for a mode");
        midi::ImportReport rep;
        auto back = roundTrip(song({k.tonic, k.scale}), rep);
        check(back.ok() && back.value().key == KeySignature{k.tonic, k.scale}, name + ": export -> import keeps the key");
        check(!rep.hasWarning("import.meta_unsupported") && rep.droppedMeta == 0, name + ": the mg:key text is not reported as dropped");
    }
    // The text event is exactly "mg:key D dorian".
    const auto texts = metaOf(written(midi::compositionToSmf(song({2, "dorian"}))), 0x01);
    check(texts.size() == 1 && std::string(texts[0].data.begin(), texts[0].data.end()) == "mg:key D dorian", "text event reads 'mg:key D dorian'");
    // A modal key change is written with its parent signature at the change bar.
    Composition kc = song({0, "major"});
    kc.keyChanges.push_back({1, {2, "dorian"}});
    const auto kcKeys = metaOf(written(midi::compositionToSmf(kc)), 0x59);
    check(kcKeys.size() == 2 && kcKeys[1].tick == 1920 && kcKeys[1].data[0] == 0 && kcKeys[1].data[1] == 1, "key change to D dorian written as 0 accidentals, minor flag");
    // A text event that disagrees with the signature (edited in a DAW) is ignored with a warning; the signature wins.
    SmfFile odd;
    RawTrack t0;
    t0.events = {meta(0, 0x59, {2, 0}), meta(0, 0x01, text("mg:key D dorian")), meta(0, 0x2F, {})};
    odd.tracks.push_back(t0);
    midi::ImportReport rep;
    auto c = midi::smfToComposition(odd, rep);
    check(c.ok() && c.value().key == KeySignature{2, "major"} && rep.hasWarning("import.key_text_ignored"), "disagreeing mg:key text ignored with a warning");
    // Versions 1 and 2 keep their historical bytes (tonic major signature, no text).
    for (auto v : {midi::SmfExportVersion::V1, midi::SmfExportVersion::V2}) {
        const SmfFile old = written(midi::compositionToSmf(song({2, "dorian"}), v));
        const auto k = metaOf(old, 0x59);
        check(k.size() == 1 && k[0].data[0] == 2 && k[0].data[1] == 0 && metaOf(old, 0x01).empty(), "V1/V2 keep the historical D dorian bytes");
    }
}

// ---------------- F3-05 ----------------
std::vector<std::string> tickZeroChannel(const SmfFile& f, std::size_t track) {
    std::vector<std::string> out;
    for (const auto& e : f.tracks[track].events)
        if (!e.isMeta() && !e.isSysEx() && e.tick == 0 && e.kind() != 0x90 && e.kind() != 0x80) out.push_back(hex(e));
    return out;
}
std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
    return s;
}

void bankSelect() {
    // bank_then_program.mid track "Bass": B0 00 00, B0 20 01, C0 21 at tick 0.
    SmfFile in;
    RawTrack t0, t1;
    t0.events = {meta(0, 0x03, text("bank")), meta(0, 0x2F, {})};
    t1.events = {meta(0, 0x03, text("Bass")), chan(0, 0xB0, {0, 0}), chan(0, 0xB0, {32, 1}), chan(0, 0xC0, {33}),
                 chan(0, 0x90, {40, 100}), chan(480, 0x80, {40, 64}), meta(480, 0x2F, {})};
    in.tracks = {t0, t1};
    midi::ImportReport rep;
    auto c = midi::smfToComposition(in, rep);  // file order as written by the DAW (not re-sorted by writeSmf)
    check(c.ok() && c.value().tracks.size() == 1, "bank file imports one track");
    if (!c.ok() || c.value().tracks.size() != 1) return;
    const Track& tr = c.value().tracks[0];
    check(tr.program == 33, "imported track program is 33 (got " + std::to_string(tr.program) + ")");
    check(tr.role == TrackRole::Bass, "imported role is bass (got " + roleName(tr.role) + ")");
    const SmfFile out = written(midi::compositionToSmf(c.value()));
    const auto order = tickZeroChannel(out, 1);
    const std::vector<std::string> want = {"B0 00 00", "B0 20 01", "C0 21"};
    check(order == want, "tick-0 order is bank MSB, bank LSB, program, no program 0 (got " + join(order) + ")");
    // A composition with bank select controls (built directly) is written bank first as well.
    Composition d = song({0, "major"});
    d.tracks[0].program = 33;
    d.tracks[0].controls = {{0, ControlType::ControlChange, 7, 100}, {0, ControlType::ControlChange, 0, 1}, {0, ControlType::ControlChange, 32, 2}};
    const auto dOrder = tickZeroChannel(written(midi::compositionToSmf(d)), 1);
    const std::vector<std::string> dWant = {"B0 00 01", "B0 20 02", "C0 21", "B0 07 64"};
    check(dOrder == dWant, "bank select first, other CCs after the program (got " + join(dOrder) + ")");
    // A project imported before the fix (track program 0, the real program stored as a tick-0 program change after the
    // bank select) is written bank first, then its program, with no spurious program 0.
    Composition legacy = song({0, "major"});
    legacy.tracks[0].program = 0;
    legacy.tracks[0].controls = {{0, ControlType::ProgramChange, 33, 0}, {0, ControlType::ControlChange, 0, 1}, {960, ControlType::ControlChange, 7, 90}};
    const auto lOrder = tickZeroChannel(written(midi::compositionToSmf(legacy)), 1);
    const std::vector<std::string> lWant = {"B0 00 01", "C0 21"};
    check(lOrder == lWant, "legacy imported project: bank, program, no program 0 (got " + join(lOrder) + ")");
    // Versions 1 and 2 keep the historical order (program first).
    const auto v2 = tickZeroChannel(written(midi::compositionToSmf(d, midi::SmfExportVersion::V2)), 1);
    check(!v2.empty() && v2[0] == "C0 21", "V2 keeps the historical program-first order");
}

// ---------------- OPP-14 ----------------
std::vector<std::string> channelEvents(const SmfFile& f) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < f.tracks.size(); ++i)
        for (const auto& e : f.tracks[i].events)
            if (!e.isMeta()) out.push_back(std::to_string(e.tick) + ":" + hex(e));
    return out;
}

void declaredMeta() {
    // (1) no key and no tempo event in the file.
    SmfFile bare;
    RawTrack t0, t1;
    t0.events = {meta(0, 0x03, text("bare")), meta(0, 0x58, {4, 2, 24, 8}), meta(0, 0x2F, {})};
    t1.events = {meta(0, 0x03, text("Drums")), chan(0, 0x99, {36, 100}), chan(240, 0x89, {36, 64}), chan(480, 0x99, {38, 100}),
                 chan(720, 0x89, {38, 64}), meta(960, 0x2F, {})};
    bare.tracks = {t0, t1};
    const SmfFile bareW = written(bare);
    midi::ImportReport rep;
    auto c = midi::smfToComposition(bareW, rep);
    check(c.ok(), "bare file imports");
    if (!c.ok()) return;
    const SmfFile out = written(midi::compositionToSmf(c.value()));
    check(metaOf(out, 0x59).empty(), "no key signature written (got " + std::to_string(metaOf(out, 0x59).size()) + ")");
    check(metaOf(out, 0x51).empty(), "no tempo written (got " + std::to_string(metaOf(out, 0x51).size()) + ")");
    check(channelEvents(out) == channelEvents(bareW), "channel events unchanged");
    // The flags survive the project JSON; a declared document carries neither field.
    const Json j = toJson(c.value());
    check(j.contains("keyDeclared") && !j["keyDeclared"].asBool(true) && j.contains("tempoDeclared") && !j["tempoDeclared"].asBool(true),
          "project JSON records the undeclared key and tempo");
    auto back = compositionFromJson(j);
    check(back.ok() && metaOf(written(midi::compositionToSmf(back.value())), 0x59).empty() &&
              metaOf(written(midi::compositionToSmf(back.value())), 0x51).empty(),
          "reopened project still exports without key and tempo events");
    const Json dj = toJson(song({0, "major"}));
    check(!dj.contains("keyDeclared") && !dj.contains("tempoDeclared"), "declared documents carry no flag field");
    // An edited key or tempo is written even when the file declared none.
    Composition edited = c.value();
    edited.key = {7, "major"};
    edited.timeMap.setTempo(0, 90.0);
    const SmfFile e = written(midi::compositionToSmf(edited));
    check(metaOf(e, 0x59).size() == 1 && metaOf(e, 0x51).size() == 1, "edited key and tempo are written");

    // (2) declared D minor and 96 qpm round-trip exactly.
    SmfFile dm = bare;
    dm.tracks[0].events.insert(dm.tracks[0].events.begin() + 1, meta(0, 0x59, {0xFF, 1}));
    dm.tracks[0].events.insert(dm.tracks[0].events.begin() + 1, meta(0, 0x51, {0x09, 0x89, 0x68}));  // 625000 us
    midi::ImportReport rep2;
    auto c2 = midi::smfToComposition(written(dm), rep2);
    check(c2.ok(), "declared file imports");
    if (c2.ok()) {
        const SmfFile o2 = written(midi::compositionToSmf(c2.value()));
        const auto k = metaOf(o2, 0x59);
        const auto t = metaOf(o2, 0x51);
        check(k.size() == 1 && k[0].tick == 0 && k[0].data == std::vector<std::uint8_t>{0xFF, 1}, "D minor key signature kept");
        check(t.size() == 1 && t[0].tick == 0 && t[0].data == std::vector<std::uint8_t>{0x09, 0x89, 0x68}, "96 qpm tempo kept");
    }

    // (3) a tempo only at tick 960 is not joined by an invented tick-0 tempo.
    SmfFile late = bare;
    late.tracks[0].events.insert(late.tracks[0].events.begin() + 1, meta(960, 0x51, {0x09, 0x89, 0x68}));  // 96 qpm at tick 960
    midi::ImportReport rep3;
    auto c3 = midi::smfToComposition(written(late), rep3);
    if (c3.ok()) {
        const auto t = metaOf(written(midi::compositionToSmf(c3.value())), 0x51);
        check(t.size() == 1 && t[0].tick == 960, "only the file's tick-960 tempo is written (got " + std::to_string(t.size()) + ")");
    } else {
        check(false, "late-tempo file imports");
    }

    // (4) songs that declare key and tempo (every generated or authored song) keep both events.
    const SmfFile g = written(midi::compositionToSmf(song({0, "major"})));
    check(metaOf(g, 0x59).size() == 1 && metaOf(g, 0x51).size() == 1, "declared C major and 120 qpm are written");
}
}  // namespace

MG_TEST_MAIN_ARGS(smf_export_fidelity_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "modal_key") modalKey();
    else if (mode == "bank_select") bankSelect();
    else if (mode == "declared_meta") declaredMeta();
    else {
        std::printf("smf_export_fidelity_check: unknown mode '%s'\n", mode.c_str());
        return 2;
    }
    if (failures) {
        std::printf("smf_export_fidelity_check: %s: %d failure(s)\n", mode.c_str(), failures);
        return 1;
    }
    std::printf("smf_export_fidelity_check: %s OK\n", mode.c_str());
    return 0;
}
