// MG-271 structure adherence (see structure_adherence.h). Sections are matched by order; every item carries a
// hard/soft category and an exact region. Key estimates use the existing Krumhansl-Schmuckler estimator
// (Krumhansl & Kessler 1982; Temperley 1999 on its limits) on the section's own notes only (KeyEvidence::NotesOnly:
// no chord-map emphasis, and never the song's last chord), which is why the estimate is soft and the declared key hard. Read-only; Qt-free.
#include "midigenesis/analysis/structure_adherence.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/py_sum.h"
#include "midigenesis/theory/theory.h"
#include "theme_return.h"

namespace mg::analysis {

namespace {
bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }
std::string family(const std::string& s) {
    if (s == "minor" || s == "aeolian" || s == "harmonic_minor" || s == "melodic_minor") return "minor";
    if (s == "major" || s == "ionian") return "major";
    return s;
}
bool sameKey(const KeySignature& a, const KeySignature& b) { return a.tonic == b.tonic && family(a.scale) == family(b.scale); }
std::string keyText(const KeySignature& k) { return theory::spellPitchClass(k.tonic, false) + " " + k.scale; }
std::string num(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

struct Ctx {
    const Composition& c;
    std::vector<Section> sections;  // sorted by start bar
    int totalBars = 0;
};

AdherenceRegion sectionRegion(const Ctx& x, std::size_t i) {
    const Section& s = x.sections[i];
    AdherenceRegion r;
    r.sectionIndex = static_cast<int>(i);
    r.section = s.label;
    r.startBar = s.startBar;
    r.endBar = s.startBar + s.bars;
    r.startTick = x.c.timeMap.barToTick(r.startBar);
    r.endTick = x.c.timeMap.barToTick(r.endBar);
    return r;
}
AdherenceRegion songRegion(const Ctx& x) {
    AdherenceRegion r;
    r.startBar = 0;
    r.endBar = std::max(1, x.totalBars);
    r.startTick = 0;
    r.endTick = std::max(x.c.endTick(), x.c.timeMap.barToTick(r.endBar));
    return r;
}
// Region over offending notes of one track: bars of the first and last onset (+1), ticks first start .. last end.
AdherenceRegion notesRegion(const Ctx& x, AdherenceRegion base, int track, const std::vector<const Note*>& notes) {
    base.track = track;
    Tick s = notes.front()->start, e = notes.front()->end();
    for (const Note* n : notes) {
        s = std::min(s, n->start);
        e = std::max(e, n->end());
        base.noteIds.push_back(n->id);
    }
    base.startTick = s;
    base.endTick = e;
    Tick lastOnset = s;
    for (const Note* n : notes) lastOnset = std::max(lastOnset, n->start);
    base.startBar = x.c.timeMap.tickToBar(s).bar;
    base.endBar = x.c.timeMap.tickToBar(lastOnset).bar + 1;
    return base;
}
bool inRange(const Note& n, Tick a, Tick b) { return n.duration > 0 && n.start >= a && n.start < b; }
}  // namespace

Result<StructureAdherenceReport> evaluateStructureAdherence(const StructureRequest& q, const Composition& c) {
    using R = Result<StructureAdherenceReport>;
    auto bad = [](const std::string& m) { return R::fail("adherence.bad_request", m); };
    if (!(q.energyTolerance >= 0.0)) return bad("energy tolerance must be >= 0");
    if (q.durationSeconds && !(*q.durationSeconds > 0.0)) return bad("duration must be > 0 seconds");
    for (int pc : q.excludedPitchClasses) if (pc < 0 || pc > 11) return bad("excluded pitch classes must be 0..11");
    for (const auto& s : q.sections) {
        if (s.bars && *s.bars < 1) return bad("section bars must be >= 1");
        if (s.energy && !(*s.energy >= 0.0 && *s.energy <= 1.0)) return bad("section energy must be 0..1");
    }
    std::vector<int> themeSource(q.sections.size(), -1);  // MG-2376: index of the earlier requested section named by theme_return
    for (std::size_t i = 0; i < q.sections.size(); ++i) {
        if (!q.sections[i].themeReturn) continue;
        for (std::size_t j = 0; j < i; ++j)
            if (q.sections[j].label == *q.sections[i].themeReturn) { themeSource[i] = static_cast<int>(j); break; }
        if (themeSource[i] < 0 || q.sections[i].themeReturn->empty())
            return bad("section " + std::to_string(i + 1) + " theme_return '" + *q.sections[i].themeReturn + "' must name an earlier section");
    }

    Ctx x{c, c.sections, 0};
    std::stable_sort(x.sections.begin(), x.sections.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
    for (const auto& s : x.sections) x.totalBars = std::max(x.totalBars, s.startBar + s.bars);
    x.totalBars = std::max(x.totalBars, c.timeMap.tickToBar(std::max<Tick>(0, c.endTick() - 1)).bar + 1);

    StructureAdherenceReport rep;
    auto add = [&](std::string constraint, bool hard, bool ok, std::string req, std::string act, AdherenceRegion reg) {
        rep.items.push_back({std::move(constraint), hard, ok, std::move(req), std::move(act), std::move(reg)});
    };

    // relative energy: density per composition section / max density
    std::vector<double> density(x.sections.size(), 0.0);
    double maxDensity = 0.0;
    for (std::size_t i = 0; i < x.sections.size(); ++i) {
        auto reg = sectionRegion(x, i);
        std::size_t count = 0;
        for (const auto& t : c.tracks) for (const auto& n : t.notes) if (inRange(n, reg.startTick, reg.endTick)) ++count;
        density[i] = x.sections[i].bars > 0 ? double(count) / x.sections[i].bars : 0.0;
        maxDensity = std::max(maxDensity, density[i]);
    }

    int requestedBar = 0;
    for (std::size_t i = 0; i < q.sections.size(); ++i) {
        const SectionRequest& sr = q.sections[i];
        const int reqBars = sr.bars.value_or(i < x.sections.size() ? x.sections[i].bars : 1);
        if (i >= x.sections.size()) {
            AdherenceRegion r;
            r.sectionIndex = static_cast<int>(i);
            r.section = sr.label;
            r.startBar = requestedBar;
            r.endBar = requestedBar + reqBars;
            r.startTick = c.timeMap.barToTick(r.startBar);
            r.endTick = c.timeMap.barToTick(r.endBar);
            add("section.exists", true, false, "section " + std::to_string(i + 1) + (sr.label.empty() ? "" : " '" + sr.label + "'"),
                "missing (composition has " + std::to_string(x.sections.size()) + " sections)", r);
            requestedBar += reqBars;
            continue;
        }
        requestedBar += reqBars;
        const Section& sec = x.sections[i];
        const AdherenceRegion reg = sectionRegion(x, i);
        if (!sr.label.empty()) add("section.label", false, sr.label == sec.label, sr.label, sec.label, reg);
        if (sr.bars) add("section.bars", true, *sr.bars == sec.bars, std::to_string(*sr.bars), std::to_string(sec.bars), reg);
        if (sr.energy) {
            if (maxDensity <= 0.0) add("section.energy", false, false, num(*sr.energy), "no notes", reg);
            else {
                double rel = density[i] / maxDensity;
                add("section.energy", false, std::abs(rel - *sr.energy) <= q.energyTolerance + 1e-12, num(*sr.energy),
                    num(rel) + " (density " + num(density[i]) + " notes/bar)", reg);
            }
        }
        for (TrackRole role : sr.requiredRoles) {
            bool present = false;
            for (const auto& t : c.tracks)
                if (t.role == role) for (const auto& n : t.notes) if (inRange(n, reg.startTick, reg.endTick)) present = true;
            add("section.required_role", true, present, roleName(role) + " plays", present ? "present" : "absent", reg);
        }
        for (TrackRole role : sr.excludedRoles) {
            bool any = false;
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
                if (c.tracks[ti].role != role) continue;
                std::vector<const Note*> off;
                for (const auto& n : c.tracks[ti].notes) if (inRange(n, reg.startTick, reg.endTick)) off.push_back(&n);
                if (off.empty()) continue;
                any = true;
                add("section.excluded_role", true, false, roleName(role) + " silent", std::to_string(off.size()) + " notes",
                    notesRegion(x, reg, static_cast<int>(ti), off));
            }
            if (!any) add("section.excluded_role", true, true, roleName(role) + " silent", "silent", reg);
        }
        if (sr.motifReturn) {
            bool back = false;
            for (const auto& t : c.tracks) for (const auto& n : t.notes) if (n.motifId == *sr.motifReturn && inRange(n, reg.startTick, reg.endTick)) back = true;
            add("section.motif_return", false, back, "motif " + *sr.motifReturn, back ? "returns" : "absent", reg);
        }
        if (sr.themeReturn) {  // MG-2376: the earlier section's theme on any pitched instrument
            const auto tr = adherence_detail::crossTrackReturn(c, x.sections[static_cast<std::size_t>(themeSource[i])], sec);
            char sim[32];
            std::snprintf(sim, sizeof sim, "%.4f", tr.similarity);
            std::string act;
            if (!tr.reason.empty()) act = tr.reason;
            else if (tr.met) act = "returns on " + tr.carrier + " (from " + tr.source + "), similarity " + sim + (tr.exact ? ", exact" : "");
            else act = "absent (best " + tr.carrier + "/" + tr.source + " " + sim + ")";
            add("section.theme_return", false, tr.met, "return of " + *sr.themeReturn, act, reg);
        }
        if (sr.key) {
            KeySignature declared = c.key;
            int best = -1;
            for (const auto& kc : c.keyChanges) if (kc.bar <= sec.startBar && kc.bar >= best) { best = kc.bar; declared = kc.key; }
            add("section.key", true, sameKey(declared, *sr.key), keyText(*sr.key), keyText(declared) + " (declared)", reg);
            Composition part = c;
            bool any = false;
            for (auto& t : part.tracks) {
                std::vector<Note> kept;
                for (const auto& n : t.notes) if (inRange(n, reg.startTick, reg.endTick)) { kept.push_back(n); if (pitched(t)) any = true; }
                t.notes = std::move(kept);
            }
            // Only the section's own chords (overlapping its tick range); the estimate itself reads notes only.
            std::vector<ChordEvent> own;
            for (const auto& ch : c.chords) if (ch.start < reg.endTick && ch.start + ch.duration > reg.startTick) own.push_back(ch);
            part.chords = std::move(own);
            if (!any) add("section.key_estimate", false, false, keyText(*sr.key), "no pitched notes", reg);
            else {
                // MG-736 FR-019: a flat or empty weighted distribution has no key (D7); never compare an invented key.
                KeyOptions ko;
                ko.mode = KeyMode::NotesOnly;
                auto est = estimateKeyWith(part, ko).value();  // default options are valid
                if (!est.key)
                    add("section.key_estimate", false, false, keyText(*sr.key), "flat pitch-class distribution", reg);
                else if (!keyModeJudged(*sr.key)) {  // MG-4920
                    add("section.key_estimate", false, false, keyText(*sr.key), "not run: " + keyModeNotJudgedText(keyText(est.legacyKey)), reg);
                    rep.items.back().judged = false;
                } else
                    add("section.key_estimate", false, sameKey(est.legacyKey, *sr.key), keyText(*sr.key),
                        keyText(est.legacyKey) + " (estimated from notes, r = " + num(est.legacyScore) + ")", reg);
            }
        }
    }

    const AdherenceRegion whole = songRegion(x);
    if (q.durationSeconds) {
        double secs = c.timeMap.tickToSeconds(c.endTick());
        double barSecs = c.timeMap.tickToSeconds(c.timeMap.ticksPerBar(0));
        add("song.duration", true, std::abs(secs - *q.durationSeconds) <= barSecs + 1e-6, num(*q.durationSeconds) + " s", num(secs) + " s", whole);
    }
    for (TrackRole role : q.requiredRoles) {
        bool present = std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) {
            return t.role == role && std::any_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.duration > 0; });
        });
        add("song.required_role", true, present, roleName(role) + " plays", present ? "present" : "absent", whole);
    }
    for (TrackRole role : q.excludedRoles) {
        bool any = false;
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            if (c.tracks[ti].role != role) continue;
            std::vector<const Note*> off;
            for (const auto& n : c.tracks[ti].notes) if (n.duration > 0) off.push_back(&n);
            if (off.empty()) continue;
            any = true;
            add("song.excluded_role", true, false, roleName(role) + " silent", std::to_string(off.size()) + " notes", notesRegion(x, whole, static_cast<int>(ti), off));
        }
        if (!any) add("song.excluded_role", true, true, roleName(role) + " silent", "silent", whole);
    }
    if (!q.excludedPitchClasses.empty()) {
        std::string req = "no pitch class";
        for (int pc : q.excludedPitchClasses) req += " " + theory::spellPitchClass(pc, false);
        bool any = false;
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            if (!pitched(c.tracks[ti])) continue;
            std::vector<const Note*> off;
            for (const auto& n : c.tracks[ti].notes)
                if (n.duration > 0 && std::find(q.excludedPitchClasses.begin(), q.excludedPitchClasses.end(), ((n.pitch % 12) + 12) % 12) != q.excludedPitchClasses.end())
                    off.push_back(&n);
            if (off.empty()) continue;
            any = true;
            add("song.excluded_pitch_class", true, false, req, std::to_string(off.size()) + " notes", notesRegion(x, whole, static_cast<int>(ti), off));
        }
        if (!any) add("song.excluded_pitch_class", true, true, req, "none", whole);
    }

    double total = 0, ok = 0;
    for (const auto& i : rep.items) {
        if (!i.judged) continue;
        double w = i.hard ? 2.0 : 1.0;
        total += w;
        if (i.satisfied) ok += w;
        else (i.hard ? rep.hardViolations : rep.softViolations)++;
    }
    rep.score = total > 0 ? ok / total : 1.0;
    return rep;
}

StructureRequest structureRequestFromPlan(const ai::SongPlan& p) {
    StructureRequest r;
    for (const auto& s : p.sections) {
        SectionRequest sr;
        sr.label = s.label;
        sr.bars = s.bars;
        sr.energy = std::clamp(s.energy, 0.0, 1.0);
        r.sections.push_back(sr);
    }
    if (!r.sections.empty()) r.sections.front().key = p.key;
    for (const auto& t : p.tracks)
        if (std::find(r.requiredRoles.begin(), r.requiredRoles.end(), t.role) == r.requiredRoles.end()) r.requiredRoles.push_back(t.role);
    return r;
}

StructureRequest structureRequestFromCompose(const gen::ComposeRequest& q) {
    StructureRequest r;
    for (const auto& s : q.sections) {
        SectionRequest sr;
        sr.label = s.label;
        sr.bars = s.bars;
        sr.energy = std::clamp(s.energy, 0.0, 1.0);
        r.sections.push_back(sr);
    }
    if (q.key && !r.sections.empty()) r.sections.front().key = *q.key;
    for (TrackRole role : q.roles)
        if (std::find(r.requiredRoles.begin(), r.requiredRoles.end(), role) == r.requiredRoles.end()) r.requiredRoles.push_back(role);
    return r;
}

// ---------------- MG-920: notes-only form segmentation and form score (e02 port) ----------------
namespace {

double formCosine(const std::vector<double>& a, const std::vector<double>& b) {
    const double na = std::sqrt(pySum(a.begin(), a.end(), [](double x) { return x * x; }));
    const double nb = std::sqrt(pySum(b.begin(), b.end(), [](double x) { return x * x; }));
    if (na == 0.0 || nb == 0.0) return 0.0;
    PySum dot;
    for (std::size_t k = 0; k < a.size() && k < b.size(); ++k) dot.add(a[k] * b[k]);
    return dot.value() / (na * nb);
}

}  // namespace

std::vector<std::vector<double>> formBarVectors(const smfview::SmfView& song) {
    const long long bar = smfview::barTicks(song);
    if (song.notes.empty() || bar <= 0) return {};
    long long maxOnset = 0;
    for (const auto& n : song.notes) maxOnset = std::max(maxOnset, n.onset);
    std::vector<std::vector<long long>> counts(static_cast<std::size_t>(maxOnset / bar + 1), std::vector<long long>(16, 0));
    for (const auto& n : song.notes) counts[static_cast<std::size_t>(n.onset / bar)][static_cast<std::size_t>(n.channel)] += 1;
    std::vector<std::vector<double>> out;
    out.reserve(counts.size());
    for (const auto& row : counts) {
        std::vector<double> r(16);
        for (std::size_t k = 0; k < 16; ++k) r[k] = std::log1p(static_cast<double>(row[k]));
        const double norm = std::sqrt(pySum(r.begin(), r.end(), [](double x) { return x * x; }));
        if (norm != 0.0)
            for (auto& x : r) x /= norm;
        out.push_back(std::move(r));
    }
    return out;
}

FormSegmentation formSegment(const std::vector<std::vector<double>>& v) {
    FormSegmentation seg;
    const int n = static_cast<int>(v.size());
    seg.bars = n;
    if (n < 2 * kFormMinBars) {
        if (n) {
            seg.starts = {0};
            seg.labels = {0};
        }
        return seg;
    }
    std::vector<std::vector<double>> sim(static_cast<std::size_t>(n), std::vector<double>(static_cast<std::size_t>(n)));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) sim[i][j] = formCosine(v[i], v[j]);
    std::vector<double> nov(static_cast<std::size_t>(n) + 1, 0.0);
    for (int t = 1; t < n; ++t) {
        double s = 0.0;
        bool started = false;
        int w = 0;
        for (int i = -kFormHalfKernel; i < kFormHalfKernel; ++i)
            for (int j = -kFormHalfKernel; j < kFormHalfKernel; ++j)
                if (t + i >= 0 && t + i < n && t + j >= 0 && t + j < n) {
                    const double term = ((i < 0) == (j < 0) ? 1.0 : -1.0) * sim[t + i][t + j];
                    s = started ? s + term : term;  // Python: int 0 + float is exact
                    started = true;
                    ++w;
                }
        nov[t] = w ? s / w : 0.0;
    }
    const std::vector<double> vals(nov.begin() + 1, nov.begin() + n);
    const double mu = pySum(vals.begin(), vals.end(), [](double x) { return x; }) / static_cast<double>(vals.size());
    const double var = pySum(vals.begin(), vals.end(), [mu](double x) { return (x - mu) * (x - mu); }) / static_cast<double>(vals.size());
    const double cut = mu + kFormThresholdSd * std::sqrt(var);
    std::vector<int> peaks;
    for (int t = 1; t < n; ++t)
        if (nov[t] >= cut && nov[t] >= nov[t - 1] && nov[t] >= nov[t + 1]) peaks.push_back(t);
    std::stable_sort(peaks.begin(), peaks.end(), [&](int a, int b) { return nov[a] != nov[b] ? nov[a] > nov[b] : a < b; });
    std::vector<int> bounds;
    for (int t : peaks) {
        if (t < kFormMinBars || t > n - kFormMinBars) continue;
        bool spaced = true;
        for (int b : bounds) spaced = spaced && std::abs(t - b) >= kFormMinBars;
        if (spaced) bounds.push_back(t);
    }
    std::sort(bounds.begin(), bounds.end());
    seg.starts = {0};
    seg.starts.insert(seg.starts.end(), bounds.begin(), bounds.end());
    const std::size_t dims = v[0].size();
    std::vector<std::vector<double>> means;
    for (std::size_t s = 0; s < seg.starts.size(); ++s) {
        const int a = seg.starts[s];
        const int z = s + 1 < seg.starts.size() ? seg.starts[s + 1] : n;
        std::vector<double> m(dims);
        for (std::size_t d = 0; d < dims; ++d) {
            PySum acc;
            for (int i = a; i < z; ++i) acc.add(v[i][d]);
            m[d] = acc.value() / static_cast<double>(z - a);
        }
        means.push_back(std::move(m));
    }
    for (std::size_t i = 0; i < means.size(); ++i) {
        int best = -1;
        double bestCos = 0.0;
        for (std::size_t j = 0; j < i; ++j) {
            const double c = formCosine(means[i], means[j]);
            if (best < 0 || c > bestCos) {  // Python max: the first maximum wins
                best = static_cast<int>(j);
                bestCos = c;
            }
        }
        const bool same = best >= 0 && formCosine(means[i], means[static_cast<std::size_t>(best)]) >= kFormSameLabel;
        int next = -1;
        for (int l : seg.labels) next = std::max(next, l);
        seg.labels.push_back(same ? seg.labels[static_cast<std::size_t>(best)] : next + 1);
    }
    return seg;
}

std::vector<int> formCanon(const std::vector<std::string>& tokens) {
    std::vector<std::string> first;
    std::vector<int> out;
    for (const auto& t : tokens) {
        const auto it = std::find(first.begin(), first.end(), t);
        if (it == first.end()) {
            out.push_back(static_cast<int>(first.size()));
            first.push_back(t);
        } else {
            out.push_back(static_cast<int>(it - first.begin()));
        }
    }
    return out;
}

std::vector<int> formCanon(const std::vector<int>& tokens) {
    std::vector<std::string> s;
    for (int t : tokens) s.push_back(std::to_string(t));
    return formCanon(s);
}

FormScore formScore(const std::vector<int>& labels, const std::vector<int>& canonTarget) {
    FormScore f;
    f.countOk = labels.size() == canonTarget.size();
    f.orderOk = formCanon(labels) == canonTarget;
    f.score = static_cast<double>(static_cast<int>(f.countOk) + static_cast<int>(f.orderOk)) / 2.0;
    return f;
}

}  // namespace mg::analysis
