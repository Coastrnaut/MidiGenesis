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
                                       const std::vector<AlbumMotifInput>& bibleMotifs) {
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
        return rep;
    }

    // Sets per measured song: whole songs and track spans.
    std::vector<std::array<ReprSet, 3>> whole(songs.size());
    std::vector<std::vector<TrackSpan>> spans(songs.size());
    for (std::size_t i : measured) {
        for (std::size_t r = 0; r < kReprs.size(); ++r) {
            auto set = representation(masked[i], kReprs[r]);
            if (!set.ok()) return Result<AlbumDupReport>(set.error());
            whole[i][r] = std::move(set).take();
        }
        auto ts = trackSpans(masked[i]);
        if (!ts.ok()) return Result<AlbumDupReport>(ts.error());
        spans[i] = std::move(ts).take();
    }

    const auto& th = albumDupThresholds();
    for (std::size_t x = 0; x < measured.size(); ++x)
        for (std::size_t y = x + 1; y < measured.size(); ++y) {
            const std::size_t ia = measured[x], ib = measured[y];
            DupPair p;
            p.a = songs[ia].id;
            p.b = songs[ib].id;
            for (std::size_t r = 0; r < kReprs.size(); ++r) {
                auto cmp = compareRepresentations(whole[ia][r], whole[ib][r]);
                if (!cmp.ok()) return Result<AlbumDupReport>(cmp.error());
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
                for (const auto& sa : spans[ia])
                    for (const auto& sb : spans[ib]) {
                        const ReprSet& A = sa.sets[r];
                        const ReprSet& B = sb.sets[r];
                        if (A.grams.size() < kDupMinSpanSet || B.grams.size() < kDupMinSpanSet) {
                            ++p.spansTooSmall;
                            continue;
                        }
                        auto cmp = compareRepresentations(A, B);
                        if (!cmp.ok()) return Result<AlbumDupReport>(cmp.error());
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
            auto ab = screenSide(*songs[ia].song, *songs[ib].song, p.b);
            if (!ab.ok()) return Result<AlbumDupReport>(ab.error());
            auto ba = screenSide(*songs[ib].song, *songs[ia].song, p.a);
            if (!ba.ok()) return Result<AlbumDupReport>(ba.error());
            p.screenAB = ab.value();
            p.screenBA = ba.value();
            p.verdict = p.flags.empty() ? "clear" : "flagged";
            // MG-4196: a pair resembling only in contour is worth a look; its verdict stays as stored before.
            if (!p.flags.empty() &&
                std::all_of(p.flags.begin(), p.flags.end(), [](const DupFlag& f) { return f.repr == SimRepr::Contour; }))
                p.level = "worth_a_look";
            rep.pairs.push_back(std::move(p));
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
        for (const auto& f : p.flags) {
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
            flags.push(std::move(fe));
        }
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
    j["statement"] = kStatement;
    return j;
}

}  // namespace mg::analysis
