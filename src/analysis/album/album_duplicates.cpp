// MG-746 (R6-102): album near-duplicate guard with the intended-reuse exemption. Queries only the shared detector
// library: the MG-703 album motif map (bible-motif uses to mask), MG-687 voice lines (the notes of a use), the MG-743
// representations (every set and comparison) and the MG-669 near-literal screen (reference detector). This file adds
// the mask, the track spans, the provisional thresholds and the report. Contract:
// specs/746-mg-746-album-near-duplicate-guard-with-intended-reuse-e/contracts/album-duplicates.md.
#include "midigenesis/analysis/album_duplicates.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <set>
#include <tuple>

#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/analysis/originality_screen.h"

namespace mg::analysis {

namespace {

constexpr std::array<SimRepr, 3> kReprs = {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset};

constexpr const char* kStatement =
    "A similarity measurement over the shared detector library, with declared bible-motif uses masked. Not a judgement "
    "of originality, copyright or merit.";

double round6(double v) { return std::round(v * 1e6) / 1e6; }

bool pitchedTrack(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}

struct Span {
    std::string label;
    int bar = 1, barLast = 1;  // 1-based, inclusive
    Tick start = 0, end = 0;
};

// Declared sections, else consecutive spans of kDupSpanBars bars over the song.
std::vector<Span> spansOf(const Composition& c) {
    std::vector<Span> out;
    if (!c.sections.empty()) {
        for (const auto& s : c.sections) {
            if (s.bars <= 0) continue;
            Span sp;
            sp.label = !s.label.empty() ? s.label : s.type;
            sp.bar = s.startBar + 1;
            sp.barLast = s.startBar + s.bars;
            sp.start = c.timeMap.barToTick(s.startBar);
            sp.end = c.timeMap.barToTick(s.startBar + s.bars);
            out.push_back(sp);
        }
        return out;
    }
    const Tick end = c.endTick();
    if (end <= 0) return out;
    const int bars = c.timeMap.tickToBar(end - 1).bar + 1;
    for (int b = 0; b < bars; b += kDupSpanBars) {
        Span sp;
        sp.bar = b + 1;
        sp.barLast = std::min(bars, b + kDupSpanBars);
        sp.label = "bars " + std::to_string(sp.bar) + "-" + std::to_string(sp.barLast);
        sp.start = c.timeMap.barToTick(b);
        sp.end = c.timeMap.barToTick(sp.barLast);
        out.push_back(sp);
    }
    return out;
}

struct TrackSpan {
    std::string track;
    Span span;
    std::array<ReprSet, 3> sets;
};

Result<std::vector<TrackSpan>> trackSpans(const Composition& c) {
    std::vector<TrackSpan> out;
    const auto spans = spansOf(c);
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (!pitchedTrack(t) || t.notes.empty()) continue;
        for (const auto& sp : spans) {
            if (sp.end <= sp.start) continue;
            const bool any = std::any_of(t.notes.begin(), t.notes.end(),
                                         [&](const Note& n) { return n.start >= sp.start && n.start < sp.end; });
            if (!any) continue;
            TrackSpan ts;
            ts.track = t.name;
            ts.span = sp;
            for (std::size_t r = 0; r < kReprs.size(); ++r) {
                ReprSelection sel;
                sel.track = static_cast<int>(ti);
                sel.spanStart = sp.start;
                sel.spanEnd = sp.end;
                auto set = representation(c, kReprs[r], 0, sel);
                if (!set.ok()) return Result<std::vector<TrackSpan>>(set.error());
                ts.sets[r] = std::move(set).take();
            }
            out.push_back(std::move(ts));
        }
    }
    return out;
}

DupSpanRef spanRef(const TrackSpan& t) { return {t.track, t.span.label, t.span.bar, t.span.barLast}; }

// The sets of one song: whole, and per pitched track and span.
struct SongSets {
    std::array<ReprSet, 3> whole;
    std::vector<TrackSpan> spans;
};

Result<SongSets> songSets(const Composition& c) {
    SongSets out;
    for (std::size_t r = 0; r < kReprs.size(); ++r) {
        auto set = representation(c, kReprs[r]);
        if (!set.ok()) return Result<SongSets>(set.error());
        out.whole[r] = std::move(set).take();
    }
    auto ts = trackSpans(c);
    if (!ts.ok()) return Result<SongSets>(ts.error());
    out.spans = std::move(ts).take();
    return out;
}

// Fills the readings and the flags of `p` from the sets of its two songs.
Status comparePair(const SongSets& a, const SongSets& b, DupPair& p) {
    const auto& th = albumDupThresholds();
    for (std::size_t r = 0; r < kReprs.size(); ++r) {
        auto cmp = compareRepresentations(a.whole[r], b.whole[r]);
        if (!cmp.ok()) return cmp.error();
        p.whole.push_back(cmp.value());
        if (cmp->known && cmp->resemblance >= th[r].whole) {
            DupFlag f;
            f.kind = "whole";
            f.repr = kReprs[r];
            f.n = cmp->n;
            f.threshold = th[r].whole;
            f.value = cmp->resemblance;
            f.sizeA = cmp->sizeA;
            f.sizeB = cmp->sizeB;
            f.shared = cmp->shared;
            p.flags.push_back(f);
        }
    }
    for (std::size_t r = 0; r < kReprs.size(); ++r)
        for (const auto& sa : a.spans)
            for (const auto& sb : b.spans) {
                const ReprSet& A = sa.sets[r];
                const ReprSet& B = sb.sets[r];
                if (A.grams.size() < kDupMinSpanSet || B.grams.size() < kDupMinSpanSet) {
                    ++p.spansTooSmall;
                    continue;
                }
                auto cmp = compareRepresentations(A, B);
                if (!cmp.ok()) return cmp.error();
                ++p.spansCompared;
                const bool aInB = cmp->containmentAinB >= cmp->containmentBinA;
                const double v = aInB ? cmp->containmentAinB : cmp->containmentBinA;
                auto& mx = p.spanMax[r];
                if (!mx || v > *mx) mx = v;
                if (th[r].span && v >= *th[r].span) {
                    DupFlag f;
                    f.kind = "span";
                    f.repr = kReprs[r];
                    f.n = cmp->n;
                    f.threshold = *th[r].span;
                    f.value = v;
                    f.direction = aInB ? "a_in_b" : "b_in_a";
                    f.sizeA = cmp->sizeA;
                    f.sizeB = cmp->sizeB;
                    f.shared = cmp->shared;
                    f.spanA = spanRef(sa);
                    f.spanB = spanRef(sb);
                    p.flags.push_back(f);
                }
            }
    return okStatus();
}

// MG-4196: a pair resembling only in contour is worth a look; its verdict stays as stored before.
void setVerdict(DupPair& p) {
    p.verdict = p.flags.empty() ? "clear" : "flagged";
    const bool contourOnly = std::all_of(p.flags.begin(), p.flags.end(), [](const DupFlag& f) { return f.repr == SimRepr::Contour; });
    p.level = !p.flags.empty() && contourOnly ? "worth_a_look" : "";
}

// ---------------- MG-3338: reprise marks ----------------

// One side of a mark inside its song. `track` is -1 with a reason when the song does not hold the passage.
struct Passage {
    int track = -1;
    Tick start = 0, end = 0;
    std::string reason;
};

Passage passageIn(const Composition& song, const std::string& songId, const std::string& part, int bar, int barLast) {
    Passage p;
    int found = -1, count = 0;
    for (std::size_t i = 0; i < song.tracks.size(); ++i)
        if (song.tracks[i].name == part) {
            found = static_cast<int>(i);
            ++count;
        }
    if (count != 1) {
        p.reason = songId + (count == 0 ? " has no part named " : " has more than one part named ") + part;
        return p;
    }
    const auto& track = song.tracks[static_cast<std::size_t>(found)];
    if (!pitchedTrack(track)) {
        p.reason = songId + ": " + part + " is a drum part; drum parts are not compared";
        return p;
    }
    p.start = song.timeMap.barToTick(bar - 1);
    p.end = song.timeMap.barToTick(barLast);
    if (std::none_of(track.notes.begin(), track.notes.end(), [&](const Note& n) { return n.start >= p.start && n.start < p.end; })) {
        p.reason = songId + ": " + part + " has no notes in bars " + std::to_string(bar) + "-" + std::to_string(barLast);
        return p;
    }
    p.track = found;
    return p;
}

void takeOut(Composition& song, const Passage& p) {
    std::erase_if(song.tracks[static_cast<std::size_t>(p.track)].notes, [&](const Note& n) { return n.start >= p.start && n.start < p.end; });
}

bool sameSpan(const std::optional<DupSpanRef>& x, const std::optional<DupSpanRef>& y) {
    if (!x || !y) return !x && !y;
    return x->track == y->track && x->label == y->label && x->bar == y->bar && x->barLast == y->barLast;
}
bool sameFlag(const DupFlag& x, const DupFlag& y) {
    return x.kind == y.kind && x.repr == y.repr && sameSpan(x.spanA, y.spanA) && sameSpan(x.spanB, y.spanB);
}

bool fewGroups(const SongSets& s, const DupSpanRef& where, SimRepr repr) {
    const auto r = static_cast<std::size_t>(std::find(kReprs.begin(), kReprs.end(), repr) - kReprs.begin());
    for (const auto& t : s.spans)
        if (sameSpan(spanRef(t), where)) return t.sets[r].grams.size() < kDupMinSpanSet;
    return true;  // no note is left in the span
}

// One mark of a flagged pair whose two passages are in the songs; a is the pair's first song.
struct MarkInPair {
    std::size_t result = 0;  // index in the report's mark list
    bool turned = false;     // the mark's `from` is the pair's second song
    Passage a, b;
};

// The flags of `pair` that are gone once the passages of `marks` are taken out of the two songs.
Result<std::vector<CoveredFlag>> goneWithout(const Composition& songA, const Composition& songB, const DupPair& pair,
                                             const std::vector<const MarkInPair*>& marks) {
    using R = Result<std::vector<CoveredFlag>>;
    Composition a = songA, b = songB;
    for (const auto* m : marks) {
        takeOut(a, m->a);
        takeOut(b, m->b);
    }
    auto sa = songSets(a), sb = songSets(b);
    if (!sa.ok()) return R(sa.error());
    if (!sb.ok()) return R(sb.error());
    DupPair left;
    if (auto s = comparePair(sa.value(), sb.value(), left); !s.ok()) return R(s.error());
    std::vector<CoveredFlag> out;
    for (const auto& f : pair.flags) {
        if (std::any_of(left.flags.begin(), left.flags.end(), [&](const DupFlag& x) { return sameFlag(x, f); })) continue;
        CoveredFlag c;
        c.flag = f;
        c.fewGroupsLeft = f.spanA && f.spanB && (fewGroups(sa.value(), *f.spanA, f.repr) || fewGroups(sb.value(), *f.spanB, f.repr));
        out.push_back(std::move(c));
    }
    return out;
}

Result<std::vector<PassageReading>> comparePassages(const Composition& from, const Passage& pf, const Composition& to, const Passage& pt) {
    using R = Result<std::vector<PassageReading>>;
    std::vector<PassageReading> out;
    for (std::size_t r = 0; r < kReprs.size(); ++r) {
        auto x = representation(from, kReprs[r], 0, ReprSelection{pf.track, pf.start, pf.end});
        auto y = representation(to, kReprs[r], 0, ReprSelection{pt.track, pt.start, pt.end});
        if (!x.ok()) return R(x.error());
        if (!y.ok()) return R(y.error());
        PassageReading p;
        p.repr = kReprs[r];
        p.groupsFrom = x->grams.size();
        p.groupsTo = y->grams.size();
        p.limit = albumDupThresholds()[r].span.value_or(albumDupThresholds()[r].whole);
        if (p.groupsFrom >= kDupMinSpanSet && p.groupsTo >= kDupMinSpanSet) {
            auto cmp = compareRepresentations(x.value(), y.value());
            if (!cmp.ok()) return R(cmp.error());
            p.value = std::max(cmp->containmentAinB, cmp->containmentBinA);
        }
        out.push_back(p);
    }
    return out;
}

const PassageReading& readingOf(const RepriseMarkResult& m, SimRepr repr) {
    return *std::find_if(m.passages.begin(), m.passages.end(), [&](const PassageReading& p) { return p.repr == repr; });
}
bool passagesAgree(const RepriseMarkResult& m, SimRepr repr) {
    const auto& p = readingOf(m, repr);
    return p.value && *p.value >= p.limit;
}

// Status of the marks of one flagged pair; the covered flags leave the pair.
Status checkMarks(const Composition& songA, const Composition& songB, const std::vector<MarkInPair>& marks, DupPair& pair,
                  std::vector<RepriseMarkResult>& results) {
    std::vector<const MarkInPair*> agreeing;
    for (const auto& m : marks) {
        RepriseMarkResult& r = results[m.result];
        auto passages = m.turned ? comparePassages(songB, m.b, songA, m.a) : comparePassages(songA, m.a, songB, m.b);
        if (!passages.ok()) return passages.error();
        r.passages = std::move(passages).take();
        auto gone = goneWithout(songA, songB, pair, {&m});
        if (!gone.ok()) return gone.error();
        for (auto& c : gone.value())
            if (passagesAgree(r, c.flag.repr)) r.covered.push_back(c);
        // Which representations the answer rests on: those of the flags that went away, else those of the pair's flags.
        std::set<SimRepr> needed;
        for (const auto& c : gone.value()) needed.insert(c.flag.repr);
        if (needed.empty())
            for (const auto& f : pair.flags) needed.insert(f.repr);
        const bool agree = std::any_of(needed.begin(), needed.end(), [&](SimRepr x) { return passagesAgree(r, x); });
        const bool tooShort = std::all_of(needed.begin(), needed.end(), [&](SimRepr x) { return !readingOf(r, x).value; });
        if (agree) agreeing.push_back(&m);
        if (!r.covered.empty()) {
            r.status = "honoured";
        } else if (agree) {
            r.status = "not_covering";
            r.reason = "the passages share their material, but the flags are raised without them too";
        } else if (tooShort) {
            r.status = "too_short";
            r.reason = "a passage is too short to compare (fewer than " + std::to_string(kDupMinSpanSet) + " different groups)";
        } else {
            r.status = "not_in_notes";
            r.reason = "the two passages do not share their material";
        }
    }
    // Two passages may return in the same span: flags that go away only when all agreeing marks are taken out together.
    if (agreeing.size() > 1) {
        auto gone = goneWithout(songA, songB, pair, agreeing);
        if (!gone.ok()) return gone.error();
        for (auto& c : gone.value()) {
            const bool known = std::any_of(results.begin(), results.end(), [&](const RepriseMarkResult& r) {
                return std::any_of(r.covered.begin(), r.covered.end(), [&](const CoveredFlag& x) { return sameFlag(x.flag, c.flag); }) &&
                       std::any_of(marks.begin(), marks.end(), [&](const MarkInPair& m) { return &results[m.result] == &r; });
            });
            if (known || !std::all_of(agreeing.begin(), agreeing.end(),
                                      [&](const MarkInPair* m) { return passagesAgree(results[m->result], c.flag.repr); }))
                continue;
            c.withOtherMarks = true;
            for (const auto* m : agreeing) {
                results[m->result].covered.push_back(c);
                results[m->result].status = "honoured";
                results[m->result].reason.clear();
            }
        }
    }
    const DupPair before = pair;
    for (const auto& m : marks) {
        RepriseMarkResult& r = results[m.result];
        for (const auto& c : r.covered) std::erase_if(pair.flags, [&](const DupFlag& f) { return sameFlag(f, c.flag); });
        if (r.status != "not_in_notes") continue;
        for (const auto& f : before.flags)
            if (f.spanA && f.spanB) r.located.push_back(m.turned ? LocatedSpan{f.repr, *f.spanB, *f.spanA} : LocatedSpan{f.repr, *f.spanA, *f.spanB});
        if (r.located.empty()) r.reason += "; no flagged span";
    }
    setVerdict(pair);
    return okStatus();
}

Result<DupScreenSide> screenSide(const Composition& candidate, const Composition& reference, const std::string& label) {
    ScreenSource s;
    s.label = label;
    s.provenance = "original";
    s.lines = screenLinesOf(reference);
    s.ppq = reference.timeMap.ppq();  // MG-4009
    auto r = originalityScreenJson(candidate, {s});
    if (!r.ok()) return Result<DupScreenSide>(r.error());
    DupScreenSide side;
    side.outcome = r.value()["outcome"].asString();
    side.maxOverlap = r.value()["max_overlap"].asDouble();
    std::set<std::string> hits;
    for (const auto& m : r.value()["matches"].asArray())
        if (m["hit"].asBool() || m["run_hit"].asBool()) hits.insert(m["track"].asString());
    side.hitTracks.assign(hits.begin(), hits.end());
    return side;
}

}  // namespace

const std::vector<DupThreshold>& albumDupThresholds() {
    // Provisional (mg-746/1), measured on the frozen songs main-01..main-04 (core.r6_album_dup_guard; contract table):
    // each value is the 0.05-grid value nearest the midpoint between the largest unplanted value and the planted value
    // (span: the planted copies, all 1.0; whole: 1.0, the same song twice). Unplanted maxima, without the one
    // pre-existing near-copy (main-02 TUNE and main-03 VERSE_LINE share their interval sequence): whole interval
    // 0.075581, contour 0.116279, onset 0.324324; span interval 0.545455, contour 0.125. Onset spans raise no flag: the
    // generic accompaniment rhythms of unrelated songs reach 1.0 while a re-rhythmed copy reaches 0.79.
    static const std::vector<DupThreshold> t = {
        {SimRepr::Interval, 0.55, 0.75, ""},
        {SimRepr::Contour, 0.55, 0.55, ""},
        {SimRepr::Onset, 0.65, std::nullopt,
         "onset spans are measured, never flagged: accompaniment rhythms of unrelated frozen songs reach 1.0"},
    };
    return t;
}

Composition maskMotifOccurrences(const Composition& song, const std::vector<AlbumMotifOccurrence>& occurrences,
                                 const std::string& songId, const std::string& motif, std::vector<MaskedSpan>* masked) {
    Composition out = song;
    for (const auto& o : occurrences) {
        if (o.type == "fragmented") continue;
        if (o.trackIndex < 0 || o.trackIndex >= static_cast<int>(song.tracks.size())) continue;
        const Track& src = song.tracks[static_cast<std::size_t>(o.trackIndex)];
        Track& dst = out.tracks[static_cast<std::size_t>(o.trackIndex)];
        std::size_t removed = 0;
        for (const auto& line : voiceLines(src)) {
            if (line.label != o.voice) continue;
            for (const auto& n : line.notes) {
                if (n.start < o.startTick || n.start >= o.endTick) continue;
                auto it = std::find_if(dst.notes.begin(), dst.notes.end(),
                                       [&](const Note& x) { return x.start == n.start && x.pitch == n.pitch; });
                if (it != dst.notes.end()) {
                    dst.notes.erase(it);
                    ++removed;
                }
            }
        }
        if (masked) masked->push_back({songId, motif, o.track, o.voice, o.bar, o.barLast, removed});
    }
    return out;
}

namespace {

// MG-4196: the bent prime-form uses among the fragmented occurrences of `motif` (contract data-model.md). For each
// alignment of the fragment's first note with a motif note, the motif must lie in the occurrence's voice line with its
// rhythm (onsets and lengths relative to its first note), at least half of its notes at the transposition and every
// other note within kDupBentSemitones. The first alignment that holds removes those notes from `song`.
void maskBentUses(Composition& song, const std::vector<AlbumMotifOccurrence>& occurrences, const AlbumMotifInput& motif,
                  const std::string& songId, std::vector<MaskedSpan>* masked) {
    const std::vector<Note>& m = motif.notes;
    if (m.empty()) return;
    for (const auto& o : occurrences) {
        if (o.type != "fragmented" || o.form != MotifForm::Prime) continue;
        if (o.trackIndex < 0 || o.trackIndex >= static_cast<int>(song.tracks.size())) continue;
        Track& dst = song.tracks[static_cast<std::size_t>(o.trackIndex)];
        std::vector<Note> line;
        for (const auto& l : voiceLines(dst))
            if (l.label == o.voice) line = l.notes;
        if (line.empty()) continue;
        const auto noteAt = [&](Tick t) -> const Note* {
            auto it = std::lower_bound(line.begin(), line.end(), t, [](const Note& n, Tick x) { return n.start < x; });
            return it != line.end() && it->start == t ? &*it : nullptr;
        };
        for (std::size_t k = 0; k < m.size(); ++k) {
            const Tick s = o.startTick - (m[k].start - m[0].start);
            std::vector<const Note*> found;
            std::size_t exact = 0;
            bool holds = s >= 0;
            for (std::size_t i = 0; holds && i < m.size(); ++i) {
                const Note* n = noteAt(s + (m[i].start - m[0].start));
                const int d = n ? n->pitch - (m[i].pitch + o.semitones) : 0;
                holds = n && n->duration == m[i].duration && std::abs(d) <= kDupBentSemitones;
                if (holds) {
                    found.push_back(n);
                    exact += d == 0;
                }
            }
            if (!holds || 2 * exact < m.size()) continue;
            std::size_t removed = 0;
            Tick last = s;
            for (const Note* n : found) {
                last = std::max(last, n->start);
                auto it = std::find_if(dst.notes.begin(), dst.notes.end(),
                                       [&](const Note& x) { return x.start == n->start && x.pitch == n->pitch; });
                if (it != dst.notes.end()) {
                    dst.notes.erase(it);
                    ++removed;
                }
            }
            MaskedSpan span{songId, motif.name, o.track, o.voice, song.timeMap.tickToBar(s).bar + 1, song.timeMap.tickToBar(last).bar + 1,
                            removed};
            span.kind = "bent";
            if (masked) masked->push_back(std::move(span));
            break;
        }
    }
}

}  // namespace

Result<AlbumDupReport> albumDuplicates(const std::vector<AlbumSongInput>& songs,
                                       const std::vector<AlbumMotifInput>& bibleMotifs, const std::vector<RepriseMark>& marks) {
    AlbumDupReport rep;
    std::vector<std::size_t> measured;
    for (std::size_t i = 0; i < songs.size(); ++i) {
        if (songs[i].song)
            measured.push_back(i);
        else
            rep.notMeasured.push_back(songs[i].id);
    }

    // Mask: the whole uses of each declared bible motif (MG-703 map, no chance draws).
    std::vector<Composition> masked;
    for (const auto& s : songs) masked.push_back(s.song ? *s.song : Composition());
    if (!bibleMotifs.empty()) {
        AlbumMotifOptions opt;
        opt.chanceDraws = 0;
        auto map = albumMotifMap(songs, bibleMotifs, opt);
        if (!map.ok()) return Result<AlbumDupReport>(map.error());
        for (const auto& m : map->motifs) {
            rep.motifs.push_back({m.name, m.status, m.status == "searched" ? std::string() : m.coverage.reason});
            if (m.status != "searched") continue;
            for (std::size_t i = 0; i < m.cells.size() && i < songs.size(); ++i) {
                if (!songs[i].song || !m.cells[i].measured) continue;
                masked[i] = maskMotifOccurrences(masked[i], m.cells[i].occurrences, songs[i].id, m.name, &rep.masked);
                for (const auto& bm : bibleMotifs)  // MG-4196: then the bent prime-form uses of the same motif
                    if (bm.name == m.name) maskBentUses(masked[i], m.cells[i].occurrences, bm, songs[i].id, &rep.masked);
            }
        }
    }
    if (measured.size() < 2) {
        rep.verdict = "too_few_songs";
        for (const auto& m : marks) rep.repriseMarks.push_back({m, "unused", "fewer than two songs are made", {}, {}, {}});
        return rep;
    }

    // Sets per measured song: whole songs and track spans.
    std::vector<SongSets> sets(songs.size());
    for (std::size_t i : measured) {
        auto s = songSets(masked[i]);
        if (!s.ok()) return Result<AlbumDupReport>(s.error());
        sets[i] = std::move(s).take();
    }

    for (std::size_t x = 0; x < measured.size(); ++x)
        for (std::size_t y = x + 1; y < measured.size(); ++y) {
            const std::size_t ia = measured[x], ib = measured[y];
            DupPair p;
            p.a = songs[ia].id;
            p.b = songs[ib].id;
            if (auto s = comparePair(sets[ia], sets[ib], p); !s.ok()) return Result<AlbumDupReport>(s.error());
            auto ab = screenSide(*songs[ia].song, *songs[ib].song, p.b);
            if (!ab.ok()) return Result<AlbumDupReport>(ab.error());
            auto ba = screenSide(*songs[ib].song, *songs[ia].song, p.a);
            if (!ba.ok()) return Result<AlbumDupReport>(ba.error());
            p.screenAB = ab.value();
            p.screenBA = ba.value();
            setVerdict(p);
            rep.pairs.push_back(std::move(p));
        }
    // MG-3338: the marks, pair by pair, against the notes that were compared.
    const auto indexOf = [&](const std::string& id) {
        return static_cast<std::size_t>(std::find_if(songs.begin(), songs.end(), [&](const AlbumSongInput& s) { return s.id == id; }) - songs.begin());
    };
    std::vector<std::vector<MarkInPair>> perPair(rep.pairs.size());
    for (const auto& mark : marks) {
        RepriseMarkResult r;
        r.mark = mark;
        const std::size_t from = indexOf(mark.from), to = indexOf(mark.to);
        if (from == songs.size() || to == songs.size()) {
            r.status = "stale";
            r.reason = "the album has no track " + (from == songs.size() ? mark.from : mark.to);
        } else if (!songs[from].song || !songs[to].song) {
            r.status = "unused";
            r.reason = (songs[from].song ? mark.to : mark.from) + " has no song yet";
        } else {
            MarkInPair m;
            m.result = rep.repriseMarks.size();
            m.turned = from > to;
            Passage pf = passageIn(*songs[from].song, mark.from, mark.fromPart, mark.fromBar, mark.fromBarLast);
            Passage pt = passageIn(*songs[to].song, mark.to, mark.toPart, mark.toBar, mark.toBarLast);
            const auto pair = std::find_if(rep.pairs.begin(), rep.pairs.end(), [&](const DupPair& p) {
                return m.turned ? p.a == mark.to && p.b == mark.from : p.a == mark.from && p.b == mark.to;
            });
            if (pf.track < 0 || pt.track < 0) {
                r.status = "not_in_notes";
                r.reason = pf.track < 0 ? pf.reason : pt.reason;
            } else if (pair == rep.pairs.end() || pair->flags.empty()) {
                r.status = "unused";
                r.reason = "the pair has no flag";
            } else {
                m.a = m.turned ? pt : pf;
                m.b = m.turned ? pf : pt;
                perPair[static_cast<std::size_t>(pair - rep.pairs.begin())].push_back(m);
            }
        }
        rep.repriseMarks.push_back(std::move(r));
    }
    for (std::size_t i = 0; i < rep.pairs.size(); ++i) {
        if (perPair[i].empty()) continue;
        DupPair& p = rep.pairs[i];
        if (auto s = checkMarks(masked[indexOf(p.a)], masked[indexOf(p.b)], perPair[i], p, rep.repriseMarks); !s.ok())
            return Result<AlbumDupReport>(s.error());
    }
    rep.verdict = std::any_of(rep.pairs.begin(), rep.pairs.end(), [](const DupPair& p) { return !p.flags.empty(); })
                      ? "flagged"
                      : "clear";
    if (rep.verdict == "flagged" &&
        std::all_of(rep.pairs.begin(), rep.pairs.end(), [](const DupPair& p) { return p.flags.empty() || !p.level.empty(); }))
        rep.level = "worth_a_look";
    return rep;
}

Json albumDuplicatesJson(const AlbumDupReport& rep) {
    Json j = Json::object();
    j["schema"] = kAlbumDupSchema;
    j["verdict"] = rep.verdict;
    // MG-4196: the new keys only when they apply, so every other report keeps its bytes.
    const bool bent = std::any_of(rep.masked.begin(), rep.masked.end(), [](const MaskedSpan& m) { return m.kind == "bent"; });
    const bool levels = !rep.level.empty() ||
                        std::any_of(rep.pairs.begin(), rep.pairs.end(), [](const DupPair& p) { return !p.level.empty(); });
    if (!rep.level.empty()) j["level"] = rep.level;
    Json d = Json::object();
    d["library"] = "shared detector library";
    d["representations_version"] = kSimilarityReprVersion;
    d["guard_version"] = kAlbumDupVersion;
    d["voices"] = "all";
    d["mask"] = "whole uses (every type except fragmented) of each declared bible motif, located by mg.album.motif_map/1";
    if (bent)
        d["mask"] = "whole uses (every type except fragmented) of each declared bible motif, located by mg.album.motif_map/1, and "
                    "bent prime-form uses (fragmented, every note in the motif's rhythm, at least half at the transposition, the "
                    "rest within 2 semitones)";
    if (bent || levels) d["hints_version"] = kAlbumDupHintsVersion;
    d["spans"] = "one pitched track inside one declared section, else inside consecutive 8-bar spans";
    j["detector"] = std::move(d);
    Json ths = Json::array();
    for (const auto& t : albumDupThresholds()) {
        Json e = Json::object();
        e["representation"] = simReprName(t.repr);
        e["n"] = simReprDefaultN(t.repr);
        e["unit"] = simReprUnit(t.repr);
        e["whole"] = t.whole;
        e["span"] = t.span ? Json(*t.span) : Json();
        if (!t.spanNote.empty()) e["span_note"] = t.spanNote;
        e["status"] = "provisional";
        e["rule"] = "flag when a whole-song resemblance or a track-span containment is at least the threshold";
        ths.push(std::move(e));
    }
    j["thresholds"] = std::move(ths);
    j["min_span_set"] = static_cast<std::int64_t>(kDupMinSpanSet);
    Json motifs = Json::array();
    for (const auto& m : rep.motifs) {
        Json e = Json::object();
        e["name"] = m.name;
        e["status"] = m.status;
        if (!m.reason.empty()) e["reason"] = m.reason;
        motifs.push(std::move(e));
    }
    j["motifs"] = std::move(motifs);
    if (rep.motifs.empty()) j["mask_statement"] = "no bible motif was declared, so nothing was masked";
    Json masked = Json::array();
    for (const auto& m : rep.masked) {
        Json e = Json::object();
        e["song"] = m.song;
        e["motif"] = m.motif;
        e["track"] = m.track;
        e["voice"] = m.voice;
        e["bar"] = m.bar;
        e["bar_last"] = m.barLast;
        e["notes"] = static_cast<std::int64_t>(m.notes);
        if (m.kind == "bent") e["kind"] = m.kind;  // MG-4196
        masked.push(std::move(e));
    }
    j["masked"] = std::move(masked);
    Json nm = Json::array();
    for (const auto& s : rep.notMeasured) nm.push(s);
    j["not_measured"] = std::move(nm);
    const auto spanJson = [](const DupSpanRef& s) {
        Json e = Json::object();
        e["track"] = s.track;
        e["label"] = s.label;
        e["bar"] = s.bar;
        e["bar_last"] = s.barLast;
        return e;
    };
    const auto sideJson = [](const DupScreenSide& s) {
        Json e = Json::object();
        e["outcome"] = s.outcome;
        e["max_overlap"] = s.maxOverlap;
        Json h = Json::array();
        for (const auto& t : s.hitTracks) h.push(t);
        e["hit_tracks"] = std::move(h);
        return e;
    };
    const auto flagJson = [&](const DupFlag& f) {
        Json fe = Json::object();
        fe["kind"] = f.kind;
        fe["representation"] = simReprName(f.repr);
        fe["n"] = f.n;
        fe["unit"] = simReprUnit(f.repr);
        fe["threshold"] = f.threshold;
        fe["threshold_status"] = "provisional";
        fe["value"] = round6(f.value);
        fe["size_a"] = static_cast<std::int64_t>(f.sizeA);
        fe["size_b"] = static_cast<std::int64_t>(f.sizeB);
        fe["shared"] = static_cast<std::int64_t>(f.shared);
        if (!f.direction.empty()) fe["direction"] = f.direction;
        if (f.spanA) fe["span_a"] = spanJson(*f.spanA);
        if (f.spanB) fe["span_b"] = spanJson(*f.spanB);
        return fe;
    };
    Json pairs = Json::array();
    for (const auto& p : rep.pairs) {
        Json e = Json::object();
        e["a"] = p.a;
        e["b"] = p.b;
        e["verdict"] = p.verdict;
        if (!p.level.empty()) e["level"] = p.level;  // MG-4196
        Json w = Json::array();
        for (const auto& c : p.whole) w.push(reprComparisonJson(c));
        e["whole"] = std::move(w);
        e["spans_compared"] = static_cast<std::int64_t>(p.spansCompared);
        e["spans_too_small"] = static_cast<std::int64_t>(p.spansTooSmall);
        Json mx = Json::object();
        for (std::size_t r = 0; r < kReprs.size(); ++r)
            if (p.spanMax[r]) mx[simReprName(kReprs[r])] = round6(*p.spanMax[r]);
            else mx[simReprName(kReprs[r])] = Json();
        e["span_max"] = std::move(mx);
        Json flags = Json::array();
        for (const auto& f : p.flags) flags.push(flagJson(f));
        e["flags"] = std::move(flags);
        Json ref = Json::object();
        ref["detector"] = kScreenDetectorName;
        ref["version"] = kScreenDetectorVersion;
        ref["threshold"] = kScreenDefaultThreshold;
        ref["role"] = "reference only; never part of the verdict";
        ref["a_vs_b"] = sideJson(p.screenAB);
        ref["b_vs_a"] = sideJson(p.screenBA);
        e["reference"] = std::move(ref);
        pairs.push(std::move(e));
    }
    j["pairs"] = std::move(pairs);
    if (!rep.repriseMarks.empty()) {  // MG-3338: only with marks, so every other report keeps its bytes
        const auto bars = [](int first, int last) {
            Json b = Json::array();
            b.push(Json(first));
            b.push(Json(last));
            return b;
        };
        Json list = Json::array();
        for (std::size_t i = 0; i < rep.repriseMarks.size(); ++i) {
            const auto& r = rep.repriseMarks[i];
            Json e = Json::object();
            e["number"] = static_cast<std::int64_t>(i + 1);
            e["from"] = r.mark.from;
            e["from_part"] = r.mark.fromPart;
            e["from_bars"] = bars(r.mark.fromBar, r.mark.fromBarLast);
            e["to"] = r.mark.to;
            e["to_part"] = r.mark.toPart;
            e["to_bars"] = bars(r.mark.toBar, r.mark.toBarLast);
            if (!r.mark.note.empty()) e["note"] = r.mark.note;
            e["status"] = r.status;
            if (!r.reason.empty()) e["reason"] = r.reason;
            Json passages = Json::array();
            for (const auto& p : r.passages) {
                Json x = Json::object();
                x["representation"] = simReprName(p.repr);
                x["groups_from"] = static_cast<std::int64_t>(p.groupsFrom);
                x["groups_to"] = static_cast<std::int64_t>(p.groupsTo);
                x["value"] = p.value ? Json(round6(*p.value)) : Json();
                x["limit"] = p.limit;
                passages.push(std::move(x));
            }
            e["passages"] = std::move(passages);
            Json covered = Json::array();
            for (const auto& c : r.covered) {
                Json x = flagJson(c.flag);
                if (c.fewGroupsLeft) x["few_groups_left"] = true;
                if (c.withOtherMarks) x["with_other_marks"] = true;
                covered.push(std::move(x));
            }
            e["covered"] = std::move(covered);
            Json located = Json::array();
            for (const auto& l : r.located) {
                Json x = Json::object();
                x["representation"] = simReprName(l.repr);
                x["from"] = spanJson(l.from);
                x["to"] = spanJson(l.to);
                located.push(std::move(x));
            }
            e["located"] = std::move(located);
            list.push(std::move(e));
        }
        j["reprise_marks"] = std::move(list);
    }
    j["statement"] = kStatement;
    return j;
}

}  // namespace mg::analysis
