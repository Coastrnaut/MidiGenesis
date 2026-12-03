// MGL plan directive realization (MG-637). Contract: specs/637-mg-637-plan-directive-realization/contracts/directives.md.
#include "midigenesis/mgl/directives.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <string>

#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

std::string idx(const char* kind, std::size_t i) { return std::string("/") + kind + "/" + std::to_string(i); }

int foldMidi(int p) {
    while (p > 127) p -= 12;
    while (p < 0) p += 12;
    return p;
}

// Diatonic degree (octave-aware; a chromatic pitch takes the scale degree below it) and its pitch, as theme_follow.cpp.
int absoluteDegree(int pitch, int tonic, const std::vector<int>& iv) {
    const int n = static_cast<int>(iv.size());
    const int rel = pitch - tonic;
    const int oct = rel >= 0 ? rel / 12 : -((-rel + 11) / 12);
    const int r = rel - oct * 12;
    int i = 0;
    for (int k = 0; k < n; ++k)
        if (iv[static_cast<std::size_t>(k)] <= r) i = k;
    return oct * n + i;
}

int degreePitch(int degree, int tonic, const std::vector<int>& iv) {
    const int n = static_cast<int>(iv.size());
    const int oct = degree >= 0 ? degree / n : -((-degree + n - 1) / n);
    const int i = degree - oct * n;
    return tonic + oct * 12 + iv[static_cast<std::size_t>(i)];
}

const std::vector<int>* scaleOf(const KeySignature& key, theory::Scale& holder) {
    auto s = theory::findScale(key.scale);
    if (!s.ok() || s.value().intervals.empty()) return nullptr;
    holder = s.value();
    return &holder.intervals;
}

const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const auto& c : chords)
        if (c.start <= t && t < c.start + c.duration) cur = &c;  // last match, as theme_follow.cpp
    return cur;
}

void warn(std::vector<Diagnostic>& ds, const std::string& message, const std::string& path, SourceLocation loc, const std::string& hint) {
    Diagnostic d;
    d.severity = Severity::Warning;
    d.code = kNoEffectCode;
    d.message = message;
    d.path = path;
    d.location = loc;
    d.hint = hint;
    ds.push_back(std::move(d));
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

}  // namespace

void applyEnergyRamp(std::vector<Note>& notes, Tick s0, Tick s1, double e0, double e1) {
    if (s1 <= s0 || e0 == e1) return;
    const auto gain = [](double e) { return 0.6 + 0.4 * std::clamp(e, 0.0, 1.0); };
    const double g0 = gain(e0);
    for (auto& n : notes) {
        const double frac = std::clamp(double(n.start - s0) / double(s1 - s0), 0.0, 1.0);
        const double e = e0 + (e1 - e0) * frac;
        const long v = std::lround(double(n.velocity) * gain(e) / g0);
        n.velocity = static_cast<int>(std::clamp<long>(v, 1, 127));
    }
}

void applyVariation(std::vector<Note>& notes, double amount, bool percussive, const std::vector<ChordEvent>& chords, const KeySignature& key, int low,
                    int high, RandomStream rng) {
    if (!(amount > 0.0) || notes.empty()) return;
    amount = std::min(amount, 1.0);
    if (percussive) {
        const int r = static_cast<int>(std::lround(20.0 * amount));
        if (r == 0) return;
        for (auto& n : notes) n.velocity = std::clamp(n.velocity + rng.range(-r, r), 1, 127);
        return;
    }
    const auto k = static_cast<std::size_t>(std::lround(0.5 * amount * double(notes.size())));
    if (k == 0) return;
    std::vector<std::size_t> order(notes.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    rng.shuffle(order);
    theory::Scale holder;
    const std::vector<int>* iv = scaleOf(key, holder);
    const int tonic = ((key.tonic % 12) + 12) % 12;
    for (std::size_t m = 0; m < k; ++m) {
        Note& n = notes[order[m]];
        const ChordEvent* c = chordAt(chords, n.start);
        const bool useChord = c && !c->pitchClasses.empty();
        const auto tone = [&](int q) {
            const int pc = ((q % 12) + 12) % 12;
            if (useChord) return std::find(c->pitchClasses.begin(), c->pitchClasses.end(), pc) != c->pitchClasses.end();
            if (!iv) return true;
            return std::find(iv->begin(), iv->end(), ((pc - tonic) % 12 + 12) % 12) != iv->end();
        };
        const auto taken = [&](int q) {
            return std::any_of(notes.begin(), notes.end(), [&](const Note& o) { return &o != &n && o.start == n.start && o.pitch == q; });
        };
        const int pref = rng.chance(0.5) ? 1 : -1;
        for (int d = 1; d <= 7; ++d) {
            bool done = false;
            for (int s : {pref, -pref}) {
                const int q = n.pitch + s * d;
                if (q < std::max(0, low) || q > std::min(127, high) || !tone(q) || taken(q)) continue;
                n.pitch = q;
                done = true;
                break;
            }
            if (done) break;
        }
    }
}

std::vector<ThemeItem> developStatement(const std::vector<ThemeItem>& items, std::string_view development, int statement, const KeySignature& key) {
    if (items.empty() || statement < 0) return items;
    theory::Scale holder;
    const std::vector<int>* iv = scaleOf(key, holder);
    const int tonic = ((key.tonic % 12) + 12) % 12;
    const auto shift = [&](int p, int steps) {
        if (!iv) return foldMidi(p + 2 * steps);
        const int deg = absoluteDegree(p, tonic, *iv);
        const int chromatic = p - degreePitch(deg, tonic, *iv);
        return foldMidi(degreePitch(deg + steps, tonic, *iv) + chromatic);
    };
    std::vector<ThemeItem> out = items;
    if (development == "sequential") {
        const int steps = statement % 3;
        if (steps == 0) return items;
        for (auto& [p, len] : out)
            if (p) p = shift(*p, steps);
        return out;
    }
    if (statement % 2 == 0) return items;
    const auto invert = [&]() {
        std::optional<int> axis;
        for (const auto& [p, len] : out)
            if (p) { axis = p; break; }
        if (!axis) return;
        for (auto& [p, len] : out) {
            if (!p) continue;
            if (!iv) { p = foldMidi(2 * *axis - *p); continue; }
            const int da = absoluteDegree(*axis, tonic, *iv), dp = absoluteDegree(*p, tonic, *iv);
            const int chromatic = *p - degreePitch(dp, tonic, *iv);
            p = foldMidi(degreePitch(2 * da - dp, tonic, *iv) - chromatic);
        }
    };
    if (development == "inversion") invert();
    else if (development == "retrograde") std::reverse(out.begin(), out.end());
    else if (development == "retrograde_inversion") {
        invert();
        std::reverse(out.begin(), out.end());
    } else if (development == "augmentation") {
        for (auto& [p, len] : out) len *= 2;
    } else if (development == "diminution") {
        for (auto& [p, len] : out) len = std::max<Tick>(1, len / 2);
    } else if (development == "fragmentation") {
        out.resize((out.size() + 1) / 2);
    } else {
        return items;  // none, or a value this version does not know
    }
    return out;
}

void applyTension(std::vector<Note>&, double, TrackRole, const std::vector<ChordEvent>&, const KeySignature&, int, int, RandomStream) {}
std::vector<CadencePoint> cadencePoints(const Document&, const std::vector<ChordSpan>&) { return {}; }
void applyCadence(std::vector<Note>&, const CadencePoint&, TrackRole, int, int) {}

std::vector<Diagnostic> directiveNoEffectDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl) {
    std::vector<Diagnostic> ds;
    // ENERGY a TO a
    for (std::size_t i = 0; i < doc.sections.size(); ++i) {
        const SectionStmt& s = doc.sections[i];
        if (s.energyTo && s.energy && *s.energyTo == *s.energy)
            warn(ds, "section " + s.name + ": ENERGY " + num(*s.energy) + " TO " + num(*s.energyTo) + " has no effect (the ramp starts and ends at the same energy)",
                 idx("sections", i) + "/energy_to", s.loc, "give a different end energy, or write ENERGY " + num(*s.energy) + " alone");
    }
    // VARIATION: realized on engine cells only
    const auto cellOf = [&](std::size_t track, const std::string& section) -> const ArrangementCell* {
        for (const auto& c : a.cells)
            if (c.track == track && c.section < a.sections.size() && a.sections[c.section].name == section) return &c;
        return nullptr;
    };
    const char* varHint = "VARIATION shapes ENGINE material only: give the track or IN block an ENGINE, use DEVELOPMENT or TRANSFORM on a theme, or remove VARIATION";
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const std::string p = idx("tracks", i);
        if (t.variation) {
            bool acts = false;
            for (const auto& c : a.cells) {
                if (c.track != i || c.muted || c.engine.empty() || c.section >= a.sections.size()) continue;
                const std::string& sec = a.sections[c.section].name;
                const bool overridden = std::any_of(t.overrides.begin(), t.overrides.end(), [&](const SectionOverride& o) { return o.section == sec && o.variation; });
                if (!overridden && *t.variation > 0.0) acts = true;
            }
            if (*t.variation <= 0.0)
                warn(ds, "track " + t.name + ": VARIATION 0 has no effect", p + "/variation", t.loc, "raise VARIATION (0..1) or remove it");
            else if (!acts)
                warn(ds, "track " + t.name + ": VARIATION has no effect (no section of the track plays ENGINE material with it)", p + "/variation", t.loc, varHint);
        }
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {
            const SectionOverride& o = t.overrides[k];
            if (!o.variation) continue;
            const std::string op = p + "/overrides/" + std::to_string(k) + "/variation";
            const ArrangementCell* c = cellOf(i, o.section);
            if (*o.variation <= 0.0)
                warn(ds, "track " + t.name + " in " + o.section + ": VARIATION 0 has no effect", op, t.loc, "raise VARIATION (0..1) or remove it");
            else if (!c || c->muted || c->engine.empty())
                warn(ds, "track " + t.name + " in " + o.section + ": VARIATION has no effect (the section " +
                             (!c ? std::string("is not played by the track") : c->muted ? std::string("is muted") : std::string("plays a theme, not an ENGINE")) + ")",
                     op, t.loc, varHint);
        }
    }
    // DEVELOPMENT: realized on every second statement of a tiled theme
    for (std::size_t i = 0; i < doc.themes.size(); ++i) {
        const ThemeStmt& th = doc.themes[i];
        if (!th.development) continue;
        const std::string p = idx("themes", i) + "/development";
        if (*th.development == "none") {
            warn(ds, "theme " + th.name + ": DEVELOPMENT NONE has no effect (the theme is played as written)", p, th.loc, "remove DEVELOPMENT NONE, or choose a development");
            continue;
        }
        const auto m = motifs.motifs.find(th.name);
        if (m == motifs.motifs.end()) continue;  // unresolved themes are reported by motif resolution
        Rational whole{0, 1};
        for (const auto& mn : m->second.notes) whole = whole + mn.length;
        const Rational ticks = whole * Rational(4LL * tl.ppq(), 1);
        if (ticks.den != 1 || ticks.num <= 0) continue;  // inexact themes are compile errors
        bool played = false, developed = false;
        for (const auto& c : a.cells) {
            if (c.muted || !c.engine.empty() || c.theme != th.name || c.section >= a.sections.size()) continue;
            played = true;
            const auto& sec = a.sections[c.section];
            if (ticks.num < sec.endTick - sec.startTick) developed = true;
        }
        if (!played)
            warn(ds, "theme " + th.name + ": DEVELOPMENT has no effect (no theme track plays the theme)", p, th.loc,
                 "play the theme on an engine-less TRACK (THEME " + th.name + ") or remove DEVELOPMENT");
        else if (!developed)
            warn(ds, "theme " + th.name + ": DEVELOPMENT has no effect (every section that plays it holds only one statement)", p, th.loc,
                 "lengthen the section or shorten the theme so a second, developed statement fits");
    }
    // VOICING and CADENCE are never generated
    for (std::size_t i = 0; i < doc.harmonies.size(); ++i) {
        const HarmonyStmt& h = doc.harmonies[i];
        const std::string label = h.name.empty() ? std::string("harmony") : "harmony " + h.name;
        if (h.voicing)
            warn(ds, label + ": VOICING has no effect (engines voice the chords; chord events keep pitch classes only)", idx("harmonies", i) + "/voicing", h.loc,
                 "remove VOICING, or choose a chord or pad engine whose voicing you want");
        if (!h.cadences.empty())
            warn(ds, label + ": CADENCE is checked against the chords but does not change the notes", idx("harmonies", i) + "/cadences", h.loc,
                 "write the cadence in the HARMONY bars (AUTHENTIC: V-I, HALF: ends on V, PLAGAL: IV-I, DECEPTIVE: V-vi)");
    }
    return ds;
}

}  // namespace mg::mgl
