// MG-2704 (extends MG-746): controls for the album near-duplicate guard. Palette rows, the within-collection baseline,
// robustness probes judged by the unchanged guard and the mask specificity. Every comparison is a call of
// albumDuplicates; the mask is the MG-746 maskMotifOccurrences over the MG-703 motif map. Contract:
// specs/2704-mg-2704-extends-mg-746-album-near-duplicate-guard-with-intended-reus/contracts/album-duplicate-controls.md.
#include "midigenesis/analysis/album_duplicate_controls.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <set>
#include <tuple>

#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/analysis/similarity_representations.h"

namespace mg::analysis {

namespace {

constexpr std::array<SimRepr, 3> kReprs = {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset};
constexpr std::array<DupProbeKind, 3> kKinds = {DupProbeKind::Transpose, DupProbeKind::TimeScale,
                                                DupProbeKind::ModeChange};

constexpr std::size_t kUnrelatedMinNotes = 16;  // enough notes for every representation's span set (kDupMinSpanSet)

constexpr const char* kCopyTrack = "unrelated_copy";   // the track that holds the copied notes

constexpr const char* kStatement =
    "Controls are advice about this guard on this album: planted copies, a baseline, palettes and the motif mask. They "
    "change no song and no order and are not a judgement of originality or merit.";
constexpr const char* kKeyNote = "mode_change follows the song's initial key only; key changes are not followed";

double round6(double v) { return std::round(v * 1e6) / 1e6; }

bool pitchedTrack(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}

std::size_t reprIndex(SimRepr r) {
    for (std::size_t i = 0; i < kReprs.size(); ++i)
        if (kReprs[i] == r) return i;
    return 0;
}

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

bool sameNotes(const Composition& a, const Composition& b) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (!(a.tracks[i].notes == b.tracks[i].notes)) return false;
    return true;
}

bool hasPitchedNotes(const Composition& c) {
    return std::any_of(c.tracks.begin(), c.tracks.end(),
                       [](const Track& t) { return pitchedTrack(t) && !t.notes.empty(); });
}

struct Span {
    std::string label;
    int bar = 1, barLast = 1;  // 1-based, inclusive
    Tick start = 0, end = 0;
};

// Declared sections, else consecutive spans of kDupSpanBars bars: the span rule of the MG-746 guard.
std::vector<Span> spansOf(const Composition& c) {
    std::vector<Span> out;
    if (!c.sections.empty()) {
        for (const auto& s : c.sections) {
            if (s.bars <= 0) continue;
            out.push_back({!s.label.empty() ? s.label : s.type, s.startBar + 1, s.startBar + s.bars,
                           c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + s.bars)});
        }
        return out;
    }
    const Tick end = c.endTick();
    if (end <= 0) return out;
    const int bars = c.timeMap.tickToBar(end - 1).bar + 1;
    for (int b = 0; b < bars; b += kDupSpanBars) {
        const int last = std::min(bars, b + kDupSpanBars);
        out.push_back({"bars " + std::to_string(b + 1) + "-" + std::to_string(last), b + 1, last, c.timeMap.barToTick(b),
                       c.timeMap.barToTick(last)});
    }
    return out;
}

std::optional<double> median(std::vector<double> v) {
    if (v.empty()) return std::nullopt;
    std::stable_sort(v.begin(), v.end());  // doubles: the order is total either way (unspecified-order guard)
    const std::size_t n = v.size();
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

DupPaletteRow paletteRow(const std::string& a, const Composition& ca, const std::string& b, const Composition& cb) {
    const auto programs = [](const Composition& c, bool& drums) {
        std::set<int> p;
        for (const auto& t : c.tracks) {
            if (t.notes.empty()) continue;
            if (pitchedTrack(t))
                p.insert(t.program);
            else
                drums = true;
        }
        return p;
    };
    DupPaletteRow r;
    r.a = a;
    r.b = b;
    const auto pa = programs(ca, r.drumsA), pb = programs(cb, r.drumsB);
    std::set_intersection(pa.begin(), pa.end(), pb.begin(), pb.end(), std::back_inserter(r.shared));
    std::set_difference(pa.begin(), pa.end(), pb.begin(), pb.end(), std::back_inserter(r.onlyA));
    std::set_difference(pb.begin(), pb.end(), pa.begin(), pa.end(), std::back_inserter(r.onlyB));
    const std::size_t uni = r.shared.size() + r.onlyA.size() + r.onlyB.size();
    if (uni > 0) r.overlap = round6(static_cast<double>(r.shared.size()) / static_cast<double>(uni));
    return r;
}

// The unrelated-copy control: over the pitched tracks of the first measured song in order, the first span that holds no
// masked note, at least kUnrelatedMinNotes notes and, in at least one representation with a span threshold, at least
// kDupMinSpanSet distinct elements (so the guard can compare it; a span of repeated chords cannot be) is copied onto a
// new track of a copy of the second measured song, starting at the first span of that song long enough to hold it
// (onsets keep their offsets); the guard runs over the album with that copy in place of the second song, with the
// album's motifs.
Result<DupUnrelatedCopy> unrelatedCopy(const std::vector<AlbumSongInput>& songs,
                                       const std::vector<AlbumMotifInput>& motifs, const AlbumDupReport& report) {
    DupUnrelatedCopy u;
    std::vector<std::size_t> measured;
    for (std::size_t i = 0; i < songs.size(); ++i)
        if (songs[i].song) measured.push_back(i);
    if (measured.size() < 2) {
        u.outcome = "not_applicable";
        u.reason = "fewer than two measured songs";
        return u;
    }
    const std::size_t ia = measured[0], ib = measured[1];
    const Composition& src = *songs[ia].song;
    u.source = songs[ia].id;
    u.target = songs[ib].id;
    bool anyPitched = false;
    const auto& th = albumDupThresholds();
    for (std::size_t ti = 0; ti < src.tracks.size(); ++ti) {
        const Track* track = &src.tracks[ti];
        if (!pitchedTrack(*track) || track->notes.empty()) continue;
        anyPitched = true;
        for (const auto& sp : spansOf(src)) {
            const bool masked = std::any_of(report.masked.begin(), report.masked.end(), [&](const MaskedSpan& m) {
                return m.song == u.source && m.track == track->name && m.bar <= sp.barLast && m.barLast >= sp.bar;
            });
            if (masked) continue;
            std::vector<Note> notes;
            for (const auto& n : track->notes)
                if (n.start >= sp.start && n.start < sp.end) notes.push_back(n);
            if (notes.size() < kUnrelatedMinNotes) continue;
            bool measurable = false;
            for (std::size_t r = 0; r < kReprs.size() && !measurable; ++r) {
                if (!th[r].span) continue;
                ReprSelection sel;
                sel.track = static_cast<int>(ti);
                sel.spanStart = sp.start;
                sel.spanEnd = sp.end;
                auto set = representation(src, kReprs[r], 0, sel);
                if (!set.ok()) return Result<DupUnrelatedCopy>(set.error());
                measurable = set->grams.size() >= kDupMinSpanSet;
            }
            if (!measurable) continue;
            Tick extent = 0;
            for (const auto& n : notes) extent = std::max(extent, n.start - sp.start + 1);
            Composition target = *songs[ib].song;
            const auto targetSpans = spansOf(target);
            const auto fit = std::find_if(targetSpans.begin(), targetSpans.end(),
                                          [&](const Span& t) { return t.end - t.start >= extent; });
            if (fit == targetSpans.end()) continue;
            for (auto& n : notes) n.start = n.start - sp.start + fit->start;
            Track copy;
            copy.name = kCopyTrack;
            copy.role = track->role;
            copy.channel = 5;
            copy.program = track->program;
            StableId maxId = 0;
            for (const auto& t : target.tracks) maxId = std::max(maxId, t.id);
            copy.id = maxId + 1;
            copy.notes = std::move(notes);
            target.tracks.push_back(std::move(copy));
            std::vector<AlbumSongInput> album = songs;
            album[ib].song = &target;
            auto rep = albumDuplicates(album, motifs);
            if (!rep.ok()) return Result<DupUnrelatedCopy>(rep.error());
            u.track = track->name;
            u.label = sp.label;
            u.bar = sp.bar;
            u.barLast = sp.barLast;
            for (const auto& p : report.pairs)
                if (p.a == u.source && p.b == u.target) u.priorVerdict = p.verdict;
            u.outcome = "missed";
            for (const auto& p : rep->pairs) {
                if (p.a != u.source || p.b != u.target) continue;
                for (const auto& f : p.flags)
                    if (u.priorVerdict == "clear" || (f.spanB && f.spanB->track == kCopyTrack)) u.outcome = "caught";
            }
            return u;
        }
    }
    u.outcome = "not_applicable";
    u.reason = anyPitched ? "no span of a pitched track is free of masked motif uses, holds enough notes and distinct "
                            "elements, and fits a span of the target"
                          : "the first measured song has no pitched notes";
    return u;
}

}  // namespace

const char* dupProbeKindName(DupProbeKind k) {
    switch (k) {
        case DupProbeKind::Transpose: return "transpose";
        case DupProbeKind::TimeScale: return "time_scale";
        case DupProbeKind::ModeChange: return "mode_change";
    }
    return "?";
}

Composition dupProbe(const Composition& song, DupProbeKind kind) {
    Composition out = song;
    if (kind == DupProbeKind::Transpose) {
        for (auto& t : out.tracks)
            if (pitchedTrack(t))
                for (auto& n : t.notes) n.pitch = std::clamp(n.pitch + 5, 0, 127);
    } else if (kind == DupProbeKind::TimeScale) {
        for (auto& t : out.tracks) {
            for (auto& n : t.notes) {
                n.start *= 2;
                n.duration *= 2;
            }
            for (auto& e : t.controls) e.tick *= 2;
        }
        for (auto& ch : out.chords) {
            ch.start *= 2;
            ch.duration *= 2;
        }
        for (auto& s : out.sections) {
            s.startBar *= 2;
            s.bars *= 2;
        }
        for (auto& k : out.keyChanges) k.bar *= 2;
    } else {
        const int tonic = ((song.key.tonic % 12) + 12) % 12;
        const bool major = song.key.scale == "major" || song.key.scale == "ionian";
        const std::array<int, 3> degrees = major ? std::array<int, 3>{4, 9, 11} : std::array<int, 3>{3, 8, 10};
        const int step = major ? -1 : 1;
        for (auto& t : out.tracks) {
            if (!pitchedTrack(t)) continue;
            for (auto& n : t.notes) {
                const int pc = ((n.pitch - tonic) % 12 + 12) % 12;
                if (std::find(degrees.begin(), degrees.end(), pc) != degrees.end())
                    n.pitch = std::clamp(n.pitch + step, 0, 127);
            }
        }
    }
    return out;
}

DupBaseline dupBaseline(const AlbumDupReport& report) {
    DupBaseline b;
    std::array<std::vector<double>, 3> values;
    for (const auto& p : report.pairs) {
        if (p.verdict != "clear") continue;
        for (const auto& c : p.whole)
            if (c.known) values[reprIndex(c.repr)].push_back(c.resemblance);
    }
    for (std::size_t r = 0; r < kReprs.size(); ++r) {
        b.reprs[r].count = values[r].size();
        if (auto m = median(values[r])) b.reprs[r].median = round6(*m);
        if (!values[r].empty()) b.reprs[r].max = round6(*std::max_element(values[r].begin(), values[r].end()));
    }
    for (const auto& p : report.pairs)
        for (const auto& f : p.flags) {
            DupFlagMargin m{p.a, p.b, f.kind, f.repr, round6(f.value), std::nullopt};
            if (const auto& mx = b.reprs[reprIndex(f.repr)].max) m.margin = round6(f.value - *mx);
            b.margins.push_back(m);
        }
    return b;
}

DupMaskRow dupMaskRow(const std::string& songId, const Composition& song, const Composition& masked,
                      const std::vector<AlbumMotifOccurrence>& occurrences) {
    DupMaskRow row;
    row.song = songId;
    const std::size_t before = noteCount(song), after = noteCount(masked);
    row.removed = before >= after ? before - after : 0;
    // Distinct song notes (track, onset, pitch) on the voice line of a whole use, inside its ticks.
    std::set<std::tuple<int, Tick, int>> inside;
    for (const auto& o : occurrences) {
        if (o.type == "fragmented") continue;
        if (o.trackIndex < 0 || o.trackIndex >= static_cast<int>(song.tracks.size())) continue;
        for (const auto& line : voiceLines(song.tracks[static_cast<std::size_t>(o.trackIndex)])) {
            if (line.label != o.voice) continue;
            for (const auto& n : line.notes)
                if (n.start >= o.startTick && n.start < o.endTick) inside.insert({o.trackIndex, n.start, n.pitch});
        }
    }
    row.inside = inside.size();
    row.exact = after <= before && row.removed == row.inside;
    return row;
}

Result<DupProbeRow> dupProbeRow(const std::string& songId, const Composition& song, const Composition& probe,
                                DupProbeKind kind) {
    DupProbeRow row;
    row.song = songId;
    row.kind = kind;
    if (sameNotes(song, probe)) {
        row.outcome = "probe_unchanged";
        return row;
    }
    const std::string copyId = songId + "~" + dupProbeKindName(kind);
    auto rep = albumDuplicates({{songId, &song}, {copyId, &probe}}, {});
    if (!rep.ok()) return Result<DupProbeRow>(rep.error());
    for (const auto& p : rep->pairs)
        for (const auto& f : p.flags) row.flags.push_back({f.kind, f.repr});
    row.outcome = row.flags.empty() ? "missed" : "caught";
    return row;
}

Result<DupControlsReport> albumDuplicateControls(const std::vector<AlbumSongInput>& songs,
                                                 const std::vector<AlbumMotifInput>& bibleMotifs,
                                                 const AlbumDupReport& report) {
    DupControlsReport out;
    std::vector<std::size_t> measured;
    for (std::size_t i = 0; i < songs.size(); ++i)
        if (songs[i].song) measured.push_back(i);

    for (std::size_t x = 0; x < measured.size(); ++x)
        for (std::size_t y = x + 1; y < measured.size(); ++y)
            out.palette.push_back(paletteRow(songs[measured[x]].id, *songs[measured[x]].song, songs[measured[y]].id,
                                             *songs[measured[y]].song));

    out.baseline = dupBaseline(report);

    for (std::size_t i : measured) {
        const Composition& song = *songs[i].song;
        for (std::size_t k = 0; k < kKinds.size(); ++k) {
            if (!hasPitchedNotes(song)) {
                DupProbeRow row;
                row.song = songs[i].id;
                row.kind = kKinds[k];
                row.outcome = "not_applicable";
                row.reason = "the song has no pitched notes";
                out.probes.push_back(row);
                continue;
            }
            auto row = dupProbeRow(songs[i].id, song, dupProbe(song, kKinds[k]), kKinds[k]);
            if (!row.ok()) return Result<DupControlsReport>(row.error());
            auto& mr = out.missRates[k];
            ++mr.count;
            if (row->outcome != "caught") ++mr.missed;
            out.probes.push_back(std::move(row).take());
        }
    }
    for (auto& mr : out.missRates)
        if (mr.count > 0) mr.rate = round6(static_cast<double>(mr.missed) / static_cast<double>(mr.count));

    // Mask specificity: the same MG-703 map (no chance draws) and the same MG-746 mask the guard applies.
    std::vector<std::vector<AlbumMotifOccurrence>> uses(songs.size());
    if (!bibleMotifs.empty()) {
        AlbumMotifOptions opt;
        opt.chanceDraws = 0;
        auto map = albumMotifMap(songs, bibleMotifs, opt);
        if (!map.ok()) return Result<DupControlsReport>(map.error());
        for (const auto& m : map->motifs) {
            if (m.status != "searched") continue;
            for (std::size_t i = 0; i < m.cells.size() && i < songs.size(); ++i)
                if (songs[i].song && m.cells[i].measured)
                    uses[i].insert(uses[i].end(), m.cells[i].occurrences.begin(), m.cells[i].occurrences.end());
        }
    }
    for (std::size_t i : measured) {
        const Composition masked = maskMotifOccurrences(*songs[i].song, uses[i]);
        out.mask.push_back(dupMaskRow(songs[i].id, *songs[i].song, masked, uses[i]));
    }

    auto u = unrelatedCopy(songs, bibleMotifs, report);
    if (!u.ok()) return Result<DupControlsReport>(u.error());
    out.unrelatedCopy = u.value();
    return out;
}

Json albumDuplicateControlsJson(const DupControlsReport& c) {
    const auto num = [](const std::optional<double>& v) { return v ? Json(*v) : Json(); };
    const auto ints = [](const std::vector<int>& v) {
        Json a = Json::array();
        for (int x : v) a.push(x);
        return a;
    };
    Json j = Json::object();
    j["schema"] = kAlbumDupControlsSchema;
    j["version"] = kAlbumDupControlsVersion;
    j["guard_version"] = kAlbumDupVersion;
    Json pal = Json::array();
    for (const auto& r : c.palette) {
        Json e = Json::object();
        e["a"] = r.a;
        e["b"] = r.b;
        e["shared"] = ints(r.shared);
        e["only_a"] = ints(r.onlyA);
        e["only_b"] = ints(r.onlyB);
        e["drums_a"] = r.drumsA;
        e["drums_b"] = r.drumsB;
        e["overlap"] = num(r.overlap);
        pal.push(std::move(e));
    }
    j["palette"] = std::move(pal);
    Json base = Json::object();
    Json reprs = Json::object();
    for (std::size_t r = 0; r < kReprs.size(); ++r) {
        Json e = Json::object();
        e["count"] = static_cast<std::int64_t>(c.baseline.reprs[r].count);
        e["median"] = num(c.baseline.reprs[r].median);
        e["max"] = num(c.baseline.reprs[r].max);
        reprs[simReprName(kReprs[r])] = std::move(e);
    }
    base["population"] = "whole-song resemblance of the pairs the guard left clear";
    base["representations"] = std::move(reprs);
    Json margins = Json::array();
    for (const auto& m : c.baseline.margins) {
        Json e = Json::object();
        e["a"] = m.a;
        e["b"] = m.b;
        e["kind"] = m.kind;
        e["representation"] = simReprName(m.repr);
        e["value"] = m.value;
        e["margin"] = num(m.margin);
        margins.push(std::move(e));
    }
    base["flag_margins"] = std::move(margins);
    j["baseline"] = std::move(base);
    Json probes = Json::array();
    for (const auto& p : c.probes) {
        Json e = Json::object();
        e["song"] = p.song;
        e["kind"] = dupProbeKindName(p.kind);
        e["outcome"] = p.outcome;
        Json fl = Json::array();
        for (const auto& [kind, repr] : p.flags) {
            Json f = Json::object();
            f["kind"] = kind;
            f["representation"] = simReprName(repr);
            fl.push(std::move(f));
        }
        e["flags"] = std::move(fl);
        if (!p.reason.empty()) e["reason"] = p.reason;
        probes.push(std::move(e));
    }
    j["probes"] = std::move(probes);
    Json rates = Json::object();
    for (std::size_t k = 0; k < kKinds.size(); ++k) {
        Json e = Json::object();
        e["count"] = static_cast<std::int64_t>(c.missRates[k].count);
        e["missed"] = static_cast<std::int64_t>(c.missRates[k].missed);
        e["rate"] = num(c.missRates[k].rate);
        rates[dupProbeKindName(kKinds[k])] = std::move(e);
    }
    j["miss_rates"] = std::move(rates);
    Json mask = Json::array();
    for (const auto& m : c.mask) {
        Json e = Json::object();
        e["song"] = m.song;
        e["removed"] = static_cast<std::int64_t>(m.removed);
        e["inside"] = static_cast<std::int64_t>(m.inside);
        e["mask_exact"] = m.exact;
        mask.push(std::move(e));
    }
    j["mask"] = std::move(mask);
    Json u = Json::object();
    u["outcome"] = c.unrelatedCopy.outcome;
    if (!c.unrelatedCopy.priorVerdict.empty()) u["prior_verdict"] = c.unrelatedCopy.priorVerdict;
    if (!c.unrelatedCopy.source.empty()) u["source"] = c.unrelatedCopy.source;
    if (!c.unrelatedCopy.target.empty()) u["target"] = c.unrelatedCopy.target;
    if (!c.unrelatedCopy.track.empty()) u["track"] = c.unrelatedCopy.track;
    if (c.unrelatedCopy.bar > 0) {
        Json s = Json::object();
        s["label"] = c.unrelatedCopy.label;
        s["bar"] = c.unrelatedCopy.bar;
        s["bar_last"] = c.unrelatedCopy.barLast;
        u["span"] = std::move(s);
    }
    if (!c.unrelatedCopy.reason.empty()) u["reason"] = c.unrelatedCopy.reason;
    j["unrelated_copy"] = std::move(u);
    j["key_note"] = kKeyNote;
    j["statement"] = kStatement;
    return j;
}

}  // namespace mg::analysis
