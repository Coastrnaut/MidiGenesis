// MG-4191: the chord checker names vi7, I7 and IV7 (major) and i7 (minor) in every key, keeps every name and every tie it
// gives today, and still does not judge a cadence on the four (specs/4191-mg-4191-chord-names-minor-sevenths).
// Synthetic songs built here (four voices, one chord a bar, 4/4 at 480 ticks a beat); no fixture.
//   ac01  the four in every key they belong to (48 cases): the label names them (status labelled, root, quality); a
//         chord-map span written with a chord symbol only, or with the written roman "vi7", gives the name as the
//         detail of the not-applicable entry; a bVII span gives no detail;
//   ac02  every chord the present table names keeps its name in 12 keys; A, C and G in a major key (A minor seventh and
//         A half-diminished seventh fit equally) stays a tie, as with the present table; D F A C E over F in C major (ii7
//         and IV7 fit equally) stays ii7, in 12 keys;
//   ac03  G7 to Am7, G7 to Cmaj7 and Fmaj7 to C at a phrase end in C major, both readings: not applicable,
//         unknown_chord, with the name as detail (the penultimate first), never a cad.type finding; G7 to C stays PAC.
// Argument: ac01 | ac02 | ac03 (each prints "mg4191_seventh_names_check: OK <part>").
// Planted (spec-handover patches on src/theory/checkers_harmony.cpp): planted-4191-table.patch fails ac01,
// planted-4191-tie.patch fails ac02, planted-4191-vocab.patch fails ac03.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/theory/checkers_harmony.h"

namespace {
using namespace mg;
using namespace mg::theory;

constexpr Tick kBar = 1920;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    if (failures < 60) std::printf("mg4191_seventh_names_check: FAIL %s\n", what.c_str());
    ++failures;
}

int pcOf(int x) { return ((x % 12) + 12) % 12; }

struct Chord {
    int root;                 // pitch class
    std::vector<int> iv;      // intervals above the root
    std::string roman;        // written roman of the chord-map span ("" = chord symbol only)
};

const std::vector<int> kMaj = {0, 4, 7}, kMin = {0, 3, 7}, kDim = {0, 3, 6}, kDom7 = {0, 4, 7, 10}, kMaj7 = {0, 4, 7, 11},
                       kMin7 = {0, 3, 7, 10}, kHdim7 = {0, 3, 6, 10}, kDim7 = {0, 3, 6, 9};

// Four voices, highest first: the root in the bass (36 + root), the other tones from 60 up; a triad doubles its root.
std::vector<int> voicing(const Chord& ch) {
    std::vector<int> upper;
    for (std::size_t i = 1; i < ch.iv.size(); ++i) upper.push_back(60 + pcOf(ch.root + ch.iv[i]));
    if (ch.iv.size() == 3) upper.push_back(72 + pcOf(ch.root));
    std::sort(upper.begin(), upper.end());
    std::vector<int> v(upper.rbegin(), upper.rend());
    v.push_back(36 + pcOf(ch.root));
    return v;  // 4 pitches, highest first
}

// A song of one chord a bar, a declared key, a chord map and one section over the whole song.
Composition song(int tonic, bool minor, const std::vector<Chord>& chords) {
    Composition c;
    c.key = {tonic, minor ? "minor" : "major"};
    c.keyDeclared = true;
    const char* names[] = {"S", "A", "T", "B"};
    for (int v = 0; v < 4; ++v) {
        Track t;
        t.name = names[v];
        c.tracks.push_back(t);
    }
    Tick at = 0;
    for (const auto& ch : chords) {
        const auto p = voicing(ch);
        for (int v = 0; v < 4; ++v) {
            Note n;
            n.start = at;
            n.duration = kBar;
            n.pitch = p[static_cast<std::size_t>(v)];
            c.tracks[static_cast<std::size_t>(v)].notes.push_back(n);
        }
        ChordEvent e;
        e.start = at;
        e.duration = kBar;
        e.roman = ch.roman;
        e.root = pcOf(ch.root);
        for (int x : ch.iv) e.pitchClasses.push_back(pcOf(ch.root + x));
        std::sort(e.pitchClasses.begin(), e.pitchClasses.end());
        c.chords.push_back(e);
        at += kBar;
    }
    Section s;
    s.label = "verse";
    s.type = "verse";
    s.startBar = 0;
    s.bars = static_cast<int>(chords.size());
    c.sections.push_back(s);
    return c;
}

CadenceOptions endAt(Tick tf) {
    CadenceOptions o;
    o.phraseEnds = std::vector<Tick>{tf};
    return o;
}

// The not-applicable entry at tick tf (reason and detail), or "-" when there is none.
std::string naAt(const CadenceModeReport& r, Tick tf) {
    for (const auto& n : r.notApplicable)
        if (n.tick && *n.tick == tf) return n.reason + "|" + n.detail;
    return "-";
}

bool judgedAt(const CadenceModeReport& r, Tick tf, const std::string& subtype = "") {
    for (const auto& f : r.findings)
        if (f.tick == tf && (subtype.empty() || f.subtype == subtype)) return true;
    return false;
}

std::string keyName(int tonic, bool minor) { return std::to_string(tonic) + (minor ? " minor" : " major"); }

struct Named {
    int offset;
    const std::vector<int>* iv;
    const char* quality;
    const char* name;
    bool minor;
};
const std::vector<Named> kFour = {{9, &kMin7, "min7", "vi7", false},
                                  {0, &kMaj7, "maj7", "I7", false},
                                  {5, &kMaj7, "maj7", "IV7", false},
                                  {0, &kMin7, "min7", "i7", true}};

int ac01() {
    int cases = 0;
    for (const auto& n : kFour)
        for (int t = 0; t < 12; ++t) {
            ++cases;
            const Chord ch{t + n.offset, *n.iv, ""};
            const Composition c = song(t, n.minor, {ch});
            const SpanLabel l = labelSpan(c, 0, kBar, c.key);
            const std::string at = std::string(n.name) + " in " + keyName(t, n.minor);
            check(l.status == SpanLabel::Status::Labelled && l.roman == n.name,
                  at + ": the label is " + toJson(l).dump());
            check(l.root == pcOf(t + n.offset) && l.quality == n.quality, at + ": root or quality " + toJson(l).dump());
            // the chord-map reading names a chord-symbol span through the not-applicable detail
            const Chord dom{t + 7, kDom7, ""};
            const Composition cm = song(t, n.minor, {dom, ch});
            check(naAt(checkCadencesChordMap(cm, endAt(kBar)), kBar) == std::string("unknown_chord|") + n.name,
                  at + ": chord map gives " + naAt(checkCadencesChordMap(cm, endAt(kBar)), kBar));
        }
    check(cases == 48, "not 48 cases");
    // a written roman "vi7" names the detail too; a bVII span (B flat major in C major) gives none
    const Composition written = song(0, false, {{7, kDom7, ""}, {9, kMin7, "vi7"}});
    check(naAt(checkCadencesChordMap(written, endAt(kBar)), kBar) == "unknown_chord|vi7", "the written vi7 gives no detail");
    const Composition flat7 = song(0, false, {{7, kDom7, ""}, {10, kMaj, ""}});
    check(naAt(checkCadencesChordMap(flat7, endAt(kBar)), kBar) == "unknown_chord|", "bVII gives a detail");
    return failures;
}

int ac02() {
    struct Old {
        int offset;
        const std::vector<int>* iv;
        const char* name;
        bool minor;
    };
    const std::vector<Old> present = {
        {0, &kMaj, "I", false},    {2, &kMin, "ii", false},     {2, &kMin7, "ii7", false},  {4, &kMin, "iii", false},
        {5, &kMaj, "IV", false},   {7, &kMaj, "V", false},      {7, &kDom7, "V7", false},   {9, &kMin, "vi", false},
        {11, &kDim, "viio", false}, {11, &kDim7, "viio7", false}, {11, &kHdim7, "viih7", false},
        {0, &kMin, "i", true},     {2, &kDim, "iio", true},     {2, &kHdim7, "iih7", true}, {3, &kMaj, "III", true},
        {5, &kMin, "iv", true},    {7, &kMaj, "V", true},       {7, &kDom7, "V7", true},    {8, &kMaj, "VI", true},
        {11, &kDim, "viio", true}, {11, &kDim7, "viio7", true}};
    for (const auto& o : present)
        for (int t = 0; t < 12; ++t) {
            const Composition c = song(t, o.minor, {{t + o.offset, *o.iv, ""}});
            const SpanLabel l = labelSpan(c, 0, kBar, c.key);
            check(l.status == SpanLabel::Status::Labelled && l.roman == o.name,
                  std::string(o.name) + " in " + keyName(t, o.minor) + ": the label is " + toJson(l).dump());
        }
    // A, C and G over an A bass in a major key: A minor seventh (new name vi7) and A half-diminished seventh (no name)
    // fit equally, both rooted on the bass; with the present names neither is preferred, so the span stays a tie.
    for (int t = 0; t < 12; ++t) {
        Composition c = song(t, false, {{t + 9, kMin7, ""}});
        const int a = pcOf(t + 9), cc = pcOf(t), g = pcOf(t + 7);
        const std::vector<int> p = {72 + g, 60 + cc, 48 + a, 36 + a};
        for (int v = 0; v < 4; ++v) c.tracks[static_cast<std::size_t>(v)].notes[0].pitch = p[static_cast<std::size_t>(v)];
        const SpanLabel l = labelSpan(c, 0, kBar, c.key);
        check(l.status == SpanLabel::Status::Unlabelled && l.reason == "tie",
              "A C G in " + keyName(t, false) + ": the tie is broken: " + toJson(l).dump());
    }
    // D F A C E held equally over an F bass in C major (and in every major key): D minor seventh (ii7) and F major seventh
    // (IV7, a new name) each hold four of the five tones. The present names prefer ii7; with the new names both would be
    // preferred and the bass would choose IV7.
    for (int t = 0; t < 12; ++t) {
        Composition c = song(t, false, {{t + 2, kMin7, ""}});
        const std::vector<int> p = {72 + pcOf(t + 4), 60 + pcOf(t), 48 + pcOf(t + 9), 36 + pcOf(t + 5)};
        for (int v = 0; v < 4; ++v) c.tracks[static_cast<std::size_t>(v)].notes[0].pitch = p[static_cast<std::size_t>(v)];
        Note second = c.tracks[1].notes[0];  // the fifth tone
        second.pitch = 60 + pcOf(t + 2);
        c.tracks[1].notes.push_back(second);
        const SpanLabel l = labelSpan(c, 0, kBar, c.key);
        std::vector<int> tones = {pcOf(t + 2), pcOf(t + 5), pcOf(t + 9), pcOf(t)};
        std::sort(tones.begin(), tones.end());
        check(l.status == SpanLabel::Status::Labelled && l.roman == "ii7" && l.root == pcOf(t + 2) && l.quality == "min7" && l.pitchClasses == tones,
              "D F A C E over F in " + keyName(t, false) + ": not the chord of the present table: " + toJson(l).dump());
    }
    return failures;
}

int ac03() {
    struct Case {
        Chord pen, fin;
        const char* name;
    };
    const std::vector<Case> cases = {{{7, kDom7, ""}, {9, kMin7, ""}, "vi7"},
                                     {{7, kDom7, ""}, {0, kMaj7, ""}, "I7"},
                                     {{5, kMaj7, ""}, {0, kMaj, ""}, "IV7"}};
    for (const auto& k : cases) {
        const Composition c = song(0, false, {k.pen, k.fin});
        const auto cm = checkCadencesChordMap(c, endAt(kBar));
        const auto rl = checkCadencesRealisedWithKey(c, c.key, endAt(kBar));
        check(naAt(cm, kBar) == std::string("unknown_chord|") + k.name && !judgedAt(cm, kBar),
              std::string(k.name) + ": chord map gives " + naAt(cm, kBar) + (judgedAt(cm, kBar) ? " and a finding" : ""));
        check(naAt(rl, kBar) == std::string("unknown_chord|") + k.name && !judgedAt(rl, kBar),
              std::string(k.name) + ": played notes give " + naAt(rl, kBar) + (judgedAt(rl, kBar) ? " and a finding" : ""));
    }
    const Composition pac = song(0, false, {{7, kDom7, ""}, {0, kMaj, ""}});
    check(judgedAt(checkCadencesChordMap(pac, endAt(kBar)), kBar, "PAC"), "G7 to C is not PAC in the chord map");
    check(judgedAt(checkCadencesRealisedWithKey(pac, pac.key, endAt(kBar)), kBar, "PAC"), "G7 to C is not PAC in the played notes");
    return failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4191_seventh_names_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    int r = 1;
    if (part == "ac01") r = ac01();
    else if (part == "ac02") r = ac02();
    else if (part == "ac03") r = ac03();
    else std::printf("mg4191_seventh_names_check: usage ac01|ac02|ac03\n");
    if (r == 0) std::printf("mg4191_seventh_names_check: OK %s\n", part.c_str());
    return r;
}
