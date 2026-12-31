// MGL semantic validation (MG-150). Rules: specs/150-mg-150-semantic-validation/contracts/semantic-rules.md.
// All passes are iterative (explicit stacks / functional-graph walks); the registry is only read.
#include "midigenesis/mgl/semantic.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <queue>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/patch.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/midi/tuning_table.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

std::string lowerCopy(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::size_t editDistance(const std::string& a, const std::string& b) {
    std::vector<std::size_t> prev(b.size() + 1), cur(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) prev[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        cur[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const std::size_t sub = prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, sub});
        }
        std::swap(prev, cur);
    }
    return prev[b.size()];
}

std::string fmt(double v) {
    std::ostringstream os;
    os << v;
    return os.str();
}

class Validator {
public:
    Validator(const Document& d, const gen::GeneratorRegistry& reg) : d_(d), reg_(reg) {}

    SemanticResult run() {
        hasPickup_ = d_.pickup.has_value();
        timing();
        genre();
        style();
        key();
        tuning();
        symbols();
        sections();
        harmonies();
        for (auto& d : checkHarmony(d_)) sink_.report(std::move(d));  // MG-152 harmony intent rules
        themes();
        tracks();
        graphs();
        // MG-153 motif/phrase rules; theme FROM cycles and unknown FROM targets are reported by graphs()/themes().
        MotifOptions mo;
        mo.reportThemeGraph = false;
        for (auto& d : resolveMotifs(d_, mo).diagnostics) sink_.report(std::move(d));
        for (auto& d : checkArrangement(d_, reg_)) sink_.report(std::move(d));  // MG-154
        for (auto& d : checkPatches(d_)) sink_.report(std::move(d));            // MG-155
        SemanticResult r;
        r.diagnostics = sink_.take();
        locateAtTokens(d_, r.diagnostics);  // MG-881: point at the offending token (text input)
        r.symbols = std::move(sym_);
        return r;
    }

private:
    const Document& d_;
    const gen::GeneratorRegistry& reg_;
    DiagnosticSink sink_{500};
    SymbolTable sym_;
    bool hasPickup_ = false;

    // MG-621: range (mgl.sem.param_range, message unchanged) then whole-number check (mgl.sem.param_integer).
    void paramValue(const gen::ParamSpec& spec, const std::string& name, double value, const std::string& path, SourceLocation loc) {
        if (!std::isfinite(value) || value < spec.min || value > spec.max) {
            err("mgl.sem.param_range", "parameter '" + name + "' = " + fmt(value) + " is outside " + fmt(spec.min) + ".." + fmt(spec.max), path,
                nameSpan(d_, path, loc),  // MG-881: the parameter name
                "default is " + fmt(spec.def));
        } else if (spec.integer && value != std::floor(value)) {
            err("mgl.sem.param_integer", "parameter '" + name + "' = " + fmt(value) + " must be a whole number", path, loc,
                "use " + fmt(std::max(spec.min, std::floor(value))) + " or " + fmt(std::min(spec.max, std::ceil(value))));
        } else if (spec.truncated && value != std::floor(value)) {  // mismatch item 15: rounded down, never silently
            sink_.warning("mgl.sem.param_truncated", "parameter '" + name + "' = " + fmt(value) + " is played as " + fmt(std::floor(value)) +
                          " (the engine rounds it down to a whole number)", path, loc,
                          "write " + fmt(std::max(spec.min, std::floor(value))) + " or " + fmt(std::min(spec.max, std::ceil(value))));
        }
    }
    static gen::ParamSpec densityModeSpec() {
        return {kDensityModeParam, 0.0, 1.0, 0.0, "0 = DENSITY leaves gaps, 1 = kept notes are lengthened", true};
    }
    // MG-621: density_mode = 1 without any DENSITY below 1 on the track has no effect.
    void densityModeUse(const TrackStmt& t, const std::string& p) {
        bool asked = false, thinned = t.density && *t.density < 1.0;
        if (auto it = t.params.find(kDensityModeParam); it != t.params.end() && it->second >= 0.5) asked = true;
        for (const auto& o : t.overrides) {
            if (auto it = o.params.find(kDensityModeParam); it != o.params.end() && it->second >= 0.5) asked = true;
            if (o.density && *o.density < 1.0) thinned = true;
        }
        if (asked && !thinned)
            sink_.warning("mgl.sem.density_mode_unused", "track " + t.name + ": density_mode has no effect without DENSITY below 1", p + "/params/" +
                          kDensityModeParam, t.loc, "add DENSITY 0..1 to the track or an IN block, or remove the parameter");
    }

    void err(const char* code, std::string msg, std::string path, SourceLocation loc, std::string hint = {}) {
        sink_.error(code, std::move(msg), std::move(path), loc, std::move(hint));
    }
    void range(const std::string& path, SourceLocation loc, const std::string& what, const std::string& value, const std::string& allowed) {
        err("mgl.sem.range", what + " " + value + " is out of range", path, loc, "allowed: " + allowed);
    }

    static std::string idx(const char* kind, std::size_t i) { return std::string("/") + kind + "/" + std::to_string(i); }

    std::string suggestion(const std::string& word, const std::map<std::string, std::size_t>& names, const std::string& fallback) const {
        std::vector<std::string> c;
        for (const auto& [n, i] : names) c.push_back(n);
        if (auto s = nearestName(word, c)) return "did you mean " + *s + "?";
        return fallback;
    }

    // ---------------- timing values (positions and exactness are MG-151) ----------------
    void timing() {
        if (d_.ppq && (*d_.ppq < 24 || *d_.ppq > 9600)) range("/ppq", d_.loc, "PPQ", std::to_string(*d_.ppq), "24..9600");
        if (d_.cueSeconds) {  // MG-2339: 0 < cue <= 3600 s with at most 3 decimals
            const double v = *d_.cueSeconds;
            const bool thousandths = std::isfinite(v) && std::abs(v * 1000.0 - std::round(v * 1000.0)) < 1e-6;
            if (!std::isfinite(v) || v <= 0.0 || v > 3600.0 || !thousandths)
                range("/cue_seconds", d_.cueLoc, "cue", fmt(v) + " s", "0 < seconds <= 3600 with at most 3 decimals");
        }
        std::map<std::tuple<int, std::int64_t, std::int64_t>, std::size_t> tempoAt;
        for (std::size_t i = 0; i < d_.tempos.size(); ++i) {
            const TempoStmt& t = d_.tempos[i];
            const std::string p = idx("tempos", i);
            if (!std::isfinite(t.bpm) || t.bpm < 20.0 || t.bpm > 400.0) range(p + "/bpm", t.loc, "tempo", fmt(t.bpm) + " BPM", "20..400 BPM");
            std::tuple<int, std::int64_t, std::int64_t> key{-1, 1, 1};  // unpositioned = document start
            if (t.at) {
                const int minBar = hasPickup_ ? 0 : 1;
                if (t.at->bar < minBar) range(p + "/at/bar", t.loc, "tempo bar", std::to_string(t.at->bar), hasPickup_ ? ">= 0 (0 is the pickup bar)" : ">= 1 (bar 0 exists only with PICKUP)");
                key = {t.at->bar, t.at->beat.num, t.at->beat.den};
                if (!hasPickup_ && t.at->bar == 1 && t.at->beat == Rational(1)) key = {-1, 1, 1};
            }
            auto [it, inserted] = tempoAt.emplace(key, i);
            if (!inserted)
                err("mgl.sem.contradiction", "two tempos at the same position (also " + idx("tempos", it->second) + ")", p, t.loc,
                    "keep one TEMPO per position");
        }
        std::map<int, std::size_t> meterAt;
        for (std::size_t i = 0; i < d_.meters.size(); ++i) {
            const MeterStmt& m = d_.meters[i];
            const std::string p = idx("meters", i);
            meterRange(m, p);
            if (m.bar && *m.bar < 1) range(p + "/bar", m.loc, "meter bar", std::to_string(*m.bar), ">= 1");
            auto [it, inserted] = meterAt.emplace(m.bar.value_or(1), i);
            if (!inserted)
                err("mgl.sem.contradiction", "two meters start at bar " + std::to_string(m.bar.value_or(1)) + " (also " + idx("meters", it->second) + ")",
                    p, m.loc, "keep one METER per bar");
        }
    }

    void meterRange(const MeterStmt& m, const std::string& p) {
        if (m.numerator < 1 || m.numerator > 64) range(p + "/numerator", m.loc, "meter numerator", std::to_string(m.numerator), "1..64");
        const bool pow2 = m.denominator >= 1 && m.denominator <= 64 && (m.denominator & (m.denominator - 1)) == 0;
        if (!pow2) range(p + "/denominator", m.loc, "meter denominator", std::to_string(m.denominator), "a power of two 1..64");
    }

    void style() {  // MG-1959: a free word, 1 to 32 of a-z, 0-9 and _
        if (!d_.style) return;
        const std::string& s = *d_.style;
        const bool ok = !s.empty() && s.size() <= 32 && std::all_of(s.begin(), s.end(), [](char ch) {
            return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_';
        });
        if (!ok) err("mgl.sem.bad_style", "invalid style '" + s + "'", "/style", d_.loc, "use one word of 1 to 32 letters, digits or underscores, such as LOFI");
    }
    void genre() {  // MG-1396
        if (!d_.genre || gen::findGenreProfile(*d_.genre).ok()) return;
        std::vector<std::string> ids;
        for (const auto& g : gen::genreProfiles()) ids.push_back(g.preset.id);
        auto s = nearestName(*d_.genre, ids);
        err("mgl.sem.unknown_genre", "unknown genre '" + *d_.genre + "'", "/genre", d_.loc,
            s ? "did you mean " + *s + "?" : "list the genres with `midigenesis presets`");
    }

    // MG-2695: the message keeps the stored scale as its first quote (the fix-it reads it there) and names the
    // statement in its text spelling, as `mgl format` writes it (KEY D_NOSUCHMODE, SCALE NOSUCHMODE).
    void unknownScale(const std::string& name, const std::string& path, SourceLocation loc, const std::string& written) {
        std::vector<std::string> names;
        for (const auto& s : theory::builtinScales()) names.push_back(s.name);
        auto s = nearestName(name, names);
        err("mgl.sem.unknown_scale", "unknown scale '" + name + "' in " + written, path, loc,
            s ? "did you mean " + *s + "?" : "use a scale from the theory library, e.g. major, minor, dorian, harmonic_minor");
    }

    void key() {
        const auto up = [](std::string v) {
            for (char& c : v) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            return v;
        };
        if (d_.scale && !theory::findScale(*d_.scale).ok()) unknownScale(*d_.scale, "/scale", d_.loc, "SCALE " + up(*d_.scale));  // MG-1404
        if (!d_.key) return;
        if (!theory::pitchClassFromName(d_.key->tonic).ok())
            err("mgl.sem.unknown_pitch_class", "unknown key tonic '" + d_.key->tonic + "'", "/key/tonic", d_.key->loc, "use A-G with optional # or b");
        if (!theory::findScale(d_.key->mode).ok()) unknownScale(d_.key->mode, "/key/mode", d_.key->loc, "KEY " + d_.key->tonic + "_" + up(d_.key->mode));
    }

    void tuning() {  // MG-1424
        if (!d_.tuning) return;
        const TuningStmt& t = *d_.tuning;
        if (t.name.empty() || t.name.size() > 32)
            err("mgl.sem.bad_tuning_name", "invalid tuning name '" + t.name + "'", "/tuning/name", d_.loc, "use one word of 1 to 32 letters, digits or underscores, such as EDO19");
        const std::string scaleName = d_.scale ? *d_.scale : d_.key ? d_.key->mode : KeySignature{}.scale;
        const auto scale = theory::findScale(scaleName);
        if (!scale.ok()) return;  // reported by key()
        const std::size_t degrees = scale->intervals.size(), n = t.cents.size();
        if (n != degrees && n != 12) {
            err("mgl.sem.tuning_length", "TUNING " + t.name + " has " + std::to_string(n) + " values, but the scale " + scaleName + " has " + std::to_string(degrees) + " degrees", "/tuning",
                d_.loc, "write " + std::to_string(degrees) + " values, one for each degree, or 12, one for each semitone above the tonic");
            return;
        }
        for (std::size_t i = 0; i < n; ++i) {
            const double v = t.cents[i], place = 100.0 * (n == degrees ? scale->intervals[i] : static_cast<int>(i));
            std::string rule;
            if (!std::isfinite(v) || v < 0 || v >= 1200) rule = "must be from 0 to less than 1200 cents";
            else if (i == 0 && v != 0) rule = "must be 0, the tonic";
            else if (i > 0 && v <= t.cents[i - 1]) rule = "must be higher than the value before it, " + fmt(t.cents[i - 1]);
            else if (std::abs(v - place) > midi::kLargestTuningShift) rule = "is more than 200 cents from " + fmt(place) + ", the usual place of this degree";
            else continue;
            err("mgl.sem.tuning_value", "TUNING " + t.name + " value " + std::to_string(i + 1) + ", " + fmt(v) + " cents, " + rule, "/tuning/cents/" + std::to_string(i), d_.loc,
                "give the cents above the tonic in rising order, first 0");
            return;
        }
    }

    // ---------------- symbol tables ----------------
    template <class Vec>
    void table(const Vec& items, const char* kind, const char* one, std::map<std::string, std::size_t>& out) {  // MG-3001: `one` is the singular word
        for (std::size_t i = 0; i < items.size(); ++i) {
            auto [it, inserted] = out.emplace(items[i].name, i);
            if (!inserted) {
                const auto& first = items[it->second];
                std::string where = first.loc.known() ? "line " + std::to_string(first.loc.line) : idx(kind, it->second);
                err("mgl.sem.duplicate_name", "duplicate " + std::string(one) + " name '" + items[i].name + "'",
                    idx(kind, i) + "/name", items[i].loc, "first declared at " + where + "; rename one of them");
            }
        }
    }
    void symbols() {
        table(d_.sections, "sections", "section", sym_.sections);
        table(d_.harmonies, "harmonies", "harmony", sym_.harmonies);
        table(d_.themes, "themes", "theme", sym_.themes);
        table(d_.tracks, "tracks", "track", sym_.tracks);
        table(d_.phrases, "phrases", "phrase", sym_.phrases);  // MG-153
    }

    void unknownRef(const std::string& what, const std::string& name, const std::map<std::string, std::size_t>& names, const std::string& path,
                    SourceLocation loc, const std::string& fallback) {
        err("mgl.sem.unknown_reference", "unknown " + what + " '" + name + "'", path, loc, suggestion(name, names, fallback));
    }

    // MG-1404: levels name bars of their section, each at most once.
    void barLevels(const SectionStmt& s, const std::string& p) {
        std::set<int> named;
        for (std::size_t k = 0; k < s.levels.size(); ++k) {
            const BarLevel& l = s.levels[k];
            const std::string lp = p + "/levels/" + std::to_string(k), bars = "1.." + std::to_string(s.bars) + ", the bars of section " + s.name;
            if (l.intensity && !(*l.intensity >= 0.0 && *l.intensity <= 1.0)) range(lp + "/intensity", s.loc, "intensity", fmt(*l.intensity), "0..1");
            if (l.polyphony && (*l.polyphony < 1 || *l.polyphony > 16)) range(lp + "/polyphony", s.loc, "polyphony", std::to_string(*l.polyphony), "1..16");
            if (!l.intensity && !l.polyphony) err("mgl.sem.contradiction", "a bar level of section '" + s.name + "' says nothing", lp, s.loc, "give INTENSITY, POLYPHONY or both");
            if (l.from < 1 || l.from > s.bars) { range(lp + "/from", s.loc, "bar", std::to_string(l.from), bars); continue; }
            if (l.to < l.from || l.to > s.bars) { range(lp + "/to", s.loc, "last bar", std::to_string(l.to), std::to_string(l.from) + ".." + std::to_string(s.bars)); continue; }
            for (int bar = l.from; bar <= l.to; ++bar)
                if (!named.insert(bar).second) {
                    err("mgl.sem.contradiction", "bar " + std::to_string(bar) + " of section '" + s.name + "' has two levels", lp, s.loc, "name each bar once");
                    break;
                }
        }
    }

    // MG-3759: ENDING only on the last section; the hit beat inside the bar, the fade within the section.
    void ending(const SectionStmt& s, const std::string& p, bool last) {
        if (!s.ending) {
            if (s.endingBeat || s.endingBars)
                err("mgl.sem.contradiction", "section '" + s.name + "' has an ending beat or length but no ENDING", p + "/ending", s.loc, "write ENDING HIT or ENDING FADE");
            return;
        }
        if (!last) {
            err("mgl.sem.ending_not_last", "section '" + s.name + "' has an ENDING but is not the last section", p + "/ending", s.loc,
                "move the ENDING to the last section");
            return;
        }
        if (*s.ending == "hit" && s.endingBars)
            err("mgl.sem.contradiction", "ENDING HIT takes no length", p + "/ending_bars", s.loc, "write ENDING HIT [AT BEAT b] or ENDING FADE n BARS");
        if (*s.ending == "fade" && s.endingBeat)
            err("mgl.sem.contradiction", "ENDING FADE takes no beat", p + "/ending_beat", s.loc, "write ENDING FADE n BARS or ENDING HIT AT BEAT b");
        if (s.endingBeat) {
            int lastBar = 0, numerator = 4;
            for (const auto& x : d_.sections) lastBar += x.bars;
            for (const auto& m : d_.meters)
                if (m.bar.value_or(1) <= lastBar) numerator = m.numerator;
            if (*s.endingBeat < Rational(1, 1) || !(*s.endingBeat < Rational(numerator + 1, 1)))
                range(p + "/ending_beat", s.loc, "hit beat", beatToString(*s.endingBeat), "1 up to (but not including) " + std::to_string(numerator + 1) + ", a beat of the last bar");
        }
        if (s.endingBars && (*s.endingBars < 1 || *s.endingBars > s.bars))
            range(p + "/ending_bars", s.loc, "fade length", std::to_string(*s.endingBars) + " bars", "1.." + std::to_string(s.bars) + " bars, the bars of section " + s.name);
    }

    void sections() {
        for (std::size_t i = 0; i < d_.sections.size(); ++i) {
            const SectionStmt& s = d_.sections[i];
            const std::string p = idx("sections", i);
            if (s.bars < 1 || s.bars > 1024) range(p + "/bars", s.loc, "section length", std::to_string(s.bars) + " bars", "1..1024 bars");
            if (s.energy && !(*s.energy >= 0.0 && *s.energy <= 1.0)) range(p + "/energy", s.loc, "energy", fmt(*s.energy), "0..1");
            if (s.tension && !(*s.tension >= 0.0 && *s.tension <= 1.0)) range(p + "/tension", s.loc, "tension", fmt(*s.tension), "0..1");
            for (const auto& [value, where] : {std::pair{s.velocity, "/velocity"}, std::pair{s.velocityTo, "/velocity_to"}})  // MG-1519
                if (value && (*value < 1 || *value > 127)) range(p + where, s.loc, "velocity", std::to_string(*value), "1..127");
            barLevels(s, p);
            if (s.velocityTo && !s.velocity)
                err("mgl.sem.contradiction", "section '" + s.name + "' has an end velocity but no start velocity", p + "/velocity_to", s.loc, "write VELOCITY <start> TO <end>");
            ending(s, p, i + 1 == d_.sections.size());  // MG-3759
            if (s.harmony && !sym_.harmonies.count(*s.harmony))
                unknownRef("harmony", *s.harmony, sym_.harmonies, p + "/harmony", s.loc, "declare it with HARMONY " + *s.harmony + " { ... }");
        }
    }

    void harmonies() {
        for (std::size_t i = 0; i < d_.harmonies.size(); ++i) {
            const HarmonyStmt& h = d_.harmonies[i];
            std::vector<std::pair<const std::vector<HarmonyBar>*, std::string>> stack{{&h.bars, idx("harmonies", i) + "/bars"}};
            while (!stack.empty()) {
                auto [bars, path] = stack.back();
                stack.pop_back();
                for (std::size_t b = 0; b < bars->size(); ++b) {
                    const HarmonyBar& bar = (*bars)[b];
                    const std::string bp = path + "/" + std::to_string(b);
                    if (bar.isGroup()) {
                        if (bar.repeat < 1 || bar.repeat > 64) range(bp + "/repeat", h.loc, "repeat count", std::to_string(bar.repeat), "1..64");
                        stack.push_back({&bar.group, bp + "/bars"});
                        continue;
                    }
                    for (std::size_t c = 0; c < bar.chords.size(); ++c) {
                        if (isRomanNumeral(bar.chords[c])) continue;  // MG-152: checked by checkHarmony
                        if (!theory::parseChordSymbol(bar.chords[c]).ok())
                            err("mgl.sem.unknown_chord", "chord '" + bar.chords[c] + "' is not a known chord quality", bp + "/" + std::to_string(c), h.loc,
                                "use a quality from the theory library, e.g. m, 7, maj7, m7b5, sus4, dim");
                    }
                }
            }
        }
    }

    void themes() {
        for (std::size_t i = 0; i < d_.themes.size(); ++i) {
            const ThemeStmt& t = d_.themes[i];
            const std::string p = idx("themes", i);
            if (t.from && !sym_.themes.count(*t.from))
                unknownRef("theme", *t.from, sym_.themes, p + "/from", t.loc, "declare THEME " + *t.from + " { ... }");
            if (t.meter) meterRange(*t.meter, p + "/meter");  // MG-1400
            for (std::size_t k = 0; k < t.motif.size(); ++k) {
                if (t.motif[k] == kRest) continue;
                if (!pitchToMidi(t.motif[k]).ok()) range(p + "/motif/" + std::to_string(k), t.loc, "pitch", t.motif[k], "MIDI 0..127 (C-1..G9)");
            }
            if (!t.motif.empty() && !t.rhythm.empty() && t.motif.size() != t.rhythm.size())
                err("mgl.sem.contradiction",
                    "motif has " + std::to_string(t.motif.size()) + " items but rhythm has " + std::to_string(t.rhythm.size()), p + "/rhythm", t.loc,
                    "give one duration per motif item (rests included)");
        }
    }

    void tracks() {
        for (std::size_t i = 0; i < d_.tracks.size(); ++i) {
            const TrackStmt& t = d_.tracks[i];
            const std::string p = idx("tracks", i);
            std::optional<gen::StrategyInfo> info;
            if (t.engine) {
                if (!reg_.contains(*t.engine)) {
                    std::vector<std::string> ids;
                    for (const auto& s : reg_.list(true)) ids.push_back(s.id);
                    auto s = nearestName(*t.engine, ids);
                    err("mgl.sem.unknown_engine", "engine '" + *t.engine + "' is not a registered strategy", p + "/engine", t.loc,
                        s ? "did you mean " + *s + "?" : "list registered strategies with `midigenesis catalog`");
                } else {
                    if (!reg_.enabled(*t.engine))
                        err("mgl.sem.engine_disabled", "engine '" + *t.engine + "' is disabled in the registry", p + "/engine", t.loc, "enable it or choose another engine");
                    auto r = reg_.info(*t.engine);
                    if (r.ok()) info = r.value();
                }
            }
            if (!t.params.empty() && !t.engine) {
                err("mgl.sem.params_without_engine", "PARAM given without ENGINE", p + "/params", t.loc, "add ENGINE <id> or remove the parameters");
            } else if (info) {
                for (const auto& [name, value] : t.params) {
                    if (name == kDensityModeParam) {  // MG-621: track parameter for every engine (not an engine parameter)
                        paramValue(densityModeSpec(), name, value, p + "/params/" + name, t.loc);
                        continue;
                    }
                    if (name == kEnergyEntryParam) {  // MG-3756: track parameter for every engine, used with ARRANGE ENERGY
                        paramValue({kEnergyEntryParam, 0.0, 1.0, 0.4, "the track rests in sections with a lower ENERGY (ARRANGE ENERGY)", false},
                                   name, value, p + "/params/" + name, t.loc);
                        continue;
                    }
                    auto spec = std::find_if(info->params.begin(), info->params.end(), [&](const gen::ParamSpec& s) { return s.name == name; });
                    if (spec == info->params.end()) {
                        std::string allowed;
                        for (const auto& s : info->params) allowed += (allowed.empty() ? "" : ", ") + s.name;
                        err("mgl.sem.unknown_param", "engine '" + *t.engine + "' has no parameter '" + name + "'", p + "/params/" + name,
                            nameSpan(d_, p + "/params/" + name, t.loc),  // MG-881: the parameter name
                            allowed.empty() ? "this engine takes no parameters" : "allowed: " + allowed);
                    } else {
                        paramValue(*spec, name, value, p + "/params/" + name, t.loc);
                    }
                }
            }
            densityModeUse(t, p);
            if (t.role) {
                auto role = roleFromName(*t.role);
                if (!role.ok()) {
                    err("mgl.sem.unknown_role", "unknown track role '" + *t.role + "'", p + "/role", t.loc,
                        "roles: drums, bass, piano, lead, pad, strings, arpeggio, guitar, winds, brass, chords, percussion, other");
                } else if (info && !info->roles.empty() && std::find(info->roles.begin(), info->roles.end(), role.value()) == info->roles.end()) {
                    sink_.warning("mgl.sem.role_mismatch", "engine '" + *t.engine + "' is not designed for role '" + *t.role + "'", p + "/role", t.loc,
                                  "the engine will still run; pick an engine listed for this role for idiomatic output");
                }
            }
            if (t.follow) {
                const bool harmony = t.follow->kind == FollowKind::Harmony;
                const auto& names = harmony ? sym_.harmonies : sym_.tracks;
                if (!names.count(t.follow->target))
                    unknownRef(harmony ? "harmony" : "track", t.follow->target, names, p + "/follow/target", t.loc,
                               harmony ? "declare HARMONY { ... } (unnamed harmonies are called main)" : "declare TRACK " + t.follow->target + " { ... }");
            }
            if (t.registerLow && t.registerHigh) {
                auto lo = pitchToMidi(*t.registerLow);
                auto hi = pitchToMidi(*t.registerHigh);
                if (!lo.ok()) range(p + "/register/low", t.loc, "pitch", *t.registerLow, "MIDI 0..127 (C-1..G9)");
                if (!hi.ok()) range(p + "/register/high", t.loc, "pitch", *t.registerHigh, "MIDI 0..127 (C-1..G9)");
                if (lo.ok() && hi.ok() && lo.value() > hi.value())
                    err("mgl.sem.contradiction", "register low " + *t.registerLow + " is above high " + *t.registerHigh, p + "/register", t.loc,
                        "write REGISTER " + *t.registerHigh + ".." + *t.registerLow);
            }
            if (t.theme && !sym_.themes.count(*t.theme) && !sym_.phrases.count(*t.theme))  // MG-164: a track may play a phrase
                unknownRef("theme", *t.theme, sym_.themes, p + "/theme", t.loc, "declare THEME " + *t.theme + " { ... }");
            for (std::size_t k = 0; k < t.overrides.size(); ++k) {  // MG-617: IN <SECTION> { THEME ... } names a theme or phrase
                const auto& ot = t.overrides[k].theme;
                if (ot && !sym_.themes.count(*ot) && !sym_.phrases.count(*ot))
                    unknownRef("theme", *ot, sym_.themes, p + "/overrides/" + std::to_string(k) + "/theme", t.loc, "declare THEME " + *ot + " { ... }");
            }
            if (t.variation && !(*t.variation >= 0.0 && *t.variation <= 1.0)) range(p + "/variation", t.loc, "variation", fmt(*t.variation), "0..1");
            for (std::size_t k = 0; k < t.sections.size(); ++k)
                if (!sym_.sections.count(t.sections[k]))
                    unknownRef("section", t.sections[k], sym_.sections, p + "/sections/" + std::to_string(k), t.loc, "declare SECTION " + t.sections[k] + " <bars> BARS");
            if (t.channel && (*t.channel < 1 || *t.channel > 16)) range(p + "/channel", t.loc, "MIDI channel", std::to_string(*t.channel), "1..16");
            for (std::size_t k = 0; k < t.drumMap.size(); ++k)  // MG-1404
                if (t.drumMap[k] < 0 || t.drumMap[k] > 127) range(p + "/drum_map/" + std::to_string(k), t.loc, "drum note", std::to_string(t.drumMap[k]), "0..127");
            if (t.maxLeap && (*t.maxLeap < 1 || *t.maxLeap > 127)) range(p + "/max_leap", t.loc, "leap", std::to_string(*t.maxLeap), "1..127 semitones");
            if (t.program && (*t.program < 0 || *t.program > 127)) range(p + "/program", t.loc, "GM program", std::to_string(*t.program), "0..127");
        }
    }

    // ---------------- dependency graphs (each node has at most one successor) ----------------
    struct GraphResult { std::vector<std::size_t> order; };

    std::vector<std::size_t> analyse(const std::vector<long long>& succ, const std::function<std::string(std::size_t)>& name,
                                     const std::function<void(std::size_t, const std::string&)>& reportCycle) {
        const std::size_t n = succ.size();
        std::vector<int> state(n, 0);  // 0 unvisited, 1 on current walk, 2 done
        std::vector<char> inCycle(n, 0);
        for (std::size_t start = 0; start < n; ++start) {
            if (state[start] != 0) continue;
            std::vector<std::size_t> path;
            long long j = static_cast<long long>(start);
            while (j >= 0 && state[static_cast<std::size_t>(j)] == 0) {
                state[static_cast<std::size_t>(j)] = 1;
                path.push_back(static_cast<std::size_t>(j));
                j = succ[static_cast<std::size_t>(j)];
            }
            if (j >= 0 && state[static_cast<std::size_t>(j)] == 1) {
                auto at = std::find(path.begin(), path.end(), static_cast<std::size_t>(j));
                std::vector<std::size_t> cyc(at, path.end());
                auto minIt = std::min_element(cyc.begin(), cyc.end());
                std::rotate(cyc.begin(), minIt, cyc.end());
                std::string text;
                for (std::size_t k : cyc) { text += name(k) + " -> "; inCycle[k] = 1; }
                text += name(cyc.front());
                reportCycle(cyc.front(), text);
            }
            for (std::size_t k : path) state[k] = 2;
        }
        // Kahn's algorithm, dependencies first, ties by declaration index.
        std::vector<std::vector<std::size_t>> dependents(n);
        std::vector<int> indegree(n, 0);
        for (std::size_t i = 0; i < n; ++i)
            if (succ[i] >= 0) { dependents[static_cast<std::size_t>(succ[i])].push_back(i); indegree[i] = 1; }
        std::priority_queue<std::size_t, std::vector<std::size_t>, std::greater<>> ready;
        for (std::size_t i = 0; i < n; ++i) if (indegree[i] == 0) ready.push(i);
        std::vector<std::size_t> order;
        while (!ready.empty()) {
            const std::size_t v = ready.top();
            ready.pop();
            order.push_back(v);
            for (std::size_t w : dependents[v]) if (--indegree[w] == 0) ready.push(w);
        }
        return order;
    }

    void graphs() {
        std::vector<long long> trackSucc(d_.tracks.size(), -1);
        for (std::size_t i = 0; i < d_.tracks.size(); ++i) {
            const auto& f = d_.tracks[i].follow;
            if (f && f->kind == FollowKind::Track) {
                auto it = sym_.tracks.find(f->target);
                if (it != sym_.tracks.end()) trackSucc[i] = static_cast<long long>(it->second);
            }
        }
        sym_.trackOrder = analyse(trackSucc, [&](std::size_t k) { return d_.tracks[k].name; }, [&](std::size_t k, const std::string& path) {
            err("mgl.sem.cycle", "tracks follow each other in a cycle: " + path, idx("tracks", k) + "/follow", d_.tracks[k].loc,
                "break the cycle: let one track follow the harmony instead");
        });
        std::vector<long long> themeSucc(d_.themes.size(), -1);
        for (std::size_t i = 0; i < d_.themes.size(); ++i) {
            const auto& f = d_.themes[i].from;
            if (f) {
                auto it = sym_.themes.find(*f);
                if (it != sym_.themes.end()) themeSucc[i] = static_cast<long long>(it->second);
            }
        }
        sym_.themeOrder = analyse(themeSucc, [&](std::size_t k) { return d_.themes[k].name; }, [&](std::size_t k, const std::string& path) {
            err("mgl.sem.cycle", "themes derive from each other in a cycle: " + path, idx("themes", k) + "/from", d_.themes[k].loc,
                "break the cycle: give one theme its own MOTIF without FROM");
        });
    }
};

}  // namespace

std::vector<Diagnostic> checkPlanAgainstBrief(const Document& doc, const std::optional<std::string>& briefGenre) {
    std::vector<Diagnostic> out;
    auto add = [&](Severity sv, const char* code, std::string msg, const char* path, std::string hint) {
        Diagnostic d;
        d.severity = sv;
        d.code = code;
        d.message = std::move(msg);
        d.path = path;
        d.location = *path ? tokenSpan(doc, path, doc.loc) : doc.loc;
        d.hint = std::move(hint);
        out.push_back(std::move(d));
    };
    if (!briefGenre || briefGenre->empty()) {
        add(Severity::Note, "mgl.sem.brief_no_genre", "the brief states no genre, so GENRE and STYLE were not compared", "", "");
        return out;
    }
    if (!doc.genre && !doc.style) {
        add(Severity::Note, "mgl.sem.brief_unstated", "the plan states neither GENRE nor STYLE, so nothing was compared with the brief genre '" + *briefGenre + "'", "",
            "add GENRE or STYLE to record what the plan is meant to be");
        return out;
    }
    std::string whole;
    std::vector<std::string> words;
    std::string w;
    for (char ch : *briefGenre) {
        const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        const bool sep = c == ' ' || c == '-' || c == '_';
        whole += sep ? '_' : c;
        if (sep) {
            if (!w.empty()) words.push_back(std::exchange(w, {}));
        } else {
            w += c;
        }
    }
    if (!w.empty()) words.push_back(w);
    const bool preset = gen::findGenreProfile(whole).ok();
    auto matches = [&](const std::string& v) { return v == whole || std::find(words.begin(), words.end(), v) != words.end(); };
    if (doc.genre && !(preset ? *doc.genre == whole : matches(*doc.genre)))
        add(Severity::Error, "mgl.sem.brief_genre_mismatch", "GENRE " + *doc.genre + " contradicts the brief genre '" + *briefGenre + "'", "/genre",
            preset ? "use GENRE " + whole : "use a GENRE the brief names, or change the brief");
    if (doc.style && !matches(*doc.style))
        add(Severity::Error, "mgl.sem.brief_style_mismatch", "STYLE " + *doc.style + " contradicts the brief genre '" + *briefGenre + "'", "/style",
            "use STYLE " + (words.empty() ? whole : words.front()) + " or another word of the brief genre");
    return out;
}

std::optional<int> tonicPitchClass(std::string_view tonic) {
    if (tonic.empty()) return std::nullopt;
    static const int base[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
    const char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(tonic[0])));
    if (letter < 'A' || letter > 'G') return std::nullopt;
    int pc = base[letter - 'A'];
    for (std::size_t i = 1; i < tonic.size(); ++i) {
        if (tonic[i] == '#') ++pc;
        else if (tonic[i] == 'b') --pc;
        else return std::nullopt;
    }
    return ((pc % 12) + 12) % 12;
}

std::string modeFamily(std::string_view mode) {
    std::string m;
    for (char ch : mode) m += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (m == "ionian" || m == "major") return "major";
    if (m == "aeolian" || m == "minor") return "minor";
    return m;
}

bool sameKey(const KeySpec& a, const KeySpec& b) {
    const auto pa = tonicPitchClass(a.tonic), pb = tonicPitchClass(b.tonic);
    return pa && pb && *pa == *pb && modeFamily(a.mode) == modeFamily(b.mode);
}

std::optional<KeySpec> keySpecFromText(std::string_view text) {
    std::string t(text);
    for (char& ch : t)
        if (ch == '_' || ch == '-') ch = ' ';
    std::istringstream in(t);
    std::string tonic, mode, extra;
    in >> tonic >> mode >> extra;
    if (tonic.empty() || !extra.empty() || !tonicPitchClass(tonic)) return std::nullopt;
    KeySpec k;
    k.tonic = tonic;
    k.tonic[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(k.tonic[0])));
    k.mode = mode.empty() ? std::string("major") : modeFamily(mode);
    return k;
}

namespace {
std::string numberText(double v) {
    std::ostringstream o;
    o << v;
    return o.str();
}
}  // namespace

std::vector<Diagnostic> checkPlanAgainstBrief(const Document& doc, const BriefValues& brief) {
    std::vector<Diagnostic> out = checkPlanAgainstBrief(doc, brief.genre);
    auto add = [&](Severity sv, const char* code, std::string msg, const char* path, std::string hint) {
        Diagnostic d;
        d.severity = sv;
        d.code = code;
        d.message = std::move(msg);
        d.path = path;
        d.location = tokenSpan(doc, path, doc.loc);
        d.hint = std::move(hint);
        out.push_back(std::move(d));
    };
    if (doc.key) {
        const std::string planKey = doc.key->tonic + " " + doc.key->mode;
        if (!brief.key)
            add(Severity::Note, "mgl.sem.brief_no_key", "the brief states no key, so KEY " + planKey + " is the plan's choice", "/key", "");
        else if (!sameKey(*doc.key, *brief.key))
            add(Severity::Error, "mgl.sem.brief_key_mismatch",
                "KEY " + planKey + " contradicts the brief key " + brief.key->tonic + " " + brief.key->mode, "/key",
                "use the brief's key, or change the brief");
    }
    if (!doc.tempos.empty()) {
        const double bpm = doc.tempos.front().bpm;
        if (!brief.tempo)
            add(Severity::Note, "mgl.sem.brief_no_tempo", "the brief states no tempo, so TEMPO " + numberText(bpm) + " is the plan's choice", "/tempos/0", "");
        else if (std::fabs(bpm - *brief.tempo) > 0.5)
            add(Severity::Error, "mgl.sem.brief_tempo_mismatch",
                "TEMPO " + numberText(bpm) + " contradicts the brief tempo " + numberText(*brief.tempo) + " BPM (allowed 0.5 BPM)", "/tempos/0",
                "use TEMPO " + numberText(*brief.tempo) + ", or change the brief");
    }
    if (!doc.meters.empty()) {
        const auto& m = doc.meters.front();
        const std::string planMetre = std::to_string(m.numerator) + "/" + std::to_string(m.denominator);
        if (!brief.metre)
            add(Severity::Note, "mgl.sem.brief_no_metre", "the brief states no metre, so METER " + planMetre + " is the plan's choice", "/meters/0", "");
        else if (m.numerator != brief.metre->first || m.denominator != brief.metre->second) {
            const std::string want = std::to_string(brief.metre->first) + "/" + std::to_string(brief.metre->second);
            add(Severity::Error, "mgl.sem.brief_metre_mismatch", "METER " + planMetre + " contradicts the brief metre " + want, "/meters/0",
                "use METER " + want + ", or change the brief");
        }
    }
    return out;
}

Result<int> pitchToMidi(std::string_view name) {
    if (!isPitchName(name)) return Result<int>::fail("mgl.pitch", "invalid pitch name '" + std::string(name) + "'");
    static const int base[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
    int pc = base[name[0] - 'A'];
    std::size_t i = 1;
    while (i < name.size() && (name[i] == '#' || name[i] == 'b')) { pc += name[i] == '#' ? 1 : -1; ++i; }
    const int octave = name.substr(i) == "-1" ? -1 : name[i] - '0';
    const int midi = (octave + 1) * 12 + pc;
    if (midi < 0 || midi > 127) return Result<int>::fail("mgl.pitch", "pitch '" + std::string(name) + "' is outside MIDI 0..127");
    return midi;
}

std::optional<std::string> nearestName(std::string_view word, const std::vector<std::string>& candidates) {
    const std::string w = lowerCopy(word);
    std::optional<std::string> best;
    std::size_t bestDist = 0;
    for (const auto& c : candidates) {
        const std::size_t dist = editDistance(w, lowerCopy(c));
        if (!best || dist < bestDist || (dist == bestDist && c < *best)) { best = c; bestDist = dist; }
    }
    if (!best) return std::nullopt;
    const std::size_t limit = std::max<std::size_t>(2, w.size() / 3);
    if (bestDist > limit) return std::nullopt;
    return best;
}

std::optional<double> planLengthSeconds(const Document& doc) {
    if (doc.sections.empty()) return std::nullopt;
    int totalBars = 0;
    for (const auto& s : doc.sections) totalBars += std::max(0, s.bars);
    const auto meterAt = [&](int bar) {
        std::pair<int, int> m{4, 4};
        for (const auto& x : doc.meters)
            if (!x.bar || *x.bar <= bar) m = {x.numerator, x.denominator};
        return m;
    };
    // Tempo events as (bar, offset in whole notes from the bar start, bpm), in written order.
    struct Ev { int bar; double off; double bpm; };
    std::vector<Ev> evs;
    for (const auto& t : doc.tempos) {
        if (!t.at) evs.push_back({0, 0.0, t.bpm});
        else {
            const auto m = meterAt(t.at->bar);
            const double beat = double(t.at->beat.num) / double(t.at->beat.den);
            evs.push_back({t.at->bar, (beat - 1.0) / m.second, t.bpm});
        }
    }
    std::stable_sort(evs.begin(), evs.end(), [](const Ev& a, const Ev& b) { return a.bar != b.bar ? a.bar < b.bar : a.off < b.off; });
    const auto bpmAt = [&](int bar, double off) {
        double bpm = 120.0;
        for (const auto& e : evs)
            if (e.bar < bar || (e.bar == bar && e.off <= off)) bpm = e.bpm;
        return bpm;
    };
    // Seconds of one bar of `whole` whole notes, split at the tempo changes written inside it.
    const auto barSeconds = [&](int bar, double whole) {
        std::vector<double> cuts{0.0};
        for (const auto& e : evs)
            if (e.bar == bar && e.off > 0.0 && e.off < whole) cuts.push_back(e.off);
        cuts.push_back(whole);
        double s = 0;
        for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
            const double bpm = bpmAt(bar, cuts[i]);
            if (bpm > 0) s += (cuts[i + 1] - cuts[i]) * 4.0 * 60.0 / bpm;
        }
        return s;
    };
    double seconds = 0;
    if (doc.pickup) {
        const Rational v = doc.pickup->value();
        seconds += barSeconds(0, double(v.num) / double(v.den));
    }
    for (int b = 1; b <= totalBars; ++b) {
        const auto m = meterAt(b);
        seconds += barSeconds(b, double(m.first) / double(m.second));
    }
    return seconds;
}

std::optional<PlanLengthFit> planLengthFit(const Document& doc, double briefSeconds) {
    if (!(briefSeconds > 0)) return std::nullopt;
    const auto plan = planLengthSeconds(doc);
    if (!plan) return std::nullopt;
    int totalBars = 0;
    for (const auto& s : doc.sections) totalBars += std::max(0, s.bars);
    // One bar of the plan's last bar: the length of the whole plan with that bar removed, subtracted.
    Document shorter = doc;
    double lastBar = 0;
    if (totalBars > 0) {
        for (auto it = shorter.sections.rbegin(); it != shorter.sections.rend(); ++it)
            if (it->bars > 0) {
                --it->bars;
                break;
            }
        lastBar = *plan - planLengthSeconds(shorter).value_or(*plan);
    }
    PlanLengthFit f;
    f.planSeconds = *plan;
    f.briefSeconds = briefSeconds;
    f.toleranceSeconds = std::max(0.1 * briefSeconds, lastBar);
    f.fits = std::abs(f.planSeconds - f.briefSeconds) <= f.toleranceSeconds;
    return f;
}

std::string formatMinSec(double seconds) {
    const long long s = std::llround(std::max(0.0, seconds));
    const long long r = s % 60;
    return std::to_string(s / 60) + ":" + (r < 10 ? "0" : "") + std::to_string(r);
}

std::string lengthFitText(const PlanLengthFit& f) {
    return "The plan lasts " + formatMinSec(f.planSeconds) + "; your brief asked for " + formatMinSec(f.briefSeconds) + " (allowed " +
           formatMinSec(f.briefSeconds - f.toleranceSeconds) + " to " + formatMinSec(f.briefSeconds + f.toleranceSeconds) + ").";
}

std::vector<Diagnostic> checkPlanDurationAgainstBrief(const Document& doc, std::optional<double> briefSeconds) {
    std::vector<Diagnostic> out;
    if (!briefSeconds) return out;
    const auto f = planLengthFit(doc, *briefSeconds);
    if (!f || f->fits) return out;
    Diagnostic d;
    d.severity = Severity::Warning;
    d.code = kBriefDurationMismatchCode;
    d.message = "plan lasts " + formatMinSec(f->planSeconds) + "; the brief asks for " + formatMinSec(f->briefSeconds) + " (allowed " +
                formatMinSec(f->briefSeconds - f->toleranceSeconds) + " to " + formatMinSec(f->briefSeconds + f->toleranceSeconds) + ")";
    d.path = "/sections/0";
    d.location = doc.sections.front().loc;
    d.hint = "change the section lengths or the tempo, or the brief's length";
    d.place = WarningPlace{};  // MG-4024: the length is the whole song's; the line stays the first section's
    d.place->scope = "song";
    d.place->barReason = "whole_song";
    out.push_back(std::move(d));
    return out;
}

SemanticResult validateSemantics(const Document& doc, const SemanticOptions& options) {
    const gen::GeneratorRegistry& reg = options.registry ? *options.registry : gen::GeneratorRegistry::builtin();
    return Validator(doc, reg).run();
}

}  // namespace mg::mgl
