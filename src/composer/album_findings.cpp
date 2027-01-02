// MG-1419: located album findings. Contract in include/midigenesis/composer/album_findings.h.
#include "midigenesis/composer/album_findings.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/analysis/album_duplicates.h"
#include "midigenesis/analysis/similarity_representations.h"
#include "midigenesis/composer/album_metrics.h"

namespace mg::album {

namespace {

std::optional<FindingSeam> seamOf(const Album& a, std::size_t pos) {
    const std::size_t n = a.tracks.size();
    if (n < 2) return std::nullopt;
    FindingSeam s;
    if (pos == 0) {
        s.from = a.tracks[0].id;
        s.to = a.tracks[1].id;
        s.join = 1;
    } else {
        s.from = a.tracks[pos - 1].id;
        s.to = a.tracks[pos].id;
        s.join = static_cast<int>(pos);
    }
    return s;
}

int kindRank(const std::string& k) { return k == "palette" ? 0 : k == "reprise" ? 1 : 2; }

std::string spanText(const analysis::DupSpanRef& r) {
    return r.track + " " + r.label + " bars " + std::to_string(r.bar) + "-" + std::to_string(r.barLast);
}

std::string seamText(const std::optional<FindingSeam>& s) {
    if (!s) return kNoSeamNote;
    return "seam " + std::to_string(s->join) + " (" + s->from + " -> " + s->to + ")";
}

}  // namespace

Result<AlbumFindings> albumFindings(const Album& a, const std::vector<const Composition*>& scores,
                                    const std::vector<analysis::AlbumMotifInput>& motifs) {
    using R = Result<AlbumFindings>;
    if (scores.size() != a.tracks.size()) return R::fail("ws.album.metrics", "scores must be given for every album track");
    AlbumFindings out;
    std::map<std::string, std::size_t> posOf;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        posOf[a.tracks[i].id] = i;
        if (!scores[i]) out.notMeasured.push_back(a.tracks[i].id);
    }
    auto base = [&](const char* kind, std::size_t pos) {
        AlbumFinding f;
        f.kind = kind;
        f.track = a.tracks[pos].id;
        f.position = static_cast<int>(pos) + 1;
        f.seam = seamOf(a, pos);
        return f;
    };

    // Palette (MG-695).
    auto checks = checkAlbumConstraints(a, scores);
    if (!checks.ok()) return R(checks.error());
    std::vector<int> palette;
    for (const auto& p : a.bible.palette) palette.push_back(p.program);
    std::stable_sort(palette.begin(), palette.end());
    palette.erase(std::unique(palette.begin(), palette.end()), palette.end());
    for (const auto& v : checks->violations) {
        auto it = posOf.find(v.track);
        if (it == posOf.end()) continue;
        AlbumFinding f = base("palette", it->second);
        f.part = v.part;
        f.program = v.program;
        f.palettePrograms = palette;
        f.statement = "part " + v.part + " of " + f.track + " uses program " + std::to_string(v.program) +
                      ", which is not in the bible palette (" + seamText(f.seam) + ")";
        out.findings.push_back(std::move(f));
    }

    // Reprises (MG-703 motif map).
    std::vector<analysis::AlbumSongInput> songs;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) songs.push_back({a.tracks[i].id, scores[i]});
    if (!motifs.empty()) {
        auto map = analysis::albumMotifMap(songs, motifs);
        if (!map.ok()) return R(map.error());
        for (const auto& m : map->motifs) {
            out.motifs.emplace_back(m.name, m.status);
            std::optional<std::size_t> first;
            for (std::size_t i = 0; i < m.cells.size(); ++i) {
                const auto& cell = m.cells[i];
                bool whole = false;
                for (const auto& o : cell.occurrences) whole = whole || o.type != "fragmented";
                if (!whole) continue;
                if (!first) {
                    first = i;
                    continue;
                }
                for (const auto& o : cell.occurrences) {
                    if (o.type == "fragmented") continue;
                    AlbumFinding f = base("reprise", i);
                    f.motif = m.name;
                    f.part = o.track;
                    f.voice = o.voice;
                    f.bar = o.bar;
                    f.barLast = o.barLast;
                    f.form = analysis::motifFormName(o.form);
                    f.type = o.type;
                    f.semitones = o.semitones;
                    f.firstTrack = a.tracks[*first].id;
                    f.statement = "reprise of bible motif " + m.name + " (first heard in " + f.firstTrack + ") in part " + o.track +
                                  ", bar " + std::to_string(o.bar) + ", " + f.form + " " + o.type + " " +
                                  std::to_string(o.semitones) + " semitones (" + seamText(f.seam) +
                                  "); left to the author, not a duplicate";
                    out.findings.push_back(std::move(f));
                }
            }
        }
    }

    // Near-duplicates (MG-746 guard, bible-motif uses masked).
    auto dup = analysis::albumDuplicates(songs, motifs);
    if (!dup.ok()) return R(dup.error());
    for (const auto& p : dup->pairs) {
        if (p.verdict != "flagged") continue;
        auto ia = posOf.find(p.a), ib = posOf.find(p.b);
        if (ia == posOf.end() || ib == posOf.end()) continue;
        const bool bLater = ib->second > ia->second;
        const std::size_t own = bLater ? ib->second : ia->second;
        const std::string other = bLater ? p.a : p.b;
        for (const auto& fl : p.flags) {
            AlbumFinding f = base("near_duplicate", own);
            f.otherTrack = other;
            f.representation = analysis::simReprName(fl.repr);
            f.flagKind = fl.kind;
            f.value = fl.value;
            f.threshold = fl.threshold;
            const auto& mine = bLater ? fl.spanB : fl.spanA;
            const auto& theirs = bLater ? fl.spanA : fl.spanB;
            if (mine) {
                f.span = spanText(*mine);
                f.bar = mine->bar;
                f.barLast = mine->barLast;
                f.part = mine->track;
            }
            if (theirs) f.otherSpan = spanText(*theirs);
            // MG-4196: a pair resembling only in contour is a hint; kind and count stay as before.
            f.statement = (p.level.empty() ? std::string("near-duplicate of ") + other
                                           : std::string("worth a look: contour resembles ") + other) +
                          " (" + fl.kind + ", " + f.representation + " " +
                          std::to_string(fl.value) + " >= " + std::to_string(fl.threshold) + ")" +
                          (f.span ? " at " + *f.span : std::string()) + (f.otherSpan ? " and " + *f.otherSpan : std::string()) +
                          " (" + seamText(f.seam) + ")";
            // MG-3338: this list does not check the marks; `studio album duplicates` does.
            if (std::any_of(a.repriseMarks.begin(), a.repriseMarks.end(), [&](const analysis::RepriseMark& m) {
                    return (m.from == p.a && m.to == p.b) || (m.from == p.b && m.to == p.a);
                }))
                f.statement += "; the album has a reprise mark for these two songs, see album duplicates";
            out.findings.push_back(std::move(f));
        }
    }

    std::stable_sort(out.findings.begin(), out.findings.end(), [](const AlbumFinding& x, const AlbumFinding& y) {
        return std::make_tuple(x.position, kindRank(x.kind), x.bar, x.part) < std::make_tuple(y.position, kindRank(y.kind), y.bar, y.part);
    });
    for (const auto& f : out.findings) {
        if (f.kind == "palette") ++out.palette;
        else if (f.kind == "reprise") ++out.reprise;
        else ++out.nearDuplicate;
    }
    return out;
}

Json albumFindingsJson(const AlbumFindings& f) {
    auto u = [](std::size_t v) { return Json(static_cast<std::uint64_t>(v)); };
    Json j = Json::object();
    j["schema"] = kAlbumFindingsSchema;
    Json list = Json::array();
    for (const auto& x : f.findings) {
        Json e = Json::object();
        e["kind"] = x.kind;
        e["track"] = x.track;
        e["position"] = x.position;
        if (x.seam) {
            Json s = Json::object();
            s["from"] = x.seam->from;
            s["to"] = x.seam->to;
            s["join"] = x.seam->join;
            e["seam"] = s;
        } else {
            e["seam"] = Json();
            e["seam_note"] = kNoSeamNote;
        }
        if (x.kind == "palette") {
            e["part"] = x.part;
            e["program"] = x.program;
            Json rule = Json::object();
            rule["field"] = "palette";
            Json progs = Json::array();
            for (int p : x.palettePrograms) progs.push(Json(p));
            rule["programs"] = progs;
            e["rule"] = rule;
        } else if (x.kind == "reprise") {
            Json o = Json::object();
            o["motif"] = x.motif;
            o["part"] = x.part;
            o["voice"] = x.voice;
            o["bar"] = x.bar;
            o["bar_last"] = x.barLast;
            o["form"] = x.form;
            o["type"] = x.type;
            o["semitones"] = x.semitones;
            e["occurrence"] = o;
            e["first_track"] = x.firstTrack;
            e["left_to_author"] = true;
        } else {
            e["other_track"] = x.otherTrack;
            e["representation"] = x.representation;
            e["flag"] = x.flagKind;
            e["value"] = x.value;
            e["threshold"] = x.threshold;
            e["span"] = x.span ? Json(*x.span) : Json();
            e["other_span"] = x.otherSpan ? Json(*x.otherSpan) : Json();
        }
        e["statement"] = x.statement;
        list.push(std::move(e));
    }
    j["findings"] = list;
    Json c = Json::object();
    c["palette"] = u(f.palette);
    c["reprise"] = u(f.reprise);
    c["near_duplicate"] = u(f.nearDuplicate);
    j["counts"] = c;
    Json nm = Json::array();
    for (const auto& t : f.notMeasured) nm.push(Json(t));
    j["not_measured"] = nm;
    Json ms = Json::array();
    for (const auto& [name, status] : f.motifs) {
        Json m = Json::object();
        m["name"] = name;
        m["status"] = status;
        ms.push(std::move(m));
    }
    j["motifs"] = ms;
    return j;
}

}  // namespace mg::album
