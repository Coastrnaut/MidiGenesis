// MG-4833 (ruling 294): the files of a run folder that guard money or an approval are never guessed. A cost cap that does not read, an
// attempt whose record is lost, and a pilot release that names nobody stop the run before its next send. See midigenesis/ai/factory.h.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <mutex>
#include <set>
#include <sstream>
#include <utility>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/guard_file.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

constexpr std::size_t kMaxRecordBytes = std::size_t{64} << 20;

std::string shown(fs::path p) { return pathToUtf8(p.make_preferred()); }

// What is wrong with a stored attempt record, "" when its cost, its limit and its safety stop can be told from it.
std::string recordProblem(const std::string& text) {
    const auto j = Json::parse(text);
    if (!j.ok() || !j.value().isObject()) return "it is damaged";
    const Json& r = j.value();
    const std::string schema = r["schema"].asString();
    if (schema != kAttemptSchema && schema.rfind("mg.factory.attempt/", 0) == 0) return "a newer version of MidiGenesis wrote it";
    if (!r.contains("limit") || r["limit"].isNull()) return "";
    const Json& limit = r["limit"];
    if (!limit.isObject() || !limit["kind"].isString()) return "it does not say which limit was reached";
    if (limit["kind"].asString() != "session" || limit["resets_at"].isNull()) return "";  // no time was named: nothing to wait for
    if (!limit["resets_at"].isInt() || limit["resets_at"].asInt() <= 0 || !r["ended_at"].isInt() || r["ended_at"].asInt() <= 0)
        return "the time at which the session limit resets does not read";
    return "";
}

// The number in "cells/<number>" and "attempt-<number>"; 0 for another name.
int numberOf(const std::string& name) {
    if (name.empty() || name.size() > 9 || !std::all_of(name.begin(), name.end(), [](unsigned char c) { return c >= '0' && c <= '9'; })) return 0;
    return std::stoi(name);
}
int attemptOf(const fs::path& folder) {
    const std::string name = pathToUtf8(folder.filename());
    return name.rfind("attempt-", 0) == 0 ? numberOf(name.substr(8)) : 0;
}
fs::path cellFolder(const fs::path& runDir, int cell) {
    char name[16];
    std::snprintf(name, sizeof name, "%03d", cell);
    return runDir / "cells" / name;
}

using Started = std::set<std::pair<int, int>>;

Started startedIn(const std::string& log) {
    Started out;
    std::istringstream lines(log);
    for (std::string line; std::getline(lines, line);) {
        std::istringstream row(line);
        std::string time, kind, cell, attempt;
        if (!std::getline(row, time, '\t') || !std::getline(row, kind, '\t') || !std::getline(row, cell, '\t') || !std::getline(row, attempt, '\t')) continue;
        if (kind == "start" && numberOf(cell) > 0 && numberOf(attempt) > 0) out.emplace(numberOf(cell), numberOf(attempt));
    }
    return out;
}

// The start lines of events.log. Every song of a run asks for them, so the last log read is kept until the file changes.
Started startedAttempts(const fs::path& runDir) {
    static std::mutex m;
    static fs::path lastFile;
    static std::uintmax_t lastSize = 0;
    static fs::file_time_type lastTime;
    static Started last;
    const fs::path file = runDir / "events.log";
    std::error_code ec;
    const auto size = fs::file_size(file, ec);
    if (ec) return {};
    const auto time = fs::last_write_time(file, ec);
    std::lock_guard<std::mutex> lock(m);
    if (!ec && file == lastFile && size == lastSize && time == lastTime) return last;
    const guard::Look log = guard::look(file, kMaxRecordBytes);
    if (log.state != guard::State::Readable) return {};
    const Started now = startedIn(log.text);
    if (!ec && log.text.size() == size) lastFile = file, lastSize = size, lastTime = time, last = now;
    return now;
}

}  // namespace

std::vector<std::pair<int, int>> startedWithoutFolder(const fs::path& runDir) {
    std::vector<std::pair<int, int>> out;
    for (const auto& [cell, attempt] : startedAttempts(runDir)) {
        std::error_code ec;
        if (!fs::exists(cellFolder(runDir, cell) / ("attempt-" + std::to_string(attempt)), ec) && !ec) out.emplace_back(cell, attempt);
    }
    return out;
}

int lastStartedAttempt(const fs::path& runDir, int cell) {
    int last = 0;
    std::error_code ec;
    for (fs::directory_iterator it(cellFolder(runDir, cell), ec), end; !ec && it != end; it.increment(ec)) last = std::max(last, attemptOf(it->path()));
    const Started started = startedAttempts(runDir);
    if (auto after = started.upper_bound({cell, 999999999}); after != started.begin())
        if (--after; after->first == cell) last = std::max(last, after->second);
    return last;
}

Result<PlannedCaps> plannedCaps(const fs::path& runDir, const Json& plan) {
    using R = Result<PlannedCaps>;
    PlannedCaps out;
    const std::string wayOut = ". Put back a copy of the file, or set the cap again with `factory plan` and --cap-usd-eq N --cell-worst-usd-eq N, "
                               "then approve the plan again; nothing was sent";
    if (!plan.contains("caps")) {
        const guard::Look consent = guard::look(runDir / "consent.json", kMaxRecordBytes);
        const auto c = consent.state == guard::State::Readable ? Json::parse(consent.text) : Result<Json>::fail("", "");
        if (c.ok() && c.value().contains("caps"))
            return R::fail("factory.cap_unreadable", "the plan " + shown(runDir / "run.json") +
                                                         " holds no cost cap, although the approval beside it names one" + wayOut);
        return out;
    }
    const Json& caps = plan["caps"];
    const auto amount = [&](const char* key) {
        const double v = caps[key].isNumber() ? caps[key].asDouble() : 0.0;
        return std::isfinite(v) && v > 0 && v <= 100000 ? v : 0.0;  // the range of usdCaps
    };
    out.capUsdEq = amount("usd_eq");
    out.cellWorstUsdEq = amount("cell_worst_usd_eq");
    if (out.capUsdEq <= 0 || out.cellWorstUsdEq <= 0 || out.cellWorstUsdEq > out.capUsdEq)
        return R::fail("factory.cap_unreadable", "the cost cap in the plan " + shown(runDir / "run.json") + " can't be read (it says " + caps.dump() + ")" + wayOut);
    return out;
}

std::vector<LostRecord> lostRecords(const fs::path& runDir) {
    std::vector<LostRecord> out;
    std::error_code ec;
    const fs::path cells = runDir / "cells";
    const auto folderLost = [&](int cell, const fs::path& folder) {
        out.push_back(LostRecord{cell, 0, folder, "the folder " + shown(folder) + " can't be read"});
    };
    const auto folders = [&](const fs::path& in, int cell) {
        std::vector<fs::path> found;
        for (fs::directory_iterator it(in, ec), end; !ec && it != end; it.increment(ec)) found.push_back(it->path());
        if (ec) folderLost(cell, in);
        ec.clear();
        std::sort(found.begin(), found.end());
        return found;
    };
    const auto recordLost = [&](int cell, int attempt, const guard::Look& look) {
        const fs::path file = cellFolder(runDir, cell) / ("attempt-" + std::to_string(attempt)) / "record.json";
        out.push_back(LostRecord{cell, attempt, file, guard::sentence(look, file, "the record")});
    };
    guard::Look gone;
    gone.state = guard::State::Gone;
    // Without the log nobody knows whether a song without a folder was sent.
    const guard::Look log = guard::look(runDir / "events.log", kMaxRecordBytes);
    if (!log.usable()) out.push_back(LostRecord{0, 1, runDir / "events.log", guard::sentence(log, runDir / "events.log", "the list of the started songs")});
    for (const auto& [cell, attempt] : startedWithoutFolder(runDir)) recordLost(cell, attempt, gone);
    if (!fs::exists(cells, ec) && !ec) return out;
    for (const fs::path& c : folders(cells, 0)) {
        const int cell = numberOf(pathToUtf8(c.filename()));
        if (cell == 0 || !fs::is_directory(c, ec)) continue;
        for (const fs::path& a : folders(c, cell)) {
            const int attempt = attemptOf(a);
            if (attempt == 0 || !fs::is_directory(a, ec)) continue;
            const fs::path file = a / "record.json";
            // The attempt's folder is made with its record, just before the send: a folder without one means that something was sent.
            const guard::Look look = guard::look(file, kMaxRecordBytes, [] { return true; }, recordProblem);
            if (!look.usable()) out.push_back(LostRecord{cell, attempt, file, guard::sentence(look, file, "the record")});
        }
    }
    return out;
}

Status checkRecords(const fs::path& runDir, const std::string& planSha256) {
    const std::vector<LostRecord> lost = lostRecords(runDir);
    if (lost.empty()) return okStatus();
    Json accepted;
    if (const guard::Look c = guard::look(runDir / "consent.json", kMaxRecordBytes); c.state == guard::State::Readable)
        if (const auto j = Json::parse(c.text); j.ok() && j.value()["plan_sha256"].asString() == planSha256) accepted = j.value()[kLostRecordsKey];
    for (const LostRecord& l : lost) {
        bool known = false;
        if (accepted.isArray())
            for (const auto& a : accepted.asArray()) known = known || (a["cell"].asInt(-1) == l.cell && a["attempt"].asInt(-1) == l.attempt);
        if (known) continue;
        return Status::fail("factory.record_unreadable",
                            (l.cell > 0 ? "cell " + std::to_string(l.cell) + ": " : std::string()) + l.sentence +
                                ", so its cost, a limit it met or a safety stop is not known. Put back a copy of the file, or check the account and approve "
                                "the plan again with `factory consent --run DIR --plan-sha256 SHA` to go on without it: a cost that can't be read then "
                                "counts at the planned worst case; nothing was sent");
    }
    return okStatus();
}

Json lostRecordsAccepted(const fs::path& runDir) {
    JsonArray out;
    for (const LostRecord& l : lostRecords(runDir))
        out.push_back(Json(JsonObject{{"cell", Json(l.cell)}, {"attempt", Json(l.attempt)}, {"why", Json(l.sentence)}}));
    return Json(std::move(out));
}

Result<std::string> releasedBy(const fs::path& runDir) {
    const fs::path file = runDir / "release.json";
    std::string author;
    const guard::Look look = guard::look(file, kMaxRecordBytes, {}, [&](const std::string& text) -> std::string {
        const auto j = Json::parse(text);
        if (!j.ok() || !j.value().isObject()) return "it is damaged";
        if (j.value()["author"].isString()) author = j.value()["author"].asString();
        if (author.empty()) return "it does not say who released the batch";
        if (!j.value()["released_at"].isInt() || j.value()["released_at"].asInt() <= 0) return "it does not say when the batch was released";
        return "";
    });
    if (!look.usable())
        return Result<std::string>::fail("factory.release_unreadable", guard::sentence(look, file, "the pilot's release") +
                                                                           ", so the rest of the batch is not released. Read the pilot songs and release it again with "
                                                                           "`factory release --run DIR --author NAME`; the old file is kept under another name; nothing was sent");
    return look.state == guard::State::Readable ? author : std::string();
}

}  // namespace mg::ai::factory
