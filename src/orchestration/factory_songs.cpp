// MG-3661: song records and play-first picks of a factory run folder (see the header).
#include "midigenesis/orchestration/factory_songs.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart_check.h"

namespace mg::factory {

namespace fs = std::filesystem;

namespace {

constexpr std::uintmax_t kMaxReadBytes = 16u * 1024u * 1024u;

bool readSmall(const fs::path& p, std::string& out) {
    std::error_code ec;
    const auto size = fs::file_size(p, ec);
    if (ec || size > kMaxReadBytes) return false;
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

std::string relOf(const fs::path& dir, const fs::path& root) {
    const std::string r = dir.lexically_relative(root).generic_string();
    return r.empty() ? "." : r;
}

void addSong(const fs::path& dir, const fs::path& root, std::vector<SongRow>& rows) {
    std::string text;
    if (!readSmall(dir / kRecordFile, text)) return;
    auto header = Json::parse(text);
    if (!header || !isSongSchema(header.value()["schema"].asString())) return;
    SongRow row;
    row.rel = relOf(dir, root);
    row.title = header.value()["brief"]["title"].asString();
    const RecordCheck c = checkRecord(dir.string());
    row.state = c.state;
    row.events = c.events;
    row.problems = c.problems;
    std::string log;
    if (readSmall(dir / kEventsFile, log)) {
        std::set<std::string> seen;
        std::istringstream lines(log);
        std::string line;
        while (std::getline(lines, line)) {
            auto e = Json::parse(line);
            if (e && e.value()["data"]["joined_reply"].asBool(false)) row.severalReplies = true;
            // MG-4253: the newest scores, or a later rebuild that filled rows.
            // A rebuild replaces the chart, so every rebuild clears both lists, also one whose chart has no remarks left
            // (reader V 4188-6).
            if (e && ((e.value()["kind"].asString() == "step" && e.value()["data"]["name"].asString() == "scores") ||
                      e.value()["kind"].asString() == "rebuild")) {
                row.filledRows.clear();
                row.ignoredMarks.clear();
                if (e.value()["data"]["remarks"].isArray())
                    for (const auto& r : e.value()["data"]["remarks"].asArray()) {
                        const std::string t = r.asString();
                        if (t.rfind("chart.count.bar_steps: ", 0) == 0) row.filledRows.push_back(t);
                        else if (const auto colon = t.find(": "); colon != std::string::npos && chart::isUnplayedControlCode(t.substr(0, colon)))
                            row.ignoredMarks.push_back(t);  // MG-4188
                    }
            }
            if (!e || !e.value()["files"].isArray()) continue;
            for (const auto& f : e.value()["files"].asArray()) {
                const std::string path = f["path"].asString();
                if (!path.empty() && seen.insert(path).second) row.files.push_back(path);
            }
        }
    }
    rows.push_back(std::move(row));
}

void walk(const fs::path& dir, const fs::path& root, int depth, std::vector<SongRow>& rows) {
    addSong(dir, root, rows);
    if (depth >= kSongSearchDepth) return;
    std::error_code ec;
    fs::directory_iterator it(dir, ec), end;
    if (ec) return;
    std::vector<fs::path> subs;
    for (; it != end; it.increment(ec)) {
        if (ec) break;
        std::error_code sec;
        if (it->is_symlink(sec)) continue;
        if (it->is_directory(sec)) subs.push_back(it->path());
    }
    for (const auto& s : subs) walk(s, root, depth + 1, rows);
}

}  // namespace

std::vector<std::string> ignoredMarkTotals(const std::vector<SongRow>& songs) {
    struct Total {
        std::string code, unit;
        long long count = 0;
        int songs = 0;
    };
    std::vector<Total> totals;
    for (const auto& s : songs) {
        std::set<std::string> counted;
        for (const auto& t : s.ignoredMarks) {
            // "CODE: <count> <unit> on line(s) ..."
            const auto colon = t.find(": ");
            if (colon == std::string::npos) continue;
            std::istringstream rest(t.substr(colon + 2));
            long long count = 0;
            std::string unit;
            if (!(rest >> count >> unit)) continue;
            const std::string code = t.substr(0, colon);
            auto it = std::find_if(totals.begin(), totals.end(), [&](const Total& x) { return x.code == code && x.unit == unit; });
            if (it == totals.end()) {
                totals.push_back({code, unit, 0, 0});
                it = totals.end() - 1;
            }
            it->count += count;
            if (counted.insert(code + " " + unit).second) ++it->songs;
        }
    }
    std::vector<std::string> out;
    for (const auto& t : totals)
        out.push_back(t.code + ": " + std::to_string(t.count) + " " + t.unit + " in " + std::to_string(t.songs) + " song(s)");
    return out;
}

std::vector<SongRow> listSongs(const std::string& runDir) {
    std::vector<SongRow> rows;
    std::error_code ec;
    const fs::path root(runDir);
    if (!fs::is_directory(root, ec)) return rows;
    walk(root, root, 0, rows);
    std::stable_sort(rows.begin(), rows.end(), [](const SongRow& a, const SongRow& b) { return a.rel < b.rel; });
    return rows;
}

Result<std::vector<Pick>> readPicks(const std::string& runDir) {
    using R = Result<std::vector<Pick>>;
    const fs::path root(runDir);
    std::error_code ec;
    fs::path file = root / "0 Play first" / "picks.json";
    if (!fs::is_regular_file(file, ec)) file = root / "picks.json";
    if (!fs::is_regular_file(file, ec)) return R::fail("factory.picks_missing", "no picks.json in this run folder yet");
    std::string text;
    if (!readSmall(file, text)) return R::fail("factory.picks_schema", "cannot read " + file.generic_string());
    auto j = Json::parse(text);
    if (!j || j.value()["schema"].asString() != kPicksSchema || !j.value()["picks"].isArray())
        return R::fail("factory.picks_schema", file.generic_string() + " is not " + std::string(kPicksSchema));
    std::vector<Pick> picks;
    int order = 0;
    for (const auto& p : j.value()["picks"].asArray()) {
        Pick k;
        k.order = p["order"].isInt() ? static_cast<int>(p["order"].asInt()) : order + 1;
        k.cell = static_cast<int>(p["cell"].asInt());
        k.file = p["file"].asString();
        k.sha256 = p["sha256"].asString();
        if (k.sha256.empty()) k.sha256 = p["midi_sha256"].asString();
        picks.push_back(std::move(k));
        ++order;
    }
    std::stable_sort(picks.begin(), picks.end(), [](const Pick& a, const Pick& b) { return a.order < b.order; });
    return R(std::move(picks));
}

}  // namespace mg::factory
