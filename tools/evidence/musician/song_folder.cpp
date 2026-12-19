// G004: factory song folder reading for the musician commands (see song_folder.h).
#include "song_folder.h"

#include <algorithm>
#include <set>
#include <sstream>

namespace mgevidence::musician {

bool SongScan::brokenChain() const {
    for (const auto& p : check.problems)
        if (p.code != "factory.record_mismatch") return true;
    return false;
}

bool SongScan::logUntrusted() const {
    for (const auto& p : check.problems)
        if (p.code == "factory.record_chain" || p.code == "factory.record_schema") return true;
    return false;
}

bool SongScan::mismatchOn(const std::string& path) const {
    for (const auto& p : check.problems)
        if (p.code == "factory.record_mismatch" && p.detail.rfind(path + ":", 0) == 0) return true;
    return false;
}

std::string SongScan::firstProblem() const {
    if (check.problems.empty()) return {};
    return check.problems.front().code + ": " + check.problems.front().detail;
}

SongScan scanSong(const fs::path& dir) {
    SongScan s;
    s.dir = dir;
    s.name = pathToUtf8(dir.filename());
    if (s.name.empty()) s.name = pathToUtf8(dir.parent_path().filename());
    s.check = mg::factory::checkRecord(pathToUtf8(dir));
    // MG-1516: files under fragments/ are the musician's scratch; one that no event names is not a record problem here.
    auto& ps = s.check.problems;
    ps.erase(std::remove_if(ps.begin(), ps.end(), [](const mg::factory::RecordProblem& p) {
                 return p.code == "factory.record_unrecorded" && p.detail.rfind("fragments/", 0) == 0;
             }),
             ps.end());
    if (s.unreadable()) return s;
    const std::string log = readBytes(dir / mg::factory::kEventsFile).value_or("");
    std::istringstream lines(log);
    std::string line;
    std::set<std::string> seen;
    while (std::getline(lines, line)) {
        auto e = mg::Json::parse(line);
        if (!e.ok() || !e.value().isObject()) break;
        const mg::Json ev = e.value();
        const std::string kind = ev["kind"].asString();
        if (kind == "send") {
            s.sendOpen = true;
        } else if (kind == "result") {
            s.sendOpen = false;
            s.lastOutcome = ev["data"]["outcome"].asString();
            s.lastFailure = ev["data"]["failure"];
        } else if (kind == "step" && ev["data"]["name"].asString() == "midi" && !ev["files"].asArray().empty()) {
            s.midiPath = ev["files"].asArray().front()["path"].asString();
            s.midiSha = ev["files"].asArray().front()["after"].asString();
        }
        for (const auto& f : ev["files"].asArray())
            if (seen.insert(f["path"].asString()).second) s.recordedFiles.push_back(f["path"].asString());
        s.events.push_back(ev);
    }
    return s;
}

std::vector<fs::path> songFolders(const Args& a) {
    const auto it = a.lists.find("song");
    const std::vector<std::string> given = it == a.lists.end() ? std::vector<std::string>{} : it->second;
    const auto parent = a.value("songs");
    if (given.empty() == !parent.has_value())
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "give --song DIR (one or more) or --songs PARENT, not both");
    std::vector<fs::path> out;
    if (parent) {
        const fs::path p = pathFromUtf8(*parent);
        std::error_code ec;
        if (!fs::is_directory(p, ec)) throw EvidenceError(kExitIo, "evidence.io.read", *parent + " is not a folder");
        std::vector<std::string> names;
        for (const auto& e : fs::directory_iterator(p, ec))
            if (e.is_directory() && fs::exists(e.path() / mg::factory::kRecordFile)) names.push_back(pathToUtf8(e.path().filename()));
        std::sort(names.begin(), names.end());
        for (const auto& n : names) out.push_back(p / pathFromUtf8(n));
    } else {
        for (const auto& g : given) out.push_back(pathFromUtf8(g));
    }
    if (out.empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "no song folder found");
    std::set<std::string> names;
    for (const auto& d : out) {
        std::string n = pathToUtf8(d.filename());
        if (n.empty()) n = pathToUtf8(d.parent_path().filename());
        if (!names.insert(n).second)
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "two song folders are named " + n);
    }
    return out;
}

}  // namespace mgevidence::musician
