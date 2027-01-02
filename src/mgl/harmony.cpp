// MGL harmony language (MG-152). Contract: specs/152-mg-152-harmony-language/contracts/harmony-language.md.
// Expansion is bounded (kMaxExpandedBars); recursion only follows repeat-group nesting, which the loaders bound.
#include "midigenesis/mgl/harmony.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>

#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

constexpr std::size_t kMaxExpandedBars = 65536;

// MG-2695: a stored lowercase word in its text spelling (as `mgl format` writes it), for messages.
std::string upperWord(std::string v) {
    for (char& c : v) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return v;
}

struct ExpBar {
    std::vector<std::string> chords;
    std::vector<std::string> paths;  // JSON pointer of each chord item in the source structure
    std::string barPath;             // JSON pointer of the source bar
};

// Expands repeat groups; returns false when the expansion would exceed kMaxExpandedBars.
bool expand(const std::vector<HarmonyBar>& bars, const std::string& path, std::vector<ExpBar>& out) {
    for (std::size_t b = 0; b < bars.size(); ++b) {
        const HarmonyBar& bar = bars[b];
        const std::string bp = path + "/" + std::to_string(b);
        if (bar.isGroup()) {
            std::vector<ExpBar> once;
            if (!expand(bar.group, bp + "/bars", once)) return false;
            const int reps = std::max(bar.repeat, 1);
            if (once.size() * static_cast<std::size_t>(reps) + out.size() > kMaxExpandedBars) return false;
            for (int r = 0; r < reps; ++r) out.insert(out.end(), once.begin(), once.end());
            continue;
        }
        if (out.size() + 1 > kMaxExpandedBars) return false;
        ExpBar e;
        e.chords = bar.chords;
        e.barPath = bp;
        for (std::size_t c = 0; c < bar.chords.size(); ++c) e.paths.push_back(bp + "/" + std::to_string(c));
        out.push_back(std::move(e));
    }
    return true;
}

std::string hpath(std::size_t i) { return "/harmonies/" + std::to_string(i); }

std::optional<KeySpec> keyAt(const Document& doc, const HarmonyStmt& h, int harmonyBar) {
    const Modulation* best = nullptr;
    for (const auto& m : h.modulations)
        if (m.bar <= harmonyBar && (!best || m.bar > best->bar)) best = &m;
    if (best) {
        KeySpec k;
        k.tonic = best->tonic;
        k.mode = best->mode;
        return k;
    }
    if (doc.key) return *doc.key;
    return std::nullopt;
}

std::optional<KeySignature> signatureOf(const KeySpec& k) {
    auto pc = theory::pitchClassFromName(k.tonic);
    if (!pc.ok() || !theory::findScale(k.mode).ok()) return std::nullopt;
    KeySignature s;
    s.tonic = pc.value();
    s.scale = k.mode;
    return s;
}

int pcMod(int v) { return ((v % 12) + 12) % 12; }

std::vector<int> voiceChord(const theory::Chord& chord, const std::string& voicing) {
    std::vector<int> v = theory::realizeChord(chord, 60);
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    if (voicing == "open" && n >= 3) v[1] += 12;
    else if (voicing == "drop2" && n >= 3) v[n - 2] -= 12;
    else if (voicing == "drop3" && n == 3) {
        // MG-2035 (version change): on three voices drop3 is drop 2 and 3, the second and third voices from the top
        // each an octave down. Before, it moved the same voice as drop2 and gave the drop2 notes.
        v[1] -= 12;
        v[0] -= 12;
    } else if (voicing == "drop3" && n >= 4) v[n - 3] -= 12;
    else if (voicing == "spread" && n >= 1) v[0] -= 12;
    std::sort(v.begin(), v.end());
    return v;
}

struct Resolved {
    theory::Chord chord;
    std::string symbol;
    std::optional<KeySpec> key;
};

// Resolves one chord item; on failure returns the diagnostic code and message.
Result<Resolved> resolveItem(const Document& doc, const HarmonyStmt& h, int harmonyBar, const std::string& text) {
    Resolved r;
    r.key = keyAt(doc, h, harmonyBar);
    if (!isRomanNumeral(text)) {
        auto c = theory::parseChordSymbol(text);
        if (!c.ok()) return Result<Resolved>::fail("mgl.sem.unknown_chord", "chord '" + text + "' is not a known chord quality");
        r.chord = c.value();
        r.symbol = text;  // absolute chords keep their spelling
        return r;
    }
    auto roman = theory::parseRoman(text);
    if (!roman.ok()) return Result<Resolved>::fail("mgl.harm.unknown_roman", "roman numeral '" + text + "' is not understood: " + roman.error().message);
    if (!r.key) return Result<Resolved>::fail("mgl.harm.roman_without_key", "roman numeral '" + text + "' needs a key");
    auto sig = signatureOf(*r.key);
    if (!sig) return Result<Resolved>::fail("mgl.harm.roman_without_key", "roman numeral '" + text + "' has no valid key in force");
    auto c = theory::romanToChord(roman.value(), *sig);
    if (!c.ok()) return Result<Resolved>::fail("mgl.harm.unknown_roman", "roman numeral '" + text + "' cannot be realised: " + c.error().message);
    r.chord = c.value();
    r.symbol = r.chord.symbol(theory::keyPrefersFlats(sig->tonic, sig->scale));
    return r;
}

std::string hintFor(const std::string& code) {
    if (code == "mgl.harm.roman_without_key") return "add KEY <TONIC_MODE> (e.g. KEY D_MINOR) or a MODULATE item at or before this bar";
    if (code == "mgl.harm.unknown_roman") return "use I..VII / i..vii with b/# and suffixes 7, maj7, 9, 6, o, o7, +, sus2, sus4, optionally /target (V7/V)";
    return "use a quality from the theory library, e.g. m, 7, maj7, m7b5, sus4, dim";
}

// Transposes the root and slash bass of an absolute chord symbol.
std::string transposeSymbol(const std::string& s, int k, std::optional<bool> preferFlats) {
    auto rootLen = [&](std::size_t i) -> std::size_t {
        if (i >= s.size() || s[i] < 'A' || s[i] > 'G') return 0;
        return (i + 1 < s.size() && (s[i + 1] == '#' || s[i + 1] == 'b')) ? 2 : 1;
    };
    const std::size_t rl = rootLen(0);
    const std::string root = s.substr(0, rl);
    const bool flats = preferFlats.value_or(root.size() == 2 && root[1] == 'b');
    const auto slash = s.find('/');
    std::string suffix = s.substr(rl, slash == std::string::npos ? std::string::npos : slash - rl);
    std::string out = theory::spellPitchClass(pcMod(theory::pitchClassFromName(root).value() + k), flats) + suffix;
    if (slash != std::string::npos) {
        const std::string bass = s.substr(slash + 1);
        out += "/" + theory::spellPitchClass(pcMod(theory::pitchClassFromName(bass).value() + k), flats);
    }
    return out;
}

void transposeBars(const Document& doc, const HarmonyStmt& h, std::vector<HarmonyBar>& bars, int k, int& counter) {
    for (auto& bar : bars) {
        if (bar.isGroup()) {
            const int start = counter;
            transposeBars(doc, h, bar.group, k, counter);
            counter = start + (counter - start) * std::max(bar.repeat, 1);
            continue;
        }
        ++counter;
        std::optional<bool> flats;
        if (auto key = keyAt(doc, h, counter)) {
            if (auto sig = signatureOf(*key)) flats = theory::keyPrefersFlats(sig->tonic, sig->scale);
        }
        for (auto& c : bar.chords)
            if (!isRomanNumeral(c) && isChordSymbol(c)) c = transposeSymbol(c, k, flats);
    }
}

std::string transposeTonic(const std::string& tonic, const std::string& mode, int k) {
    auto pc = theory::pitchClassFromName(tonic);
    if (!pc.ok()) return tonic;
    const int n = pcMod(pc.value() + k);
    return theory::spellPitchClass(n, theory::keyPrefersFlats(n, mode));
}

}  // namespace

std::vector<std::vector<std::string>> expandHarmonyBars(const HarmonyStmt& h) {
    std::vector<ExpBar> e;
    expand(h.bars, "", e);
    std::vector<std::vector<std::string>> out;
    out.reserve(e.size());
    for (auto& b : e) out.push_back(std::move(b.chords));
    return out;
}

std::string cadencePairText(const std::string& prev, const std::string& last, const std::string& type) {
    return prev + " -> " + last + " is " + (type == "none" ? std::string("not a cadence") : "a " + type + " cadence");
}

CadenceReading readCadence(const std::string& prev, const std::string& last, const std::optional<KeySpec>& key) {
    CadenceReading out;
    std::string keyText;
    std::optional<KeySignature> sig;
    if (key) {
        keyText = key->tonic + " " + key->mode;
        for (char& ch : keyText)
            if (ch == '_') ch = ' ';
        sig = signatureOf(*key);
    }
    const auto degree = [&](const std::string& text) -> std::optional<theory::RomanChord> {
        if (isRomanNumeral(text)) {
            auto r = theory::parseRoman(text);
            if (r.ok()) return r.value();
            out.reason = text + " is not a known roman numeral";
            return std::nullopt;
        }
        auto c = theory::parseChordSymbol(text);
        if (!c.ok()) {
            out.reason = text + " is not a known chord";
            return std::nullopt;
        }
        if (!sig) {
            out.reason = key ? text + " cannot be read in " + keyText : "there is no key";
            return std::nullopt;
        }
        auto r = theory::romanOfChord(c.value(), *sig);
        if (!r) out.reason = text + " cannot be read in " + keyText;
        return r;
    };
    const auto a = degree(prev);
    if (!a) return out;
    const auto b = degree(last);
    if (!b) return out;
    out.checked = true;
    out.type = theory::cadenceName(theory::classifyCadence(*a, *b));
    return out;
}

std::vector<Diagnostic> checkHarmony(const Document& doc) {
    DiagnosticSink sink(500);
    for (std::size_t i = 0; i < doc.harmonies.size(); ++i) {
        const HarmonyStmt& h = doc.harmonies[i];
        const std::string p = hpath(i);
        std::vector<ExpBar> bars;
        if (!expand(h.bars, p + "/bars", bars)) {
            sink.error("mgl.harm.too_long", "harmony '" + h.name + "' expands to more than " + std::to_string(kMaxExpandedBars) + " bars",
                       p + "/bars", h.loc, "reduce the repeat counts");
            continue;
        }
        const int n = static_cast<int>(bars.size());
        std::map<int, std::size_t> modAt;
        for (std::size_t k = 0; k < h.modulations.size(); ++k) {
            const Modulation& m = h.modulations[k];
            const std::string mp = p + "/modulations/" + std::to_string(k);
            if (m.bar < 1 || m.bar > n)
                sink.error("mgl.harm.bar_range", "modulation at harmony bar " + std::to_string(m.bar) + " is outside 1.." + std::to_string(n), mp + "/bar",
                           h.loc, "harmony bars count the expanded progression from 1");
            auto [it, inserted] = modAt.emplace(m.bar, k);
            if (!inserted)
                sink.error("mgl.harm.duplicate_modulation", "two modulations at harmony bar " + std::to_string(m.bar), mp, h.loc,
                           "keep one MODULATE per bar (also /modulations/" + std::to_string(it->second) + ")");
            if (!theory::pitchClassFromName(m.tonic).ok())
                sink.error("mgl.sem.unknown_pitch_class", "unknown modulation tonic '" + m.tonic + "'", mp + "/key/tonic", h.loc, "use A-G with optional # or b");
            if (!theory::findScale(m.mode).ok())
                sink.error("mgl.sem.unknown_scale", "unknown scale '" + m.mode + "' in MODULATE " + m.tonic + "_" + upperWord(m.mode), mp + "/key/mode", h.loc,
                           "use a scale from the theory library, e.g. major, minor, dorian, harmonic_minor");
        }
        for (std::size_t k = 0; k < h.locks.size(); ++k) {
            const LockRange& l = h.locks[k];
            if (l.from < 1 || l.to < l.from || l.to > n)
                sink.error("mgl.harm.lock_range", "lock " + std::to_string(l.from) + ".." + std::to_string(l.to) + " is not a range inside 1.." + std::to_string(n),
                           p + "/locks/" + std::to_string(k), h.loc, "write LOCK BARS a..b with 1 <= a <= b <= the harmony length");
        }
        std::set<std::string> reported;
        for (int b = 0; b < n; ++b) {
            for (std::size_t c = 0; c < bars[static_cast<std::size_t>(b)].chords.size(); ++c) {
                const std::string& text = bars[static_cast<std::size_t>(b)].chords[c];
                if (!isRomanNumeral(text)) continue;  // absolute chords are checked by the semantic chord rule
                const std::string& ip = bars[static_cast<std::size_t>(b)].paths[c];
                if (reported.count(ip)) continue;
                auto r = resolveItem(doc, h, b + 1, text);
                if (!r.ok()) {
                    reported.insert(ip);
                    sink.error(r.error().code, r.error().message, ip, h.loc, hintFor(r.error().code));
                } else if (const auto sig = r.value().key ? signatureOf(*r.value().key) : std::nullopt; sig) {  // MG-5166
                    if (const auto twice = theory::loweredTwice(text, *sig)) {
                        reported.insert(ip);
                        sink.warning("mgl.harm.flat_on_lowered", twice->message, ip, h.loc, twice->hint);
                    }
                }
            }
        }
        // Cadence goals: the last chord of the goal bar and the chord before it, numerals or chord names (MG-4137) read in
        // the key in force at the goal bar. A chord that cannot be read is left to mgl effects, which names it.
        for (std::size_t k = 0; k < h.cadences.size(); ++k) {
            const CadenceGoal& g = h.cadences[k];
            const std::string cp = p + "/cadences/" + std::to_string(k);
            const int bar = g.bar.value_or(n);
            if (bar < 1 || bar > n) {
                sink.error("mgl.harm.bar_range", "cadence at harmony bar " + std::to_string(bar) + " is outside 1.." + std::to_string(n), cp + "/bar", h.loc,
                           "harmony bars count the expanded progression from 1");
                continue;
            }
            std::vector<std::string> flat;
            for (int b = 0; b < bar; ++b) for (const auto& c : bars[static_cast<std::size_t>(b)].chords) flat.push_back(c);
            if (flat.size() < 2) continue;
            const std::string& last = flat.back();
            const std::string& prev = flat[flat.size() - 2];
            const CadenceReading reading = readCadence(prev, last, keyAt(doc, h, bar));
            if (!reading.checked) continue;  // unknown chords are reported above
            const std::string& got = reading.type;
            if (got != g.type) {
                // MG-4137 (lead ruling 2026-12-22): with numerals the plan is refused as before; when a chord is a name the same
                // finding is a warning, so a plan that opened before still opens.
                const bool named = !isRomanNumeral(prev) || !isRomanNumeral(last);
                const std::string message = "cadence goal '" + g.type + "' (CADENCE " + upperWord(g.type) + ") at harmony bar " + std::to_string(bar) + " but " +
                                            cadencePairText(prev, last, got);
                const std::string hint = "change the chords or the CADENCE goal (authentic: V-I, half: x-V, plagal: IV-I, deceptive: V-vi)";
                Diagnostic d{named ? Severity::Warning : Severity::Error, "mgl.harm.cadence_mismatch", message, cp, h.loc, hint};
                d.place = WarningPlace{};  // MG-4024: the message counts the harmony's bars
                d.place->namesKind = "harmony";
                d.place->namesName = h.name;
                d.place->namesBar = bar;
                sink.report(std::move(d));
            }
        }
    }
    return sink.take();
}

HarmonyRealization realizeHarmony(const Document& doc, const MusicalTimeline& timeline) {
    HarmonyRealization out;
    DiagnosticSink sink(500);
    std::map<std::string, std::size_t> byName;
    for (std::size_t i = 0; i < doc.harmonies.size(); ++i) byName.emplace(doc.harmonies[i].name, i);

    struct Placement { std::size_t harmony; int startBar; int bars; };
    std::vector<Placement> placements;
    if (!doc.sections.empty()) {
        int bar = 1;
        for (const auto& s : doc.sections) {
            const std::string name = s.harmony.value_or("main");
            auto it = byName.find(name);
            if (it != byName.end() && s.bars > 0) placements.push_back({it->second, bar, s.bars});
            bar += std::max(s.bars, 0);
        }
    } else if (!doc.harmonies.empty()) {
        placements.push_back({0, 1, -1});
    }

    for (const auto& pl : placements) {
        const HarmonyStmt& h = doc.harmonies[pl.harmony];
        const std::string p = hpath(pl.harmony);
        std::vector<ExpBar> bars;
        if (!expand(h.bars, p + "/bars", bars) || bars.empty()) {
            sink.error("mgl.harm.too_long", "harmony '" + h.name + "' cannot be expanded", p + "/bars", h.loc, "reduce the repeat counts");
            continue;
        }
        const int n = static_cast<int>(bars.size());
        const int count = pl.bars < 0 ? n : pl.bars;
        const std::string voicing = h.voicing.value_or("close");
        std::set<std::string> reported;
        for (int j = 0; j < count && !sink.full(); ++j) {
            const int hb = j % n + 1;
            const int mglBar = pl.startBar + j;
            const ExpBar& eb = bars[static_cast<std::size_t>(hb - 1)];
            auto start = timeline.barStart(mglBar);
            auto next = timeline.barStart(mglBar + 1);
            if (!start.ok() || !next.ok()) {
                sink.error("mgl.time.bar_range", "harmony bar falls outside the timeline", eb.barPath, h.loc, "shorten the plan");
                break;
            }
            const Tick len = next.value() - start.value();
            const Tick k = static_cast<Tick>(eb.chords.size());
            if (len % k != 0) {
                if (reported.insert(eb.barPath).second)
                    sink.error("mgl.harm.inexact_split", std::to_string(k) + " chords cannot share bar " + std::to_string(mglBar) + " (" + std::to_string(len) +
                                                             " ticks) in equal whole ticks", eb.barPath, h.loc,
                               "use a chord count that divides the bar, or raise PPQ (e.g. PPQ 480 or 960)");
                continue;
            }
            for (std::size_t c = 0; c < eb.chords.size(); ++c) {
                auto r = resolveItem(doc, h, hb, eb.chords[c]);
                if (!r.ok()) {
                    if (reported.insert(eb.paths[c]).second) sink.error(r.error().code, r.error().message, eb.paths[c], h.loc, hintFor(r.error().code));
                    continue;
                }
                ChordSpan s;
                s.start = start.value() + static_cast<Tick>(c) * (len / k);
                s.end = s.start + len / k;
                s.bar = mglBar;
                s.harmonyBar = hb;
                s.harmony = h.name;
                s.text = eb.chords[c];
                s.roman = isRomanNumeral(s.text);
                s.symbol = r.value().symbol;
                s.root = r.value().chord.root;
                s.quality = r.value().chord.quality.symbol;
                s.bass = r.value().chord.bass;
                s.pitchClasses = r.value().chord.pitchClasses();
                if (r.value().key) { s.key.tonic = r.value().key->tonic; s.key.mode = r.value().key->mode; }
                s.locked = std::any_of(h.locks.begin(), h.locks.end(), [&](const LockRange& l) { return hb >= l.from && hb <= l.to; });
                s.voicing = voiceChord(r.value().chord, voicing);
                out.spans.push_back(std::move(s));
            }
        }
    }
    std::stable_sort(out.spans.begin(), out.spans.end(), [](const ChordSpan& a, const ChordSpan& b) { return a.start < b.start; });
    out.diagnostics = sink.take();
    return out;
}

Result<Document> transposeHarmony(const Document& doc, int semitones) {
    if (semitones < -24 || semitones > 24)
        return Result<Document>::fail("mgl.harm.transpose_range", "transposition " + std::to_string(semitones) + " is outside -24..24 semitones");
    Document out = doc;
    if (out.key) out.key->tonic = transposeTonic(out.key->tonic, out.key->mode, semitones);
    for (auto& h : out.harmonies)
        for (auto& m : h.modulations) m.tonic = transposeTonic(m.tonic, m.mode, semitones);
    // Absolute chords are spelled for the transposed key in force at their first occurrence.
    for (auto& h : out.harmonies) {
        int counter = 0;
        transposeBars(out, h, h.bars, semitones, counter);
    }
    return out;
}

std::vector<ChordEvent> toChordEvents(const HarmonyRealization& r) {
    std::vector<ChordEvent> out;
    out.reserve(r.spans.size());
    for (const auto& s : r.spans) {
        ChordEvent e;
        e.start = s.start;
        e.duration = s.end - s.start;
        e.symbol = s.symbol;
        e.roman = s.roman ? s.text : std::string();
        e.root = s.root;
        e.pitchClasses = s.pitchClasses;
        e.bass = s.bass;
        e.locked = s.locked;
        out.push_back(std::move(e));
    }
    return out;
}

Status applyHarmony(Composition& c, const std::vector<ChordEvent>& events) {
    std::vector<ChordEvent> next = events;
    for (const auto& old : c.chords) {
        if (!old.locked) continue;
        auto it = std::find_if(next.begin(), next.end(), [&](const ChordEvent& e) {
            return e.start == old.start && e.duration == old.duration && e.symbol == old.symbol && e.root == old.root &&
                   e.pitchClasses == old.pitchClasses && e.bass == old.bass;
        });
        if (it == next.end())
            return Status::fail("mgl.harm.locked", "locked chord " + old.symbol + " at tick " + std::to_string(old.start) +
                                                       " would change; the harmony was not applied (unlock it or reproduce it exactly)");
        it->locked = true;  // a harmony write never removes an existing lock
    }
    c.chords = std::move(next);
    return okStatus();
}

}  // namespace mg::mgl
