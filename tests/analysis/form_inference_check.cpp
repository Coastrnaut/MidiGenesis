// MG-2029 evaluation.form_inference (specs/2029-mg-2029-evaluation-form-and-tension-system-measure-part-2), AC-2:
//   planted  50 songs from a fixed seed: each picks a form (AABA, ABAB, ABAC, AABB, ABCA, ABACABA, ABABCB), writes new
//            random lead, chord and bass material for each new letter, copies it for each repeat with a random
//            transposition of 0..+5 and up to one changed note in ten, plays the same drums in every section and, in
//            about a third, holds a pedal note under every section; at least 45 of 50 match up to renaming.
//   chorus   the last chorus is the first moved up a whole tone: same letter, transpose +2.
//   labels   the same song with renamed (and all-equal) labels: identical reading and JSON.
//   pedal    two sections sharing only a held pedal under different material get different letters; two sections
//            holding only the same pedal are not a repeat.
//   no sections: 4-bar blocks; determinism (two runs give equal JSON).
// Usage: form_inference_check
#include "mg_test_main.h"

#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/form_inference.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

struct Lcg {
    std::uint64_t s;
    explicit Lcg(std::uint64_t seed) : s(seed * 2654435761u + 1) {}
    int range(int lo, int hi) {  // inclusive
        s = s * 6364136223846793005ull + 1442695040888963407ull;
        return lo + static_cast<int>((s >> 33) % static_cast<std::uint64_t>(hi - lo + 1));
    }
};

Note note(Tick start, Tick dur, int pitch, int vel = 90) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}

Track track(const char* name, TrackRole role, int channel) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

// Material for one letter: notes relative to the section start, per track (0 lead, 1 chords, 2 bass).
using Material = std::vector<std::vector<Note>>;

Material newMaterial(Lcg& rng, int bars) {
    Material m(3);
    for (Tick t = 0; t < bars * kBar;) {  // lead: eighths and quarters
        const Tick d = rng.range(0, 1) ? kBeat / 2 : kBeat;
        if (rng.range(0, 5) != 0) m[0].push_back(note(t, d, rng.range(62, 79)));
        t += d;
    }
    for (int b = 0; b < bars; ++b) {
        const int root = rng.range(48, 59);
        for (int half = 0; half < 2; ++half)
            for (int p : {root, root + 4, root + 7}) m[1].push_back(note(b * kBar + half * 2 * kBeat, 2 * kBeat, p, 70));
        for (int q = 0; q < 4; ++q) m[2].push_back(note(b * kBar + q * kBeat, kBeat, root - 12 + (q % 2 ? 7 : 0), 85));
    }
    return m;
}

Composition plant(const std::string& form, int bars, bool pedal, std::uint64_t seed) {
    Lcg rng(seed);
    Composition c;
    c.tracks = {track("lead", TrackRole::Lead, 0), track("keys", TrackRole::Chords, 1), track("bass", TrackRole::Bass, 2),
                track("drums", TrackRole::Drums, kPercussionChannel)};
    if (pedal) c.tracks.push_back(track("pad", TrackRole::Pad, 3));
    std::map<char, Material> mats;
    for (std::size_t i = 0; i < form.size(); ++i) {
        const Tick s0 = static_cast<Tick>(i) * bars * kBar;
        const char L = form[i];
        int shift = 0;
        Material m;
        if (!mats.count(L)) {
            mats[L] = newMaterial(rng, bars);
            m = mats[L];
        } else {
            m = mats[L];
            shift = rng.range(0, 5);
            for (auto& part : m)
                for (auto& n : part) {
                    n.pitch += shift;
                    if (rng.range(0, 9) == 0) n.pitch += rng.range(1, 3);  // up to about one changed note in ten
                }
        }
        for (std::size_t p = 0; p < 3; ++p)
            for (Note n : m[p]) {
                n.start += s0;
                c.tracks[p].notes.push_back(n);
            }
        for (int b = 0; b < bars; ++b)  // the same drums everywhere
            for (int s = 0; s < 8; ++s) {
                c.tracks[3].notes.push_back(note(s0 + b * kBar + s * kBeat / 2, 60, 42, 70));
                if (s % 4 == 0) c.tracks[3].notes.push_back(note(s0 + b * kBar + s * kBeat / 2, 60, 36, 110));
                if (s % 4 == 2) c.tracks[3].notes.push_back(note(s0 + b * kBar + s * kBeat / 2, 60, 38, 100));
            }
        if (pedal) c.tracks[4].notes.push_back(note(s0, bars * kBar, 36, 60));
        Section sec;
        sec.label = std::string("part_") + L;
        sec.type = "custom";
        sec.startBar = static_cast<int>(i) * bars;
        sec.bars = bars;
        c.sections.push_back(sec);
    }
    return c;
}

// Relabels a letter sequence in order of first appearance.
std::string canonical(const std::vector<std::string>& letters) {
    std::map<std::string, char> m;
    std::string out;
    for (const auto& l : letters) {
        if (!m.count(l)) m[l] = static_cast<char>('A' + m.size());
        out += m[l];
    }
    return out;
}

std::vector<std::string> lettersOf(const FormReading& r) {
    std::vector<std::string> v;
    for (const auto& u : r.units) v.push_back(u.letter);
    return v;
}

int planted() {
    const std::vector<std::string> forms = {"AABA", "ABAB", "ABAC", "AABB", "ABCA", "ABACABA", "ABABCB"};
    Lcg pick(2029);
    int ok = 0;
    for (int k = 0; k < 50; ++k) {
        const std::string form = forms[static_cast<std::size_t>(pick.range(0, static_cast<int>(forms.size()) - 1))];
        const int bars = pick.range(0, 1) ? 4 : 8;
        const bool pedal = pick.range(0, 2) == 0;
        const Composition c = plant(form, bars, pedal, 1000 + static_cast<std::uint64_t>(k));
        const FormReading r = inferForm(c);
        const std::string got = canonical(lettersOf(r));
        const bool match = got == form;  // the planted forms are already in order of first appearance
        if (match) ++ok;
        else std::printf("fixture %d: planted %s, inferred %s (%s)\n", k + 1, form.c_str(), got.c_str(), r.form.c_str());
    }
    std::printf("planted fixtures matched up to renaming: %d of 50\n", ok);
    CHECK(ok >= 45);
    return 0;
}

int chorus() {
    // verse, chorus, verse, chorus + 2 semitones, no other change.
    Composition c = plant("ABAB", 4, false, 77);
    // Rebuild the last chorus exactly as the first one moved up a whole tone (the planter adds random changes).
    const Tick c1 = 1 * 4 * kBar, c2 = 3 * 4 * kBar;
    for (std::size_t p = 0; p < 3; ++p) {
        auto& notes = c.tracks[p].notes;
        std::vector<Note> keep, moved;
        for (const auto& n : notes) {
            if (n.start >= c2) continue;
            keep.push_back(n);
            if (n.start >= c1 && n.start < c1 + 4 * kBar) {
                Note x = n;
                x.start += c2 - c1;
                x.pitch += 2;
                moved.push_back(x);
            }
        }
        keep.insert(keep.end(), moved.begin(), moved.end());
        notes = keep;
    }
    const FormReading r = inferForm(c);
    CHECK(r.units.size() == 4);
    CHECK(r.units[3].letter == r.units[1].letter);
    CHECK(r.units[3].repeats == 1);
    CHECK(r.units[3].transpose == 2);
    CHECK(r.units[3].similarity == 1.0);
    CHECK(r.units[1].letter != r.units[0].letter);
    std::printf("transposed chorus: %s, last chorus repeats unit 2 at %+d\n", r.form.c_str(), r.units[3].transpose);
    return 0;
}

int labels() {
    Composition c = plant("AABA", 4, true, 99);
    const FormReading a = inferForm(c);
    Composition renamed = c, same = c;
    const std::vector<std::string> names = {"chorus", "x1", "bridge", "intro"};
    for (std::size_t i = 0; i < renamed.sections.size(); ++i) {
        renamed.sections[i].label = names[i % names.size()];
        renamed.sections[i].type = i % 2 ? "chorus" : "verse";
        same.sections[i].label = "s";
        same.sections[i].type = "custom";
    }
    const std::string ja = formReadingJson(a).dump();
    CHECK(formReadingJson(inferForm(renamed)).dump() == ja);
    CHECK(formReadingJson(inferForm(same)).dump() == ja);
    CHECK(formReadingJson(inferForm(c)).dump() == ja);  // deterministic
    CHECK(a.basis == "sections");
    std::printf("renamed labels: %s in every labelling\n", a.form.c_str());
    return 0;
}

int pedal() {
    // Two sections over the same held pedal with different (sparse) material above it.
    Composition c;
    c.tracks = {track("pad", TrackRole::Pad, 0), track("lead", TrackRole::Lead, 1)};
    for (int s = 0; s < 2; ++s) {
        c.tracks[0].notes.push_back(note(s * 4 * kBar, 4 * kBar, 36, 60));
        Section sec;
        sec.label = "same";
        sec.startBar = s * 4;
        sec.bars = 4;
        c.sections.push_back(sec);
    }
    for (int q = 0; q < 8; ++q) c.tracks[1].notes.push_back(note(q * kBeat, kBeat, 60 + q));
    for (int q = 0; q < 8; ++q) c.tracks[1].notes.push_back(note(4 * kBar + q * 2 * kBeat + kBeat / 2, kBeat, 72 - q * 2));
    FormReading r = inferForm(c);
    CHECK(r.units.size() == 2 && r.units[1].letter != r.units[0].letter && r.units[1].repeats == -1);
    // Two sections that hold only the same pedal: too little evidence for a repeat.
    c.tracks[1].notes.clear();
    r = inferForm(c);
    CHECK(r.units.size() == 2 && r.units[1].repeats == -1 && r.units[1].letter == "B");
    CHECK(r.units[0].onsets == 1 && r.units[1].onsets == 1);
    // A pedal held across both sections (one note) adds nothing to the second section.
    c.tracks[0].notes = {note(0, 8 * kBar, 36, 60)};
    r = inferForm(c);
    CHECK(r.units[1].onsets == 0 && r.units[1].repeats == -1);
    std::printf("held pedal: never a repeat\n");
    return 0;
}

int blocks() {
    Composition c = plant("ABAB", 4, false, 55);
    c.sections.clear();
    const FormReading r = inferForm(c);
    CHECK(r.basis == "blocks4");
    CHECK(r.units.size() == 4);
    CHECK(canonical(lettersOf(r)) == "ABAB");
    std::printf("no sections: 4-bar blocks read %s\n", r.form.c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN(form_inference_check) {
    if (planted() || chorus() || labels() || pedal() || blocks()) return 1;
    std::printf("form_inference_check: OK\n");
    return 0;
}
