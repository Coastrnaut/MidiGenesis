// MG-1070 motif development from actual notes (see motif_develop.h).
#include "midigenesis/generators/motif_develop.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/theory/theory.h"

namespace mg::gen::motif {
namespace {

using Dev = Result<std::pair<std::vector<Note>, RelationReport>>;

int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

KeySignature keyAt(const Composition& c, Tick tick) {
    const int bar = c.timeMap.tickToBar(std::max<Tick>(0, tick)).bar;
    KeySignature k = c.key;
    int best = -1;
    for (const auto& kc : c.keyChanges)
        if (kc.bar <= bar && kc.bar >= best) { best = kc.bar; k = kc.key; }
    return k;
}

std::vector<int> intervalsOf(const KeySignature& k) {
    auto s = theory::findScale(k.scale);
    return s.ok() ? s.value().intervals : std::vector<int>{0, 2, 4, 5, 7, 9, 11};
}

// Absolute scale step of `pitch` (the step at or below it) and its chromatic offset above that step.
std::pair<int, int> stepOf(int pitch, const KeySignature& k) {
    const auto iv = intervalsOf(k);
    const int m = static_cast<int>(iv.size());
    const int rel = pitch - k.tonic;
    const int oct = floorDiv(rel, 12);
    const int r = rel - 12 * oct;
    int idx = 0;
    for (int i = 0; i < m; ++i)
        if (iv[static_cast<std::size_t>(i)] <= r) idx = i;
    return {oct * m + idx, r - iv[static_cast<std::size_t>(idx)]};
}

int pitchOfStep(int step, int chromatic, const KeySignature& k) {
    const auto iv = intervalsOf(k);
    const int m = static_cast<int>(iv.size());
    const int oct = floorDiv(step, m);
    const int idx = step - oct * m;
    return k.tonic + 12 * oct + iv[static_cast<std::size_t>(idx)] + chromatic;
}

std::string signedText(int v) { return (v >= 0 ? "+" : "") + std::to_string(v); }

int trackIndexOf(const Composition& c, StableId id) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].id == id) return static_cast<int>(i);
    return -1;
}

Note noteAt(Tick start, Tick duration, int pitch, int velocity) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

void finish(RelationReport& r) {
    r.holds = !r.pairs.empty() && std::all_of(r.pairs.begin(), r.pairs.end(), [](const RelationPair& p) { return p.holds; });
}

RelationPair pairOf(const NoteFigure& f, std::size_t i, const Note& res) {
    RelationPair p;
    p.sourceOnset = f.begin + f.figure.notes[i].onset;
    p.sourceDuration = f.figure.notes[i].duration;
    p.sourcePitch = f.pitches[i];
    p.resultOnset = res.start;
    p.resultDuration = res.duration;
    p.resultPitch = res.pitch;
    p.interval = res.pitch - p.sourcePitch;
    p.timeOffset = res.start - p.sourceOnset;
    return p;
}

Status mapTransformError(const Error& e) {
    if (e.code == "motif.locked") return Status(e);
    return Status::fail("motif.invalid", e.message);
}

}  // namespace

Result<NoteFigure> figureFromNotes(const Composition& c, const SourceSelection& s) {
    using R = Result<NoteFigure>;
    const int ti = trackIndexOf(c, s.track);
    if (ti < 0) return R::fail("motif.invalid", "unknown source track");
    if (s.begin < 0 || s.end <= s.begin) return R::fail("motif.invalid", "the source range must satisfy 0 <= begin < end");
    const Track& t = c.tracks[static_cast<std::size_t>(ti)];
    Voice voice = s.voice;
    if (voice == Voice::Default) {
        auto src = c.metadata.find("source");
        voice = src != c.metadata.end() && src->second == "smf-import" ? Voice::Unset : Voice::Highest;
    }
    std::map<Tick, const Note*> byOnset, lowest;
    bool shared = false;
    for (const auto& n : t.notes) {
        if (n.start < s.begin || n.start >= s.end) continue;
        if (s.low && n.pitch < *s.low) continue;
        if (s.high && n.pitch > *s.high) continue;
        auto it = byOnset.find(n.start);
        if (it == byOnset.end()) { byOnset[n.start] = &n; lowest[n.start] = &n; continue; }
        shared = true;
        if (n.pitch > it->second->pitch) it->second = &n;
        if (n.pitch < lowest[n.start]->pitch) lowest[n.start] = &n;
    }
    if (byOnset.empty()) return R::fail("motif.invalid", "no note in the source range");
    if (shared && voice == Voice::Unset) {
        auto describe = [](const std::map<Tick, const Note*>& m) {
            int lo = 127, hi = 0;
            for (const auto& [on, n] : m) { lo = std::min(lo, n->pitch); hi = std::max(hi, n->pitch); }
            return std::to_string(lo) + "-" + std::to_string(hi) + " (" + std::to_string(m.size()) + " notes)";
        };
        return R::fail("motif.selection_ambiguous", "several notes start at the same tick; choose a voice or a pitch range: highest: " +
                                                        describe(byOnset) + "; lowest: " + describe(lowest));
    }
    if (voice == Voice::Lowest) byOnset = lowest;
    NoteFigure f;
    f.begin = s.begin;
    f.track = s.track;
    f.figure.span = s.end - s.begin;
    std::vector<const Note*> ns;
    for (const auto& [on, n] : byOnset) ns.push_back(n);
    for (std::size_t i = 0; i < ns.size(); ++i) {
        const Note& n = *ns[i];
        const Tick limit = i + 1 < ns.size() ? ns[i + 1]->start : s.end;
        FigureNote fn;
        fn.degree = static_cast<int>(i);
        fn.onset = n.start - s.begin;
        fn.duration = std::max<Tick>(1, std::min(n.duration, limit - n.start));
        fn.velocity = std::clamp(n.velocity, 1, 127);
        fn.locked = n.locked;
        f.figure.notes.push_back(fn);
        f.pitches.push_back(n.pitch);
        const KeySignature k = keyAt(c, n.start);
        const auto [step, chrom] = stepOf(n.pitch, k);
        f.scaleDegrees.push_back(step);
        f.chromaticOffsets.push_back(chrom);
        f.keys.push_back(k);
        f.noteIds.push_back(n.id);
    }
    f.selection = "track '" + t.name + "' [" + std::to_string(s.begin) + "," + std::to_string(s.end) + ") " +
                  (voice == Voice::Lowest ? "lowest" : "highest") + " note per onset" +
                  (s.low || s.high ? ", pitch " + std::to_string(s.low.value_or(0)) + ".." + std::to_string(s.high.value_or(127)) : "");
    return f;
}

std::string leftKeyWarning(const Composition& c, const std::vector<MovedNote>& moved) {
    if (!c.keyDeclared) return {};
    const auto inKey = [&](Tick at, int pitch) {
        const KeySignature k = keyAt(c, at);
        const auto s = theory::findScale(k.scale);
        return !s.ok() || theory::inScale(pitch, k.tonic, s.value());
    };
    const MovedNote* first = nullptr;
    std::vector<int> pitches;
    int count = 0;
    for (const auto& n : moved) {
        if (!inKey(n.before, n.pitchBefore) || inKey(n.after, n.pitchAfter)) continue;
        ++count;
        if (!first || n.after < first->after) first = &n;
        if (std::find(pitches.begin(), pitches.end(), n.pitchAfter) == pitches.end()) pitches.push_back(n.pitchAfter);
    }
    if (!first) return {};
    constexpr std::size_t kNamed = 8;
    const KeySignature key = keyAt(c, first->after);
    const bool flats = theory::keyPrefersFlats(key.tonic, key.scale);
    std::string text = "transposing moves " + std::to_string(count) + (count == 1 ? " note" : " notes") + " out of the key: ";
    for (std::size_t i = 0; i < pitches.size() && i < kNamed; ++i)
        text += (i ? ", " : "") + theory::spellPitchClass(((pitches[i] % 12) + 12) % 12, flats) + std::to_string(pitches[i] / 12 - 1);
    if (pitches.size() > kNamed) text += " and " + std::to_string(pitches.size() - kNamed) + " more";
    std::string scale = key.scale;
    std::replace(scale.begin(), scale.end(), '_', ' ');
    return text + ", first at bar " + std::to_string(c.timeMap.tickToBar(first->after).bar + 1) + ", outside " + theory::spellPitchClass(key.tonic, flats) + " " +
           scale + "; move by scale steps to stay in the key, or keep the notes if they are meant";
}

Dev answer(const Composition& c, const NoteFigure& f, const AnswerSpec& a) {
    std::vector<Note> out;
    RelationReport rep;
    rep.relation = a.mode == AnswerMode::Real ? "real " + signedText(a.semitones) : "diatonic " + signedText(a.steps);
    const Tick shift = a.targetBegin - f.begin;
    for (std::size_t i = 0; i < f.figure.notes.size(); ++i) {
        const auto& fn = f.figure.notes[i];
        int pitch = a.mode == AnswerMode::Real ? f.pitches[i] + a.semitones
                                               : pitchOfStep(f.scaleDegrees[i] + a.steps, f.chromaticOffsets[i], f.keys[i]);
        out.push_back(noteAt(f.begin + fn.onset + shift, fn.duration, pitch, fn.velocity));
    }
    int lo = 127, hi = 0;
    for (const auto& n : out) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
    if (lo < a.low || hi > a.high) {
        auto first = std::find_if(out.begin(), out.end(), [&](const Note& n) { return n.pitch < a.low || n.pitch > a.high; });
        const std::string which = "note " + std::to_string(first - out.begin() + 1) + " (pitch " + std::to_string(first->pitch) +
                                  " at tick " + std::to_string(first->start) + ")";
        if (!a.allowOctave)
            return Dev::fail("motif.range", which + " leaves the track range " + std::to_string(a.low) + ".." + std::to_string(a.high));
        int k = hi > a.high ? -((hi - a.high + 11) / 12) : (a.low - lo + 11) / 12;
        if (lo + 12 * k < a.low || hi + 12 * k > a.high)
            return Dev::fail("motif.range", which + " does not fit the track range " + std::to_string(a.low) + ".." +
                                                std::to_string(a.high) + " even with an octave move");
        for (auto& n : out) n.pitch += 12 * k;
        rep.octaveShift = k;
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        RelationPair p = pairOf(f, i, out[i]);
        const bool timeOk = p.timeOffset == shift && p.resultDuration == p.sourceDuration;
        if (a.mode == AnswerMode::Real) {
            p.holds = timeOk && p.interval == a.semitones + 12 * rep.octaveShift;
        } else {
            const auto [rs, rc] = stepOf(out[i].pitch, f.keys[i]);
            const int m = static_cast<int>(intervalsOf(f.keys[i]).size());
            // In-scale sources: the measured step distance; a chromatic source: its offset above the moved step.
            p.holds = timeOk && (f.chromaticOffsets[i] == 0
                                     ? rc == 0 && rs - f.scaleDegrees[i] == a.steps + m * rep.octaveShift
                                     : out[i].pitch == pitchOfStep(f.scaleDegrees[i] + a.steps + m * rep.octaveShift,
                                                                   f.chromaticOffsets[i], f.keys[i]));
            if (f.chromaticOffsets[i] != 0) p.note = "chromatic_source";
        }
        rep.pairs.push_back(p);
    }
    std::vector<MovedNote> moved;
    for (const auto& p : rep.pairs) moved.push_back({p.sourceOnset, p.sourcePitch, p.resultOnset, p.resultPitch});
    if (std::string w = leftKeyWarning(c, moved); !w.empty()) rep.warnings.push_back(std::move(w));  // MG-2279
    if (rep.octaveShift != 0) rep.relation += " (octave " + signedText(rep.octaveShift) + ")";
    finish(rep);
    return std::pair{std::move(out), std::move(rep)};
}

Dev varyRhythm(const NoteFigure& f, const RhythmRelation& r) {
    if (auto st = validate(f.figure); !st) return Dev::fail("motif.invalid", st.error().message);
    if (f.figure.notes.size() < 2) return Dev::fail("motif.invalid", "a rhythm relation needs at least two notes");
    for (const auto& n : f.figure.notes)
        if (n.duration < kMinFigureNote) return Dev::fail("motif.invalid", "a source note is shorter than 30 ticks");
    Result<Figure> t = Figure{};
    RelationReport rep;
    switch (r.kind) {
        case RhythmKind::Displacement:
            if (r.offset < 0 || r.offset > f.figure.span) return Dev::fail("motif.invalid", "displacement outside [0, span]");
            t = displace(f.figure, r.offset);
            rep.relation = "displacement " + std::to_string(r.offset);
            break;
        case RhythmKind::Dotted:
            t = dottedPairs(f.figure);
            rep.relation = "dotted";
            break;
        case RhythmKind::Augment:
            t = augmentRational(f.figure, r.p, r.q);
            rep.relation = "augment " + std::to_string(r.p) + "/" + std::to_string(r.q);
            break;
        case RhythmKind::Diminish:
            t = diminishRational(f.figure, r.p, r.q);
            rep.relation = "diminish " + std::to_string(r.p) + "/" + std::to_string(r.q);
            break;
        case RhythmKind::Rotate:
            t = rotateRhythm(f.figure, r.k);
            rep.relation = "rotate " + std::to_string(r.k);
            break;
    }
    if (!t) return mapTransformError(t.error()).error();
    Figure out = t.value();
    for (const auto& n : out.notes) {
        if (n.onset + n.duration > f.figure.span)
            return Dev::fail("motif.overrun", "a note would end at " + std::to_string(n.onset + n.duration) + ", past the span " +
                                                  std::to_string(f.figure.span));
        if (n.duration < kMinFigureNote) return Dev::fail("motif.invalid", "a note would be shorter than 30 ticks");
    }
    out.span = f.figure.span;
    std::vector<Note> notes(f.figure.notes.size());
    std::vector<bool> seen(f.figure.notes.size(), false);
    for (const auto& n : out.notes) {
        const auto i = static_cast<std::size_t>(n.degree);  // the source index (degree = index)
        if (i >= notes.size() || seen[i]) return Dev::fail("motif.invalid", "the relation changed the note set");
        seen[i] = true;
        notes[i] = noteAt(f.begin + n.onset, n.duration, f.pitches[i], n.velocity);
    }
    // Expected onsets measured independently of the transform where the relation defines them.
    const auto& src = f.figure.notes;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        RelationPair p = pairOf(f, i, notes[i]);
        bool timeOk = true;
        const Tick so = src[i].onset, ro = notes[i].start - f.begin;
        if (r.kind == RhythmKind::Displacement) timeOk = ro == (so + r.offset) % f.figure.span;
        else if (r.kind == RhythmKind::Augment || r.kind == RhythmKind::Diminish) timeOk = ro * r.q == so * r.p && notes[i].duration * r.q == src[i].duration * r.p;
        else if (r.kind == RhythmKind::Dotted) timeOk = ro >= so && notes[i].duration > 0;
        p.holds = timeOk && p.resultPitch == p.sourcePitch && notes[i].start + notes[i].duration <= f.begin + f.figure.span;
        rep.pairs.push_back(p);
    }
    std::vector<Note> sorted = notes;
    std::stable_sort(sorted.begin(), sorted.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    finish(rep);
    return std::pair{std::move(sorted), std::move(rep)};
}

analysis::Finding landingFinding(const Composition& c, StableId track, const Note& last, const EndingSpec& e) {
    analysis::Finding fd;
    fd.code = "motif.landing";
    fd.evidence = "notes";
    const KeySignature k = keyAt(c, last.start);
    const auto [step, chrom] = stepOf(last.pitch, k);
    const int m = static_cast<int>(intervalsOf(k).size());
    const int degree = step - floorDiv(step, m) * m + 1;
    fd.actual = chrom == 0 ? "degree " + std::to_string(degree) : "chromatic";
    fd.location = analysis::locateNotes(c, trackIndexOf(c, track), {last.id}, last.start, last.start + std::max<Tick>(1, last.duration));
    if (!e.landing) {
        fd.severity = analysis::FindingSeverity::Advisory;
        fd.status = analysis::FindingStatus::NotStated;
        fd.requested = "open";
        fd.message = "open ending; the last note is " + fd.actual + " at " + analysis::locationText(fd.location);
        return fd;
    }
    fd.severity = e.hard ? analysis::FindingSeverity::Hard : analysis::FindingSeverity::Advisory;
    fd.requested = "degree " + std::to_string(*e.landing);
    const bool met = chrom == 0 && degree == *e.landing;
    fd.status = met ? analysis::FindingStatus::Met : (e.hard ? analysis::FindingStatus::Violated : analysis::FindingStatus::Ambiguous);
    fd.message = "the last note is " + fd.actual + " (requested " + fd.requested + ") at " + analysis::locationText(fd.location);
    return fd;
}

Dev alternateEnding(const Composition& c, const NoteFigure& f, const EndingSpec& e) {
    if (e.beats < 1) return Dev::fail("motif.invalid", "an ending needs at least one beat");
    if (e.landing && (*e.landing < 1 || *e.landing > 7)) return Dev::fail("motif.invalid", "the landing degree must be 1..7");
    const Tick end = f.begin + f.figure.span;
    const Tick beat = c.timeMap.ticksPerBeat(c.timeMap.tickToBar(std::max<Tick>(0, end - 1)).bar);
    const Tick cut = end - e.beats * beat;
    std::vector<std::size_t> finals;
    for (std::size_t i = 0; i < f.figure.notes.size(); ++i)
        if (f.begin + f.figure.notes[i].onset >= cut) finals.push_back(i);
    if (finals.empty()) return Dev::fail("motif.invalid", "no note starts in the final " + std::to_string(e.beats) + " beats");
    for (std::size_t i : finals)
        if (f.figure.notes[i].locked) return Dev::fail("motif.locked", "a locked note lies in the final beats");
    for (std::size_t i : finals)
        if (intervalsOf(f.keys[i]).size() != 7) return Dev::fail("motif.invalid", "the ending needs a seven-note key");
    if (e.landing) {
        const Tick landingTick = f.begin + f.figure.notes[finals.back()].onset;
        if (auto st = checkLandingConflict(c, f.track, landingTick, *e.landing, e.hard); !st) return st.error();
    }
    std::vector<Note> out;
    RelationReport rep;
    rep.relation = e.landing ? "ending land " + std::to_string(*e.landing) : "ending open";
    if (!e.landing) {
        for (std::size_t i : finals)
            out.push_back(noteAt(f.begin + f.figure.notes[i].onset, f.figure.notes[i].duration,
                                 pitchOfStep(f.scaleDegrees[i] + 1, 0, f.keys[i]), f.figure.notes[i].velocity));
    } else {
        const std::size_t first = finals.front();
        const KeySignature k = f.keys[finals.back()];
        // The last retained note (or the first final note's own pitch when none is retained).
        int prevPitch = first > 0 ? f.pitches[first - 1] : f.pitches[first];
        int r = stepOf(prevPitch, k).first;
        auto nearestLanding = [&](int fromPitch) {
            int best = -1;
            for (int oct = -1; oct <= 11; ++oct) {
                const int p = pitchOfStep(oct * 7 + (*e.landing - 1), 0, k);
                if (p < 0 || p > 127) continue;
                if (best < 0 || std::abs(p - fromPitch) < std::abs(best - fromPitch)) best = p;  // ties: lower (found first)
            }
            return best;
        };
        const int target = stepOf(nearestLanding(prevPitch), k).first;
        const int sgnT = target > r ? 1 : target < r ? -1 : 0;
        const int dist = std::abs(target - r);
        for (std::size_t j = 0; j < finals.size(); ++j) {
            const auto& fn = f.figure.notes[finals[j]];
            int pitch;
            if (j + 1 < finals.size()) {
                pitch = pitchOfStep(r + sgnT * std::min(static_cast<int>(j) + 1, dist), 0, k);
            } else {
                const int before = j > 0 ? out.back().pitch : prevPitch;
                pitch = nearestLanding(before);
            }
            out.push_back(noteAt(f.begin + fn.onset, fn.duration, pitch, fn.velocity));
        }
    }
    for (std::size_t j = 0; j < finals.size(); ++j) {
        RelationPair p = pairOf(f, finals[j], out[j]);
        p.holds = p.timeOffset == 0 && p.resultDuration == p.sourceDuration;
        rep.pairs.push_back(p);
    }
    rep.landing = landingFinding(c, f.track, out.back(), e);
    finish(rep);
    if (e.landing && rep.landing->status != analysis::FindingStatus::Met) rep.holds = false;
    return std::pair{std::move(out), std::move(rep)};
}

Result<edit::ScopedProposal> placeDevelopment(const Composition& base, std::string baseToken, StableId track,
                                              std::vector<Note> notes, edit::RegenScope scope,
                                              std::vector<StableId> extraProtected) {
    using R = Result<edit::ScopedProposal>;
    if (scope.begin < 0 || scope.end <= scope.begin) return R::fail("regen.bad_region", "the target range must satisfy 0 <= begin < end");
    const int ti = trackIndexOf(base, track);
    if (ti < 0) return R::fail("regen.no_track", "unknown track");
    const Track& bt = base.tracks[static_cast<std::size_t>(ti)];
    if (bt.locked) return R::fail("regen.locked", "track '" + bt.name + "' is locked");
    auto locks = regionLocksOf(base);
    if (!locks) return R::fail("regen.locked", "the song's region locks cannot be read (" + locks.error().message + "); nothing was written");
    const auto sections = lockedSectionRegions(base);
    auto protectedNote = [&](const Note& n) {
        if (n.locked || std::find(extraProtected.begin(), extraProtected.end(), n.id) != extraProtected.end()) return true;
        for (const auto& l : locks.value())
            if ((l.kinds & kRegionNotes) && regionLockCovers(l, track) && noteSoundsIn(n, l)) return true;
        for (const auto& l : sections)
            if (noteSoundsIn(n, l)) return true;
        return false;
    };
    Composition result = base;
    Track& t = result.tracks[static_cast<std::size_t>(ti)];
    const OwnedBars bars = ownedBars(base, scope.begin, scope.end);  // MG-5404: the early first note of the next bar stays
    std::erase_if(t.notes, [&](const Note& n) { return bars.contains(n) && !protectedNote(n); });
    fitBesideKept(notes, t.notes, bars);
    for (auto& n : notes) {
        n.id = result.allocateId();
        t.notes.push_back(n);
    }
    t.sortEvents();
    scope.tracks = {track};
    return edit::makeScopedProposal(base, std::move(baseToken), std::move(result), std::move(scope), std::move(extraProtected));
}

Status checkLandingConflict(const Composition& c, StableId track, Tick landingTick, int landingDegree, bool hard) {
    (void)track;
    if (!hard) return okStatus();
    const ChordEvent* chord = nullptr;
    for (const auto& ch : c.chords)
        if (ch.start <= landingTick && landingTick < ch.start + ch.duration) chord = &ch;
    if (!chord) return okStatus();
    bool locked = chord->locked;
    if (!locked) {
        auto locks = regionLocksOf(c);
        if (!locks) return Status::fail("motif.conflict", "the song's region locks cannot be read (" + locks.error().message + ")");
        for (const auto& l : locks.value())
            if ((l.kinds & kRegionChords) && l.start <= chord->start && chord->start < l.end) locked = true;
    }
    if (!locked) return okStatus();
    const KeySignature k = keyAt(c, landingTick);
    const int pc = theory::pc(pitchOfStep(landingDegree - 1, 0, k));
    if (std::find(chord->pitchClasses.begin(), chord->pitchClasses.end(), pc) != chord->pitchClasses.end()) return okStatus();
    return Status::fail("motif.conflict", "landing degree " + std::to_string(landingDegree) + " at tick " + std::to_string(landingTick) +
                                              " is not a tone of the locked chord " + chord->symbol + " (from tick " +
                                              std::to_string(chord->start) + "); nothing was changed");
}

Result<AuditionPair> makeAuditionPair(const Composition& base, const NoteFigure& f, const std::vector<Note>& variation,
                                      std::uint64_t seed) {
    using R = Result<AuditionPair>;
    if (f.figure.notes.empty() || variation.empty()) return R::fail("motif.invalid", "an audition pair needs a source and a variation");
    auto song = [&](const std::vector<Note>& notes, Tick shift) {
        Composition s;
        s.title = "audition";
        s.timeMap = base.timeMap;
        s.key = base.key;
        Track t;
        t.id = s.allocateId();
        t.name = "Audition";
        t.role = TrackRole::Lead;
        t.channel = 0;
        t.program = 0;
        for (Note n : notes) {
            n.id = s.allocateId();
            n.start -= shift;
            n.locked = false;
            n.motifId.clear();
            t.notes.push_back(n);
        }
        t.sortEvents();
        s.tracks = {t};
        return s;
    };
    std::vector<Note> repetition;
    for (std::size_t i = 0; i < f.figure.notes.size(); ++i)
        repetition.push_back(noteAt(f.begin + f.figure.notes[i].onset, f.figure.notes[i].duration, f.pitches[i], f.figure.notes[i].velocity));
    Tick shiftV = variation.front().start;
    for (const auto& n : variation) shiftV = std::min(shiftV, n.start);
    // The variation is placed relative to the same figure start when it lies inside the source range.
    if (shiftV >= f.begin && shiftV < f.begin + f.figure.span) shiftV = f.begin;
    Composition rep = song(repetition, f.begin), var = song(variation, shiftV);
    Tick length = f.figure.span;
    for (const Composition* x : {&rep, &var})
        for (const auto& n : x->tracks[0].notes) length = std::max(length, n.start + n.duration);
    // Equal file length: one section to the first bar line at or after the longer of the two.
    int bars = 1;
    while (base.timeMap.barToTick(bars) < length && bars < 100000) ++bars;
    length = base.timeMap.barToTick(bars);
    for (Composition* x : {&rep, &var}) x->sections = {{"audition", "custom", 0, bars, 0.5, 0.5, false}};
    std::uint64_t z = seed + 0x9E3779B97F4A7C15ull;  // splitmix64
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    AuditionPair p;
    p.seed = seed;
    p.lengthTicks = length;
    p.order = (z & 1) ? "variation_first" : "repetition_first";
    p.a = p.order == "repetition_first" ? rep : var;
    p.b = p.order == "repetition_first" ? var : rep;
    return p;
}

std::string relationReportText(const RelationReport& r) {
    std::string o = "relation: " + r.relation + "\n";
    for (const auto& p : r.pairs)
        o += std::to_string(p.sourceOnset) + " " + std::to_string(p.sourceDuration) + " " + std::to_string(p.sourcePitch) + " -> " +
             std::to_string(p.resultOnset) + " " + std::to_string(p.resultDuration) + " " + std::to_string(p.resultPitch) +
             " interval " + std::to_string(p.interval) + " offset " + std::to_string(p.timeOffset) + (p.holds ? " holds" : " fails") +
             (p.note.empty() ? "" : " " + p.note) + "\n";
    o += std::string("holds: ") + (r.holds ? "yes" : "no") + "\n";
    if (r.octaveShift != 0) o += "octave_shift: " + std::to_string(r.octaveShift) + "\n";
    if (r.landing)
        o += "landing: " + analysis::findingStatusName(r.landing->status) + " " + analysis::findingSeverityName(r.landing->severity) +
             " requested " + r.landing->requested + " actual " + r.landing->actual + " at " + analysis::locationText(r.landing->location) + "\n";
    for (const auto& w : r.warnings) o += "warning: " + w + "\n";
    return o;
}


Result<AnswerProposal> answerProposal(const Composition& c, std::string baseToken, const AnswerRequest& r) {
    using R = Result<AnswerProposal>;
    const int ti = trackIndexOf(c, r.track);
    if (ti < 0) return R::fail("motif.invalid", "the song has no part with id " + std::to_string(r.track));
    const Track& t = c.tracks[static_cast<std::size_t>(ti)];
    const int length = r.endBar - r.startBar;
    if (r.startBar < 0 || length <= 0 || length > 100000 || r.atBar < 0 || r.atBar > 100000)
        return R::fail("motif.invalid", "the source bars must satisfy 0 <= start bar < end bar and the answer bar must be 0 or more");
    auto bars = [&](int first) { return length == 1 ? "bar " + std::to_string(first + 1) : "bars " + std::to_string(first + 1) + "-" + std::to_string(first + length); };
    const std::string sourceBars = bars(r.startBar), answerBars = bars(r.atBar);
    if (r.atBar < r.endBar && r.startBar < r.atBar + length)
        return R::fail("motif.invalid", "the answer (" + answerBars + ") would overlap the source (" + sourceBars + ") of part '" + t.name + "'");
    const Tick begin = c.timeMap.barToTick(r.startBar), end = c.timeMap.barToTick(r.endBar);
    const Tick at = c.timeMap.barToTick(r.atBar), atEnd = c.timeMap.barToTick(r.atBar + length);
    if (std::none_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= begin && n.start < end; }))
        return R::fail("motif.empty", "no note of part '" + t.name + "' starts in " + sourceBars + ", so there is nothing to answer");
    if (t.locked) return R::fail("motif.locked", "part '" + t.name + "' is locked");
    auto locks = regionLocksOf(c);
    if (!locks) return R::fail("motif.locked", "the song's region locks cannot be read (" + locks.error().message + ")");
    const RegionLock span{"answer", at, atEnd, {}, kRegionNotes, "answer", "range", "all"};
    for (const auto& n : t.notes)
        if (n.locked && noteSoundsIn(n, span))
            return R::fail("motif.locked", "part '" + t.name + "' has a locked note in " + answerBars + " (pitch " + std::to_string(n.pitch) +
                                               " at tick " + std::to_string(n.start) + ")");
    for (const auto& l : locks.value())
        if ((l.kinds & kRegionNotes) && regionLockCovers(l, r.track) && l.start < atEnd && at < l.end)
            return R::fail("motif.locked", "region lock " + l.id + " covers part '" + t.name + "' in " + answerBars + " (reason: " + l.reason + ")");
    for (const auto& l : lockedSectionRegions(c))
        if (l.start < atEnd && at < l.end)
            return R::fail("motif.locked", "the locked section " + l.reason + " covers " + answerBars);
    SourceSelection sel;
    sel.track = r.track;
    sel.begin = begin;
    sel.end = end;
    auto figure = figureFromNotes(c, sel);
    if (!figure) return figure.error();
    AnswerSpec spec;
    spec.targetBegin = at;
    spec.mode = r.mode;
    spec.semitones = r.semitones;
    spec.steps = r.steps;
    spec.allowOctave = r.allowOctave;
    auto made = answer(c, figure.value(), spec);
    if (!made) return made.error();
    AnswerProposal out;
    out.notes = static_cast<int>(made->first.size());
    out.report = made->second;
    out.reportText = relationReportText(out.report);
    edit::RegenScope scope;
    scope.tracks = {r.track};
    scope.begin = at;
    scope.end = atEnd;
    auto placed = placeDevelopment(c, std::move(baseToken), r.track, std::move(made->first), scope);
    if (!placed) return placed.error();
    out.proposal = std::move(placed.value());
    return out;
}

}  // namespace mg::gen::motif
