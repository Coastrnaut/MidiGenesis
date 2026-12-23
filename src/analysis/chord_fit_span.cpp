// MG-2039: duration-aware chord fit. See include/midigenesis/analysis/chord_fit_span.h.
#include "midigenesis/analysis/chord_fit_span.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "chord_fit_rules.h"
#include "metric_families.h"
#include "midigenesis/analysis/non_chord_class.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace detail {

// The onset reading's chord at t (metric_song.cpp chordAt): stable start order, last chord with start <= t < end.
const ChordEvent* chordAtTick(const std::vector<const ChordEvent*>& chords, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const ChordEvent* ch : chords) {
        if (ch->start > t) break;
        if (t < ch->start + ch->duration) cur = ch;
    }
    return cur;
}

// The onset reading's chord-tone rule (metric_song.cpp chordTone).
bool isChordTone(const ChordEvent& ch, const std::vector<int>& tensions, int pitch) {
    const int p = theory::pc(pitch);
    if (std::any_of(ch.pitchClasses.begin(), ch.pitchClasses.end(), [&](int x) { return theory::pc(x) == p; })) return true;
    return std::any_of(tensions.begin(), tensions.end(), [&](int t) { return theory::pc(ch.root + t) == p; });
}

std::vector<const ChordEvent*> chordsByStart(const Composition& c) {
    std::vector<const ChordEvent*> chords;
    for (const auto& ch : c.chords) chords.push_back(&ch);
    std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    return chords;
}

}  // namespace detail

namespace {

using detail::chordAtTick;
using detail::chordsByStart;
using detail::isChordTone;

// The tracks both readings judge.
bool isJudged(const Track& t) { return detail::isPitched(t) && t.channel != kPercussionChannel && !t.notes.empty(); }

// The parts of one track's notes: the one walk behind the totals and the listed segments (MG-3375).
std::vector<ChordFitSegment> walkTrack(const Composition& c, const std::vector<const ChordEvent*>& chords, const Track& t,
                                       const std::vector<int>& tensions) {
    std::vector<ChordFitSegment> out;
    for (std::size_t ni = 0; ni < t.notes.size(); ++ni) {
        const Note& n = t.notes[ni];
        if (n.duration <= 0) continue;
        const Tick a = n.start, b = n.start + n.duration;
        // Cut points: the note's ends and every chord start or end strictly inside the note; one chord holds
        // between consecutive cuts because no chord event begins or ends there.
        std::vector<Tick> cuts = {a, b};
        for (const ChordEvent* ch : chords) {
            for (const Tick x : {ch->start, ch->start + ch->duration})
                if (x > a && x < b) cuts.push_back(x);
        }
        std::stable_sort(cuts.begin(), cuts.end());
        cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
        for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
            ChordFitSegment seg;
            seg.note = ni;
            seg.pitch = n.pitch;
            seg.start = cuts[i];
            seg.end = cuts[i + 1];
            if (const ChordEvent* ch = chordAtTick(chords, cuts[i])) {
                seg.chord = static_cast<std::size_t>(ch - c.chords.data());
                seg.chordTone = isChordTone(*ch, tensions, n.pitch);
            }
            out.push_back(seg);
        }
    }
    return out;
}

double round6(double v) { return std::round(v * 1e6) / 1e6; }

Json tickJson(Tick t) { return Json(static_cast<std::int64_t>(t)); }

// MG-3380: how many parts of a track fall into each class, zeros included.
Json classCounts(const std::vector<std::optional<NonChordPart>>& parts) {
    Json o = Json::object();
    for (const NonChordClass k : kNonChordClasses)
        o[nonChordClassName(k)] = Json(static_cast<std::int64_t>(std::count_if(parts.begin(), parts.end(), [&](const auto& p) { return p && p->kind == k; })));
    return o;
}

// MG-3380: the class of one part, why, and the note it resolves to.
void addClass(Json& segment, const NonChordPart& p, const std::vector<Note>& notes) {
    segment["class"] = nonChordClassName(p.kind);
    segment["reason"] = p.reason;
    segment["flag"] = p.kind == NonChordClass::Unexplained ? "flagged" : "advisory";
    if (p.resolvesTo) {
        const Note& n = notes[*p.resolvesTo];
        segment["resolves_to"] = Json(JsonObject{{"pitch", Json(n.pitch)}, {"start", tickJson(n.start)}});
    }
}

}  // namespace

std::vector<SpanChordFit> spanChordFitByTrack(const Composition& c, const HarmonicSettings& s) {
    const auto chords = chordsByStart(c);
    std::vector<SpanChordFit> out;
    for (const auto& t : c.tracks) {
        if (!isJudged(t)) continue;
        SpanChordFit r;
        r.track = t.name;
        r.role = roleName(t.role);
        r.notes = t.notes.size();
        for (const ChordFitSegment& seg : walkTrack(c, chords, t, s.tensions)) {
            const std::int64_t len = seg.end - seg.start;
            if (!seg.chord) {
                r.uncoveredTicks += len;
                continue;
            }
            r.coveredTicks += len;
            if (seg.chordTone) r.chordToneTicks += len;
        }
        if (r.coveredTicks > 0) r.share = static_cast<double>(r.chordToneTicks) / static_cast<double>(r.coveredTicks);
        out.push_back(std::move(r));
    }
    return out;
}

std::vector<TrackSegments> spanChordFitSegments(const Composition& c, const HarmonicSettings& s) {
    const auto chords = chordsByStart(c);
    std::vector<TrackSegments> out;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (!isJudged(t)) continue;
        TrackSegments r;
        r.track = t.name;
        r.trackIndex = ti;
        r.segments = walkTrack(c, chords, t, s.tensions);
        std::size_t covered = 0, tones = 0;
        for (const ChordFitSegment& seg : r.segments) {
            if (!seg.chord) continue;
            ++covered;
            if (seg.chordTone) ++tones;
        }
        if (covered > 0) r.countShare = static_cast<double>(tones) / static_cast<double>(covered);
        out.push_back(std::move(r));
    }
    return out;
}

void addChordFitSegments(Json& report, const Composition& score) {
    Json& fit = report["chord_fit"];
    JsonArray& rows = fit["tracks"].mutArray();  // the instrument lists the same tracks in the same order
    JsonArray list;
    const HarmonicSettings settings = harmonicSettingsFrom(score);
    const auto tracks = spanChordFitSegments(score, settings);
    for (std::size_t i = 0; i < tracks.size() && i < rows.size(); ++i) {
        const TrackSegments& t = tracks[i];
        const Json trackIndex(static_cast<std::int64_t>(t.trackIndex));
        rows[i]["track_index"] = trackIndex;
        rows[i]["span_chord_tone_count"] = t.countShare ? Json(round6(*t.countShare)) : Json();
        const auto classes = classifyNonChordParts(score, t, settings);  // MG-3380
        rows[i]["non_chord"] = t.countShare ? classCounts(classes) : Json();
        rows[i]["flagged"] = t.countShare ? rows[i]["non_chord"]["unexplained"] : Json();
        if (score.chords.empty()) continue;  // no chord map: nothing to cut at and nothing to judge against
        const std::vector<Note>& notes = score.tracks[t.trackIndex].notes;
        for (std::size_t k = 0; k < t.segments.size(); ++k) {
            const ChordFitSegment& seg = t.segments[k];
            Json o = Json::object();
            o["track"] = t.track;
            o["track_index"] = trackIndex;
            o["note"] = Json(static_cast<std::int64_t>(seg.note));
            o["pitch"] = seg.pitch;
            o["start"] = tickJson(seg.start);
            o["end"] = tickJson(seg.end);
            o["ticks"] = tickJson(seg.end - seg.start);
            if (seg.chord) {
                const ChordEvent& ch = score.chords[*seg.chord];
                o["chord"] = Json(JsonObject{{"symbol", Json(ch.symbol)}, {"start", tickJson(ch.start)}});
                o["chord_tone"] = Json(seg.chordTone);
            } else {
                o["chord"] = Json();
                o["chord_tone"] = Json();
            }
            if (classes[k]) addClass(o, *classes[k], notes);
            list.push_back(std::move(o));
        }
    }
    fit["segments"] = Json(std::move(list));
}

std::string chordFitSegmentsText(const Json& report) {
    std::string s = "outcome " + report["outcome"].asString();
    std::string failed;
    for (const Json& f : report["failed_fields"].asArray()) failed += (failed.empty() ? ": " : ", ") + f.asString();
    s += failed + "\n";
    const Json& fit = report["chord_fit"];
    std::map<std::int64_t, std::size_t> count;  // segments per track_index
    for (const Json& seg : fit["segments"].asArray()) ++count[seg["track_index"].asInt()];
    for (const Json& t : fit["tracks"].asArray()) {
        s += t["track"].asString() + ": segments " + std::to_string(count[t["track_index"].asInt()]);
        if (t.contains("reason")) s += ", not judged (" + t["reason"].asString() + ")";
        else if (t["span_chord_tone_count"].isNull()) s += ", not judged (no chord sounds under it)";
        else s += ", chord tones by count " + t["span_chord_tone_count"].dump() + ", by time " + t["span_chord_tone_time"].dump() +
                  ", flagged " + t["flagged"].dump();
        s += "\n";
    }
    return s;
}

}  // namespace mg::analysis
