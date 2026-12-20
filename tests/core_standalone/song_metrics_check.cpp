// MG-623 Qt-free song-level metric check: links only mg_core and runs in every preset including the core-only one.
// Hand-computed known answers for melody-chord fit (fit.py rules, tensions, 3/4, overlapping chords, weakest section),
// section contrast (declared sections, 8-bar blocks on 160 bars, trailing block, drums-only segment), chorus hook
// recurrence/distinctiveness, energy curve fit, unknown cases, and the registry entries (kind, sources, order).
// Usage: song_metrics_check ; prints "song_metrics_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick Q = 480;     // quarter note
constexpr Tick BAR = 1920;  // 4/4 bar

bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

Composition base() {
    Composition c;
    c.key = {0, "major"};
    c.tracks.reserve(16);  // track() hands out references into the vector
    return c;
}
void chord(Composition& c, Tick start, Tick dur, int root, std::vector<int> pcs, const std::string& sym = "") {
    ChordEvent e;
    e.start = start;
    e.duration = dur;
    e.root = root;
    e.pitchClasses = std::move(pcs);
    e.symbol = sym;
    c.chords.push_back(e);
}
void section(Composition& c, const std::string& label, const std::string& type, int startBar, int bars, double energy = 0.5) {
    Section s;
    s.label = label;
    s.type = type;
    s.startBar = startBar;
    s.bars = bars;
    s.energy = energy;
    c.sections.push_back(s);
}
Track& track(Composition& c, const std::string& name, TrackRole role, int channel = 0) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    c.tracks.push_back(t);
    return c.tracks.back();
}
void note(Composition& c, Track& t, Tick start, Tick dur, int pitch, int vel = 100) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    t.notes.push_back(n);
}
std::optional<MetricValue> get(const std::vector<MetricValue>& v, const std::string& id) {
    for (const auto& m : v)
        if (m.id == id) return m;
    return std::nullopt;
}
[[maybe_unused]] const TrackChordFit* fitOf(const std::vector<TrackChordFit>& v, const std::string& name) {
    for (const auto& f : v)
        if (f.track == name) return &f;
    return nullptr;
}
bool known(const std::vector<MetricValue>& v, const std::string& id, double value, double eps = 1e-6) {
    auto m = get(v, id);
    if (!m || m->unknown || !near(m->value, value, eps)) {
        std::fprintf(stderr, "  %s: %s value=%.9f expected %.9f (%s)\n", id.c_str(), !m ? "missing" : m->unknown ? "unknown" : "known", m ? m->value : -1.0,
                     value, m ? m->explanation.c_str() : "");
        return false;
    }
    return true;
}
bool unknown(const std::vector<MetricValue>& v, const std::string& id) {
    auto m = get(v, id);
    if (!m || !m->unknown || m->value != 0.0 || m->confidence != 0.0) {
        std::fprintf(stderr, "  %s: expected unknown (%s)\n", id.c_str(), m ? m->explanation.c_str() : "missing");
        return false;
    }
    return true;
}
bool explains(const std::vector<MetricValue>& v, const std::string& id, const std::string& text) {
    auto m = get(v, id);
    if (!m || m->explanation.find(text) == std::string::npos) {
        std::fprintf(stderr, "  %s: explanation lacks '%s' (%s)\n", id.c_str(), text.c_str(), m ? m->explanation.c_str() : "missing");
        return false;
    }
    return true;
}

const char* kIds[] = {"song.hook_recurrence",          "song.hook_distinctiveness",        "song.melody_chord_tone_time",
                      "song.melody_strong_beat_chord_tones", "song.melody_in_scale_time", "song.melody_fit_section_min",
                      "song.section_contrast",         "song.energy_curve_fit"};

// ---------------- melody-chord fit ----------------
int fitChecks() {
    {  // all chord tones
        Composition c = base();
        chord(c, 0, 4 * BAR, 0, {0, 4, 7});
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        const int ps[] = {60, 64, 67, 72, 64, 67, 60, 64};
        for (int i = 0; i < 8; ++i) note(c, lead, i * Q, Q, ps[i]);
        auto& drums = track(c, "DRUMS", TrackRole::Drums, 9);
        note(c, drums, 0, Q, 36);
        auto& perc = track(c, "SHAKER", TrackRole::Other, kPercussionChannel);
        note(c, perc, 0, Q, 70);
        const auto v = computeSongDescriptors(c);
        CHECK(known(v, "song.melody_chord_tone_time", 1.0));
        CHECK(known(v, "song.melody_strong_beat_chord_tones", 1.0));
        CHECK(known(v, "song.melody_in_scale_time", 1.0));
        const auto per = melodyChordFitByTrack(c, {});
        CHECK(per.size() == 1);  // drums role and percussion channel excluded (fit.py)
        CHECK(per[0].track == "LEAD" && per[0].role == "lead" && per[0].notes == 8 && per[0].low == 60 && per[0].high == 72);
    }
    {  // fractions, chromatic note, tensions
        Composition c = base();
        chord(c, 0, 4 * BAR, 0, {0, 4, 7});
        auto& bass = track(c, "BASS", TrackRole::Bass);
        note(c, bass, 0, BAR, 36);
        note(c, bass, BAR, BAR, 38);
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        note(c, lead, 0, Q, 60);           // strong, chord tone
        note(c, lead, Q, Q, 62);           // ninth
        note(c, lead, 2 * Q, Q, 62);       // strong (beat 3), ninth
        note(c, lead, 3 * Q, Q, 64);       // chord tone
        note(c, lead, BAR, 2 * Q, 64);     // strong, chord tone
        note(c, lead, BAR + 2 * Q, 2 * Q, 66);  // strong, F#: not a chord tone, not in C major
        auto v = computeSongDescriptors(c);
        CHECK(known(v, "song.melody_chord_tone_time", 1920.0 / 3840.0));
        CHECK(known(v, "song.melody_strong_beat_chord_tones", 0.5));
        CHECK(known(v, "song.melody_in_scale_time", 0.75));
        auto per = melodyChordFitByTrack(c, {});
        CHECK(per.size() == 2 && per[0].track == "BASS" && per[1].track == "LEAD");  // score order, bass included per track
        CHECK(near(per[0].chordToneTime, 0.5) && per[0].strongBeatChordTones && near(*per[0].strongBeatChordTones, 0.5));
        CHECK(near(per[1].inScaleTime, 0.75) && per[1].low == 60 && per[1].high == 66);
        c.metadata["analysis.tensions"] = "2";  // planned ninths count as chord tones (style-aware)
        v = computeSongDescriptors(c);
        CHECK(known(v, "song.melody_chord_tone_time", 2880.0 / 3840.0));
        CHECK(known(v, "song.melody_strong_beat_chord_tones", 0.75));
        CHECK(explains(v, "song.melody_chord_tone_time", "tensions"));
        per = melodyChordFitByTrack(c, harmonicSettingsFrom(c));
        CHECK(near(per[1].chordToneTime, 0.75));
    }
    {  // 3/4: only the bar start is strong
        Composition c = base();
        c.timeMap.setMeter(0, 3, 4);
        chord(c, 0, 4 * 1440, 0, {0, 4, 7});
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        note(c, lead, 0, Q, 60);         // bar 1 beat 1, chord tone
        note(c, lead, 960, Q, 62);       // bar 1 beat 3: not strong in 3/4
        note(c, lead, 1440, Q, 62);      // bar 2 beat 1, not a chord tone
        note(c, lead, 2880, Q, 64);      // bar 3 beat 1, chord tone
        const auto v = computeSongDescriptors(c);
        CHECK(known(v, "song.melody_strong_beat_chord_tones", 2.0 / 3.0));
    }
    {  // overlapping chords: the last chord by start containing the onset; notes outside chords count in the denominator
        Composition c = base();
        chord(c, 0, 2 * BAR, 0, {0, 4, 7});
        chord(c, BAR, BAR, 2, {2, 5, 9});
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        note(c, lead, 0, Q, 64);         // C chord: E chord tone
        note(c, lead, BAR, Q, 65);       // Dm wins: F chord tone
        note(c, lead, BAR + Q, Q, 64);   // Dm: E not a chord tone
        note(c, lead, 3 * BAR, Q, 60);   // no chord: counts, never a chord tone
        const auto v = computeSongDescriptors(c);
        CHECK(known(v, "song.melody_chord_tone_time", 0.5));
        CHECK(known(v, "song.melody_strong_beat_chord_tones", 2.0 / 3.0));
    }
    {  // weakest section is named
        Composition c = base();
        chord(c, 0, 4 * BAR, 0, {0, 4, 7});
        section(c, "VERSE", "verse", 0, 2);
        section(c, "CHORUS", "chorus", 2, 2);
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        const int verse[] = {62, 62, 60, 62};
        for (int i = 0; i < 4; ++i) note(c, lead, i * 2 * Q, Q, verse[i]);
        for (int i = 0; i < 4; ++i) note(c, lead, 2 * BAR + i * 2 * Q, Q, i % 2 ? 64 : 67);
        const auto v = computeSongDescriptors(c);
        CHECK(known(v, "song.melody_fit_section_min", 0.25));
        CHECK(explains(v, "song.melody_fit_section_min", "VERSE"));
        CHECK(known(v, "song.melody_strong_beat_chord_tones", 5.0 / 8.0));
    }
    {  // unknowns: no chord map; no melody; no qualifying section
        Composition c = base();
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        for (int i = 0; i < 8; ++i) note(c, lead, i * Q, Q, 60);
        auto v = computeSongDescriptors(c);
        CHECK(unknown(v, "song.melody_chord_tone_time"));
        CHECK(unknown(v, "song.melody_strong_beat_chord_tones"));
        CHECK(unknown(v, "song.melody_fit_section_min"));
        CHECK(known(v, "song.melody_in_scale_time", 1.0));  // needs no chords
        Composition d = base();
        chord(d, 0, BAR, 0, {0, 4, 7});
        auto& dr = track(d, "DRUMS", TrackRole::Drums, 9);
        note(d, dr, 0, Q, 36);
        v = computeSongDescriptors(d);
        for (const char* id : {"song.melody_chord_tone_time", "song.melody_strong_beat_chord_tones", "song.melody_in_scale_time", "song.melody_fit_section_min"})
            CHECK_MSG(unknown(v, id), id);
    }
    return 0;
}

// ---------------- section contrast ----------------
int contrastChecks() {
    {  // declared sections, hand-computed
        Composition c = base();
        section(c, "A", "verse", 0, 4);
        section(c, "B", "chorus", 4, 4);
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        auto& bass = track(c, "BASS", TrackRole::Bass);
        for (int b = 0; b < 4; ++b)
            for (int i = 0; i < 4; ++i) note(c, lead, b * BAR + i * Q, Q, 60);
        for (int b = 4; b < 8; ++b) {
            for (int i = 0; i < 8; ++i) note(c, lead, b * BAR + i * Q / 2, Q / 2, 72);
            note(c, bass, b * BAR, BAR, 36);
        }
        const auto segs = songContrastSegments(c);
        CHECK(segs.size() == 2 && segs[0].declared && segs[0].label == "A" && segs[1].startBar == 4 && segs[1].bars == 4);
        const auto v = computeSongDescriptors(c);
        const double d = (5.0 / 9.0 + 8.0 / 12.0 + 0.5) / 3.0;
        CHECK(known(v, "song.section_contrast", d));
        CHECK(near(get(v, "song.section_contrast")->confidence, (8.0 / 64.0) * (1.0 / 3.0), 1e-9));
        CHECK(explains(v, "song.section_contrast", "declared sections"));
    }
    {  // 160 bars, no sections: 20 blocks of 8 bars, confidence 1
        Composition c = base();
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        for (int b = 0; b < 160; ++b) {
            const bool odd = (b / 8) % 2 == 1;
            const int n = odd ? 8 : 4;
            for (int i = 0; i < n; ++i) note(c, lead, b * BAR + i * (BAR / n), BAR / n, odd ? 64 : 60);
        }
        const auto segs = songContrastSegments(c);
        CHECK(segs.size() == 20 && !segs[0].declared && segs[19].startBar == 152 && segs[19].bars == 8);
        const auto t0 = std::chrono::steady_clock::now();
        const auto v = computeSongDescriptors(c);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::printf("song_metrics_check: 160-bar song family computed in %.2f ms\n", ms);
        CHECK(known(v, "song.section_contrast", (0.5 + 4.0 / 12.0) / 3.0));
        CHECK(get(v, "song.section_contrast")->confidence > 0.0);
        CHECK(near(get(v, "song.section_contrast")->confidence, 1.0));
        CHECK(explains(v, "song.section_contrast", "8-bar blocks"));
        // one declared section is not enough: blocks are used
        section(c, "ALL", "verse", 0, 160);
        CHECK(songContrastSegments(c).size() == 20);
    }
    {  // trailing partial block kept at >= 4 bars, dropped below
        Composition c = base();
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        for (int b = 0; b < 21; ++b) note(c, lead, b * BAR, Q, 60);
        auto segs = songContrastSegments(c);  // bars 0..20: blocks 0,8 full, trailing 16..20 = 5 bars
        CHECK(segs.size() == 3 && segs[2].startBar == 16 && segs[2].bars == 5);
        c.tracks[0].notes.resize(19);  // bars 0..18: trailing 3 bars dropped
        segs = songContrastSegments(c);
        CHECK(segs.size() == 2);
    }
    {  // short piece without sections: unknown
        Composition c = base();
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        for (int b = 0; b < 12; ++b) note(c, lead, b * BAR, Q, 60);
        CHECK(unknown(computeSongDescriptors(c), "song.section_contrast"));
    }
    {  // a segment without pitched notes uses the density and texture components only
        Composition c = base();
        section(c, "X", "intro", 0, 2);
        section(c, "Y", "verse", 2, 2);
        auto& dr = track(c, "DRUMS", TrackRole::Drums, 9);
        auto& lead = track(c, "LEAD", TrackRole::Lead);
        for (int b = 0; b < 4; ++b)
            for (int i = 0; i < 4; ++i) note(c, dr, b * BAR + i * Q, Q / 2, 36);
        for (int b = 2; b < 4; ++b)
            for (int i = 0; i < 4; ++i) note(c, lead, b * BAR + i * Q, Q, 60);
        CHECK(known(computeSongDescriptors(c), "song.section_contrast", (0.5 + 0.5) / 2.0));
    }
    return 0;
}

// ---------------- chorus hook ----------------
Composition hookSong(const std::vector<int>& v1, const std::vector<int>& c1, const std::vector<int>& v2, const std::vector<int>& c2) {
    Composition c = base();
    section(c, "V1", "verse", 0, 2);
    section(c, "C1", "chorus", 2, 2);
    section(c, "V2", "verse", 4, 2);
    section(c, "C2", "Chorus", 6, 2);
    auto& lead = track(c, "LEAD", TrackRole::Lead);
    const std::vector<int>* parts[] = {&v1, &c1, &v2, &c2};
    for (int s = 0; s < 4; ++s)
        for (std::size_t i = 0; i < parts[s]->size(); ++i) note(c, lead, s * 2 * BAR + Tick(i) * Q, Q, (*parts[s])[i]);
    return c;
}
int hookChecks() {
    const std::vector<int> hook = {60, 62, 64, 65, 67, 65, 64, 62};  // +2 +2 +1 +2 -2 -1 -2
    const std::vector<int> flat(8, 60);
    {
        const auto v = computeSongDescriptors(hookSong(flat, hook, flat, hook));
        CHECK(known(v, "song.hook_recurrence", 1.0));
        CHECK(known(v, "song.hook_distinctiveness", 1.0));
    }
    {  // transposed a fourth higher
        std::vector<int> up;
        for (int p : hook) up.push_back(p + 5);
        CHECK(known(computeSongDescriptors(hookSong(flat, hook, flat, up)), "song.hook_recurrence", 1.0));
    }
    {  // 3 of 7 interval positions match
        const std::vector<int> other = {60, 62, 64, 65, 66, 67, 68, 69};  // +2 +2 +1 +1 +1 +1 +1
        CHECK(known(computeSongDescriptors(hookSong(flat, hook, flat, other)), "song.hook_recurrence", 3.0 / 7.0));
    }
    {  // verse contains the hook: not distinct
        CHECK(known(computeSongDescriptors(hookSong(hook, hook, flat, hook)), "song.hook_distinctiveness", 0.0));
    }
    {  // one chorus: recurrence unknown, distinctiveness measured; no chorus: both unknown
        Composition c = hookSong(flat, hook, flat, hook);
        c.sections[3].type = "verse";
        auto v = computeSongDescriptors(c);
        CHECK(unknown(v, "song.hook_recurrence"));
        CHECK(known(v, "song.hook_distinctiveness", 0.0));  // the former second chorus is now non-chorus material holding the hook
        c.sections[1].type = "verse";
        v = computeSongDescriptors(c);
        CHECK(unknown(v, "song.hook_recurrence"));
        CHECK(unknown(v, "song.hook_distinctiveness"));
    }
    return 0;
}

// ---------------- energy curve ----------------
Composition energySong(const std::vector<double>& plan, const std::vector<int>& perBar) {
    Composition c = base();
    auto& lead = track(c, "LEAD", TrackRole::Lead);
    for (std::size_t s = 0; s < plan.size(); ++s) {
        section(c, "S" + std::to_string(s + 1), "verse", int(s) * 4, 4, plan[s]);
        for (int b = 0; b < 4; ++b)
            for (int i = 0; i < perBar[s]; ++i) note(c, lead, (Tick(s) * 4 + b) * BAR + i * (BAR / perBar[s]), BAR / perBar[s], 60);
    }
    return c;
}
int energyChecks() {
    CHECK(known(computeSongDescriptors(energySong({0.2, 0.4, 0.6, 0.8}, {1, 2, 3, 4})), "song.energy_curve_fit", 1.0));
    auto v = computeSongDescriptors(energySong({0.8, 0.6, 0.4, 0.2}, {1, 2, 3, 4}));
    CHECK(known(v, "song.energy_curve_fit", 1.0 / 3.0));
    CHECK(explains(v, "song.energy_curve_fit", "S1"));
    v = computeSongDescriptors(energySong({0.2, 0.4, 0.6, 0.8}, {1, 2, 4, 3}));
    CHECK(known(v, "song.energy_curve_fit", 1.0 - (1.0 / 3.0 + 1.0 / 3.0) / 4.0));
    CHECK(explains(v, "song.energy_curve_fit", "S3"));
    CHECK(unknown(computeSongDescriptors(energySong({0.5, 0.5, 0.5}, {1, 2, 3})), "song.energy_curve_fit"));
    CHECK(unknown(computeSongDescriptors(energySong({0.2, 0.8}, {1, 2})), "song.energy_curve_fit"));
    return 0;
}

// ---------------- registry ----------------
int registryChecks() {
    static_assert(static_cast<int>(MetricKind::Guard) == 2, "guard is the third kind");
    CHECK(kindName(MetricKind::Guard) == "guard");
    const auto& reg = metricRegistry();
    std::size_t first = reg.size();
    for (std::size_t i = 0; i < reg.size(); ++i)
        if (reg[i].family == "song") { first = i; break; }
    std::size_t later = 0;  // MG-756 seam and MG-1248..MG-1252 literature families are appended after the song family,
    // then the MG-1485/MG-2051/MG-2063/MG-2074 research families
    for (std::size_t i = first; i < reg.size(); ++i)
        if (reg[i].family == "seam" || reg[i].family == "literature" || reg[i].family == "relative_register" ||
            reg[i].family == "coordination" || reg[i].family == "versioned")
            ++later;
    CHECK(first + 8 + later == reg.size());  // appended after every earlier family
    const MetricKind kinds[] = {MetricKind::Descriptor, MetricKind::Descriptor, MetricKind::Guard, MetricKind::Guard,
                                MetricKind::Guard,      MetricKind::Guard,      MetricKind::Descriptor, MetricKind::Guard};
    for (std::size_t i = 0; i < 8; ++i) {
        const auto& s = reg[first + i];
        CHECK_MSG(s.id == kIds[i], s.id);
        CHECK_MSG(s.kind == kinds[i], s.id);
        CHECK_MSG(!s.baseline && s.version == 1, s.id);
        CHECK_MSG(!s.formula.empty() && !s.units.empty() && !s.direction.empty() && !s.scope.empty() && !s.confidence.empty() &&
                      !s.unknownWhen.empty() && !s.overlap.empty() && !s.fixture.empty(),
                  s.id);
        CHECK_MSG(s.source.find("S11") != std::string::npos && s.source.find("not a quality score") != std::string::npos, s.id);
        CHECK_MSG(s.direction.find("better") == std::string::npos, s.id);
    }
    CHECK(reg[first].source.find("S1114") != std::string::npos && reg[first].source.find("S1116") != std::string::npos);
    CHECK(reg[first + 2].source.find("S1120") != std::string::npos && reg[first + 2].source.find("fit.py") != std::string::npos);
    Composition c = base();
    chord(c, 0, BAR, 0, {0, 4, 7});
    auto& lead = track(c, "LEAD", TrackRole::Lead);
    for (int i = 0; i < 8; ++i) note(c, lead, i * Q, Q, 60);
    const auto all = computeAllMetrics(c);
    CHECK(all.size() == metricCount());
    for (const char* id : kIds) CHECK_MSG(get(all, id).has_value(), id);
    const auto song = computeSongDescriptors(c);
    CHECK(song.size() == 8);
    for (std::size_t i = 0; i < 8; ++i) CHECK(song[i].id == kIds[i]);
    const std::string json = registryJson();
    CHECK(json.find("\"guard\"") != std::string::npos);
    CHECK(registryMarkdown().find("`guard`") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(song_metrics_check) {
    if (int r = fitChecks()) return r;
    if (int r = contrastChecks()) return r;
    if (int r = hookChecks()) return r;
    if (int r = energyChecks()) return r;
    if (int r = registryChecks()) return r;
    std::printf("song_metrics_check: OK\n");
    return 0;
}
