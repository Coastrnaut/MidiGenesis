// MGL motif language (MG-153). Contract: specs/153-mg-153-motif-language/contracts/motif-language.md.
// Memoized depth-first resolution; recursion depth is bounded by kMaxMotifDepth, sizes by kMaxMotifItems, and exact
// fractions by kMaxTerm so int64 arithmetic cannot overflow.
#include "midigenesis/mgl/motif.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <set>

#include "midigenesis/core/hash.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/theory/theory.h"
#include "plan_values.h"
#include "scale_steps.h"

namespace mg::mgl {
namespace {

constexpr std::size_t kNamedNotes = 8;  // MG-1409: notes named in one warning
constexpr std::int64_t kMaxTerm = std::int64_t(1) << 31;  // numerator/denominator bound for lengths and offsets

std::string ratioText(const Rational& r) { return r.den == 1 ? std::to_string(r.num) : std::to_string(r.num) + "/" + std::to_string(r.den); }
bool tooExtreme(const Rational& r) { return r.num > kMaxTerm || r.den > kMaxTerm || r.num < -kMaxTerm; }

Result<std::vector<MotifNote>> fail(const std::string& code, const std::string& message) {
    return Result<std::vector<MotifNote>>::fail(code, message);
}

}  // namespace

std::string motifContent(const std::vector<MotifNote>& notes) {
    std::string s = "mot1|";
    for (std::size_t i = 0; i < notes.size(); ++i) {
        if (i) s += ';';
        s += notes[i].pitch ? std::to_string(*notes[i].pitch) : std::string("r");
        s += ':' + std::to_string(notes[i].length.num) + '/' + std::to_string(notes[i].length.den);
    }
    return s;
}

std::string motifIdentity(const std::vector<MotifNote>& notes) {
    const std::uint64_t h = fnv1a64(motifContent(notes), kStdFnvBasis);  // MG-1026: published FNV-1a 64 basis
    char buf[32];
    std::snprintf(buf, sizeof buf, "mot1-%016llx", static_cast<unsigned long long>(h));
    return buf;
}

Rational totalLength(const std::vector<MotifNote>& notes) {
    Rational t(0);
    for (const auto& n : notes) t = t + n.length;
    return t;
}

std::string describeTransform(const MotifTransform& t) {
    if (t.op == "transpose") return "transpose(" + std::to_string(t.semitones.value_or(0)) + ")";
    if (t.op == "diatonic") return "diatonic(" + std::to_string(t.steps.value_or(0)) + ")";
    if (t.op == "invert") return "invert(" + t.axis.value_or("?") + ")";
    if (t.op == "augment" || t.op == "diminish") return t.op + "(" + (t.factor ? ratioText(*t.factor) : std::string("?")) + ")";
    if (t.op == "fragment") return "fragment(" + std::to_string(t.from.value_or(0)) + ".." + std::to_string(t.to.value_or(0)) + ")";
    return t.op;
}

Result<std::vector<MotifNote>> applyTransform(const std::vector<MotifNote>& notes, const MotifTransform& t, const KeySignature* key) {
    // Argument shape: exactly the arguments the op needs.
    const bool wantSemis = t.op == "transpose", wantAxis = t.op == "invert", wantFactor = t.op == "augment" || t.op == "diminish",
               wantRange = t.op == "fragment", wantSteps = t.op == "diatonic";
    if (!wantSteps && !wantSemis && !wantAxis && !wantFactor && !wantRange && t.op != "retrograde")
        return fail("mgl.motif.argument", "unknown transform '" + t.op + "'");
    if (wantSemis != t.semitones.has_value() || wantAxis != t.axis.has_value() || wantFactor != t.factor.has_value() ||
        wantSteps != t.steps.has_value() || wantRange != (t.from.has_value() || t.to.has_value()) || (wantRange && !(t.from && t.to)))
        return fail("mgl.motif.argument", "transform '" + t.op + "' needs " +
                                              (wantSteps ? "exactly 'steps'" : wantSemis ? "exactly 'semitones'" : wantAxis ? "exactly 'axis'" : wantFactor ? "exactly 'factor'"
                                                                                                    : wantRange ? "exactly 'from' and 'to'" : "no arguments"));
    std::vector<MotifNote> out = notes;
    auto movePitches = [&](auto&& fn, const std::string& what) -> Result<std::vector<MotifNote>> {
        for (std::size_t i = 0; i < out.size(); ++i) {
            if (!out[i].pitch) continue;
            const int p = fn(*out[i].pitch);
            if (p < 0 || p > 127)
                return fail("mgl.motif.range", what + " moves item " + std::to_string(i + 1) + " to MIDI " + std::to_string(p) + ", outside 0..127");
            out[i].pitch = p;
        }
        return out;
    };
    if (t.op == "transpose") {
        if (*t.semitones < -127 || *t.semitones > 127) return fail("mgl.motif.argument", "transposition must be -127..127 semitones");
        const int n = *t.semitones;
        return movePitches([n](int p) { return p + n; }, describeTransform(t));
    }
    if (wantSteps) {
        if (*t.steps < -127 || *t.steps > 127) return fail("mgl.motif.argument", "a diatonic move must be -127..127 scale steps");
        const KeySignature home = key ? *key : KeySignature{};
        auto scale = theory::findScale(home.scale);  // an unknown mode is reported by the semantic pass
        const std::vector<int> iv = scale.ok() && !scale.value().intervals.empty() ? scale.value().intervals : std::vector<int>{0, 2, 4, 5, 7, 9, 11};
        const int tonic = ((home.tonic % 12) + 12) % 12, n = *t.steps;
        return movePitches([&](int p) { return moveBySteps(p, n, tonic, iv); }, describeTransform(t));
    }
    if (t.op == "invert") {
        auto axis = pitchToMidi(*t.axis);
        if (!axis.ok()) return fail("mgl.motif.argument", "invalid inversion axis '" + *t.axis + "'");
        const int a = axis.value();
        return movePitches([a](int p) { return 2 * a - p; }, describeTransform(t));
    }
    if (t.op == "retrograde") {
        std::reverse(out.begin(), out.end());
        return out;
    }
    if (wantFactor) {
        const Rational f = *t.factor;
        if (f.num <= 0 || Rational(64) < f || f < Rational(1, 64))
            return fail("mgl.motif.factor", "factor " + ratioText(f) + " is outside 1/64..64");
        for (auto& n : out) {
            n.length = t.op == "augment" ? n.length * f : n.length / f;
            if (tooExtreme(n.length))
                return fail("mgl.motif.factor", "length " + ratioText(n.length) + " after " + describeTransform(t) + " is too extreme to represent exactly");
        }
        return out;
    }
    const int a = *t.from, b = *t.to, n = static_cast<int>(out.size());
    if (a < 1 || b < a || b > n)
        return fail("mgl.motif.fragment_range", "fragment " + std::to_string(a) + ".." + std::to_string(b) + " is not inside 1.." + std::to_string(n));
    return std::vector<MotifNote>(out.begin() + (a - 1), out.begin() + b);
}

namespace {

// The key as a score writes it; nothing when the tonic or the mode is unknown (the semantic pass reports that).
std::optional<KeySignature> keyOf(const std::string& tonic, const std::string& mode) {
    auto pc = theory::pitchClassFromName(tonic);
    if (!pc.ok() || !theory::findScale(mode).ok()) return std::nullopt;
    return KeySignature{pc.value(), mode};
}

enum class State { Unvisited, InProgress, Done, Failed };

class Resolver {
public:
    Resolver(const Document& d, const MotifOptions& o) : d_(d), o_(o) {
        for (std::size_t i = 0; i < d.themes.size(); ++i) themeIdx_.emplace(d.themes[i].name, i);
        for (std::size_t i = 0; i < d.phrases.size(); ++i) phraseIdx_.emplace(d.phrases[i].name, i);
        themeState_.assign(d.themes.size(), State::Unvisited);
        phraseState_.assign(d.phrases.size(), State::Unvisited);
        themeRes_.resize(d.themes.size());
        phraseRes_.resize(d.phrases.size());
        themeLevel_.assign(d.themes.size(), 0);
        phraseLevel_.assign(d.phrases.size(), 0);
        if (!d.key && !d.scale) return;
        home_ = keyOf(d.key ? d.key->tonic : "C", d.scale ? *d.scale : d.key->mode);  // MG-1404: SCALE before the mode of KEY
        if (!d.key) return;
        std::vector<std::optional<KeySignature>> keys{home_, keyOf(d.key->tonic, d.key->mode)};
        for (const auto& h : d.harmonies)
            for (const auto& m : h.modulations) keys.push_back(keyOf(m.tonic, m.mode));
        for (const auto& k : keys)
            if (k)
                for (const int i : theory::findScale(k->scale).value().intervals) inKeys_.insert((k->tonic + i) % 12);
    }

    MotifResolution run() {
        for (std::size_t j = 0; j < d_.phrases.size(); ++j) {
            if (themeIdx_.count(d_.phrases[j].name))
                err("mgl.motif.duplicate_name", "phrase '" + d_.phrases[j].name + "' has the same name as a theme", "/phrases/" + std::to_string(j) + "/name",
                    d_.phrases[j].loc, "themes and phrases share one namespace; rename one of them");
        }
        for (std::size_t i = 0; i < d_.themes.size(); ++i) theme(i, 0);
        for (std::size_t i = 0; i < d_.phrases.size(); ++i) phrase(i, 0);
        MotifResolution r;
        for (std::size_t i = 0; i < d_.themes.size(); ++i)
            if (themeRes_[i] && themeIdx_.at(d_.themes[i].name) == i) r.motifs.emplace(d_.themes[i].name, *themeRes_[i]);
        for (std::size_t i = 0; i < d_.phrases.size(); ++i)
            if (phraseRes_[i] && phraseIdx_.at(d_.phrases[i].name) == i) r.phrases.emplace(d_.phrases[i].name, *phraseRes_[i]);
        r.diagnostics = sink_.take();
        return r;
    }

private:
    struct Node { bool isPhrase; std::size_t index; };
    const Document& d_;
    const MotifOptions& o_;
    DiagnosticSink sink_{500};
    std::map<std::string, std::size_t> themeIdx_, phraseIdx_;
    std::vector<State> themeState_, phraseState_;
    std::vector<int> themeLevel_, phraseLevel_;  // MG-166: reference chain levels
    std::size_t total_ = 0;                     // MG-166: resolved items so far
    bool budgetReported_ = false;
    std::optional<KeySignature> home_;  // MG-1409: the plan's KEY
    std::set<int> inKeys_;              // the pitch classes of KEY, SCALE and every MODULATE; empty without KEY
    std::vector<std::optional<ResolvedMotif>> themeRes_;
    std::vector<std::optional<ResolvedPhrase>> phraseRes_;
    std::vector<Node> path_;
    std::set<std::string> reportedCycles_;

    void err(const std::string& code, const std::string& msg, const std::string& path, SourceLocation loc, const std::string& hint = {}) {
        sink_.error(code, msg, path, loc, hint);
    }
    std::string nameOf(const Node& n) const { return n.isPhrase ? d_.phrases[n.index].name : d_.themes[n.index].name; }

    void cycle(const Node& back) {
        auto it = std::find_if(path_.begin(), path_.end(), [&](const Node& n) { return n.isPhrase == back.isPhrase && n.index == back.index; });
        std::vector<Node> cyc(it, path_.end());
        auto minIt = std::min_element(cyc.begin(), cyc.end(), [](const Node& a, const Node& b) { return a.index < b.index; });
        std::rotate(cyc.begin(), minIt, cyc.end());
        std::string text, key;
        for (const auto& n : cyc) { text += nameOf(n) + " -> "; key += (n.isPhrase ? "p" : "t") + std::to_string(n.index) + ","; }
        text += nameOf(cyc.front());
        if (!reportedCycles_.insert(key).second) return;
        const Node& first = cyc.front();
        if (first.isPhrase) {
            // MG-881: point at the item of the first phrase that refers to the next member of the cycle.
            const PhraseStmt& fp = d_.phrases[first.index];
            const std::string next = nameOf(cyc.size() > 1 ? cyc[1] : cyc.front());
            SourceLocation at = fp.loc;
            for (std::size_t j = 0; j < fp.items.size(); ++j)
                if (fp.items[j].ref && *fp.items[j].ref == next) {
                    at = tokenSpan(d_, "/phrases/" + std::to_string(first.index) + "/items/" + std::to_string(j) + "/ref", fp.loc);
                    break;
                }
            err("mgl.motif.cycle", "phrases reference each other in a cycle: " + text, "/phrases/" + std::to_string(first.index), at,
                "break the cycle: a phrase cannot contain itself directly or indirectly");
        } else if (o_.reportThemeGraph) {
            err("mgl.motif.cycle", "themes derive from each other in a cycle: " + text, "/themes/" + std::to_string(first.index) + "/from",
                d_.themes[first.index].loc, "break the cycle: give one theme its own MOTIF without FROM");
        }
    }

    // MG-166: total resolved material across all themes and phrases is bounded, so many references to one large phrase cannot
    // multiply memory (each reference copies the material).
    bool overBudget(std::size_t items, const std::string& path, SourceLocation loc) {
        total_ += items;
        if (total_ <= kMaxTotalMotifItems) return false;
        if (!budgetReported_)
            err("mgl.motif.too_long", "the plan's themes and phrases resolve to more than " + std::to_string(kMaxTotalMotifItems) + " items in total", path, loc,
                "reuse fewer large phrases or shorten them");
        budgetReported_ = true;
        return true;
    }

    // MG-2348: the refusal names the theme or phrase the chain starts from (the top of the chain being resolved) and the
    // one where the limit is passed; one name when they are the same item.
    bool tooDeep(int depth, const Node& at, const std::string& path, SourceLocation loc) {
        if (depth <= kMaxMotifDepth) return false;
        const auto named = [&](const Node& n) { return std::string(n.isPhrase ? "phrase '" : "theme '") + nameOf(n) + "'"; };
        const Node& start = path_.empty() ? at : path_.front();
        const bool same = start.isPhrase == at.isPhrase && start.index == at.index;
        err("mgl.motif.too_deep",
            "motif references nest deeper than " + std::to_string(kMaxMotifDepth) + " levels: " + named(start) + (same ? "" : " reaches " + named(at)),
            path, loc, "flatten the chain of phrase/theme references");
        return true;
    }

    // MG-1409: names the notes that a run of TRANSPOSE statements (the first at `first`) took out of every key. The song stays.
    void warnOutOfKey(const std::vector<MotifNote>& before, const std::vector<MotifNote>& after, const std::string& name, const std::string& first,
                      SourceLocation loc) {
        const auto inKey = [&](int pitch) { return inKeys_.count(pitch % 12) != 0; };
        std::vector<int> left;
        for (std::size_t i = 0; i < before.size() && i < after.size(); ++i)
            if (before[i].pitch && after[i].pitch && inKey(*before[i].pitch) && !inKey(*after[i].pitch) &&
                std::find(left.begin(), left.end(), *after[i].pitch) == left.end())
                left.push_back(*after[i].pitch);
        if (left.empty()) return;
        std::string text;
        for (std::size_t i = 0; i < left.size() && i < kNamedNotes; ++i) text += (i ? ", " : "") + pitchName(left[i]);
        if (left.size() > kNamedNotes) text += " and " + std::to_string(left.size() - kNamedNotes) + " more";
        sink_.warning("mgl.motif.out_of_key", "TRANSPOSE moves '" + name + "' out of the key: " + text, first, loc,
                      "use DIATONIC with a number of scale steps to stay in the key, or keep the notes if they are meant");
    }

    // Applies transforms; reports at <base>/<k> on failure.
    bool transformAll(std::vector<MotifNote>& notes, const std::vector<MotifTransform>& ts, const std::string& base, SourceLocation loc,
                      const std::string& name, std::vector<std::string>* lineage) {
        std::vector<MotifNote> before;  // the notes before a run of TRANSPOSE statements, which count as one move
        std::size_t first = 0;
        for (std::size_t k = 0; k < ts.size(); ++k) {
            if (ts[k].op == "transpose" && (k == 0 || ts[k - 1].op != "transpose")) {
                before = notes;
                first = k;
            }
            auto r = applyTransform(notes, ts[k], home_ ? &*home_ : nullptr);
            if (!r.ok()) {
                err(r.error().code, r.error().message, base + "/" + std::to_string(k), loc, "see the MGL motif contract: transforms and their arguments");
                return false;
            }
            notes = std::move(r.value());
            if (lineage) lineage->push_back(describeTransform(ts[k]));
            if (o_.warnOutOfKey && !inKeys_.empty() && ts[k].op == "transpose" && (k + 1 == ts.size() || ts[k + 1].op != "transpose"))
                warnOutOfKey(before, notes, name, base + "/" + std::to_string(first), loc);
        }
        return true;
    }

    const ResolvedMotif* theme(std::size_t i, int depth) {
        const ThemeStmt& t = d_.themes[i];
        const std::string p = "/themes/" + std::to_string(i);
        switch (themeState_[i]) {
            case State::Done: return &*themeRes_[i];
            case State::Failed: return nullptr;
            case State::InProgress: cycle({false, i}); return nullptr;
            case State::Unvisited: break;
        }
        if (tooDeep(depth, {false, i}, p, t.loc)) { themeState_[i] = State::Failed; return nullptr; }
        if (budgetReported_) { themeState_[i] = State::Failed; return nullptr; }  // MG-166: stop copying once the budget is exhausted
        themeState_[i] = State::InProgress;
        path_.push_back({false, i});
        auto out = build(i, t, p, depth);
        path_.pop_back();
        if (!out) { themeState_[i] = State::Failed; return nullptr; }
        // MG-166: the chain length counts even when the source was memoized earlier (in-order chains never recurse deeply).
        int level = 1;
        if (t.from)
            if (auto it = themeIdx_.find(*t.from); it != themeIdx_.end()) level = themeLevel_[it->second] + 1;
        if (tooDeep(level, {false, i}, p, t.loc) || overBudget(out->notes.size() + out->lineage.size(), p, t.loc)) { themeState_[i] = State::Failed; return nullptr; }
        themeLevel_[i] = level;
        themeRes_[i] = std::move(*out);
        themeState_[i] = State::Done;
        return &*themeRes_[i];
    }

    std::optional<ResolvedMotif> build(std::size_t, const ThemeStmt& t, const std::string& p, int depth) {
        ResolvedMotif m;
        m.name = t.name;
        const bool own = !t.motif.empty() || t.intervals.has_value();
        if (!t.motif.empty() && t.intervals) {
            err("mgl.motif.contradiction", "theme '" + t.name + "' has both MOTIF and INTERVALS", p + "/intervals", t.loc, "keep one of the two forms");
            return std::nullopt;
        }
        if (!t.motif.empty()) {
            for (std::size_t k = 0; k < t.motif.size(); ++k) {
                MotifNote n;
                if (t.motif[k] != kRest) {
                    auto midi = pitchToMidi(t.motif[k]);
                    if (!midi.ok()) {  // MG-150 reports mgl.sem.range in the semantic pass
                        if (o_.reportThemeGraph) err("mgl.motif.range", midi.error().message, p + "/motif/" + std::to_string(k), t.loc, "MIDI 0..127 (C-1..G9)");
                        return std::nullopt;
                    }
                    n.pitch = midi.value();
                }
                m.notes.push_back(n);
            }
        } else if (t.intervals) {
            auto start = pitchToMidi(t.intervals->start);
            if (!start.ok()) {
                err("mgl.motif.range", start.error().message, p + "/intervals/start", t.loc, "MIDI 0..127 (C-1..G9)");
                return std::nullopt;
            }
            int cur = start.value();
            m.notes.push_back(MotifNote{cur, Rational(1, 4)});
            for (std::size_t k = 0; k < t.intervals->steps.size(); ++k) {
                const auto& s = t.intervals->steps[k];
                if (!s) { m.notes.push_back(MotifNote{std::nullopt, Rational(1, 4)}); continue; }
                cur += *s;
                if (cur < 0 || cur > 127) {
                    err("mgl.motif.range", "interval step " + std::to_string(k + 1) + " reaches MIDI " + std::to_string(cur) + ", outside 0..127",
                        p + "/intervals/steps/" + std::to_string(k), t.loc, "check the step signs and sizes");
                    return std::nullopt;
                }
                m.notes.push_back(MotifNote{cur, Rational(1, 4)});
            }
        }
        if (t.from) {
            auto it = themeIdx_.find(*t.from);
            if (it == themeIdx_.end()) {  // MG-150 reports it in the semantic pass
                if (o_.reportThemeGraph) err("mgl.sem.unknown_reference", "unknown theme '" + *t.from + "'", p + "/from", t.loc, "declare THEME " + *t.from + " { ... }");
                return std::nullopt;
            }
            const ResolvedMotif* src = theme(it->second, depth + 1);
            if (!src) return std::nullopt;
            if (!own) m.notes = src->notes;
            m.lineage = src->lineage.empty() ? std::vector<std::string>{src->name} : src->lineage;
        }
        if (!t.rhythm.empty()) {
            if (t.rhythm.size() != m.notes.size()) {
                // Pitch-form mismatches are MG-150's mgl.sem.contradiction; report the other forms here.
                if (o_.reportThemeGraph || t.motif.empty())
                    err("mgl.motif.contradiction", "theme '" + t.name + "' has " + std::to_string(m.notes.size()) + " items but " + std::to_string(t.rhythm.size()) +
                                                       " durations", p + "/rhythm", t.loc, "give one duration per item (rests included)");
                return std::nullopt;
            }
            for (std::size_t k = 0; k < t.rhythm.size(); ++k) m.notes[k].length = t.rhythm[k].value();
        }
        if (!transformAll(m.notes, t.transforms, p + "/transforms", t.loc, t.name, &m.lineage)) return std::nullopt;
        if (m.notes.size() > kMaxMotifItems) {
            err("mgl.motif.too_long", "theme '" + t.name + "' resolves to more than " + std::to_string(kMaxMotifItems) + " items", p, t.loc);
            return std::nullopt;
        }
        if (t.pickup && !upbeat(m, t, p + "/pickup")) return std::nullopt;
        m.identity = motifIdentity(m.notes);
        return m;
    }

    // MG-1478: the first notes and rests that are the upbeat the theme states.
    bool upbeat(ResolvedMotif& m, const ThemeStmt& t, const std::string& path) {
        const auto refused = [&](const std::string& why, const std::string& hint) {
            err("mgl.motif.upbeat", "theme '" + t.name + "' cannot have the upbeat " + t.pickup->toString() + ": " + why, path, t.loc, hint);
            return false;
        };
        if (themeMeter(d_, t.name)) return refused("it also has its own METER", "keep PICKUP or METER: each places the bars in its own way");
        const Rational length = t.pickup->value();
        Rational sum(0, 1);
        while (m.upbeatItems < m.notes.size() && sum < length) sum = sum + m.notes[m.upbeatItems++].length;
        if (!(sum == length)) return refused("no note or rest ends there", "give the length of the first notes and rests that come before beat 1");
        if (m.upbeatItems == m.notes.size()) return refused("the whole theme is that long", "the note on beat 1 and what follows belong to the theme too");
        return true;
    }

    std::string refHint(const std::string& name) const {
        std::vector<std::string> names;
        for (const auto& [n, i] : themeIdx_) names.push_back(n);
        for (const auto& [n, i] : phraseIdx_) names.push_back(n);
        if (auto s = nearestName(name, names)) return "did you mean " + *s + "?";
        return "declare THEME " + name + " { ... } or PHRASE " + name + " { ... }";
    }

    const ResolvedPhrase* phrase(std::size_t i, int depth) {
        const PhraseStmt& ph = d_.phrases[i];
        const std::string p = "/phrases/" + std::to_string(i);
        switch (phraseState_[i]) {
            case State::Done: return &*phraseRes_[i];
            case State::Failed: return nullptr;
            case State::InProgress: cycle({true, i}); return nullptr;
            case State::Unvisited: break;
        }
        if (tooDeep(depth, {true, i}, p, ph.loc)) { phraseState_[i] = State::Failed; return nullptr; }
        if (budgetReported_) { phraseState_[i] = State::Failed; return nullptr; }  // MG-166: stop copying once the budget is exhausted
        phraseState_[i] = State::InProgress;
        path_.push_back({true, i});
        auto out = buildPhrase(ph, p, depth);
        path_.pop_back();
        if (!out) { phraseState_[i] = State::Failed; return nullptr; }
        int level = 1;  // MG-166: nesting level from resolved references, independent of resolution order
        for (const auto& item : ph.items) {
            if (!item.ref) continue;
            if (auto t = themeIdx_.find(*item.ref); t != themeIdx_.end()) level = std::max(level, themeLevel_[t->second] + 1);
            else if (auto q = phraseIdx_.find(*item.ref); q != phraseIdx_.end()) level = std::max(level, phraseLevel_[q->second] + 1);
        }
        if (tooDeep(level, {true, i}, p, ph.loc) || overBudget(out->notes.size() + out->recurrences.size(), p, ph.loc)) { phraseState_[i] = State::Failed; return nullptr; }
        phraseLevel_[i] = level;
        phraseRes_[i] = std::move(*out);
        phraseState_[i] = State::Done;
        return &*phraseRes_[i];
    }

    std::optional<ResolvedPhrase> buildPhrase(const PhraseStmt& ph, const std::string& p, int depth) {
        ResolvedPhrase out;
        out.name = ph.name;
        Rational offset(0);
        for (std::size_t k = 0; k < ph.items.size(); ++k) {
            const PhraseItem& item = ph.items[k];
            const std::string ip = p + "/items/" + std::to_string(k);
            std::vector<MotifNote> notes;
            if (item.rest) {
                notes.push_back(MotifNote{std::nullopt, item.rest->value()});
            } else if (item.ref) {
                std::string srcIdentity;
                const std::vector<Recurrence>* nested = nullptr;
                if (auto t = themeIdx_.find(*item.ref); t != themeIdx_.end()) {
                    const ResolvedMotif* m = theme(t->second, depth + 1);
                    if (!m) return std::nullopt;
                    notes = m->notes;
                    srcIdentity = m->identity;
                } else if (auto q = phraseIdx_.find(*item.ref); q != phraseIdx_.end()) {
                    const ResolvedPhrase* r = phrase(q->second, depth + 1);
                    if (!r) return std::nullopt;
                    notes = r->notes;
                    srcIdentity = r->identity;
                    nested = &r->recurrences;
                } else {
                    err("mgl.sem.unknown_reference", "unknown theme or phrase '" + *item.ref + "'", ip + "/ref", ph.loc, refHint(*item.ref));
                    return std::nullopt;
                }
                if (!transformAll(notes, item.transforms, ip + "/transforms", ph.loc, *item.ref, nullptr)) return std::nullopt;
                Recurrence rec;
                rec.ref = *item.ref;
                rec.sourceIdentity = srcIdentity;
                rec.identity = motifIdentity(notes);
                rec.offset = offset;
                rec.item = k;
                out.recurrences.push_back(rec);
                // Nested positions are only meaningful when the reference is not transformed.
                if (nested && item.transforms.empty()) {
                    for (Recurrence n : *nested) {
                        n.offset = offset + n.offset;
                        n.item = k;
                        ++n.depth;
                        out.recurrences.push_back(std::move(n));
                    }
                }
            }
            if (out.notes.size() + notes.size() > kMaxMotifItems) {
                err("mgl.motif.too_long", "phrase '" + ph.name + "' resolves to more than " + std::to_string(kMaxMotifItems) + " items", p, ph.loc,
                    "split the phrase or reduce repetitions");
                return std::nullopt;
            }
            offset = offset + totalLength(notes);
            if (tooExtreme(offset)) {
                err("mgl.motif.too_long", "phrase '" + ph.name + "' offsets are too extreme to represent exactly", p, ph.loc);
                return std::nullopt;
            }
            out.notes.insert(out.notes.end(), notes.begin(), notes.end());
        }
        out.identity = motifIdentity(out.notes);
        return out;
    }
};

}  // namespace

MotifResolution resolveMotifs(const Document& doc, const MotifOptions& options) { return Resolver(doc, options).run(); }

}  // namespace mg::mgl
