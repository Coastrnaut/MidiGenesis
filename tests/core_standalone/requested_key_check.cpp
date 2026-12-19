// MG-2040: brief adherence scores the requested key against the key estimated from the notes, never the declared key.
// Qt-free (mg_core only). Planted: a song that declares D minor while its notes are in E major must fail a D minor brief
// (the old rule compared the declared label with the request and passed). Also: a song declared C major with D minor
// notes passes a D minor brief; a drum-only song declared D minor fails with "cannot be estimated"; the actual text names
// the estimated key first and the declared key as not used. Test adherence.requested_vs_estimated_key.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/brief_adherence.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d) [%s]\n", #x, __FILE__, __LINE__, label); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

// A melody over the scale degrees of `tonic` major or minor, held long on tonic, third and fifth so the estimate is clear.
Composition song(int tonic, bool minor, std::optional<KeySignature> declared) {
    Composition c;
    c.title = "probe";
    c.keyDeclared = declared.has_value();
    if (declared) c.key = *declared;
    Track t;
    t.id = 1;
    t.name = "Keys";
    t.role = TrackRole::Lead;
    const std::vector<int> major = {0, 2, 4, 5, 7, 9, 11, 12, 7, 4, 0}, minorSteps = {0, 2, 3, 5, 7, 8, 10, 12, 7, 3, 0};
    const auto& steps = minor ? minorSteps : major;
    Tick at = 0;
    StableId id = 10;
    for (int rep = 0; rep < 4; ++rep)
        for (std::size_t i = 0; i < steps.size(); ++i) {
            Note n;
            n.id = id++;
            n.start = at;
            const int s = steps[i];
            const bool chordTone = s == 0 || s == 12 || s == 7 || s == 3 || s == 4;
            n.duration = chordTone ? 960 : 240;
            n.pitch = 60 + tonic + s;
            t.notes.push_back(n);
            at += n.duration;
        }
    c.tracks.push_back(t);
    return c;
}

const AdherenceItem* keyItem(const AdherenceReport& r) {
    for (const auto& it : r.items)
        if (it.constraint == "key") return &it;
    return nullptr;
}

ai::ConstraintSet briefFor(int tonic, const char* scale) {
    ai::ConstraintSet q;
    q.key = KeySignature{tonic, scale};
    return q;
}

int planted() {
    const char* label = "planted: declared D minor, notes E major";
    const Composition c = song(4, false, KeySignature{2, "minor"});
    const AdherenceReport r = promptAdherence(briefFor(2, "minor"), c);
    const AdherenceItem* it = keyItem(r);
    CHECK(it != nullptr);
    CHECK(!it->satisfied);
    CHECK(it->hard && r.hardViolations);
    CHECK(it->requested == "D minor");
    CHECK(it->actual.rfind("E major (estimated from the notes", 0) == 0);
    CHECK(it->actual.find("declared D minor, not used") != std::string::npos);
    return 0;
}

int labelIgnored() {
    const char* label = "declared C major, notes D minor";
    const Composition c = song(2, true, KeySignature{0, "major"});
    const AdherenceReport r = promptAdherence(briefFor(2, "minor"), c);
    const AdherenceItem* it = keyItem(r);
    CHECK(it && it->satisfied);
    CHECK(it->actual.rfind("D minor (estimated from the notes", 0) == 0);
    CHECK(it->actual.find("declared C major, not used") != std::string::npos);
    // The same notes with no declared key: the same verdict, no declared part.
    const AdherenceReport u = promptAdherence(briefFor(2, "minor"), song(2, true, std::nullopt));
    const AdherenceItem* ut = keyItem(u);
    CHECK(ut && ut->satisfied && ut->actual == "D minor (estimated from the notes)");
    // Declared and notes agree.
    const AdherenceReport a = promptAdherence(briefFor(2, "minor"), song(2, true, KeySignature{2, "minor"}));
    CHECK(keyItem(a) && keyItem(a)->satisfied);
    return 0;
}

int notEstimable() {
    const char* label = "drums only, declared D minor";
    Composition c;
    c.keyDeclared = true;
    c.key = KeySignature{2, "minor"};
    Track t;
    t.id = 1;
    t.name = "Drums";
    t.role = TrackRole::Drums;
    t.channel = kPercussionChannel;
    for (int i = 0; i < 8; ++i) {
        Note n;
        n.id = static_cast<StableId>(10 + i);
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 120;
        n.pitch = 36;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    const AdherenceReport r = promptAdherence(briefFor(2, "minor"), c);
    const AdherenceItem* it = keyItem(r);
    CHECK(it && !it->satisfied);
    CHECK(it->actual.rfind("not run: the key cannot be estimated", 0) == 0);
    CHECK(it->actual.find("declared D minor, not used") != std::string::npos);
    return 0;
}
}  // namespace

// An open fifth (C and G only) has no clear third: the verdict is ambiguous, so the item is not satisfied even when the
// request names one of the candidate keys, and the text says why.
int ambiguous() {
    const char* label = "open fifth, declared C major";
    Composition c;
    c.keyDeclared = true;
    c.key = KeySignature{0, "major"};
    Track t;
    t.id = 1;
    t.name = "Fifths";
    t.role = TrackRole::Piano;
    for (int i = 0; i < 8; ++i)
        for (int p : {48, 55, 60, 67}) {
            Note n;
            n.id = static_cast<StableId>(10 + i * 4 + (p % 4));
            n.start = static_cast<Tick>(i) * 1920;
            n.duration = 1920;
            n.pitch = p;
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    const KeyVerdict v = keyVerdictNotesOnly(KeySignature{0, "major"}, c);
    CHECK(v.status == "ambiguous");
    const AdherenceReport r = promptAdherence(briefFor(0, "major"), c);
    const AdherenceItem* it = keyItem(r);
    CHECK(it && !it->satisfied && r.hardViolations);
    CHECK(it->actual.find("(estimated from the notes: ") != std::string::npos);
    CHECK(it->actual.find("tied with") != std::string::npos || it->actual.find("no clear third") != std::string::npos);
    return 0;
}

MG_TEST_MAIN(requested_key_check) {
    if (int rc = ambiguous()) return rc;
    if (int rc = planted()) return rc;
    if (int rc = labelIgnored()) return rc;
    if (int rc = notEstimable()) return rc;
    std::printf("requested_key_check: OK\n");
    return 0;
}
