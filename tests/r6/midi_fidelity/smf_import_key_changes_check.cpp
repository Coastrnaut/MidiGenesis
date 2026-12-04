// MG-830 (R6-254) core.r6_smf_import_key_changes (RP-178 F3-02): MIDI import keeps key signatures of any track as the
// song key (tick 0) or song key changes (later), reads the SMF export version 3 "mg:key" text at every key, reports
// conflicts, off-bar and malformed keys, and never invents a key. Written before the implementation. Qt-free, offline.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "smf_builder.h"

namespace {
using namespace mg;
using namespace mgtest_smf;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
int countCode(const midi::ImportReport& r, const std::string& code) {
    int n = 0;
    for (const auto& w : r.warnings) n += w.code == code;
    return n;
}
bool importBytes(const std::vector<std::uint8_t>& bytes, Composition& out, midi::ImportReport& rep) {
    auto f = midi::readSmf(bytes);
    if (!f) return false;
    auto c = midi::smfToComposition(f.value(), rep);
    if (!c) return false;
    out = c.value();
    return true;
}
std::string keysText(const Composition& c) {
    std::string s = std::to_string(c.key.tonic) + " " + c.key.scale + (c.keyDeclared ? " (declared)" : " (not declared)");
    for (const auto& k : c.keyChanges) s += "; bar " + std::to_string(k.bar) + ": " + std::to_string(k.key.tonic) + " " + k.key.scale;
    return s;
}
const Tick kBar = 1920;
std::vector<midi::RawEvent> notes(Tick end) { return {noteOn(0, 60), noteOff(end, 60)}; }

void keyChangeAtBar5() {
    Composition c;
    midi::ImportReport r;
    // C major at 0, D major (2 sharps) at the start of bar 5 (0-based bar 4)
    check(importBytes(file({{keySig(0, 0, 0), keySig(4 * kBar, 2, 0)}, notes(8 * kBar)}, 8 * kBar), c, r), "import key change");
    std::printf("key change: %s\n", keysText(c).c_str());
    check(c.key == KeySignature{0, "major"} && c.keyDeclared, "song key C major, declared");
    check(c.keyChanges.size() == 1 && c.keyChanges[0].bar == 4 && c.keyChanges[0].key == KeySignature{2, "major"}, "D major at bar 5 (0-based 4)");
    check(r.warnings.empty(), "no warning");
}

void keyOnTrack2() {
    Composition c;
    midi::ImportReport r;
    // Eb minor = 6 flats, minor flag; only on track 2
    check(importBytes(file({{}, notes(2 * kBar), {keySig(0, -6, 1), noteOn(0, 63), noteOff(kBar, 63)}}, 2 * kBar), c, r), "import key on track 2");
    std::printf("track 2 key: %s\n", keysText(c).c_str());
    check(c.key == KeySignature{3, "minor"} && c.keyDeclared, "song key Eb minor (pc 3), declared");
    check(c.keyChanges.empty() && r.warnings.empty(), "no change, no warning");
}

void conflictAtTick0() {
    Composition c;
    midi::ImportReport r;
    // track 0 G major (1 sharp), track 2 A major (3 sharps) at tick 0
    check(importBytes(file({{keySig(0, 1, 0)}, notes(kBar), {keySig(0, 3, 0), noteOn(0, 69), noteOff(kBar, 69)}}, kBar), c, r), "import conflicting keys");
    check(c.key == KeySignature{7, "major"}, "track 0 key G major kept (got " + keysText(c) + ")");
    check(countCode(r, "import.key_conflict") == 1, "import.key_conflict reported");
    bool named = false;
    for (const auto& w : r.warnings)
        if (w.code == "import.key_conflict") named = w.message.find("G major") != std::string::npos && w.message.find("A major") != std::string::npos;
    check(named, "conflict message names the kept and the ignored key");
}

void offBarAndSameBar() {
    Composition c;
    midi::ImportReport r;
    // E major (4 sharps) at bar 1 + 100 ticks -> bar 2; F major (1 flat) at bar 2 exactly: same bar, later tick wins
    check(importBytes(file({{keySig(0, 0, 0), keySig(kBar + 100, 4, 0), keySig(2 * kBar, -1, 0), keySig(3 * kBar + 5, 2, 0)}, notes(5 * kBar)}, 5 * kBar), c, r),
          "import off-bar keys");
    std::printf("off-bar: %s\n", keysText(c).c_str());
    check(c.keyChanges.size() == 2 && c.keyChanges[0].bar == 2 && c.keyChanges[0].key == KeySignature{5, "major"} && c.keyChanges[1].bar == 4 &&
              c.keyChanges[1].key == KeySignature{2, "major"},
          "F major at bar 2 (later tick wins), D major moved to bar 4");
    check(countCode(r, "import.key_misaligned") == 2, "two import.key_misaligned");
    check(countCode(r, "import.key_conflict") == 1, "same-bar collision reported as import.key_conflict");
}

void malformedAndNoKey() {
    {
        Composition c;
        midi::ImportReport r;
        check(importBytes(file({{keySig(0, 9, 0)}, notes(kBar)}, kBar), c, r), "import bad key");
        check(countCode(r, "import.key_unsupported") == 1, "|sf| > 7 -> import.key_unsupported");
        check(!c.keyDeclared && c.key == KeySignature{} && c.keyChanges.empty(), "bad key ignored, nothing invented");
    }
    {
        Composition c;
        midi::ImportReport r;
        check(importBytes(file({{}, notes(kBar)}, kBar), c, r), "import without key");
        check(!c.keyDeclared && c.key == KeySignature{} && c.keyChanges.empty() && r.warnings.empty(), "no key -> default, not declared, no change, no warning");
        // re-export writes no key signature (V3, undeclared default)
        const auto f = midi::compositionToSmf(c, midi::SmfExportVersion::V3);
        bool anyKey = false;
        for (const auto& t : f.tracks)
            for (const auto& e : t.events) anyKey |= e.isMeta() && e.metaType == 0x59;
        check(!anyKey, "no invented key signature on re-export (SMF export version 3)");
    }
}

void keyTexts() {
    {
        Composition c;
        midi::ImportReport r;
        // mg:key text at bar 2 without a signature there
        check(importBytes(file({{keySig(0, 0, 0), text(2 * kBar, 0x01, "mg:key D dorian")}, notes(3 * kBar)}, 3 * kBar), c, r), "import lone mg:key");
        check(countCode(r, "import.key_text_ignored") == 1 && c.keyChanges.empty(), "mg:key without a signature -> import.key_text_ignored");
    }
    {
        Composition c;
        midi::ImportReport r;
        // mg:key E dorian next to a C major signature at bar 1: does not agree (E dorian is written as 2 sharps minor)
        check(importBytes(file({{keySig(0, 0, 0), keySig(kBar, 0, 0), text(kBar, 0x01, "mg:key E dorian")}, notes(2 * kBar)}, 2 * kBar), c, r),
              "import disagreeing mg:key");
        check(countCode(r, "import.key_text_ignored") == 1, "disagreeing mg:key -> import.key_text_ignored");
        check(c.keyChanges.size() == 1 && c.keyChanges[0].key == KeySignature{0, "major"}, "the signature is kept");
    }
}

void modalRoundTrip() {
    Composition c;
    c.title = "Modal key change";
    c.key = {2, "major"};
    c.keyChanges = {{8, {4, "dorian"}}};
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 12; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * kBar;
        n.duration = kBar / 2;
        n.pitch = 62 + (i % 5);
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3));
    Composition back;
    midi::ImportReport r;
    check(importBytes(bytes, back, r), "import modal song (SMF export version 3)");
    std::printf("modal: %s\n", keysText(back).c_str());
    check(back.key == KeySignature{2, "major"}, "song key D major");
    check(back.keyChanges.size() == 1 && back.keyChanges[0].bar == 8 && back.keyChanges[0].key == KeySignature{4, "dorian"}, "E dorian at bar 9 (0-based 8)");
    check(r.warnings.empty(), "modal round trip: no warning");
}
}  // namespace

MG_TEST_MAIN(r6_smf_import_key_changes_check) {
    keyChangeAtBar5();
    keyOnTrack2();
    conflictAtTick0();
    offBarAndSameBar();
    malformedAndNoKey();
    keyTexts();
    modalRoundTrip();
    if (failures) {
        std::printf("r6_smf_import_key_changes_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_smf_import_key_changes_check: OK\n");
    return 0;
}
