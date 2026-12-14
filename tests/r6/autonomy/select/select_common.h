#pragma once
// Shared pool builders for the MG-764 archive selection tests: candidates realised from the frozen plan item 004 songs, a
// near-identical copy (one velocity changed, so a new revision but the same notes), a transposed copy, a candidate with
// no notes (unknown fingerprint) and a looping exploit whose bars repeat the song's first two bars verbatim. Hard-check
// outcomes are set by hand (`setChecks`) so a pool can plant any feasibility order. Offline, 0 USD.
#include <random>

#include "../loop/auto_loop_common.h"
#include "midigenesis/evolution/campaign_guards.h"
#include "midigenesis/orchestration/autonomy_select.h"

namespace autoselect {
using namespace autoloop;

// `total` hard checks of which the first `satisfied` hold; the others miss by `distance` each.
inline void setChecks(LoopEvaluation& e, int satisfied, int total, double distance = 1.0) {
    e.checks.clear();
    for (int k = 0; k < total; ++k) {
        LoopCheck c;
        c.id = "planted." + std::to_string(k / 10) + std::to_string(k % 10);
        c.family = "located";
        c.satisfied = k < satisfied;
        c.distance = c.satisfied ? 0.0 : distance;
        e.checks.push_back(c);
    }
    e.satisfiedHard = satisfied;
    e.hardTotal = total;
    e.failedDistance = (total - satisfied) * distance;
}

inline void rehash(LoopCandidate& c) {
    c.evaluation.revision = mgl::revisionOf(c.project);
    const auto rec = evo::exactRecurrence(c.project.score);
    c.evaluation.recurrenceKnown = rec.known;
    c.evaluation.recurrence = rec.value;
}

// The frozen song realised at `seed`, with hand-set checks.
inline std::optional<LoopCandidate> realise(const FrozenSong& s, std::uint64_t seed, int satisfied, int total, double distance = 1.0) {
    auto parsed = mgl::parseText(s.text);
    if (!parsed.ok()) return std::nullopt;
    mgl::CompileOptions co;
    co.seed = seed;
    auto r = mgl::compile(*parsed.document, co);
    if (!r.ok()) return std::nullopt;
    LoopCandidate c{mgl::Project{*parsed.document, *r.composition}, {}, "offline", seed};
    rehash(c);
    setChecks(c.evaluation, satisfied, total, distance);
    return c;
}

inline bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

// Same notes, one velocity changed: a new revision, an identical fingerprint.
inline LoopCandidate nearCopy(const LoopCandidate& c, int satisfied, int total) {
    LoopCandidate d = c;
    for (auto& t : d.project.score.tracks)
        if (!t.notes.empty()) {
            t.notes.front().velocity = t.notes.front().velocity > 60 ? t.notes.front().velocity - 1 : t.notes.front().velocity + 1;
            break;
        }
    rehash(d);
    setChecks(d.evaluation, satisfied, total);
    return d;
}

inline LoopCandidate transposed(const LoopCandidate& c, int semitones, int satisfied, int total) {
    LoopCandidate d = c;
    for (auto& t : d.project.score.tracks)
        if (pitched(t))
            for (auto& n : t.notes) n.pitch = std::clamp(n.pitch + semitones, 0, 127);
    rehash(d);
    setChecks(d.evaluation, satisfied, total);
    return d;
}

inline LoopCandidate noNotes(const LoopCandidate& c, int satisfied, int total) {
    LoopCandidate d = c;
    for (auto& t : d.project.score.tracks) t.notes.clear();
    rehash(d);
    setChecks(d.evaluation, satisfied, total);
    return d;
}

// Every bar repeats the song's first two bars verbatim (all tracks) up to the song's end.
inline std::optional<LoopCandidate> loopingExploit(const LoopCandidate& c, int total) {
    auto tl = mgl::buildTimeline(c.project.plan);
    if (!tl.ok()) return std::nullopt;
    auto a = tl.timeline->barStart(1), b = tl.timeline->barStart(3);
    if (!a.ok() || !b.ok() || b.value() <= a.value()) return std::nullopt;
    const Tick from = a.value(), len = b.value() - a.value(), end = c.project.score.endTick();
    LoopCandidate d = c;
    for (auto& t : d.project.score.tracks) {
        std::vector<Note> window;
        for (const auto& n : t.notes)
            if (n.start >= from && n.start < from + len) window.push_back(n);
        t.notes.clear();
        for (Tick off = 0; from + off < end; off += len)
            for (Note n : window) {
                n.start += off;
                if (n.start >= end) continue;
                n.id = d.project.score.allocateId();
                t.notes.push_back(n);
            }
    }
    rehash(d);
    setChecks(d.evaluation, total, total);  // planted: every hard check met
    return d;
}

inline double similarity(const LoopCandidate& a, const LoopCandidate& b) {
    const auto cmp = analysis::compareFingerprints(analysis::invariantFingerprint(a.project.score, 4, analysis::FingerprintVoices::All),
                                                   analysis::invariantFingerprint(b.project.score, 4, analysis::FingerprintVoices::All));
    return cmp.known ? cmp.similarity : -1.0;
}

inline std::vector<std::string> keptRevisions(const ArchiveReport& r) {
    std::vector<std::string> out;
    for (const auto& e : r.entries) out.push_back(e.revision);
    return out;
}

inline std::string rejectionOf(const ArchiveReport& r, const std::string& revision) {
    for (const auto& x : r.rejected)
        if (x.revision == revision) return x.code;
    return {};
}

}  // namespace autoselect
