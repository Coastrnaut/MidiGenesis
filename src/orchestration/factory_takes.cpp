// MG-3031: see include/midigenesis/orchestration/factory_takes.h.
#include "midigenesis/orchestration/factory_takes.h"

#include <algorithm>
#include <filesystem>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

namespace mg::orch::factory {
namespace fs = std::filesystem;

namespace {

std::vector<int> attemptNumbers(const fs::path& dir) {
    std::vector<int> out;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const std::string name = pathToUtf8(e.path().filename());
        if (!e.is_directory(ec) || name.rfind("attempt-", 0) != 0 || name.size() == 8) continue;
        const std::string digits = name.substr(8);
        if (digits.size() > 9 || !std::all_of(digits.begin(), digits.end(), [](char c) { return c >= '0' && c <= '9'; })) continue;
        const int n = std::stoi(digits);
        if (n > 0 && std::to_string(n) == digits) out.push_back(n);
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> reasonCodes(const Json& reasons) {
    std::vector<std::string> out;
    if (!reasons.isArray()) return out;
    for (const auto& r : reasons.asArray()) out.push_back(r["code"].asString());
    return out;
}

TakeEntry entryOf(const fs::path& dir, int n) {
    TakeEntry t;
    t.attempt = n;
    const std::string rel = "attempt-" + std::to_string(n);
    const fs::path adir = dir / rel;
    std::error_code ec;
    if (!fs::is_regular_file(adir / "post.json", ec)) {
        t.reason = kTakeNotPosted;
        return t;
    }
    auto bytes = readText(pathToUtf8(adir / "post.json"));
    auto post = bytes.ok() ? Json::parse(bytes.value()) : Result<Json>::fail("factory.io", "unreadable");
    if (!post.ok() || !post.value().isObject() || !post.value()["built"].isBool()) {
        t.reason = kTakeUnreadable;
        return t;
    }
    const Json& p = post.value();
    t.kind = p["kind"].asString();
    t.state = p["state"].asString();
    if (!p["built"].asBool()) {
        t.reason = kTakeNotBuilt;
        t.details = reasonCodes(p["reasons"]);
        return t;
    }
    const std::string recorded = p["outputs"]["midi"].asString();
    if (!fs::is_regular_file(adir / "song.mid", ec)) {
        t.reason = kTakeMissing;
        return t;
    }
    auto midi = readText(pathToUtf8(adir / "song.mid"));
    if (!midi.ok() || recorded.size() != 64 || sha256Hex(midi.value()) != recorded) {
        t.reason = kTakeDiffers;
        return t;
    }
    t.path = rel + "/song.mid";
    t.sha256 = recorded;
    t.details = reasonCodes(p["reasons"]);  // a built take the judge held keeps its link; its reasons stand beside it
    return t;
}

}  // namespace

Result<TakeHistory> takeHistory(const std::string& songDir) {
    const fs::path dir = pathFromUtf8(songDir);
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return Result<TakeHistory>::fail("factory.io", songDir + " is not a song folder");
    TakeHistory h;
    for (int n : attemptNumbers(dir)) {
        TakeEntry t = entryOf(dir, n);
        if (t.reason && (*t.reason == kTakeMissing || *t.reason == kTakeDiffers || *t.reason == kTakeUnreadable)) h.clean = false;
        h.attempts.push_back(std::move(t));
    }
    return h;
}

Json TakeHistory::toJson(const std::string& song) const {
    Json j = Json::object();
    j["schema"] = kTakesSchema;
    j["song"] = song;
    j["clean"] = clean;
    j["scope"] = "attempt folders only; the song's event log is checked by factory state";
    Json list = Json::array();
    for (const auto& t : attempts) {
        Json e = Json::object();
        e["attempt"] = t.attempt;
        e["kind"] = t.kind;
        e["state"] = t.state;
        if (t.path) {
            Json take = Json::object();
            take["path"] = *t.path;
            take["sha256"] = *t.sha256;
            e["take"] = take;
        } else {
            e["take"] = Json();
        }
        e["reason"] = t.reason ? Json(*t.reason) : Json();
        Json d = Json::array();
        for (const auto& x : t.details) d.push(x);
        e["details"] = d;
        list.push(e);
    }
    j["attempts"] = list;
    return j;
}

}  // namespace mg::orch::factory
