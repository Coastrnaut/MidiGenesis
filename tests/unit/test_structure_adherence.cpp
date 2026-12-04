// MG-271 structure adherence: planted violations with exact regions and hard/soft categories, satisfied
// pieces, plan / compose-request conversion, explicit exclusions and invalid requests. Written before the
// implementation. 4/4, 120 BPM, PPQ 480 (one bar = 1920 ticks). Fixtures are synthetic; no prompt set is read.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/structure_adherence.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

namespace {
constexpr Tick kBar = 1920;
struct Planted {
    Composition c;
    StableId cSharp = 0;
    std::vector<StableId> padIds;
};
// Section a = bars 0-3 (Lead quarters, m1 tagged in bar 0, Bass whole notes); section b = bars 4-5 (Lead eighths,
// Pad chord in bar 5). One Lead C# planted in bar 2. Densities: a 20 notes / 4 bars = 5, b 19 / 2 = 9.5.
Planted planted() {
    Planted p;
    Composition& c = p.c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "verse", 0, 4, 0.3, 0.3, false}, {"b", "chorus", 4, 2, 0.9, 0.6, false}};
    c.motifs.push_back({"m1", {0, 2, 4, 5}, {480, 480, 480, 480}, "test"});
    Track lead = fxTrack(c, TrackRole::Lead, 0), bass = fxTrack(c, TrackRole::Bass, 1), pad = fxTrack(c, TrackRole::Pad, 2);
    const int scale[] = {60, 62, 64, 65, 67, 69, 71, 72};
    for (int i = 0; i < 16; ++i) {
        fxNote(c, lead, Tick(i) * 480, 440, scale[i % 8]);
        if (i < 4) lead.notes.back().motifId = "m1";
        if (i == 9) { lead.notes.back().pitch = 61; p.cSharp = lead.notes.back().id; }  // bar 2, beat 2
    }
    for (int i = 0; i < 16; ++i) fxNote(c, lead, 4 * kBar + Tick(i) * 240, 200, scale[i % 8]);
    for (int b = 0; b < 4; ++b) fxNote(c, bass, Tick(b) * kBar, 1800, 36);
    for (int x : {60, 64, 67}) { fxNote(c, pad, 5 * kBar, 1800, x); p.padIds.push_back(pad.notes.back().id); }
    c.tracks = {lead, bass, pad};
    return p;
}
StructureRequest plantedRequest() {
    StructureRequest r;
    SectionRequest a;
    a.label = "a"; a.bars = 4; a.energy = 0.1; a.requiredRoles = {TrackRole::Lead};
    SectionRequest b;
    b.label = "b"; b.bars = 4; b.energy = 1.0; b.requiredRoles = {TrackRole::Bass}; b.excludedRoles = {TrackRole::Pad};
    b.motifReturn = "m1"; b.key = KeySignature{7, "major"};
    SectionRequest cc;
    cc.label = "c"; cc.bars = 2;
    r.sections = {a, b, cc};
    r.requiredRoles = {TrackRole::Lead};
    r.excludedPitchClasses = {1};
    return r;
}
const StructureAdherenceItem* find(const StructureAdherenceReport& r, const std::string& constraint, int section, bool satisfied) {
    for (const auto& i : r.items)
        if (i.constraint == constraint && i.region.sectionIndex == section && i.satisfied == satisfied) return &i;
    return nullptr;
}
int unsatisfied(const StructureAdherenceReport& r) { return int(std::count_if(r.items.begin(), r.items.end(), [](auto& i) { return !i.satisfied; })); }
}  // namespace

class TestStructureAdherence : public QObject {
    Q_OBJECT
private slots:
    // US1: every planted fault is reported once with its exact region and category.
    void plantedViolations() {
        auto p = planted();
        auto res = evaluateStructureAdherence(plantedRequest(), p.c);
        QVERIFY(res.ok());
        const auto& r = res.value();
        QCOMPARE(unsatisfied(r), 9);
        QCOMPARE(r.hardViolations, 6);
        QCOMPARE(r.softViolations, 3);

        auto* energy = find(r, "section.energy", 0, false);
        QVERIFY(energy && !energy->hard);
        QCOMPARE(energy->region.startBar, 0);
        QCOMPARE(energy->region.endBar, 4);
        QCOMPARE(energy->region.endTick, 4 * kBar);
        QCOMPARE(energy->region.section, std::string("a"));

        auto* bars = find(r, "section.bars", 1, false);
        QVERIFY(bars && bars->hard);
        QCOMPARE(bars->region.startBar, 4);
        QCOMPARE(bars->region.endBar, 6);
        QCOMPARE(bars->requested, std::string("4"));
        QCOMPARE(bars->actual, std::string("2"));

        auto* bass = find(r, "section.required_role", 1, false);
        QVERIFY(bass && bass->hard);
        QVERIFY(bass->requested.find("bass") != std::string::npos);
        QCOMPARE(bass->region.track, -1);
        QCOMPARE(bass->region.startTick, 4 * kBar);

        auto* pad = find(r, "section.excluded_role", 1, false);
        QVERIFY(pad && pad->hard);
        QCOMPARE(pad->region.track, 2);
        QCOMPARE(pad->region.startBar, 5);
        QCOMPARE(pad->region.endBar, 6);
        QCOMPARE(pad->region.startTick, 5 * kBar);
        QCOMPARE(pad->region.endTick, 5 * kBar + 1800);
        auto ids = pad->region.noteIds;
        std::sort(ids.begin(), ids.end());
        QVERIFY(ids == p.padIds);

        auto* motif = find(r, "section.motif_return", 1, false);
        QVERIFY(motif && !motif->hard);
        auto* key = find(r, "section.key", 1, false);
        QVERIFY(key && key->hard);
        QVERIFY(key->actual.find("C major") != std::string::npos);
        auto* est = find(r, "section.key_estimate", 1, false);
        QVERIFY(est && !est->hard);

        auto* missing = find(r, "section.exists", 2, false);
        QVERIFY(missing && missing->hard);
        QCOMPARE(missing->region.startBar, 8);
        QCOMPARE(missing->region.endBar, 10);
        QCOMPARE(missing->region.section, std::string("c"));

        auto* pc = find(r, "song.excluded_pitch_class", -1, false);
        QVERIFY(pc && pc->hard);
        QCOMPARE(pc->region.track, 0);
        QCOMPARE(pc->region.startBar, 2);
        QCOMPARE(pc->region.endBar, 3);
        QVERIFY(pc->region.noteIds == std::vector<StableId>{p.cSharp});
        QCOMPARE(pc->region.startTick, Tick(9) * 480);

        // satisfied items are present too
        QVERIFY(find(r, "section.bars", 0, true));
        QVERIFY(find(r, "section.label", 1, true));
        QVERIFY(find(r, "section.energy", 1, true));
        QVERIFY(find(r, "section.required_role", 0, true));
        QVERIFY(find(r, "song.required_role", -1, true));
        // weighted score: hard 2, soft 1
        double total = 0, ok = 0;
        for (const auto& i : r.items) { double w = i.hard ? 2 : 1; total += w; if (i.satisfied) ok += w; }
        QCOMPARE(r.score, ok / total);
    }
    void satisfiedPiece() {
        auto p = planted();
        StructureRequest r;
        SectionRequest a;
        a.label = "a"; a.bars = 4; a.energy = 5.0 / 9.5; a.requiredRoles = {TrackRole::Lead, TrackRole::Bass}; a.motifReturn = "m1"; a.key = KeySignature{0, "ionian"};
        SectionRequest b;
        b.label = "b"; b.bars = 2; b.energy = 1.0; b.excludedRoles = {TrackRole::Drums};
        r.sections = {a, b};
        r.requiredRoles = {TrackRole::Lead, TrackRole::Pad};
        r.excludedPitchClasses = {3, 8};
        r.durationSeconds = 12.0;  // 6 bars at 120 BPM
        auto res = evaluateStructureAdherence(r, p.c);
        QVERIFY(res.ok());
        for (const auto& i : res.value().items) QVERIFY2(i.satisfied, (i.constraint + " " + i.requested + " / " + i.actual).c_str());
        QCOMPARE(res.value().score, 1.0);
        QCOMPARE(res.value().hardViolations, 0);
        auto empty = evaluateStructureAdherence(StructureRequest{}, p.c);
        QVERIFY(empty.ok());
        QVERIFY(empty.value().items.empty());
        QCOMPARE(empty.value().score, 1.0);
    }
    void regionsUseExclusiveEndBar() {
        auto p = planted();
        auto r = evaluateStructureAdherence(plantedRequest(), p.c).value();
        for (const auto& i : r.items) {
            QVERIFY2(i.region.endBar > i.region.startBar || i.region.sectionIndex == -1, i.constraint.c_str());
            QVERIFY2(i.region.endTick > i.region.startTick, i.constraint.c_str());
        }
    }
    void keyChangeSatisfies() {
        auto p = planted();
        p.c.keyChanges.push_back({4, KeySignature{7, "major"}});
        auto r = evaluateStructureAdherence(plantedRequest(), p.c).value();
        QVERIFY(find(r, "section.key", 1, true));
        QCOMPARE(r.hardViolations, 5);
    }
    // Defect fix (research, 2026-12-03): the per-section estimate reads the section's own notes only. Section a
    // (bars 0-3) is a near tie between C major and A minor on its notes (C major wins); the song-final chord Am in
    // section b (G major notes) must neither move section a's estimate nor stand in for evidence in either section.
    void keyEstimateReadsSectionNotesOnly() {
        Composition c;
        c.key = {0, "major"};
        c.keyChanges.push_back({4, KeySignature{7, "major"}});
        c.timeMap.setTempo(0, 120);
        c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}, {"b", "chorus", 4, 4, 0.5, 0.5, false}};
        Track lead = fxTrack(c, TrackRole::Lead, 0);
        Tick at = 0;
        for (int p : {60, 72, 62, 64, 65, 67, 79, 69, 81, 71}) { fxNote(c, lead, at, 480, p); at += 480; }  // C2 D E F G2 A2 B
        at = 4 * kBar;
        for (int p : {67, 79, 67, 69, 71, 83, 72, 74, 86, 76, 78}) { fxNote(c, lead, at, 480, p); at += 480; }  // G3 A B2 C D2 E F#
        c.tracks = {lead};
        c.chords.push_back({0, 4 * kBar, "C", "I", 0, {0, 4, 7}, -1, false});
        c.chords.push_back({4 * kBar, 3 * kBar, "G", "I", 7, {7, 11, 2}, -1, false});
        c.chords.push_back({7 * kBar, kBar, "Am", "ii", 9, {9, 0, 4}, -1, false});
        StructureRequest q;
        SectionRequest a;
        a.key = KeySignature{0, "major"};
        SectionRequest b;
        b.key = KeySignature{7, "major"};
        q.sections = {a, b};
        auto r = evaluateStructureAdherence(q, c).value();
        auto* ea = find(r, "section.key_estimate", 0, true);
        QVERIFY2(ea, "section a estimate must be C major from its own notes");
        QVERIFY(ea->actual.find("C major") != std::string::npos);
        auto* eb = find(r, "section.key_estimate", 1, true);
        QVERIFY2(eb, "section b estimate must be G major from its own notes");
        QVERIFY(eb->actual.find("G major") != std::string::npos);
    }
    // US2
    void fromPlan() {
        ai::SongPlan plan;
        plan.key = KeySignature{2, "minor"};
        plan.sections = {ai::PlanSection{"intro", "intro", 8, 0.2, ""}, ai::PlanSection{"drop", "climax", 16, 0.9, ""}};
        plan.tracks = {ai::TrackPlan{TrackRole::Lead, "", "", ""}, ai::TrackPlan{TrackRole::Bass, "", "", ""}};
        auto r = structureRequestFromPlan(plan);
        QCOMPARE(r.sections.size(), std::size_t(2));
        QCOMPARE(r.sections[0].label, std::string("intro"));
        QCOMPARE(*r.sections[1].bars, 16);
        QCOMPARE(*r.sections[0].energy, 0.2);
        QVERIFY(r.sections[0].key.has_value() && r.sections[0].key->tonic == 2);
        QVERIFY(!r.sections[1].key.has_value());
        QVERIFY((r.requiredRoles == std::vector<TrackRole>{TrackRole::Lead, TrackRole::Bass}));
    }
    void composedPieceHasNoHardViolation() {
        gen::ComposeRequest req;
        req.preset = "progressive_trance";
        req.tempo = 128;
        req.key = KeySignature{2, "minor"};
        req.seed = 11;
        req.sections = {gen::FormSection{"intro", "intro", 8, 0.3}, gen::FormSection{"theme", "chorus", 8, 0.9}};
        auto comp = gen::composeSong(req);
        QVERIFY(comp.ok());
        auto sr = structureRequestFromCompose(req);
        QCOMPARE(sr.sections.size(), std::size_t(2));
        auto r = evaluateStructureAdherence(sr, comp.value());
        QVERIFY(r.ok());
        for (const auto& i : r.value().items)
            if (i.hard) QVERIFY2(i.satisfied, (i.constraint + " " + i.requested + " / " + i.actual).c_str());
        QCOMPARE(r.value().hardViolations, 0);
    }
    // US3
    void songExclusions() {
        auto p = planted();
        Track drums = fxTrack(p.c, TrackRole::Drums, 9);
        std::vector<StableId> drumIds;
        for (int i = 0; i < 4; ++i) { fxNote(p.c, drums, Tick(i) * kBar + 960, 120, 37); drumIds.push_back(drums.notes.back().id); }  // pitch class 1, ignored for pitch classes
        p.c.tracks.push_back(drums);
        StructureRequest r;
        r.excludedRoles = {TrackRole::Drums, TrackRole::Strings};
        r.excludedPitchClasses = {1};
        auto res = evaluateStructureAdherence(r, p.c).value();
        auto* d = find(res, "song.excluded_role", -1, false);
        QVERIFY(d && d->hard);
        QCOMPARE(d->region.track, 3);
        QCOMPARE(d->region.startBar, 0);
        QCOMPARE(d->region.endBar, 4);
        QVERIFY(d->region.noteIds == drumIds);
        QVERIFY(find(res, "song.excluded_role", -1, true));  // strings absent
        int pcItems = 0;
        for (const auto& i : res.items)
            if (i.constraint == "song.excluded_pitch_class" && !i.satisfied) { ++pcItems; QCOMPARE(i.region.track, 0); }
        QCOMPARE(pcItems, 1);  // only the Lead C#, never the drums
        StructureRequest clean;
        clean.excludedPitchClasses = {3};
        auto cr = evaluateStructureAdherence(clean, p.c).value();
        QCOMPARE(cr.items.size(), std::size_t(1));
        QVERIFY(cr.items[0].satisfied);
        QCOMPARE(cr.items[0].region.sectionIndex, -1);
    }
    void missingSection() {
        auto p = planted();
        StructureRequest r;
        SectionRequest s;
        s.bars = 3;
        r.sections = {s, s, s, s};  // composition has 2 sections
        auto res = evaluateStructureAdherence(r, p.c).value();
        auto* m2 = find(res, "section.exists", 2, false);
        auto* m3 = find(res, "section.exists", 3, false);
        QVERIFY(m2 && m3);
        QCOMPARE(m2->region.startBar, 6);  // requested cumulative position 3 + 3
        QCOMPARE(m3->region.startBar, 9);
        QCOMPARE(m3->region.endBar, 12);
    }
    // Convergence T012
    void durationLabelAndNoNotes() {
        auto p = planted();
        StructureRequest r;
        r.durationSeconds = 30.0;
        SectionRequest a;
        a.label = "intro";
        r.sections = {a};
        auto res = evaluateStructureAdherence(r, p.c).value();
        auto* d = find(res, "song.duration", -1, false);
        QVERIFY(d && d->hard);
        QCOMPARE(d->region.startBar, 0);
        QCOMPARE(d->region.endBar, 6);
        auto* l = find(res, "section.label", 0, false);
        QVERIFY(l && !l->hard);
        QCOMPARE(l->actual, std::string("a"));
        Composition empty;
        empty.timeMap.setTempo(0, 120);
        empty.sections = {{"a", "verse", 0, 2, 0.5, 0.5, false}};
        SectionRequest s;
        s.energy = 0.5;
        s.key = KeySignature{0, "major"};
        StructureRequest q;
        q.sections = {s};
        auto e = evaluateStructureAdherence(q, empty).value();
        auto* en = find(e, "section.energy", 0, false);
        QVERIFY(en && !en->hard && en->actual == "no notes");
        auto* ke = find(e, "section.key_estimate", 0, false);
        QVERIFY(ke && !ke->hard && ke->actual == "no pitched notes");
        QVERIFY(find(e, "section.key", 0, true));
    }
    // Convergence T013
    void fromComposeRoles() {
        gen::ComposeRequest req;
        req.roles = {TrackRole::Lead, TrackRole::Bass, TrackRole::Lead};
        req.sections = {gen::FormSection{"a", "verse", 4, 0.5}};
        auto r = structureRequestFromCompose(req);
        QVERIFY((r.requiredRoles == std::vector<TrackRole>{TrackRole::Lead, TrackRole::Bass}));
        QVERIFY(!r.sections[0].key.has_value());
        auto res = evaluateStructureAdherence(r, planted().c).value();
        for (const auto& i : res.items) QVERIFY(i.constraint != "section.key" && i.constraint != "section.key_estimate");
    }
    void badRequest() {
        auto p = planted();
        std::vector<StructureRequest> bad(5);
        bad[0].sections = {SectionRequest{}}; bad[0].sections[0].energy = 1.5;
        bad[1].sections = {SectionRequest{}}; bad[1].sections[0].bars = 0;
        bad[2].excludedPitchClasses = {12};
        bad[3].energyTolerance = -0.1;
        bad[4].durationSeconds = 0.0;
        for (const auto& r : bad) {
            auto res = evaluateStructureAdherence(r, p.c);
            QVERIFY(!res.ok());
            QCOMPARE(res.error().code, std::string("adherence.bad_request"));
        }
    }
    void readOnly() {
        auto p = planted();
        const std::string before = toJson(p.c).dump(-1);
        (void)evaluateStructureAdherence(plantedRequest(), p.c);
        QCOMPARE(toJson(p.c).dump(-1), before);
    }
    void promptAdherenceUnchanged() {
        auto p = planted();
        ai::ConstraintSet q;
        q.tempo = 120;
        q.key = KeySignature{0, "major"};
        q.instruments = {TrackRole::Lead, TrackRole::Strings};
        auto rep = promptAdherence(q, p.c);
        QCOMPARE(rep.items.size(), std::size_t(4));
        QVERIFY(rep.hardViolations);  // strings missing
        QCOMPARE(rep.score, 6.0 / 8.0);
    }
};

MG_QTEST_GUILESS_MAIN(test_structure_adherence, TestStructureAdherence)
#include "test_structure_adherence.moc"
