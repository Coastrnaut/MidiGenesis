// MG-1499 AC-1: the person can audition triplet-lead and triplet-percussion variants side by side over the straight
// beat. A planted song (straight drum beat, lead of straight eighths) is auditioned: both parts of the audio are heard and
// differ; the lead variant has every lead note on an eighth-note triplet; the percussion variant adds three notes per beat;
// the drums in both equal the song's; the song is unchanged; refusals for no lead, no beat and a bad passage.
// Contract: specs/1499-mg-1499-evaluation-rhythm-musician-measure/contracts/triplet-audition.md
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/triplet_audition.h"

using namespace mg;

#define TA_CHECK(x) do { if (!(x)) { std::printf("triplet_audition_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480;
constexpr int kBars = 8;

Note note(Tick s, Tick d, int p, int v) {
    Note n;
    n.start = s;
    n.duration = d;
    n.pitch = p;
    n.velocity = v;
    return n;
}

Composition planted(bool withDrums, bool withLead) {
    Composition c;
    c.title = "Triplet planted";
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, 4, 4);
    if (withDrums) {
        Track d;
        d.name = "Drums";
        d.role = TrackRole::Drums;
        d.channel = 9;
        for (int b = 0; b < kBars * 4; ++b) {
            d.notes.push_back(note(b * kBeat, 120, b % 2 == 0 ? 36 : 38, 100));
            d.notes.push_back(note(b * kBeat, 120, 42, 70));
            d.notes.push_back(note(b * kBeat + 240, 120, 42, 60));
        }
        c.tracks.push_back(d);
    }
    if (withLead) {
        Track l;
        l.name = "Lead";
        l.role = TrackRole::Lead;
        l.channel = 0;
        l.program = 80;
        for (int e = 0; e < kBars * 8; ++e) l.notes.push_back(note(e * 240, 220, 60 + (e % 8), 90));
        l.notes.push_back(note(120, 100, 79, 80));  // a sixteenth that collides with the second eighth on triplet 1/3
        c.tracks.push_back(l);
    }
    Track bass;
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    for (int b = 0; b < kBars; ++b) bass.notes.push_back(note(b * 4 * kBeat, 4 * kBeat - 10, 36, 90));
    c.tracks.push_back(bass);
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
        t.sortEvents();
    }
    return c;
}

const Track* track(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

std::string key(const std::vector<Note>& v) {
    std::string s;
    for (const auto& n : v) s += std::to_string(n.start) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ":" + std::to_string(n.velocity) + ";";
    return s;
}

// The song's notes of `t` starting in [a, b), moved by -a and cut at b.
std::vector<Note> passageOf(const Track& t, Tick a, Tick b) {
    std::vector<Note> out;
    for (auto n : t.notes)
        if (n.start >= a && n.start < b) {
            n.start -= a;
            n.duration = std::min(n.duration, b - a - n.start);
            out.push_back(n);
        }
    return out;
}

float peak(const audio::Buffer& b, std::size_t firstFrame, std::size_t frames) {
    float p = 0;
    for (std::size_t i = firstFrame * b.channels; i < (firstFrame + frames) * b.channels && i < b.samples.size(); ++i) p = std::max(p, std::fabs(b.samples[i]));
    return p;
}

}  // namespace

MG_TEST_MAIN(triplet_audition_check) {
    const Composition song = planted(true, true);
    const Composition before = song;

    // ---- refusals ----
    TA_CHECK(audio::tripletVariants(planted(false, true)).error().code == "audition.no_beat");
    TA_CHECK(audio::tripletVariants(planted(true, false)).error().code == "audition.no_lead");
    TA_CHECK(audio::tripletVariants(song, {100, 4}).error().code == "audition.bad_passage");
    TA_CHECK(audio::tripletVariants(song, {0, 0}).error().code == "audition.bad_passage");

    // ---- US1: two parts, both heard, different, over the song's own beat ----
    const audio::TripletPassage passage{2, 4};  // bars 3..6
    auto aud = audio::tripletAudition(song, passage);
    TA_CHECK(aud.ok());
    const auto& v = aud.value().variants;
    TA_CHECK(v.firstBar == 2 && v.bars == 4);
    const Tick a = song.timeMap.barToTick(2), b = song.timeMap.barToTick(6), len = b - a;
    // the straight beat: drums equal the song's drums in the passage, in both variants
    const auto drums = key(passageOf(*track(song, "Drums"), a, b));
    TA_CHECK(key(track(v.lead, "Drums")->notes) == drums && key(track(v.percussion, "Drums")->notes) == drums);
    TA_CHECK(key(track(v.lead, "Bass")->notes) == key(passageOf(*track(song, "Bass"), a, b)));
    // lead variant: every lead note on an eighth-note triplet, no added percussion part
    const Track* lead = track(v.lead, "Lead");
    TA_CHECK(lead && !lead->notes.empty());
    for (const auto& n : lead->notes) TA_CHECK(n.start % (kBeat / 3) == 0 && n.start < len);
    TA_CHECK(!track(v.lead, "Triplet percussion"));
    // percussion variant: lead as written, plus 3 maracas notes per beat on the triplets, accented on the beat
    TA_CHECK(key(track(v.percussion, "Lead")->notes) == key(passageOf(*track(song, "Lead"), a, b)));
    const Track* perc = track(v.percussion, "Triplet percussion");
    TA_CHECK(perc && perc->role == TrackRole::Percussion && perc->channel == 9);
    TA_CHECK(static_cast<int>(perc->notes.size()) == 4 * 4 * 3 && v.percussionAdded == 48);
    for (std::size_t i = 0; i < perc->notes.size(); ++i) {
        const auto& n = perc->notes[i];
        TA_CHECK(n.start == static_cast<Tick>(i) * (kBeat / 3) && n.pitch == audio::kTripletPercussionKey);
        TA_CHECK(n.velocity == (i % 3 == 0 ? audio::kTripletAccentVelocity : audio::kTripletVelocity));
    }
    // both parts are heard (above -40 dBFS) and differ
    const auto& buf = aud.value().audio;
    const std::size_t pFrame = static_cast<std::size_t>(std::llround(aud.value().percussionStartSeconds * buf.sampleRate));
    const std::size_t gapFrames = static_cast<std::size_t>(audio::kTripletGapSeconds * buf.sampleRate);
    TA_CHECK(pFrame > gapFrames && pFrame < buf.frames());
    const std::size_t leadFrames = pFrame - gapFrames, percFrames = buf.frames() - pFrame;
    TA_CHECK(peak(buf, 0, leadFrames) > 0.01f && peak(buf, pFrame, percFrames) > 0.01f);
    TA_CHECK(peak(buf, leadFrames, gapFrames) == 0.0f);  // the silence between
    std::vector<float> partA(buf.samples.begin(), buf.samples.begin() + static_cast<long>(leadFrames * buf.channels));
    std::vector<float> partB(buf.samples.begin() + static_cast<long>(pFrame * buf.channels), buf.samples.end());
    TA_CHECK(partA != partB);
    // the song is unchanged
    TA_CHECK(projectText(song) == projectText(before));

    // ---- US2: counts (passage from bar 1 holds the planted collision) ----
    auto whole = audio::tripletVariants(song, {0, 1});
    TA_CHECK(whole.ok());
    // bar 1: 8 eighths (4 on the beat stay, 4 off-beat move to 1/3) and the sixteenth at 120 (moves to 1/3, earlier
    // onset than the eighth at 240, so the eighth is dropped)
    TA_CHECK(whole.value().leadDropped == 1);
    TA_CHECK(whole.value().leadMoved == 4);
    TA_CHECK(track(whole.value().lead, "Lead")->notes.size() == 8);

    std::printf("triplet_audition_check: OK (moved %d, dropped %d, added %d; parts %.2f s and %.2f s)\n", v.leadMoved, v.leadDropped,
                v.percussionAdded, static_cast<double>(leadFrames) / buf.sampleRate, static_cast<double>(percFrames) / buf.sampleRate);
    return 0;
}
