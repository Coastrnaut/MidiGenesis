// Form specialist role (MG-214). See include/midigenesis/orchestration/form_specialist.h.
// Formal functions (theme, return, development, contrast, climax) follow the formal-function view of S017 (Caplin);
// section relations are measured as symbolic self-similarity in the spirit of S028 (Foote, novelty from
// self-similarity, here on notes, not audio); the climax follows the plan's energy arc (S062, narrative structure and
// tension). Thresholds are original documented defaults. Development uses only the registered MG-244 algorithmic-form
// strategies, contrast only registered strategies of the track role, return only the MGL theme mechanism built from
// the piece's own notes; no theme or form is copied.
#include "midigenesis/orchestration/form_specialist.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <numeric>
#include <set>
#include <tuple>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/family_strategies.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/semantic.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt2(double x) {
    std::string s = std::to_string(std::round(x * 100.0) / 100.0);
    return s.substr(0, s.find('.') + 3);
}

bool isRhythm(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

const char* const kFormMetrics[] = {"form.section_contrast", "form.motif_recurrence", "form.self_similarity_mean", "longform.theme_recurrence",
                                    "longform.energy_arc_fit", "longform.form_balance"};

std::map<std::string, double> formMetrics(const Composition& c) {
    std::map<std::string, double> out;
    for (const auto& mv : analysis::computeAllMetrics(c))
        if (!mv.unknown && std::find(std::begin(kFormMetrics), std::end(kFormMetrics), mv.id) != std::end(kFormMetrics)) out[mv.id] = round4(mv.value);
    return out;
}

using Event = std::tuple<int, Tick, int, Tick>;  // bar index in section, offset in bar, pitch (relative or absolute), duration (0 unless asked)

struct Span {
    Tick s0 = 0, s1 = 0;
};
Span spanOf(const Composition& c, const Section& s, int bars) { return {c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + bars)}; }

std::vector<const Note*> notesIn(const Track& t, Span sp) {
    std::vector<const Note*> v;
    for (const auto& n : t.notes)
        if (n.start >= sp.s0 && n.start < sp.s1) v.push_back(&n);
    return v;
}

std::set<Event> events(const Composition& c, const Track& t, const Section& s, int bars, bool absolute, bool withDuration = false) {
    const Span sp = spanOf(c, s, bars);
    const auto v = notesIn(t, sp);
    int lo = 128;
    for (const Note* n : v) lo = std::min(lo, n->pitch);
    std::set<Event> e;
    for (const Note* n : v) {
        const int bar = c.timeMap.tickToBar(n->start).bar;
        const Tick d = withDuration ? std::min(n->duration, sp.s1 - n->start) : 0;
        e.insert({bar - s.startBar, n->start - c.timeMap.barToTick(bar), absolute ? n->pitch : n->pitch - lo, d});
    }
    return e;
}

double jaccard(const std::set<Event>& a, const std::set<Event>& b) {
    if (a.empty() && b.empty()) return 0;
    std::size_t inter = 0;
    for (const auto& x : a) inter += b.count(x);
    return static_cast<double>(inter) / static_cast<double>(a.size() + b.size() - inter);
}

// Similarity of track `t` between sections a and b over their shared bars; nullopt when either has no note there.
std::optional<double> trackSimilarity(const Composition& c, const Track& t, const Section& a, const Section& b) {
    const int n = std::min(a.bars, b.bars);
    if (n < 1) return std::nullopt;
    const auto ea = events(c, t, a, n, false), eb = events(c, t, b, n, false);
    if (ea.empty() || eb.empty()) return std::nullopt;
    return jaccard(ea, eb);
}

bool exactSame(const Composition& c, const Track& t, const Section& a, const Section& b) {
    const int n = std::min(a.bars, b.bars);
    const auto ea = events(c, t, a, n, true, true), eb = events(c, t, b, n, true, true);
    return !ea.empty() && ea == eb;
}

std::optional<double> sectionSimilarity(const Composition& c, const Section& a, const Section& b, bool* exact = nullptr) {
    double sum = 0;
    int k = 0;
    bool all = true;
    for (const auto& t : c.tracks) {
        if (isRhythm(t)) continue;
        if (auto s = trackSimilarity(c, t, a, b)) {
            sum += *s;
            ++k;
            all = all && exactSame(c, t, a, b);
        }
    }
    if (exact) *exact = k > 0 && all;
    if (k == 0) return std::nullopt;
    return sum / k;
}

bool pitchedIn(const Composition& c, const Section& s) {
    const Span sp = spanOf(c, s, s.bars);
    for (const auto& t : c.tracks)
        if (!isRhythm(t) && !notesIn(t, sp).empty()) return true;
    return false;
}

std::vector<std::string> pitchedTracksIn(const Composition& c, const Section& s) {
    std::vector<std::string> v;
    const Span sp = spanOf(c, s, s.bars);
    for (const auto& t : c.tracks)
        if (!isRhythm(t) && !notesIn(t, sp).empty()) v.push_back(t.name);
    return v;
}

// A bar of the section recurs exactly (offsets and pitches) later in the same section.
bool internalReturn(const Composition& c, const Track& t, const Section& s) {
    std::map<int, std::set<std::pair<Tick, int>>> bars;
    for (const Note* n : notesIn(t, spanOf(c, s, s.bars))) {
        const int bar = c.timeMap.tickToBar(n->start).bar;
        bars[bar].insert({n->start - c.timeMap.barToTick(bar), n->pitch});
    }
    for (auto i = bars.begin(); i != bars.end(); ++i)
        for (auto j = std::next(i); j != bars.end(); ++j)
            if (!i->second.empty() && i->second == j->second) return true;
    return false;
}

std::vector<const Section*> ordered(const Composition& c) {
    std::vector<const Section*> v;
    for (const auto& s : c.sections) v.push_back(&s);
    std::stable_sort(v.begin(), v.end(), [](const Section* a, const Section* b) { return a->startBar < b->startBar; });
    return v;
}

// Climax: the single section with the highest declared energy ("" when shared or none).
std::string climaxOf(const std::vector<const Section*>& secs) {
    if (secs.empty()) return {};
    double m = -1;
    for (const Section* s : secs) m = std::max(m, s->energy);
    std::string who;
    int count = 0;
    for (const Section* s : secs)
        if (std::abs(s->energy - m) < 1e-9) {
            if (count++ == 0) who = s->label;
        }
    return count == 1 ? who : std::string();
}

bool validLabel(const std::string& s) {
    if (s.empty() || !std::isalpha(static_cast<unsigned char>(s[0]))) return false;
    std::size_t end = s.size();
    if (s.back() == '\'') --end;
    for (std::size_t i = 1; i < end; ++i)
        if (!std::isalnum(static_cast<unsigned char>(s[i]))) return false;
    return end >= 1;
}

FormError bad(std::string code, std::string message) { return FormError{std::move(code), std::move(message)}; }

std::string pitchName(int midi) {
    static const char* const names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    for (int oct : {midi / 12 - 1, midi / 12 - 2, midi / 12}) {
        const std::string n = std::string(names[midi % 12]) + std::to_string(oct);
        auto r = mgl::pitchToMidi(n);
        if (r.ok() && r.value() == midi) return n;
    }
    return {};
}

mgl::Duration durationOf(Tick ticks, int ppq) {
    std::int64_t num = ticks, den = 4LL * ppq;
    const std::int64_t g = std::gcd(num, den);
    mgl::Duration d;
    d.num = num / g;
    d.den = den / g;
    return d;
}

// MG-2376: the key in force at 0-based score bar `bar0` (the latest key change at or before it, else the score key).
KeySignature keyAtBar(const Composition& c, int bar0) {
    KeySignature k = c.key;
    int best = -1;
    for (const auto& kc : c.keyChanges)
        if (kc.bar <= bar0 && kc.bar >= best) {
            best = kc.bar;
            k = kc.key;
        }
    return k;
}

// MG-2376: the realised chord that starts last inside section `s`, or null.
const ChordEvent* lastChordIn(const Composition& c, const Section& s) {
    const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
    const ChordEvent* last = nullptr;
    for (const auto& ch : c.chords)
        if (ch.start >= a && ch.start < b && (!last || ch.start >= last->start)) last = &ch;
    return last;
}

// MG-2376: true when the last chord of `s` is rooted on the tonic of the key in force at the section's last bar.
bool endsOnTonic(const Composition& c, const Section& s) {
    const ChordEvent* ch = lastChordIn(c, s);
    return ch && ch->root == keyAtBar(c, s.startBar + s.bars - 1).tonic;
}

}  // namespace

std::string formDeviceName(FormDevice d) {
    switch (d) {
        case FormDevice::Return: return "return";
        case FormDevice::Contrast: return "contrast";
        case FormDevice::Development: return "development";
        case FormDevice::Climax: return "climax";
        case FormDevice::Open: return "open";
    }
    return "return";
}

std::optional<FormDevice> formDeviceFromName(const std::string& name) {
    for (auto d : {FormDevice::Return, FormDevice::Contrast, FormDevice::Development, FormDevice::Climax, FormDevice::Open})
        if (formDeviceName(d) == name) return d;
    return std::nullopt;
}

std::string formConstraintKindName(FormConstraintKind k) {
    switch (k) {
        case FormConstraintKind::Return: return "return";
        case FormConstraintKind::Contrast: return "contrast";
        case FormConstraintKind::Development: return "development";
        case FormConstraintKind::Climax: return "climax";
    }
    return "return";
}

std::vector<FormConstraint> formConstraintsFromScheme(const std::string& scheme, const std::vector<std::string>& sections, std::string* error) {
    auto fail = [&](std::string why) {
        if (error) *error = std::move(why);
        return std::vector<FormConstraint>{};
    };
    std::vector<std::string> tokens;
    const bool spaced = std::any_of(scheme.begin(), scheme.end(), [](unsigned char ch) { return std::isspace(ch); });
    if (spaced) {
        std::string cur;
        for (char ch : scheme) {
            if (std::isspace(static_cast<unsigned char>(ch))) {
                if (!cur.empty()) tokens.push_back(cur);
                cur.clear();
            } else {
                cur += ch;
            }
        }
        if (!cur.empty()) tokens.push_back(cur);
    } else {
        for (std::size_t i = 0; i < scheme.size(); ++i) {
            if (scheme[i] == '\'') {
                if (tokens.empty() || tokens.back().back() == '\'') return fail("the scheme '" + scheme + "' has a misplaced prime");
                tokens.back() += '\'';
            } else {
                tokens.push_back(std::string(1, scheme[i]));
            }
        }
    }
    for (const auto& t : tokens)
        if (!validLabel(t)) return fail("the scheme label '" + t + "' is not a letter label (letters and digits, optionally followed by ')");
    if (tokens.size() != sections.size())
        return fail("the scheme '" + scheme + "' has " + std::to_string(tokens.size()) + " labels for " + std::to_string(sections.size()) + " sections");
    std::vector<FormConstraint> out;
    std::vector<std::pair<std::string, std::size_t>> firsts;  // base label -> first section index, in order
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const bool primed = tokens[i].back() == '\'';
        const std::string base = primed ? tokens[i].substr(0, tokens[i].size() - 1) : tokens[i];
        auto it = std::find_if(firsts.begin(), firsts.end(), [&](const auto& f) { return f.first == base; });
        if (it != firsts.end()) {
            FormConstraint c;
            c.kind = primed ? FormConstraintKind::Development : FormConstraintKind::Return;
            c.section = sections[i];
            c.reference = sections[it->second];
            c.origin = "scheme";
            out.push_back(c);
            continue;
        }
        if (primed) return fail("the scheme label '" + tokens[i] + "' develops a label that has not appeared yet");
        for (const auto& f : firsts) {
            FormConstraint c;
            c.kind = FormConstraintKind::Contrast;
            c.section = sections[i];
            c.reference = sections[f.second];
            c.origin = "scheme";
            out.push_back(c);
        }
        firsts.push_back({base, i});
    }
    if (error) error->clear();
    return out;
}

std::optional<double> formSectionSimilarity(const Composition& c, const std::string& a, const std::string& b) {
    const Section* sa = detail::sectionByLabel(c, a);
    const Section* sb = detail::sectionByLabel(c, b);
    if (!sa || !sb) return std::nullopt;
    return sectionSimilarity(c, *sa, *sb);
}

FormReview analyseForm(const Snapshot& snapshot, const FormOptions& options, const RoleContext& ctx) {
    FormReview rv;
    rv.provenance.role = kFormSpecialistRole;
    const Composition& c = snapshot.project.score;
    const auto secs = ordered(c);
    if (secs.empty()) {
        rv.error = "orch.form.no_sections";
        rv.summary = "The score has no sections: there is no form to analyse.";
        return rv;
    }
    int totalBars = 0;
    for (const Section* s : secs) totalBars = std::max(totalBars, s->startBar + s->bars);
    auto add = [&](std::string code, FindingSeverity sev, const Section* s, std::vector<std::string> tracks, std::string text) {
        FormFinding f;
        f.code = std::move(code);
        f.severity = sev;
        f.bar = s ? s->startBar + 1 : 1;
        f.section = s ? s->label : "";
        f.tracks = std::move(tracks);
        f.explanation = "Bar " + std::to_string(f.bar) + (f.section.empty() ? "" : " (" + f.section + ")") + ": " + text;
        rv.findings.push_back(std::move(f));
    };
    // roles
    std::map<std::string, std::string> letterOf;
    char next = 'A';
    std::vector<const Section*> nonEmpty;
    int returns = 0, varied = 0;
    for (const Section* s : secs) {
        FormSection fs;
        fs.label = s->label;
        fs.bar = s->startBar + 1;
        fs.bars = s->bars;
        fs.energy = s->energy;
        int pitched = 0;
        for (const auto& t : c.tracks)
            if (!isRhythm(t)) pitched += static_cast<int>(notesIn(t, spanOf(c, *s, s->bars)).size());
        fs.density = s->bars > 0 ? round4(static_cast<double>(pitched) / s->bars) : 0;
        if (!pitchedIn(c, *s)) {
            fs.role = "empty";
            fs.letter = "-";
        } else if (nonEmpty.empty()) {
            fs.role = "theme";
            fs.letter = std::string(1, next++);
        } else {
            double best = -1;
            const Section* ref = nullptr;
            for (const Section* e : nonEmpty)
                if (auto v = sectionSimilarity(c, *s, *e)) {
                    fs.similarities[e->label] = round4(*v);
                    if (*v > best + 1e-12) {
                        best = *v;
                        ref = e;
                    }
                }
            if (!ref) {
                fs.role = "unknown";
                fs.letter = "?";
            } else if (best >= kReturnMin - 1e-9) {
                fs.role = "return";
                fs.reference = ref->label;
                std::string l = letterOf[ref->label];
                if (!l.empty() && l.back() == '\'') l.pop_back();
                fs.letter = l;
                sectionSimilarity(c, *s, *ref, &fs.exactReturn);
                ++returns;
            } else if (best > kContrastMax + 1e-9) {
                fs.role = "development";
                fs.reference = ref->label;
                std::string l = letterOf[ref->label];
                if (!l.empty() && l.back() == '\'') l.pop_back();
                fs.letter = l + "'";
                ++varied;
            } else {
                fs.role = "contrast";
                fs.letter = next <= 'Z' ? std::string(1, next++) : std::string("Z");
                ++varied;
            }
        }
        letterOf[s->label] = fs.letter;
        if (fs.role != "empty") nonEmpty.push_back(s);
        rv.sections.push_back(std::move(fs));
    }
    for (std::size_t i = 0; i < rv.sections.size(); ++i) rv.scheme += (i ? " " : "") + rv.sections[i].letter;
    rv.climax = climaxOf(secs);
    // form-aware checks
    if (nonEmpty.size() >= 3 && returns == 0)
        add("form.no_return", FindingSeverity::Warning, nonEmpty.back(), pitchedTracksIn(c, *nonEmpty.back()),
            "no section restates earlier material (similarity >= " + fmt2(kReturnMin) + ").");
    if (nonEmpty.size() >= 2 && varied == 0)
        add("form.no_contrast", FindingSeverity::Warning, nonEmpty[1], pitchedTracksIn(c, *nonEmpty[1]),
            "every later section restates earlier material; there is no contrasting or developing section.");
    if (secs.size() >= 3 && rv.climax.empty()) {
        double m = -1;
        const Section* first = nullptr;
        for (const Section* s : secs)
            if (s->energy > m + 1e-9) {
                m = s->energy;
                first = s;
            }
        add("form.no_climax", FindingSeverity::Info, first, {}, "the highest energy (" + fmt2(m) + ") is shared by several sections; there is no single climax.");
    }
    if (secs.size() >= 3 && !rv.climax.empty()) {
        const Section* cs = detail::sectionByLabel(c, rv.climax);
        if (cs && cs->startBar * 3 < totalBars)
            add("form.early_climax", FindingSeverity::Info, cs, {}, "the climax starts in the first third of the piece (" + std::to_string(totalBars) + " bars).");
    }
    // recurrence constraints
    std::vector<std::string> labels;
    for (const Section* s : secs) labels.push_back(s->label);
    for (const auto& ic : snapshot.constraints) {
        if (ic.kind != ConstraintKind::Form) continue;
        std::string err;
        auto cs = formConstraintsFromScheme(ic.value, labels, &err);
        if (!err.empty()) {
            add("form.constraint_unknown", FindingSeverity::Info, nullptr, {}, "intent constraint '" + ic.id + "': " + err + "; no recurrence constraint derived.");
            continue;
        }
        rv.constraints.insert(rv.constraints.end(), cs.begin(), cs.end());
    }
    rv.constraints.insert(rv.constraints.end(), options.constraints.begin(), options.constraints.end());
    for (auto& k : rv.constraints) {
        const Section* s = detail::sectionByLabel(c, k.section);
        const std::string what = formConstraintKindName(k.kind) + " " + k.section + (k.kind == FormConstraintKind::Climax ? "" : " <- " + k.reference);
        k.status = "unknown";
        k.similarity = -1;
        if (!s) {
            k.detail = "unknown section '" + k.section + "'";
        } else if (k.kind == FormConstraintKind::Climax) {
            k.status = rv.climax == k.section ? "met" : "violated";
            k.detail = rv.climax.empty() ? "no single climax" : "the climax is " + rv.climax;
        } else {
            const Section* r = detail::sectionByLabel(c, k.reference);
            if (!r || r == s) {
                k.detail = !r ? "unknown reference '" + k.reference + "'" : "the section is its own reference";
            } else if (auto v = sectionSimilarity(c, *s, *r)) {
                k.similarity = round4(*v);
                bool met = false;
                if (k.kind == FormConstraintKind::Return) met = *v >= kReturnMin - 1e-9;
                else if (k.kind == FormConstraintKind::Contrast) met = *v <= kContrastMax + 1e-9;
                else met = *v > kContrastMax + 1e-9 && *v < kReturnMin - 1e-9;
                k.status = met ? "met" : "violated";
                k.detail = "similarity " + fmt2(*v);
            } else {
                k.detail = "no pitched track has notes in both sections";
            }
        }
        if (k.status == "violated")
            add("form.constraint", FindingSeverity::Warning, s, pitchedTracksIn(c, *s), what + " (" + k.origin + ") is violated: " + k.detail + ".");
        else if (k.status == "unknown")
            add("form.constraint_unknown", FindingSeverity::Info, s, {}, what + " (" + k.origin + ") cannot be evaluated: " + k.detail + ".");
    }
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const FormFinding& a, const FormFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        return a.code < b.code;
    });
    rv.metrics = formMetrics(c);
    int warnings = 0;
    for (const auto& f : rv.findings) warnings += f.severity == FindingSeverity::Info ? 0 : 1;
    rv.summary = "Form " + rv.scheme + " over " + std::to_string(secs.size()) + " sections" + (rv.climax.empty() ? ", no single climax" : ", climax " + rv.climax) +
                 ": " + (warnings == 0 ? std::string("no form warning") : std::to_string(warnings) + " warnings") + ".";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json ss = Json::array();
        for (const auto& s : rv.sections) {
            Json o = Json::object();
            o["section"] = s.label;
            o["role"] = s.role;
            o["energy"] = s.energy;
            ss.push(o);
        }
        brief["sections"] = ss;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "form specialist", brief, rv.provenance);
    }
    return rv;
}

Json formReviewToJson(const FormReview& r) {
    Json j = Json::object();
    j["error"] = r.error;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["scheme"] = r.scheme;
    j["climax"] = r.climax;
    j["provenance"] = provenanceToJson(r.provenance);
    Json ss = Json::array();
    for (const auto& s : r.sections) {
        Json o = Json::object();
        o["label"] = s.label;
        o["bar"] = s.bar;
        o["bars"] = s.bars;
        o["energy"] = s.energy;
        o["density"] = s.density;
        Json sim = Json::object();
        for (const auto& [k, v] : s.similarities) sim[k] = v;
        o["similarities"] = sim;
        o["role"] = s.role;
        o["reference"] = s.reference;
        o["letter"] = s.letter;
        o["exact_return"] = s.exactReturn;
        ss.push(o);
    }
    j["sections"] = ss;
    Json cs = Json::array();
    for (const auto& k : r.constraints) {
        Json o = Json::object();
        o["kind"] = formConstraintKindName(k.kind);
        o["section"] = k.section;
        o["reference"] = k.reference;
        o["status"] = k.status;
        o["similarity"] = k.similarity;
        o["origin"] = k.origin;
        o["detail"] = k.detail;
        cs.push(o);
    }
    j["constraints"] = cs;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["section"] = f.section;
        Json ts = Json::array();
        for (const auto& t : f.tracks) ts.push(t);
        o["tracks"] = ts;
        o["explanation"] = f.explanation;
        fs.push(o);
    }
    j["findings"] = fs;
    Json ms = Json::object();
    for (const auto& [k, v] : r.metrics) ms[k] = v;
    j["metrics"] = ms;
    j["metrics_label"] = "registry estimates (MG-273 metrics), not quality or listening";  // MG-2376
    return j;
}

FormResult proposeForm(const Snapshot& snapshot, const FormRequest& request, const RoleContext& ctx) {
    FormResult out;
    out.provenance.role = kFormSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = bad(std::move(code), std::move(message));
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    if (request.candidates < 1 || request.candidates > kMaxFormCandidates) return fail("orch.form.bad_request", "candidates must be 1..8");
    const auto device = formDeviceFromName(request.device);
    if (!device) return fail("orch.form.bad_request", "unknown device '" + request.device + "' (return, contrast, development, climax, open)");
    const auto planSecs = detail::planSections(base.plan);
    auto inPlan = [&](const std::string& l) { return std::any_of(planSecs.begin(), planSecs.end(), [&](const detail::PlanSection& s) { return s.name == l; }); };
    const Section* target = detail::sectionByLabel(c, request.section);
    if (!target || !inPlan(request.section)) return fail("orch.form.bad_request", "the plan has no section '" + request.section + "'");
    const std::uint64_t planSeed = c.seed != 0 ? c.seed : 1;

    // ---------------- climax ----------------
    if (*device == FormDevice::Climax) {
        const auto secs = ordered(c);
        if (climaxOf(secs) == target->label) return fail("orch.form.bad_request", "section '" + target->label + "' is already the single climax");
        double m = 0;
        for (const Section* s : secs)
            if (s != target) m = std::max(m, s->energy);
        std::map<std::string, double> changes;
        if (m < 1.0 - 1e-9) {
            changes[target->label] = round4(std::min(1.0, m + 0.1));
        } else {
            changes[target->label] = 1.0;
            for (const Section* s : secs)
                if (s != target && s->energy > 0.9 + 1e-9) changes[s->label] = 0.9;
        }
        for (const auto& [label, e] : changes) {
            const Section* s = detail::sectionByLabel(c, label);
            if (s->locked) return fail("orch.form.locked", "section '" + label + "' is locked; its energy cannot change");
        }
        mgl::Document plan = base.plan;
        for (auto& s : plan.sections) {
            auto it = changes.find(s.name);
            if (it == changes.end()) continue;
            if (s.energyTo) return fail("orch.form.bad_request", "section '" + s.name + "' has an energy ramp; set its energy first");
            s.energy = it->second;
        }
        FormCandidate cand;
        cand.device = "climax";
        cand.strategy = "energy";
        cand.seed = planSeed;
        cand.kind = ChangeKind::PlanRevision;
        const auto dry = detail::planDryRun(base, plan, planSeed);
        if (!dry.ok) {
            out.dropped.push_back("energy: " + dry.failure);
            return fail("orch.form.infeasible", "the climax plan revision failed its dry run: " + dry.failure);
        }
        const Composition& rc = dry.project.score;
        cand.confirmed = climaxOf(ordered(rc)) == target->label;
        if (!cand.confirmed) return fail("orch.form.infeasible", "the revised energies do not make '" + target->label + "' the single climax");
        // nothing outside the changed sections may change
        for (std::size_t i = 0; i < c.tracks.size() && i < rc.tracks.size(); ++i) {
            auto outside = [&](const Composition& comp, const Note& n) {
                const Section* s = detail::sectionAtBar(comp, comp.timeMap.tickToBar(n.start).bar);
                return !s || !changes.count(s->label);
            };
            std::vector<std::tuple<Tick, int, Tick, int>> a, b;
            for (const auto& n : c.tracks[i].notes)
                if (outside(c, n)) a.push_back({n.start, n.pitch, n.duration, n.velocity});
            for (const auto& n : rc.tracks[i].notes)
                if (outside(rc, n)) b.push_back({n.start, n.pitch, n.duration, n.velocity});
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            if (a != b) return fail("orch.form.infeasible", "the climax plan revision would change notes outside the revised sections (" + c.tracks[i].name + ")");
        }
        cand.plan = std::move(plan);
        cand.metrics = formMetrics(rc);
        cand.score = 1;
        std::string what;
        for (const auto& [label, e] : changes) what += (what.empty() ? "" : ", ") + label + " " + fmt2(e);
        cand.rationale = "form specialist: climax at section " + target->label + " by minimal energy changes (" + what + "); it is now the single highest-energy section.";
        cand.id = "form-1-climax-s" + std::to_string(planSeed);
        out.candidates.push_back(std::move(cand));
        return out;
    }

    // ---------------- open (MG-2376) ----------------
    if (*device == FormDevice::Open) {
        if (!request.reference.empty() || !request.track.empty() || !request.strategies.empty())
            return fail("orch.form.bad_request", "the open device takes only a section (no reference, track or strategies)");
        if (planSecs.back().name == target->label)
            return fail("orch.form.bad_request", "section '" + target->label + "' is the last section; an open ending needs a following section");
        mgl::Document plan = base.plan;
        auto st = std::find_if(plan.sections.begin(), plan.sections.end(), [&](const mgl::SectionStmt& x) { return x.name == target->label; });
        const std::string hname = st->harmony.value_or("main");
        auto hit = std::find_if(plan.harmonies.begin(), plan.harmonies.end(), [&](const mgl::HarmonyStmt& h) { return h.name == hname; });
        if (hit == plan.harmonies.end()) return fail("orch.form.bad_request", "section '" + target->label + "' has no harmony to end openly");
        const mgl::HarmonyStmt orig = *hit;
        const auto expanded = mgl::expandHarmonyBars(orig);
        const int n = static_cast<int>(expanded.size());
        const int bars = st->bars;
        if (n < 1 || bars < 1) return fail("orch.form.bad_request", "section '" + target->label + "' has no harmony to end openly");
        if (!orig.modulations.empty() && n != bars)
            return fail("orch.form.bad_request", "harmony '" + hname + "' modulates and does not span section '" + target->label + "' exactly; open it by hand");
        const std::string copyName = hname + "_open_" + target->label;
        if (std::any_of(plan.harmonies.begin(), plan.harmonies.end(), [&](const mgl::HarmonyStmt& h) { return h.name == copyName; }))
            return fail("orch.form.bad_request", "section '" + target->label + "' already has an open harmony ('" + copyName + "')");
        const int lastHb = (bars - 1) % n + 1;  // harmony bar the section's last bar plays (MG-152 placement loops the progression)
        if (target->locked) return fail("orch.form.locked", "section '" + target->label + "' is locked; only the user may unlock it");
        for (const auto& l : orig.locks)
            if (lastHb >= l.from && lastHb <= l.to)
                return fail("orch.form.locked", "harmony '" + hname + "' locks bar " + std::to_string(lastHb) + ", the last chord of section '" + target->label + "'");
        if (!endsOnTonic(c, *target)) return fail("orch.form.bad_request", "section '" + target->label + "' already ends away from the tonic");
        // the section-owned copy: one plain bar per section bar, the last one on V with a half-cadence goal
        mgl::HarmonyStmt copy;
        copy.name = copyName;
        copy.voicing = orig.voicing;
        copy.modulations = orig.modulations;
        copy.loc = orig.loc;
        for (int j = 0; j < bars; ++j) {
            mgl::HarmonyBar hb;
            hb.chords = j + 1 == bars ? std::vector<std::string>{"V"} : expanded[static_cast<std::size_t>(j % n)];
            copy.bars.push_back(std::move(hb));
        }
        for (int j = 1; j < bars; ++j) {  // copy bar j plays harmony bar (j - 1) % n + 1
            const int hb = (j - 1) % n + 1;
            for (const auto& g : orig.cadences)
                if (g.bar.value_or(n) == hb) copy.cadences.push_back({g.type, j});
            for (const auto& l : orig.locks)
                if (hb >= l.from && hb <= l.to) copy.locks.push_back({j, j});
        }
        copy.cadences.push_back({"half", bars});
        const std::string dropped = expanded[static_cast<std::size_t>(lastHb - 1)].empty() ? "?" : expanded[static_cast<std::size_t>(lastHb - 1)].back();
        plan.harmonies.push_back(std::move(copy));
        st->harmony = copyName;
        FormCandidate cand;
        cand.device = "open";
        cand.strategy = "half_cadence";
        cand.seed = planSeed;
        cand.kind = ChangeKind::PlanRevision;
        const auto dry = detail::planDryRun(base, plan, planSeed);
        if (!dry.ok) {
            out.dropped.push_back("half_cadence: " + dry.failure);
            return fail("orch.form.infeasible", "the open plan revision failed its dry run: " + dry.failure);
        }
        const Composition& rc = dry.project.score;
        const Section* rt = detail::sectionByLabel(rc, target->label);
        if (!rt || !lastChordIn(rc, *rt) || endsOnTonic(rc, *rt))
            return fail("orch.form.infeasible", "the revised harmony still ends section '" + target->label + "' on the tonic");
        for (std::size_t i = 0; i < c.tracks.size() && i < rc.tracks.size(); ++i) {
            auto outside = [&](const Composition& comp, const Note& nn) {
                int bar = comp.timeMap.tickToBar(nn.start).bar;
                if (bar + 1 < comp.totalBars() && startsEarlyFor(nn.start, nn.end(), comp.timeMap.barToTick(bar + 1))) ++bar;  // MG-5404: the bar it opens
                const Section* s = detail::sectionAtBar(comp, bar);
                return !s || s->label != target->label;
            };
            std::vector<std::tuple<Tick, int, Tick, int>> a, b;
            for (const auto& nn : c.tracks[i].notes)
                if (outside(c, nn)) a.push_back({nn.start, nn.pitch, nn.duration, nn.velocity});
            for (const auto& nn : rc.tracks[i].notes)
                if (outside(rc, nn)) b.push_back({nn.start, nn.pitch, nn.duration, nn.velocity});
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            if (a != b) return fail("orch.form.infeasible", "the open plan revision would change notes outside section '" + target->label + "' (" + c.tracks[i].name + ")");
        }
        cand.confirmed = true;
        cand.plan = std::move(plan);
        cand.metrics = formMetrics(rc);
        cand.score = 1;
        cand.rationale = "form specialist: open ending of section " + target->label + " by a half cadence: its own copy of harmony " + hname +
                         " ends on V instead of " + dropped + ", so the section no longer closes on the tonic.";
        cand.id = "form-1-open-s" + std::to_string(planSeed);
        out.candidates.push_back(std::move(cand));
        return out;
    }

    // ---------------- track devices ----------------
    const Section* ref = detail::sectionByLabel(c, request.reference);
    if (!ref || !inPlan(request.reference)) return fail("orch.form.bad_request", "the plan has no reference section '" + request.reference + "'");
    if (ref == target) return fail("orch.form.bad_request", "the target and the reference are the same section");
    const Track* tr = detail::trackByName(c, request.track);
    if (!tr) return fail("orch.form.bad_request", "no track '" + request.track + "'");
    const mgl::TrackStmt* ts = detail::planTrack(base.plan, tr->name);
    if (!ts) return fail("orch.form.bad_request", "the plan has no track '" + tr->name + "'");
    if (isRhythm(*tr)) return fail("orch.form.bad_request", "track '" + tr->name + "' is a drum track; form similarity compares pitched material only");
    const auto planned = detail::engineIn(*ts, target->label);
    if (!planned) return fail("orch.form.bad_request", "track '" + tr->name + "' does not play in section '" + target->label + "'");
    for (const auto& o : ts->overrides)
        if (o.engine && (o.section == target->label || (*device == FormDevice::Return && o.section == ref->label)))
            return fail("orch.form.bad_request", "a section override sets the engine of '" + tr->name + "' in '" + o.section + "'; remove it first");
    const Span refSpan = spanOf(c, *ref, ref->bars), tgtSpan = spanOf(c, *target, target->bars);

    const OwnedBars refBars = ownedBars(c, refSpan.s0, refSpan.s1), tgtBars = ownedBars(c, tgtSpan.s0, tgtSpan.s1);  // MG-5404
    // The line of the reference section: its own notes in order. An early first note starts with the section, as a theme starts on the line.
    const auto lineOfReference = [&] {
        std::vector<Note> line;
        for (Note n : tr->notes) {
            if (!refBars.contains(n)) continue;
            if (n.start < refSpan.s0) {
                n.duration = n.end() - refSpan.s0;
                n.start = refSpan.s0;
            }
            line.push_back(n);
        }
        std::sort(line.begin(), line.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        return line;
    };

    if (*device == FormDevice::Return) {
        if (!detail::engineIn(*ts, ref->label)) return fail("orch.form.bad_request", "track '" + tr->name + "' does not play in section '" + ref->label + "'");
        if (ts->theme) return fail("orch.form.bad_request", "track '" + tr->name + "' already plays a theme");
        if (planned->empty()) return fail("orch.form.bad_request", "track '" + tr->name + "' has no engine to keep in the other sections");
        const auto refNotes = lineOfReference();
        if (refNotes.empty()) return fail("orch.form.bad_request", "track '" + tr->name + "' has no notes in section '" + ref->label + "'");
        for (std::size_t i = 1; i < refNotes.size(); ++i)
            if (refNotes[i].start < refNotes[i - 1].end())
                return fail("orch.form.bad_request", "the material of '" + tr->name + "' in '" + ref->label + "' is polyphonic; a theme return needs a single line");
        if (!request.strategies.empty()) return fail("orch.form.bad_request", "a return uses the plan theme mechanism, not strategies");
    }
    if (tr->locked) return fail("orch.form.locked", "track '" + tr->name + "' is locked; only the user may unlock it");
    if (target->locked) return fail("orch.form.locked", "section '" + target->label + "' is locked; only the user may unlock it");
    if (*device == FormDevice::Return && ref->locked) return fail("orch.form.locked", "section '" + ref->label + "' is locked; a theme return re-tiles it");

    auto outsideUnchanged = [&](const Composition& rc, const std::vector<OwnedBars>& allowed) {
        if (rc.tracks.size() != c.tracks.size()) return false;
        auto in = [&](const std::string& name, const Note& n) {
            return name == tr->name && std::any_of(allowed.begin(), allowed.end(), [&](const OwnedBars& bars) { return bars.contains(n); });
        };
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {
            std::vector<std::tuple<Tick, int, Tick, int, int>> a, b;
            for (const auto& n : c.tracks[i].notes)
                if (!in(c.tracks[i].name, n)) a.push_back({n.start, n.pitch, n.duration, n.velocity, static_cast<int>(n.articulation)});
            for (const auto& n : rc.tracks[i].notes)
                if (!in(rc.tracks[i].name, n)) b.push_back({n.start, n.pitch, n.duration, n.velocity, static_cast<int>(n.articulation)});
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            if (a != b) return false;
        }
        return true;
    };

    if (*device == FormDevice::Return) {
        const auto refNotes = lineOfReference();
        mgl::ThemeStmt theme;
        std::string name = "form_" + detail::lower(tr->name) + "_" + detail::lower(ref->label);
        for (char& ch : name)
            if (!std::isalnum(static_cast<unsigned char>(ch))) ch = '_';
        if (name.size() > 56) name.resize(56);
        std::string unique = name;
        for (int k = 2; std::any_of(base.plan.themes.begin(), base.plan.themes.end(), [&](const mgl::ThemeStmt& t) { return t.name == unique; }) ||
                        std::any_of(base.plan.phrases.begin(), base.plan.phrases.end(), [&](const mgl::PhraseStmt& t) { return t.name == unique; });
             ++k)
            unique = name + "_" + std::to_string(k);
        theme.name = unique;
        const int ppq = c.timeMap.ppq();
        Tick cursor = refSpan.s0;
        for (const Note& n : refNotes) {
            if (n.start > cursor) {
                theme.motif.push_back("r");
                theme.rhythm.push_back(durationOf(n.start - cursor, ppq));
            }
            const std::string pn = pitchName(n.pitch);
            if (pn.empty()) return fail("orch.form.infeasible", "pitch " + std::to_string(n.pitch) + " has no MGL pitch name");
            const Tick d = std::min(n.duration, refSpan.s1 - n.start);
            theme.motif.push_back(pn);
            theme.rhythm.push_back(durationOf(d, ppq));
            cursor = n.start + d;
        }
        if (cursor < refSpan.s1) {
            theme.motif.push_back("r");
            theme.rhythm.push_back(durationOf(refSpan.s1 - cursor, ppq));
        }
        mgl::Document plan = base.plan;
        plan.themes.push_back(theme);
        mgl::TrackStmt& pt = *std::find_if(plan.tracks.begin(), plan.tracks.end(), [&](const mgl::TrackStmt& t) { return t.name == tr->name; });
        for (const auto& s : planSecs) {
            if (s.name == ref->label || s.name == target->label) continue;
            const auto e = detail::engineIn(pt, s.name);
            if (!e || e->empty()) continue;
            auto ov = std::find_if(pt.overrides.begin(), pt.overrides.end(), [&](const mgl::SectionOverride& o) { return o.section == s.name; });
            if (ov == pt.overrides.end()) {
                mgl::SectionOverride o;
                o.section = s.name;
                pt.overrides.push_back(o);
                ov = std::prev(pt.overrides.end());
            }
            if (!ov->engine) ov->engine = *e;
            for (const auto& [k, v] : pt.params) ov->params.emplace(k, v);
        }
        pt.params.clear();
        pt.engine.reset();
        pt.theme = unique;
        FormCandidate cand;
        cand.device = "return";
        cand.strategy = "theme";
        cand.seed = planSeed;
        cand.kind = ChangeKind::PlanRevision;
        const auto dry = detail::planDryRun(base, plan, planSeed);
        if (!dry.ok) {
            out.dropped.push_back("theme " + unique + ": " + dry.failure);
            return fail("orch.form.infeasible", "the theme return failed its dry run: " + dry.failure);
        }
        const Composition& rc = dry.project.score;
        const Track* rt = detail::trackByName(rc, tr->name);
        const Section* rref = detail::sectionByLabel(rc, ref->label);
        const Section* rtgt = detail::sectionByLabel(rc, target->label);
        if (!rt || !rref || !rtgt) return fail("orch.form.infeasible", "the revised plan lost the track or a section");
        if (!outsideUnchanged(rc, {refBars, tgtBars})) {
            out.dropped.push_back("theme " + unique + ": notes outside the allowed region changed");
            return fail("orch.form.infeasible", "the theme return would change notes outside the track's reference and target sections");
        }
        cand.confirmed = exactSame(rc, *rt, *rref, *rtgt);
        const auto sim = trackSimilarity(rc, *rt, *rref, *rtgt);
        cand.similarity = sim ? round4(*sim) : -1;
        if (!cand.confirmed) {
            out.dropped.push_back("theme " + unique + ": the target is not an exact restatement (locked notes or a shorter section)");
            return fail("orch.form.infeasible", "the theme return is not an exact restatement of '" + ref->label + "'");
        }
        cand.internalReturn = internalReturn(rc, *rt, *rtgt);
        cand.plan = std::move(plan);
        cand.metrics = formMetrics(rc);
        cand.score = 1;
        cand.rationale = "form specialist: theme return of " + tr->name + " from section " + ref->label + " in section " + target->label + " via theme " + unique + " (" +
                         std::to_string(refNotes.size()) + " notes, exact restatement); the planned engine " + *planned + " stays in every other section.";
        cand.id = "form-1-return-s" + std::to_string(planSeed);
        out.candidates.push_back(std::move(cand));
        return out;
    }

    // contrast / development: regenerate the target section with a registered strategy, planned engine restored
    const bool dev = *device == FormDevice::Development;
    const auto& registry = gen::GeneratorRegistry::builtin();
    auto compatible = [&](const gen::StrategyInfo& s) {
        if (std::find(s.roles.begin(), s.roles.end(), tr->role) == s.roles.end()) return false;
        if (dev) return s.category == "form";
        return s.category != "form" && s.category != "transition" && s.id != *planned;
    };
    std::vector<std::string> strategies;
    if (!request.strategies.empty()) {
        for (const auto& id : request.strategies) {
            auto info = registry.info(id);
            if (!info.ok() || !compatible(info.value()))
                return fail("orch.form.bad_request", "strategy '" + id + "' is not a registered " + (dev ? "algorithmic-form" : "contrast") + " strategy for this track");
            strategies.push_back(id);
        }
    } else {
        for (const auto& s : registry.list())
            if (compatible(s) && !gen::fam::pickedOnlyByName(s.id)) strategies.push_back(s.id);  // MG-1546: old seeds, old picks
        if (strategies.empty()) return fail("orch.form.bad_request", "no registered strategy suits the role of track '" + tr->name + "' for a " + request.device);
        const std::size_t rot = static_cast<std::size_t>(ctx.seed % strategies.size());
        std::rotate(strategies.begin(), strategies.begin() + static_cast<std::ptrdiff_t>(rot), strategies.end());
    }
    const auto plannedReg = detail::planRegister(*ts);
    const auto current = events(c, *tr, *target, target->bars, true);
    std::vector<std::set<Event>> kept;
    const std::size_t maxAttempts = 4 * request.candidates;
    for (std::size_t i = 0; i < maxAttempts && out.candidates.size() < request.candidates; ++i) {
        const std::string& id = strategies[i % strategies.size()];
        const std::uint64_t seed = ctx.seed + i / strategies.size();
        FormCandidate cand;
        cand.device = request.device;
        cand.strategy = id;
        cand.seed = seed;
        cand.kind = ChangeKind::Transaction;
        if (*planned != id) {
            mgl::TxOp set;
            set.kind = mgl::TxOpKind::AdjustTrack;
            set.track = tr->name;
            set.engine = id;
            cand.transaction.ops.push_back(set);
        }
        mgl::TxOp regen;
        regen.kind = mgl::TxOpKind::RegeneratePhrase;
        regen.track = tr->name;
        regen.section = target->label;
        regen.seed = seed;
        cand.transaction.ops.push_back(regen);
        if (*planned != id) {
            mgl::TxOp restore;
            restore.kind = mgl::TxOpKind::AdjustTrack;
            restore.track = tr->name;
            restore.engine = *planned;  // "" clears, as planned
            cand.transaction.ops.push_back(restore);
        }
        const std::string tag = id + " seed " + std::to_string(seed);
        const auto dry = detail::dryRun(base, cand.transaction);
        if (!dry.ok) {
            out.dropped.push_back(tag + ": " + dry.failure);
            continue;
        }
        const Composition& rc = dry.project.score;
        const Track* rt = detail::trackByName(rc, tr->name);
        const Section* rref = detail::sectionByLabel(rc, ref->label);
        const Section* rtgt = detail::sectionByLabel(rc, target->label);
        if (!rt || !rref || !rtgt || std::none_of(rt->notes.begin(), rt->notes.end(), [&](const Note& n) { return tgtBars.contains(n); })) {
            out.dropped.push_back(tag + ": no notes in the target section");
            continue;
        }
        if (plannedReg) {
            if (std::any_of(rt->notes.begin(), rt->notes.end(),
                            [&](const Note& n) { return tgtBars.contains(n) && (n.pitch < plannedReg->first || n.pitch > plannedReg->second); })) {
                out.dropped.push_back(tag + ": notes outside the track register");
                continue;
            }
        }
        if (!outsideUnchanged(rc, {tgtBars})) {
            out.dropped.push_back(tag + ": notes outside the target section changed");
            continue;
        }
        const auto sim = trackSimilarity(rc, *rt, *rref, *rtgt);
        if (!sim) {
            out.dropped.push_back(tag + ": similarity to the reference is unknown");
            continue;
        }
        cand.similarity = round4(*sim);
        cand.internalReturn = internalReturn(rc, *rt, *rtgt);
        cand.confirmed = dev ? (cand.internalReturn && *sim < kReturnMin - 1e-9) : *sim <= kContrastMax + 1e-9;
        if (!cand.confirmed) {
            out.dropped.push_back(tag + (dev ? ": no bar returns inside the section, or it restates the reference" : ": similarity " + fmt2(*sim) + " is above the contrast threshold"));
            continue;
        }
        const auto ev = events(rc, *rt, *rtgt, rtgt->bars, true);
        cand.distanceToCurrent = round4(1.0 - jaccard(ev, current));
        if (cand.distanceToCurrent < kMinFormDistance) {
            out.dropped.push_back(tag + ": too close to the current material");
            continue;
        }
        if (std::any_of(kept.begin(), kept.end(), [&](const std::set<Event>& o) { return 1.0 - jaccard(ev, o) < kMinFormDistance; })) {
            out.dropped.push_back(tag + ": too close to an earlier candidate");
            continue;
        }
        kept.push_back(ev);
        cand.score = round4(dev ? 1.0 - std::abs(*sim - 0.55) : 1.0 - *sim);
        cand.metrics = formMetrics(rc);
        cand.transaction.baseRevision = snapshot.contentRevision;
        cand.rationale = "form specialist: " + request.device + " of " + tr->name + " in section " + target->label + " against " + ref->label + " with " + id + " (seed " +
                         std::to_string(seed) + "), section only, planned engine kept: similarity " + fmt2(*sim) +
                         (cand.internalReturn ? ", a bar returns inside the section" : "") + ".";
        out.candidates.push_back(std::move(cand));
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i)
        out.candidates[i].id = "form-" + std::to_string(i + 1) + "-" + out.candidates[i].strategy + "-s" + std::to_string(out.candidates[i].seed);
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const FormCandidate& a, const FormCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty())
        out.error = bad("orch.form.infeasible", "no " + request.device + " candidate was confirmed within " + std::to_string(maxAttempts) + " attempts");
    return out;
}

ChangeRequest formProposal(const Snapshot& snapshot, const FormCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kFormSpecialistRole, candidate.kind);
    if (candidate.kind == ChangeKind::PlanRevision) {
        r.plan = candidate.plan;
        r.seed = candidate.seed;
    } else {
        r.transaction = candidate.transaction;
        r.transaction.baseRevision = snapshot.contentRevision;
    }
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
