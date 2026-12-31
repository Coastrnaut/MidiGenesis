// MG-440 motif lane (see include/midigenesis/arrange/motif_lane.h). Qt-free, read-only.
#include "midigenesis/arrange/motif_lane.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <optional>

#include "midigenesis/arrange/harmony_lane.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

std::string_view unknownReasonText(UnknownReason r) {
    switch (r) {
        case UnknownReason::None: return "";
        case UnknownReason::MotifNotStored: return "motif not stored in the song";
        case UnknownReason::SimultaneousNotes: return "simultaneous notes";
        case UnknownReason::OutsideScale: return "notes outside the key's scale";
        case UnknownReason::PitchesDoNotMatch: return "pitches do not match a supported transformation";
        case UnknownReason::RhythmDoesNotMatch: return "rhythm does not match a supported transformation";
    }
    return "";
}

namespace {

const char* pitchName(PitchRelation p) {
    switch (p) {
        case PitchRelation::Original: return "original";
        case PitchRelation::Transposed: return "transposed";
        case PitchRelation::Inverted: return "inverted";
        case PitchRelation::Retrograde: return "retrograde";
        case PitchRelation::RetrogradeInversion: return "retrograde inversion";
    }
    return "";
}

int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

// Absolute scale step of a pitch, or nullopt outside the scale.
std::optional<int> scaleStep(int pitch, int tonic, const theory::Scale& s) {
    const int rel = pitch - tonic;
    const int oct = floorDiv(rel, 12);
    const int pc = rel - 12 * oct;
    const auto it = std::find(s.intervals.begin(), s.intervals.end(), pc);
    if (it == s.intervals.end()) return std::nullopt;
    return oct * static_cast<int>(s.intervals.size()) + static_cast<int>(it - s.intervals.begin());
}

int octaveFreeShift(int diff, int n) {
    int k = ((diff % n) + n) % n;
    if (k > n / 2) k -= n;
    return k;
}

// Durations relation: d against D (same order). Returns nullopt when no supported relation fits.
std::optional<std::pair<RhythmRelation, int>> rhythmRelation(const std::vector<Tick>& d, const std::vector<Tick>& D) {
    if (d.size() != D.size() || d.empty()) return std::nullopt;
    if (d == D) return std::make_pair(RhythmRelation::Same, 1);
    if (D[0] > 0 && d[0] % D[0] == 0 && d[0] / D[0] >= 2) {
        const Tick f = d[0] / D[0];
        bool ok = true;
        for (std::size_t i = 0; i < d.size() && ok; ++i) ok = d[i] == D[i] * f;
        if (ok) return std::make_pair(RhythmRelation::Augmented, static_cast<int>(f));
    }
    if (d[0] > 0 && D[0] % d[0] == 0 && D[0] / d[0] >= 2) {
        const Tick f = D[0] / d[0];
        bool ok = true;
        for (std::size_t i = 0; i < d.size() && ok; ++i) ok = D[i] == d[i] * f;
        if (ok) return std::make_pair(RhythmRelation::Diminished, static_cast<int>(f));
    }
    return std::nullopt;
}

std::string positionText(const MusicalPosition& p) { return "bar " + std::to_string(p.bar + 1) + " beat " + std::to_string(p.beat + 1); }

}  // namespace

std::string MotifRelation::label() const {
    if (!known) return std::string("unknown: ") + std::string(unknownReasonText(reason));
    std::string s;
    if (fragment) s = "fragment (first " + std::to_string(fragmentNotes) + " of " + std::to_string(motifNotes) + " notes), ";
    if (pitch == PitchRelation::Transposed)
        s += "transposed " + std::string(steps > 0 ? "up " : "down ") + std::to_string(std::abs(steps)) + " scale steps";
    else
        s += pitchName(pitch);
    if (rhythm == RhythmRelation::Augmented) s += ", augmented x" + std::to_string(factor);
    if (rhythm == RhythmRelation::Diminished) s += ", diminished /" + std::to_string(factor);
    if (!alsoMatches.empty()) {
        s += " (also matches: ";
        for (std::size_t i = 0; i < alsoMatches.size(); ++i) s += (i ? ", " : "") + alsoMatches[i];
        s += ")";
    }
    return s;
}

MotifRelation relateToMotif(const MotifDef& motif, const std::vector<int>& steps, const std::vector<Tick>& durations, int scaleSize) {
    MotifRelation r;
    const std::size_t n = motif.degrees.size(), k = steps.size();
    r.motifNotes = n;
    if (n == 0 || k == 0 || k > n || durations.size() != k || motif.durations.size() != n || scaleSize <= 0) {
        r.reason = UnknownReason::PitchesDoNotMatch;
        return r;
    }
    const bool full = k == n;
    const auto& m = motif.degrees;
    struct Candidate { PitchRelation rel; bool reversed; bool inverted; };
    const Candidate order[] = {{PitchRelation::Original, false, false},
                               {PitchRelation::Inverted, false, true},
                               {PitchRelation::Retrograde, true, false},
                               {PitchRelation::RetrogradeInversion, true, true}};
    std::vector<const Candidate*> pitchMatches;
    for (const Candidate& c : order) {
        if (c.reversed && !full) continue;
        bool ok = true;
        for (std::size_t i = 0; i < k && ok; ++i) {
            const int md = c.reversed ? m[n - 1 - i] - m[n - 1] : m[i] - m[0];
            ok = steps[i] - steps[0] == (c.inverted ? -md : md);
        }
        if (ok) pitchMatches.push_back(&c);
    }
    if (pitchMatches.empty()) {
        r.reason = UnknownReason::PitchesDoNotMatch;
        return r;
    }
    // The first pitch match whose rhythm also fits is reported; the other pitch matches are listed.
    for (const Candidate* c : pitchMatches) {
        std::vector<Tick> D(motif.durations.begin(), motif.durations.begin() + static_cast<std::ptrdiff_t>(k));
        if (c->reversed) D.assign(motif.durations.rbegin(), motif.durations.rend());
        const auto rh = rhythmRelation(durations, D);
        if (!rh) continue;
        r.known = true;
        r.pitch = c->rel;
        r.rhythm = rh->first;
        r.factor = rh->second;
        r.fragment = !full;
        r.fragmentNotes = k;
        if (c->rel == PitchRelation::Original) {
            r.steps = octaveFreeShift(steps[0] - m[0], scaleSize);
            if (r.steps != 0) r.pitch = PitchRelation::Transposed;
        }
        for (const Candidate* o : pitchMatches)
            if (o != c) r.alsoMatches.push_back(pitchName(o->rel));
        return r;
    }
    r.reason = UnknownReason::RhythmDoesNotMatch;
    return r;
}

std::size_t MotifLane::occurrenceCount() const {
    std::size_t c = 0;
    for (const auto& e : motifs) c += e.occurrences.size();
    return c;
}

std::string MotifLane::text() const {
    if (motifs.empty()) return "No stored motifs\n";
    std::string t;
    if (occurrenceCount() == 0) t += "No motif occurrences\n";
    for (const auto& e : motifs) {
        if (e.stored)
            t += "Motif '" + e.id + "': " + std::to_string(e.length) + " notes, " + std::to_string(e.totalDuration) + " ticks; lineage: " +
                 (e.provenance.empty() ? std::string("lineage not stored in the song") : e.provenance) + "; " +
                 std::to_string(e.occurrences.size()) + " occurrences\n";
        else
            t += "Unknown motif '" + e.id + "': not stored in the song; " + std::to_string(e.occurrences.size()) + " occurrences\n";
        for (const auto& o : e.occurrences) t += "  " + o.description + "\n";
    }
    return t;
}

MotifLane buildMotifLane(const Composition& song) {
    MotifLane lane;
    lane.fingerprint = tl::songFingerprint(song);
    std::map<std::string, std::size_t> index;
    for (const auto& md : song.motifs) {
        if (index.count(md.id)) continue;  // first definition wins
        MotifEntry e;
        e.id = md.id;
        e.stored = true;
        e.length = md.degrees.size();
        for (Tick d : md.durations) e.totalDuration += d;
        e.provenance = md.provenance;
        index[md.id] = lane.motifs.size();
        lane.motifs.push_back(std::move(e));
    }
    std::map<std::string, MotifEntry> unknown;
    auto defOf = [&](const std::string& id) -> const MotifDef* {
        for (const auto& md : song.motifs)
            if (md.id == id) return &md;
        return nullptr;
    };

    for (const Track& t : song.tracks) {
        std::map<std::string, std::vector<const Note*>> byMotif;
        for (const Note& n : t.notes)
            if (!n.motifId.empty() && n.duration > 0) byMotif[n.motifId].push_back(&n);
        for (auto& [id, notes] : byMotif) {
            std::stable_sort(notes.begin(), notes.end(), [](const Note* a, const Note* b) {
                if (a->start != b->start) return a->start < b->start;
                if (a->pitch != b->pitch) return a->pitch < b->pitch;
                return a->id < b->id;
            });
            const MotifDef* def = defOf(id);
            // Runs of contiguous notes (simultaneous starts stay in the run and mark it).
            struct Run { std::vector<const Note*> notes; bool simultaneous = false; };
            std::vector<Run> runs;
            for (const Note* n : notes) {
                if (!runs.empty()) {
                    const Note* prev = runs.back().notes.back();
                    if (n->start == prev->start) {
                        runs.back().notes.push_back(n);
                        runs.back().simultaneous = true;
                        continue;
                    }
                    if (n->start == prev->end() && !(def && !runs.back().simultaneous && runs.back().notes.size() >= def->degrees.size())) {
                        runs.back().notes.push_back(n);
                        continue;
                    }
                }
                runs.push_back(Run{{n}, false});
            }
            for (const Run& run : runs) {
                MotifOccurrence o;
                o.motifId = id;
                o.trackId = t.id;
                o.trackName = t.name;
                o.begin = run.notes.front()->start;
                o.end = o.begin;
                for (const Note* n : run.notes) {
                    o.notes.push_back(n->id);
                    o.end = std::max(o.end, n->end());
                }
                o.beginPos = song.timeMap.positionAt(o.begin);
                o.endPos = song.timeMap.positionAt(o.end);
                o.relation.motifNotes = def ? def->degrees.size() : 0;
                if (!def) {
                    o.relation.reason = UnknownReason::MotifNotStored;
                } else if (run.simultaneous) {
                    o.relation.reason = UnknownReason::SimultaneousNotes;
                } else {
                    const KeySignature key = keyAtBar(song, o.beginPos.bar);
                    auto scale = theory::findScale(key.scale);
                    std::vector<int> steps;
                    std::vector<Tick> durs;
                    bool inScale = scale.ok();
                    for (const Note* n : run.notes) {
                        if (!inScale) break;
                        auto s = scaleStep(n->pitch, key.tonic, scale.value());
                        if (!s) {
                            inScale = false;
                            break;
                        }
                        steps.push_back(*s);
                        durs.push_back(n->duration);
                    }
                    if (!inScale)
                        o.relation.reason = UnknownReason::OutsideScale;
                    else
                        o.relation = relateToMotif(*def, steps, durs, static_cast<int>(scale.value().intervals.size()));
                }
                o.description = "track '" + t.name + "': " + positionText(o.beginPos) + " to " + positionText(o.endPos) + ", " +
                                std::to_string(o.notes.size()) + " notes, " + o.relation.label();
                if (def) {
                    lane.motifs[index[id]].occurrences.push_back(std::move(o));
                } else {
                    auto& u = unknown[id];
                    u.id = id;
                    u.stored = false;
                    u.occurrences.push_back(std::move(o));
                }
            }
        }
    }
    for (auto& [id, e] : unknown) lane.motifs.push_back(std::move(e));
    for (auto& e : lane.motifs)
        std::stable_sort(e.occurrences.begin(), e.occurrences.end(), [](const MotifOccurrence& a, const MotifOccurrence& b) { return a.begin < b.begin; });
    return lane;
}

namespace {
// Three notes are the shortest fragment that names its source: one or two notes begin nearly every theme (MG-2502).
constexpr std::size_t kShortestFragment = 3;

// Whether theme `later` is a transformation of theme `earlier`; the relation says which.
bool derivedFrom(const MotifDef& earlier, const MotifDef& later, int scaleSize, MotifRelation& relation) {
    if (later.degrees.size() < 2) return false;
    relation = relateToMotif(earlier, later.degrees, later.durations, scaleSize);
    return relation.known && (!relation.fragment || relation.fragmentNotes >= kShortestFragment);
}
}  // namespace

ThemeCheck buildThemeCheck(const Composition& song) {
    ThemeCheck out;
    const MotifLane lane = buildMotifLane(song);
    std::map<std::string, const MotifEntry*> byId;
    for (const auto& e : lane.motifs) byId[e.id] = &e;
    const auto scale = theory::findScale(keyAtBar(song, 0).scale);
    const int scaleSize = scale.ok() ? static_cast<int>(scale.value().intervals.size()) : 7;

    const auto count = [](ThemeCheckEntry& e, const MotifEntry& from) {
        e.occurrences = from.occurrences.size();
        for (const auto& o : from.occurrences) {
            if (o.relation.known) ++e.known;
            else if (from.stored) ++e.unknownByReason[std::string(unknownReasonText(o.relation.reason))];
        }
    };
    for (std::size_t j = 0; j < song.motifs.size(); ++j) {
        const MotifDef& theme = song.motifs[j];
        ThemeCheckEntry e;
        e.id = theme.id;
        e.stored = true;
        e.lineage = theme.provenance;
        const auto earlier = song.motifs.begin() + static_cast<std::ptrdiff_t>(j);
        if (std::any_of(song.motifs.begin(), earlier, [&](const MotifDef& m) { return m.id == theme.id; })) {
            e.skipReason = "an earlier theme has this id";  // its notes are compared with that one
        } else {
            count(e, *byId.at(theme.id));
            e.checked = e.occurrences > 0;
            if (!e.checked) e.skipReason = "no tagged notes";
        }
        for (auto i = song.motifs.begin(); i != earlier; ++i) {
            MotifRelation relation;
            if (!derivedFrom(*i, theme, scaleSize, relation)) continue;
            if (e.derived) {
                e.alsoMatches.push_back(i->id);
            } else {
                e.derived = true;
                e.source = i->id;
                e.relation = relation.label();
            }
        }
        out.entries.push_back(std::move(e));
    }
    for (const auto& from : lane.motifs) {
        if (from.stored) continue;
        ThemeCheckEntry e;
        e.id = from.id;
        e.skipReason = "motif not stored";
        count(e, from);
        out.entries.push_back(std::move(e));
    }
    if (out.entries.empty()) out.note = "No stored motifs";
    return out;
}

}  // namespace mg::arrange
