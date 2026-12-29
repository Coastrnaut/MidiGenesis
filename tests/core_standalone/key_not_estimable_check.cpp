// MG-3519: the key is "cannot be estimated" when no pitched note sounds. Qt-free (mg_core only). An empty song, a
// drums-only song and an even chromatic run (flat pitch-class distribution) go through every key surface: the
// notes-only estimate, the analyze metrics, the chart analysis key, the findings key check, the prompt adherence key
// item and the adherence instrument. None may show "C major" or a key-derived pass or distance; the checks that need the
// key say they did not run. A pitched song keeps its defined key (planted contrast: the same assertions fail on it).
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/chart_headroom.h"
#include "midigenesis/analysis/findings.h"
#include "midigenesis/analysis/key_estimate.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d) [%s]\n", #x, __FILE__, __LINE__, label); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

const char* kPlan = "MGL 1\nCOMPOSITION \"Key plan\"\nKEY D_MINOR\nTEMPO 120\nMETER 4/4\nSECTION A 2 BARS { TYPE VERSE; HARMONY h }\n"
                    "HARMONY h { Dm | A }\nTRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY h; REGISTER C2..C3 }\n";

Composition base() {
    Composition c;
    c.title = "probe";
    c.keyDeclared = false;
    return c;
}

Composition emptySong() { return base(); }

Composition drumsSong() {
    Composition c = base();
    Track t;
    t.id = 1;
    t.name = "Drums";
    t.role = TrackRole::Drums;
    t.channel = kPercussionChannel;
    for (int i = 0; i < 16; ++i) {
        Note n;
        n.id = static_cast<StableId>(10 + i);
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 120;
        n.pitch = i % 2 ? 38 : 36;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

Composition chromaticSong() {  // all 12 pitch classes, equal durations: flat distribution
    Composition c = base();
    Track t;
    t.id = 2;
    t.name = "Keys";
    t.role = TrackRole::Chords;
    for (int i = 0; i < 12; ++i) {
        Note n;
        n.id = static_cast<StableId>(100 + i);
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

Composition pitchedSong() {  // D minor triad arpeggios: a defined estimate
    Composition c = base();
    Track t;
    t.id = 3;
    t.name = "Keys";
    t.role = TrackRole::Chords;
    const int pcs[] = {62, 65, 69, 62, 65, 69, 61, 64, 69, 62};
    for (int i = 0; i < 10; ++i) {
        Note n;
        n.id = static_cast<StableId>(200 + i);
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 480;
        n.pitch = pcs[i];
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

const AdherenceItem* promptItem(const AdherenceReport& r, const std::string& constraint) {
    for (const auto& i : r.items)
        if (i.constraint == constraint) return &i;
    return nullptr;
}

const MetricResult* metric(const std::vector<MetricResult>& ms, const std::string& id) {
    for (const auto& m : ms)
        if (m.id == id) return &m;
    return nullptr;
}

// Every surface on a song whose notes-only estimate is undefined; `why` is the expected wording.
int checkUndefined(const char* label, Composition c, const std::string& why) {
    KeyOptions o;
    o.mode = KeyMode::NotesOnly;
    const auto est = estimateKeyWith(c, o);
    CHECK(est.ok() && !est.value().defined && !est.value().key);
    CHECK(keyNotEstimableText(est.value().reason) == why);
    CHECK(estimateKey(c).key.tonic == 0 && estimateKey(c).key.scale == "major");  // legacy bytes unchanged (FR-005)

    // analyze metrics: with no pitched note the key-based metric is unknown (the flat case has notes to measure).
    if (why.find("no pitched note") != std::string::npos) {
        const auto ms = computeMetrics(c);
        const MetricResult* m = metric(ms, "harmony.scale_alignment");
        CHECK(m && m->unknown);
    }

    // chart analysis key: unknown.
    {
        Composition copy = c;
        const chart::ChartTerms t = chart::chartTerms(copy, chart::Dialect::Funk, "");
        CHECK(t.keyEstimate["status"].asString() == "unknown");
    }

    // findings key check: not estimable, with and without a requested key.
    for (bool stated : {false, true}) {
        FindingRequest q;
        if (stated) q.key = KeySignature{2, "minor"};
        bool seen = false;
        for (const auto& f : actualEventFindings(q, c)) {
            if (f.code != "key.mismatch") continue;
            seen = true;
            CHECK(f.actual.find("C major") == std::string::npos);
            CHECK(f.actual.find("not estimable") != std::string::npos || f.actual == "no notes");
            if (stated) CHECK(f.status == FindingStatus::NotEstimable);
        }
        CHECK(seen);
    }

    // prompt adherence key item: not run, no estimated key (FR-001, FR-004).
    ai::ConstraintSet q;
    q.key = KeySignature{2, "minor"};
    const AdherenceReport pr = promptAdherence(q, c);
    const AdherenceItem* it = promptItem(pr, "key");
    CHECK(it != nullptr);
    CHECK(it->actual == "not run: the key " + why);
    CHECK(!it->satisfied);
    CHECK(it->actual.find("C major") == std::string::npos);
    // A declared key is shown as declared and not used; with no estimate the item is not satisfied (MG-2040).
    Composition declared = c;
    declared.keyDeclared = true;
    declared.key = KeySignature{2, "minor"};
    const AdherenceReport dr = promptAdherence(q, declared);  // held: promptItem points into it
    const AdherenceItem* dit = promptItem(dr, "key");
    CHECK(dit && dit->actual == "not run: the key " + why + "; declared D minor, not used" && !dit->satisfied);
    // MG-1445 FR-005: in the brief's list of asks this key is unmeasured with a reason, not "not met".
    AdherenceBrief brief;
    brief.source = "prompt";
    brief.prompt = q;
    const auto listed = briefAdherenceJson(brief, c);
    CHECK(listed.ok());
    const Json& asks = listed.value()["asks"];
    CHECK(asks["items"].size() == 1 && asks["met"].asInt() == 0 && asks["not_met"].asInt() == 0 && asks["unmeasured"].asInt() == 1);
    const Json& ask = asks["items"].asArray()[0];
    CHECK(ask["ask"].asString() == "key" && ask["status"].asString() == "unmeasured" && !ask["reason"].asString().empty());

    // adherence instrument: realised and shipped "cannot be estimated" with null confidence; key verdict did not run.
    const auto plan = instrumentPlanFromMgl(kPlan);
    CHECK(plan.ok());
    const auto doc = adherenceInstrumentJson(nullptr, plan.value(), c);
    CHECK(doc.ok());
    const Json& j = doc.value();
    CHECK(j["realised_key"]["key"].asString() == why && j["realised_key"]["confidence"].isNull());
    CHECK(j["shipped"]["key"].asString() == why && j["shipped"]["confidence"].isNull());
    CHECK(j["declared_key"].isString());  // the schema keeps a string; the default is declared text, not an estimate
    const Json& kf = j["score_vs_plan"]["key"];
    CHECK(kf["actual"].asString() == why && kf["pass"].isNull() && kf["margin"].isNull());
    CHECK(kf["status"].asString() == "not_estimable");
    return 0;
}

int checkPitched() {
    const char* label = "pitched";
    const Composition c = pitchedSong();
    KeyOptions o;
    o.mode = KeyMode::NotesOnly;
    const auto est = estimateKeyWith(c, o);
    CHECK(est.ok() && est.value().defined && est.value().key);
    ai::ConstraintSet q;
    q.key = KeySignature{2, "minor"};
    const AdherenceReport pr = promptAdherence(q, c);
    const AdherenceItem* it = promptItem(pr, "key");
    CHECK(it && it->actual.find(" (estimated from the notes") != std::string::npos);  // MG-2040 wording: estimate first
    const auto plan = instrumentPlanFromMgl(kPlan);
    CHECK(plan.ok());
    const auto doc = adherenceInstrumentJson(nullptr, plan.value(), c);
    CHECK(doc.ok());
    const Json& j = doc.value();
    CHECK(j["realised_key"]["confidence"].isNumber() && j["shipped"]["confidence"].isNumber());
    CHECK(j["declared_key"].isString());
    CHECK(j["score_vs_plan"]["key"]["pass"].isBool() && j["score_vs_plan"]["key"]["margin"].isNumber());
    return 0;
}
}  // namespace

MG_TEST_MAIN(key_not_estimable_check) {
    if (int rc = checkUndefined("empty", emptySong(), "cannot be estimated (no pitched note sounds)")) return rc;
    if (int rc = checkUndefined("drums", drumsSong(), "cannot be estimated (no pitched note sounds)")) return rc;
    if (int rc = checkUndefined("chromatic", chromaticSong(), "cannot be estimated (flat pitch-class distribution)")) return rc;
    if (int rc = checkPitched()) return rc;
    std::printf("key_not_estimable_check: OK\n");
    return 0;
}
