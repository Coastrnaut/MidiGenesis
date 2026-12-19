// MG-1515: `mg_evidence run-report` (specs/1515-mg-1515-experiment-runner-mg-evidence-musician-present-part-2).
// For each factory song record: the cause class of a failed AI run from a fixed list (names shared with the batch
// runner's classes, MG-3668), the failure code and message behind it, and whether a repair was tried. Read-only.
#include "../commands.h"
#include "song_folder.h"

#include <map>

namespace mgevidence {

namespace {

using mg::Json;

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
    return s;
}
bool hasAny(const std::string& code, std::initializer_list<const char*> words) {
    const std::string l = lower(code);
    for (const char* w : words)
        if (l.find(w) != std::string::npos) return true;
    return false;
}

struct Row {
    std::string cls, code, message;
};

// Spec FR-002, first match wins.
Row classify(const musician::SongScan& s) {
    if (s.unreadable() || !s.check.problems.empty()) return {"record_broken", s.check.problems.empty() ? "" : s.check.problems.front().code, s.firstProblem()};
    const std::string st = s.check.state;
    if (st == "replied" || st == "delivered") return {"none", "", ""};
    if (st == "held") {
        std::string reasons;
        for (auto it = s.events.rbegin(); it != s.events.rend(); ++it)
            if ((*it)["kind"].asString() == "state") {
                for (const auto& r : (*it)["data"]["reasons"].asArray()) reasons += (reasons.empty() ? "" : "; ") + (r.isString() ? r.asString() : r.dump());
                break;
            }
        return {"held", "held", reasons};
    }
    if (st == "planned") return {"not_sent", "", ""};
    if (s.sendOpen) return {"interrupted", "", "a send has no result (it may have reached the provider)"};
    const std::string code = s.lastFailure["code"].asString(), message = s.lastFailure["message"].asString();
    const std::string o = s.lastOutcome;
    std::string cls = "other";
    if (o == "timeout") cls = "timeout";
    else if (o == "uncertain") cls = "uncertain";
    else if (o == "refused") cls = hasAny(code, {"spend", "credit", "billing", "usage_limit", "usage limit"}) ? "spend"
                                   : hasAny(code, {"rate", "overload"})                                     ? "rate_limit"
                                                                                                             : "refused_by_model";
    else if (o == "failed") cls = hasAny(code, {"malformed", "empty", "parse"}) ? "malformed" : "other";
    return {cls, code, message};
}

struct Repairs {
    int count = 0;
    std::string last;
};
Repairs repairsOf(const musician::SongScan& s) {
    Repairs r;
    bool awaiting = false;
    for (const auto& e : s.events) {
        const std::string kind = e["kind"].asString();
        if (kind == "repair") {
            ++r.count;
            r.last = "recorded";
            awaiting = false;
        } else if (kind == "send" && e["data"]["attempt"].asString().rfind("repair-", 0) == 0) {
            ++r.count;
            r.last = "none";
            awaiting = true;
        } else if (kind == "send") {
            awaiting = false;
        } else if (kind == "result" && awaiting) {
            r.last = e["data"]["outcome"].asString();
            awaiting = false;
        }
    }
    return r;
}

Outcome run(const Args& a) {
    const auto songs = musician::songFolders(a);
    const bool failedOnly = a.flag("failed-only");
    Json rows = Json::array();
    std::map<std::string, std::int64_t> counts;
    std::string text = "song\tstate\tclass\tcode\trepair_tried\trepairs\tlast_repair_outcome\n";
    for (const auto& dir : songs) {
        const auto s = musician::scanSong(dir);
        const Row c = classify(s);
        const Repairs rp = repairsOf(s);
        ++counts[c.cls];
        if (failedOnly && c.cls == "none") continue;
        Json row = Json::object();
        row["song"] = s.name;
        row["state"] = s.check.state;
        row["class"] = c.cls;
        row["code"] = c.code;
        row["message"] = c.message;
        row["repair_tried"] = rp.count > 0;
        row["repairs"] = rp.count;
        row["last_repair_outcome"] = rp.last;
        rows.push(row);
        text += s.name + "\t" + s.check.state + "\t" + c.cls + "\t" + (c.code.empty() ? "-" : c.code) + "\t" + (rp.count > 0 ? "yes" : "no") + "\t" +
                std::to_string(rp.count) + "\t" + (rp.last.empty() ? "-" : rp.last) + "\n";
    }
    Json result = Json::object();
    result["schema"] = "mg.evidence.run_report/1";
    Json cj = Json::object();
    for (const auto& [k, n] : counts) cj[k] = n;
    result["counts"] = cj;
    result["songs"] = rows;
    Outcome o = Outcome::ok(result);
    o.text = text;
    return o;
}

}  // namespace

Command runReportCommand() {
    Command c;
    c.name = "run-report";
    c.summary = "per AI song run: the cause class of a failure and whether a repair was tried (MG-1515)";
    c.schema = "mg.evidence.run_report/1";
    c.usage = "(--song DIR)... | --songs PARENT [--failed-only] [--json]";
    c.valueOptions = {"songs"};
    c.listOptions = {"song"};
    c.flagOptions = {"failed-only"};
    c.run = run;
    return c;
}

}  // namespace mgevidence
