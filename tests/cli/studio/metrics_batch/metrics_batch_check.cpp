// MG-3703 metrics_batch_check: compares a `studio metrics batch` table with `midigenesis analyze --all` outputs cell by
// cell (SC-001, SC-004), and unit-checks the Qt-free list and map parsing.
//   mg_core_tests metrics_batch_check units
//   mg_core_tests metrics_batch_check table <table.tsv> <expect.tsv>
//   mg_core_tests metrics_batch_check index <song.mid> [<track name>]   (lead `#N` = the named track's row; prints N)
// expect.tsv lines: `<file cell><TAB><analyze --all JSON path>` for a scored row, or `<file cell><TAB>error: <reason>` for a
// failed row (its row_status must start with that text). Rows must appear in the table in the expect order, and the table
// must hold no other row.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "mg_test_main.h"

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {

int failures = 0;
void fail(const std::string& m) {
    ++failures;
    std::printf("FAIL %s\n", m.c_str());
}
#define EXPECT(c, m) \
    do {             \
        if (!(c)) fail(m); \
    } while (0)

std::string readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto at = s.find(sep, start);
        out.push_back(s.substr(start, at == std::string::npos ? std::string::npos : at - start));
        if (at == std::string::npos) break;
        start = at + 1;
    }
    return out;
}

void units() {
    using namespace mg::analysis;
    auto l = parseBatchList("# comment\n\na.mid\r\nsub/b.mid\textra column\n  \nc.mid", "base");
    EXPECT(l.ok() && l.value().size() == 3, "list: comments, blank lines, CRLF and extra columns");
    if (l.ok() && l.value().size() == 3) {
        EXPECT(l.value()[0].text == "a.mid", "list: CR removed");
        EXPECT(l.value()[1].text == "sub/b.mid", "list: path is the text before the first tab");
        EXPECT(l.value()[1].path == std::filesystem::path("base") / "sub/b.mid", "list: relative to the list folder");
    }
    EXPECT(!parseBatchList("# only\n\n", "base").ok(), "list: empty refused");
    auto dup = parseBatchList("a.mid\nb.mid\na.mid\n", "base");
    EXPECT(!dup.ok() && dup.error().code == "metrics_batch.duplicate_entry", "list: duplicate refused");
    if (l.ok()) {
        auto m = parseLeadMap("# map\na.mid\tLEAD\nc.mid\tKeys 2\tignored\n", l.value());
        EXPECT(m.ok() && m.value().size() == 2 && m.value().at("c.mid") == "Keys 2", "map: entries and track names");
        auto code = [&](const char* text) {
            auto r = parseLeadMap(text, l.value());
            return r.ok() ? std::string("ok") : r.error().code;
        };
        EXPECT(code("x.mid\tLEAD\n") == "metrics_batch.map_unknown_entry", "map: entry not in the list");
        EXPECT(code("a.mid\tA\na.mid\tB\n") == "metrics_batch.map_duplicate", "map: entry twice");
        EXPECT(code("a.mid\n") == "metrics_batch.map_line", "map: line without a track");
    }
    // Table text: header layout, sanitised cells, failed rows.
    BatchRow ok;
    ok.file = "a\tb.mid";
    ok.sha256 = "00";
    ok.status = "ok";
    const std::size_t n = metricRegistry().size();
    ok.values.assign(n, std::optional<std::string>("0.5"));
    ok.statuses.assign(n, "known");
    ok.values[0] = std::nullopt;
    ok.statuses[0] = "unknown: two\nlines";
    const std::string t = metricsBatchTable({ok}, "sha");
    const auto lines = split(t, '\n');
    EXPECT(lines.size() == 3 && lines[2].empty(), "table: header, one row, final newline");
    if (lines.size() == 3) {
        const auto h = split(lines[0], '\t'), r = split(lines[1], '\t');
        EXPECT(h.size() == 5 + 2 * n && r.size() == h.size(), "table: 5 + 2 x metric columns in header and row");
        EXPECT(h[0] == "file" && h[4] == "row_status" && h[5] == metricRegistry()[0].id && h[5 + n] == "status:" + metricRegistry()[0].id,
               "table: column order");
        EXPECT(r[0] == "a b.mid" && r[5].empty() && r[5 + n] == "unknown: two lines", "table: tabs and newlines in cells become spaces");
    }
    EXPECT(metricsBatchScorerSha256().size() == 64 && metricsBatchScorerSha256() == metricsBatchScorerSha256(), "scorer digest: stable sha256");
    std::printf("units: done\n");
}

void table(const std::string& tablePath, const std::string& expectPath) {
    const auto& registry = analysis::metricRegistry();
    const std::size_t n = registry.size();
    auto lines = split(readFile(tablePath), '\n');
    EXPECT(!lines.empty() && lines.back().empty(), "table ends with a newline");
    if (!lines.empty() && lines.back().empty()) lines.pop_back();
    if (lines.empty()) return fail("table is empty");
    const auto header = split(lines[0], '\t');
    EXPECT(header.size() == 5 + 2 * n, "header has 5 + 2 x " + std::to_string(n) + " columns");
    std::vector<std::pair<std::string, std::string>> expect;
    for (auto l : split(readFile(expectPath), '\n')) {
        while (!l.empty() && l.back() == '\r') l.pop_back();  // file(WRITE) writes CRLF on Windows
        if (!l.empty()) {
            const auto tab = l.find('\t');
            expect.push_back({l.substr(0, tab), l.substr(tab + 1)});
        }
    }
    EXPECT(lines.size() == expect.size() + 1, "table has one row per expected entry");
    std::string scorer;
    std::size_t compared = 0, unknown = 0;
    for (std::size_t r = 0; r < expect.size() && r + 1 < lines.size(); ++r) {
        const auto cells = split(lines[r + 1], '\t');
        const std::string& name = expect[r].first;
        if (cells.size() != header.size()) {
            fail(name + ": " + std::to_string(cells.size()) + " cells");
            continue;
        }
        EXPECT(cells[0] == name, "row " + std::to_string(r + 1) + " is " + name + " (got " + cells[0] + ")");
        if (scorer.empty()) scorer = cells[2];
        EXPECT(cells[2] == scorer && scorer.size() == 64, name + ": one scorer_sha256 for the run");
        const std::string& want = expect[r].second;
        if (want.rfind("error: ", 0) == 0) {
            EXPECT(cells[4].rfind(want, 0) == 0, name + ": row_status starts with '" + want + "' (got '" + cells[4] + "')");
            for (std::size_t i = 0; i < n; ++i)
                EXPECT(cells[5 + i].empty() && cells[5 + n + i] == "not scored", name + ": failed row cell " + registry[i].id);
            continue;
        }
        EXPECT(cells[4] == "ok", name + ": row_status ok (got '" + cells[4] + "')");
        EXPECT(cells[1].size() == 64, name + ": sha256 column");
        auto doc = Json::parse(readFile(want));
        if (!doc.ok()) {
            fail(name + ": cannot parse " + want);
            continue;
        }
        const Json& m = doc.value()["metrics"];
        EXPECT(m.isObject() && m.size() == n, name + ": analyze --all reports every registered metric");
        for (std::size_t i = 0; i < n; ++i) {
            const std::string& id = registry[i].id;
            EXPECT(header[5 + i] == id && header[5 + n + i] == "status:" + id, "header names " + id);
            const Json& e = m[id];
            const bool isUnknown = e["unknown"].asBool();
            const std::string value = isUnknown ? std::string() : e["value"].dump();
            std::string status = isUnknown ? e["explanation"].asString() : std::string("known");
            for (auto& ch : status)
                if (ch == '\t' || ch == '\r' || ch == '\n') ch = ' ';
            EXPECT(cells[5 + i] == value, name + " " + id + ": value '" + cells[5 + i] + "' vs analyze '" + value + "'");
            EXPECT(cells[5 + n + i] == status, name + " " + id + ": status '" + cells[5 + n + i] + "' vs analyze '" + status + "'");
            EXPECT(!cells[5 + i].empty() || cells[5 + n + i] != "known", name + " " + id + ": an empty cell is explained");
            ++compared;
            unknown += isUnknown ? 1 : 0;
        }
    }
    std::printf("table: %zu rows, %zu cells compared with analyze --all (%zu unknown)\n", expect.size(), compared, unknown);
}

// Lead by index (`#N`): for every sounding pitched track with a unique name, the `#N` row equals the by-name row; an index
// out of range and a drums track are refused like --melody-track. With a name, prints `index <N>` of that track.
void index(const std::string& song, const std::string& wanted) {
    using namespace mg::analysis;
    std::ostringstream notes;
    auto c = openSongForAnalysis(song, notes);
    if (!c) return fail("cannot open " + song);
    const auto& tracks = c.value().tracks;
    const BatchEntry e{"song", song};
    EXPECT(leadTrackIndex("#0") == std::optional<std::size_t>(0) && leadTrackIndex("#12") == std::optional<std::size_t>(12), "#N parses");
    EXPECT(!leadTrackIndex("#") && !leadTrackIndex("#x") && !leadTrackIndex("LEAD") && !leadTrackIndex("#1234567"), "other values are names");
    std::size_t compared = 0;
    std::optional<std::size_t> found;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const auto& t = tracks[i];
        if (t.name == wanted && melodyTrackByName(c.value(), wanted) == &t) found = i;
        const bool pitched = !t.notes.empty() && t.role != TrackRole::Drums && t.role != TrackRole::Percussion;
        const BatchRow byIndex = scoreBatchEntry(e, "#" + std::to_string(i));
        if (!pitched) {
            EXPECT(byIndex.status.rfind("error: melody-track: ", 0) == 0, "#" + std::to_string(i) + " (not pitched) refused");
            continue;
        }
        EXPECT(byIndex.ok(), "#" + std::to_string(i) + " scored");
        if (melodyTrackByName(c.value(), t.name) != &t) continue;  // empty or shared name: only the index reaches it
        const BatchRow byName = scoreBatchEntry(e, t.name);
        EXPECT(byIndex.values == byName.values && byIndex.statuses == byName.statuses, "#" + std::to_string(i) + " equals --melody-track " + t.name);
        ++compared;
    }
    const BatchRow out = scoreBatchEntry(e, "#" + std::to_string(tracks.size()));
    EXPECT(out.status.rfind("error: melody-track: ", 0) == 0, "an index past the last track is refused");
    EXPECT(compared > 0, "at least one track compared by index and by name");
    if (!wanted.empty()) {
        EXPECT(found.has_value(), "track " + wanted + " found");
        if (found) std::printf("index %zu\n", *found);
    }
    std::printf("index: %zu tracks, %zu compared by index and name\n", tracks.size(), compared);
}

}  // namespace

MG_TEST_MAIN_ARGS(metrics_batch_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "units") {
        units();
    } else if (mode == "index" && (argc == 3 || argc == 4)) {
        index(argv[2], argc == 4 ? argv[3] : "");
    } else if (mode == "table" && argc == 4) {
        table(argv[2], argv[3]);
    } else {
        std::printf("usage: metrics_batch_check units | table <table.tsv> <expect.tsv> | index <song> [<track name>]\n");
        return 2;
    }
    if (failures) {
        std::printf("metrics_batch_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("metrics_batch_check: OK\n");
    return 0;
}
