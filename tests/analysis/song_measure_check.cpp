// Wave-1 group G023 read-only song measures on planted songs (480 ticks to the quarter):
//  expectancy (MG-1647 backlog.cap_0233.ac01_expectation_explanation_only_model_inputs): the explanation names exactly the
//  model's inputs; planted changes to everything the model does not read leave its bytes unchanged.
//  motifs (MG-1648 backlog.cap_0234.ac01_untagged_motif_found_ostinato_not): an untagged literal repeat is a motif; a
//  pattern played back to back six times is an ostinato and never a motif.
//  dead (MG-1649 backlog.cap_0234.ac02_lead_gap_not_dead_section): a lead rest while bass and drums play is not a dead
//  section; bars where no part sounds are.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/dead_sections.h"
#include "midigenesis/analysis/expectancy_explain.h"
#include "midigenesis/analysis/motif_discovery.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

Note note(StableId id, Tick start, Tick duration, int pitch, int velocity = 90) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

// A lead line of eight quarter notes with a bass under it.
Composition expectancySong() {
    Composition c;
    Track lead;
    lead.id = 1;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    lead.program = 73;
    const int pitches[8] = {60, 62, 64, 72, 71, 69, 67, 60};
    for (int i = 0; i < 8; ++i) lead.notes.push_back(note(10 + i, i * 480, 480, pitches[i]));
    lead.notes.push_back(note(30, 0, 480, 55));  // a lower note at the same start: not the melody
    Track bass;
    bass.id = 2;
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    for (int i = 0; i < 4; ++i) bass.notes.push_back(note(40 + i, i * 960, 960, 36));
    c.tracks = {bass, lead};
    return c;
}

std::string explained(const Composition& c) {
    auto e = analysis::explainExpectancy(c);
    if (!e.ok()) return "error " + e.error().message;
    return analysis::expectancyExplanationJson(c, e.value()).dump();
}

int expectancy() {
    const Composition base = expectancySong();
    auto e = analysis::explainExpectancy(base);
    check(e.ok(), "the planted song is explained");
    if (!e.ok()) return 1;
    check(e->track == 1, "the lead track is chosen");
    check(e->melodyNotes == 8 && e->notes.size() == 7, "eight melody notes, seven scored (the higher note at a shared start)");
    const Json j = analysis::expectancyExplanationJson(base, e.value());
    std::set<std::string> model;
    for (const char* n : gen::expect::kExpectancyInputNames) model.insert(n);
    std::set<std::string> listed;
    for (const auto& n : j["model_inputs"].asArray()) listed.insert(n.asString());
    check(listed == model && j["model_inputs"].asArray().size() == 3, "model_inputs is the model's own list");
    for (const auto& n : j["notes"].asArray()) {
        std::set<std::string> keys;
        for (const auto& [k, v] : n["inputs"].asObject()) keys.insert(k);
        check(keys == model, "a note names exactly the model's inputs");
    }
    // The second melody note has no pitch before the previous one; its total is the proximity part.
    const Json& second = j["notes"].asArray()[0];
    check(second["inputs"]["pitch_before_previous"].isNull(), "the absent input is null");
    check(second["total"].asDouble() == second["parts"]["proximity"].asDouble(), "without the earlier pitch the total is the proximity");
    // Every value comes from the model itself.
    for (const auto& n : e->notes)
        check(n.parts.total == gen::expect::expectancy(n.inputs.pitchBeforePrevious, n.inputs.previousPitch, n.inputs.pitch),
              "the explained total is the model's score");

    // Planted extra inputs: none of them changes a byte.
    const std::string reference = explained(base);
    auto plant = [&](const char* what, auto change) {
        Composition c = base;
        change(c);
        check(explained(c) == reference, std::string("planted ") + what + " leaves the explanation unchanged");
    };
    plant("loudness", [](Composition& c) { for (auto& n : c.tracks[1].notes) n.velocity = 20 + static_cast<int>(n.id % 90); });
    plant("length", [](Composition& c) { for (auto& n : c.tracks[1].notes) n.duration = 60 + static_cast<Tick>(n.id * 7); });
    plant("instrument", [](Composition& c) { c.tracks[1].program = 30; });
    plant("channel", [](Composition& c) { c.tracks[1].channel = 5; });
    plant("extra track", [](Composition& c) {
        Track pad;
        pad.id = 3;
        pad.name = "Pad";
        pad.role = TrackRole::Pad;
        pad.channel = 2;
        pad.notes.push_back(note(90, 0, 3840, 48));
        c.tracks.push_back(pad);
    });

    // A pitch the model reads changes the explanation of that note and the next two.
    Composition moved = base;
    for (auto& n : moved.tracks[1].notes)
        if (n.id == 13) n.pitch = 65;
    auto m = analysis::explainExpectancy(moved);
    check(m.ok() && explained(moved) != reference, "a changed melody pitch changes the explanation");
    if (m.ok())
        for (std::size_t i = 0; i < m->notes.size(); ++i) {
            const bool touched = m->notes[i].index >= 3 && m->notes[i].index <= 5;
            const bool same = m->notes[i].inputs.pitch == e->notes[i].inputs.pitch &&
                              m->notes[i].inputs.previousPitch == e->notes[i].inputs.previousPitch &&
                              m->notes[i].inputs.pitchBeforePrevious == e->notes[i].inputs.pitchBeforePrevious;
            check(touched != same, "only the moved note and the next two read the moved pitch");
        }

    // Edge cases: one note, no pitched track, a track that does not exist.
    Composition one;
    Track solo;
    solo.role = TrackRole::Lead;
    solo.notes.push_back(note(1, 0, 480, 60));
    one.tracks.push_back(solo);
    auto o = analysis::explainExpectancy(one);
    check(o.ok() && o->notes.empty() && analysis::expectancyExplanationJson(one, o.value())["outcome"].asString() == "too_short",
          "a one-note melody is too short");
    Composition drumsOnly;
    Track d;
    d.role = TrackRole::Drums;
    d.channel = kPercussionChannel;
    d.notes.push_back(note(1, 0, 120, 36));
    drumsOnly.tracks.push_back(d);
    check(!analysis::explainExpectancy(drumsOnly).ok(), "a song without a pitched track is refused");
    check(!analysis::explainExpectancy(base, 7).ok(), "a track that does not exist is refused");
    check(analysis::explainExpectancy(base, 0).ok(), "the bass may be chosen on request");
    return failures;
}

// One lead part: motif M (five notes), three filler notes, a four-note pattern six times back to back, two filler notes,
// M again, one closing note. `transpose` moves the second M; `aa` puts the second M right after the first.
Composition motifSong(int transpose = 0, bool aa = false) {
    Composition c;
    Track t;
    t.id = 1;
    t.name = "Lead";
    t.role = TrackRole::Lead;
    StableId id = 100;
    Tick at = 0;
    auto add = [&](int pitch, Tick dur) {
        t.notes.push_back(note(id++, at, dur, pitch));
        at += dur;
    };
    auto motif = [&](int shift) {
        const int p[5] = {60, 64, 67, 65, 62};
        const Tick d[5] = {240, 240, 480, 240, 720};
        for (int i = 0; i < 5; ++i) add(p[i] + shift, d[i]);
    };
    motif(0);
    if (aa) {
        motif(transpose);
        add(45, 960);
        c.tracks.push_back(t);
        return c;
    }
    for (int p : {70, 71, 73}) add(p, 480);
    for (int r = 0; r < 6; ++r)
        for (int p : {72, 76, 79, 76}) add(p, 120);
    for (int p : {50, 52}) add(p, 480);
    motif(transpose);
    add(45, 960);
    c.tracks.push_back(t);
    return c;
}

int motifs() {
    // Untagged motif found, ostinato listed apart and never as a motif.
    const Composition base = motifSong();
    auto d = analysis::discoverMotifs(base);
    check(d.ok(), "the planted song is searched");
    if (!d.ok()) return 1;
    check(d->motifs.size() == 1, "exactly one motif (the longest figure; no sub-figure or ostinato listed again)");
    if (d->motifs.size() == 1) {
        const auto& m = d->motifs[0];
        check(m.pitches == std::vector<int>({60, 64, 67, 65, 62}), "the motif is the five-note figure");
        check(m.places.size() == 2 && m.places[0].start == 0, "both places of the motif are found");
        check(!m.tagged && !m.places[0].tagged, "the motif is reported untagged");
        for (const auto& p : m.places) check(p.start < 3360 || p.start >= 3360 + 2880, "no motif place lies inside the ostinato run");
    }
    check(d->ostinatos.size() == 1, "the pattern is one ostinato");
    if (d->ostinatos.size() == 1) {
        const auto& o = d->ostinatos[0];
        check(o.run == 6 && o.pitches == std::vector<int>({72, 76, 79, 76}), "the ostinato is the four-note pattern, run 6");
        check(o.start == 3360 && o.end == 3360 + 2880, "the ostinato span is its six statements");
    }
    const Json j = analysis::motifDiscoveryJson(base, d.value());
    check(j["schema"].asString() == analysis::kMelodyMotifsSchema && j["outcome"].asString() == "found", "the JSON names its schema");
    check(analysis::motifDiscoveryJson(base, analysis::discoverMotifs(base).value()).dump() == j.dump(), "the same song gives the same bytes");

    // Only literal repeats count.
    auto moved = analysis::discoverMotifs(motifSong(2));
    check(moved.ok() && moved->motifs.empty() && moved->ostinatos.size() == 1, "a transposed restatement is not a motif");
    // Two back to back is a motif, not an ostinato.
    auto aa = analysis::discoverMotifs(motifSong(0, true));
    check(aa.ok() && aa->motifs.size() == 1 && aa->ostinatos.empty(), "A A is a motif, not an ostinato");
    // Tags: a tagged motif says so; a tagged ostinato stays an ostinato.
    Composition tagged = base;
    for (auto& n : tagged.tracks[0].notes) n.motifId = "m1";
    auto tg = analysis::discoverMotifs(tagged);
    check(tg.ok() && tg->motifs.size() == 1 && tg->motifs[0].tagged && tg->ostinatos.size() == 1 && tg->ostinatos[0].tagged,
          "tagged notes are reported tagged and the tagged ostinato stays an ostinato");
    // Too short, drums not searched, a track that does not exist.
    Composition shortSong;
    Track s3;
    s3.role = TrackRole::Lead;
    for (int i = 0; i < 3; ++i) s3.notes.push_back(note(1 + i, i * 480, 480, 60 + i));
    shortSong.tracks.push_back(s3);
    auto sh = analysis::discoverMotifs(shortSong);
    check(sh.ok() && sh->motifs.empty() && sh->ostinatos.empty() &&
              analysis::motifDiscoveryJson(shortSong, sh.value())["outcome"].asString() == "none",
          "a three-note part has nothing to report");
    Composition withDrums = base;
    Track dr = base.tracks[0];
    dr.role = TrackRole::Drums;
    dr.channel = kPercussionChannel;
    withDrums.tracks.push_back(dr);
    auto wd = analysis::discoverMotifs(withDrums);
    check(wd.ok() && wd->tracks == std::vector<int>({0}) && wd->motifs.size() == 1, "drum parts are not searched");
    check(!analysis::discoverMotifs(base, 4).ok(), "a track that does not exist is refused");
    return failures;
}

// 4/4, 1920 ticks a bar. Lead in bars 1-2 and 5-6 (rests in bars 3-4); bass and drums in bars 1-6; nothing in bars 7-8;
// everyone again in bars 9-10. `offset` bars of silence are put before everything.
constexpr Tick kBar = 1920;
Composition deadSong(int offset = 0) {
    Composition c;
    Track lead, bass, drums;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = kPercussionChannel;
    StableId id = 1;
    auto at = [&](int bar) { return static_cast<Tick>(bar + offset) * kBar; };
    for (int b : {0, 1, 4, 5, 8, 9}) lead.notes.push_back(note(id++, at(b), kBar, 72));
    for (int b : {0, 1, 2, 3, 4, 5, 8, 9}) {
        bass.notes.push_back(note(id++, at(b), kBar, 36));
        for (int q = 0; q < 4; ++q) drums.notes.push_back(note(id++, at(b) + q * 480, 120, 36));
    }
    c.tracks = {lead, bass, drums};
    return c;
}

int deadBarsAt(const analysis::DeadSections& d, std::size_t i) { return static_cast<int>(d.findings[i].extra["first_bar"].asInt()); }
int deadLength(const analysis::DeadSections& d, std::size_t i) { return static_cast<int>(d.findings[i].extra["bars"].asInt()); }

int dead() {
    const Composition base = deadSong();
    const auto d = analysis::deadSections(base);
    check(d.barsExamined == 10, "ten bars are examined (the last note ends on the bar line, no bar is added)");
    check(d.findings.size() == 1, "one dead section; the lead rest in bars 3-4 is not dead");
    if (d.findings.size() == 1) {
        const auto& f = d.findings[0];
        check(f.code == analysis::kDeadSectionCode && f.severity == analysis::FindingSeverity::Advisory, "the finding is song.dead_section, advisory");
        check(deadBarsAt(d, 0) == 7 && deadLength(d, 0) == 2, "the dead section is bars 7-8");
        check(f.location.track == -1 && f.location.startTick == 6 * kBar && f.location.endTick == 8 * kBar && f.location.position == "7.1.0",
              "the finding is located song-wide at bar 7");
    }
    for (const auto& f : d.findings) check(f.location.startTick >= 4 * kBar || f.location.endTick <= 2 * kBar, "no finding covers bars 3-4");
    const Json j = analysis::deadSectionsJson(d);
    check(j["schema"].asString() == analysis::kFindingsSchema && j["outcome"].asString() == "dead_sections" && j["bars_examined"].asInt() == 10,
          "the result is in the shared findings form");
    check(analysis::deadSectionsJson(analysis::deadSections(base)).dump() == j.dump(), "the same song gives the same bytes");

    // A note held over the bar line keeps bar 7 alive; muted, it does not; velocity 0 never sounds.
    Track pad;
    pad.name = "Pad";
    pad.role = TrackRole::Pad;
    pad.channel = 2;
    pad.notes.push_back(note(900, 5 * kBar, kBar + 10, 60));
    Composition held = base;
    held.tracks.push_back(pad);
    const auto h = analysis::deadSections(held);
    check(h.findings.size() == 1 && deadBarsAt(h, 0) == 8 && deadLength(h, 0) == 1, "a note held into bar 7 keeps it alive");
    held.tracks.back().muted = true;
    const auto m = analysis::deadSections(held);
    check(m.findings.size() == 1 && deadBarsAt(m, 0) == 7 && deadLength(m, 0) == 2, "a muted part does not sound");
    Composition silentNote = base;
    silentNote.tracks[1].notes.push_back(note(901, 6 * kBar, kBar, 40, 0));
    const auto v = analysis::deadSections(silentNote);
    check(v.findings.size() == 1 && deadLength(v, 0) == 2, "a velocity-0 note does not sound");
    // Empty bars at the start are reported; an empty song has nothing to examine.
    const auto lead1 = analysis::deadSections(deadSong(1));
    check(lead1.findings.size() == 2 && deadBarsAt(lead1, 0) == 1 && deadLength(lead1, 0) == 1 && deadBarsAt(lead1, 1) == 8,
          "a silent first bar is reported");
    const auto none = analysis::deadSections(Composition{});
    check(none.findings.empty() && none.barsExamined == 0 && analysis::deadSectionsJson(none)["outcome"].asString() == "none",
          "an empty song has no dead section");
    // Without the full stop there is nothing to report, even though the lead rests.
    Composition playing = base;
    for (auto* t : {&playing.tracks[1], &playing.tracks[2]})
        for (int b : {6, 7}) t->notes.push_back(note(950 + static_cast<StableId>(b) + (t == &playing.tracks[1] ? 0 : 10), static_cast<Tick>(b) * kBar, 480, 38));
    check(analysis::deadSections(playing).findings.empty(), "lead rests under a playing band give no finding");
    return failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(song_measure_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "expectancy") failed = expectancy();
    if (wanted == "motifs") failed = motifs();
    if (wanted == "dead") failed = dead();
    if (failed == 0) std::printf("song_measure_check %s: OK\n", wanted.c_str());
    else std::printf("song_measure_check %s: %d failures\n", wanted.c_str(), failed);
    return failed == 0 ? 0 : 1;
}
