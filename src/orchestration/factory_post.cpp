// MG-3657: the song factory post-step, events and checker (include/midigenesis/orchestration/factory_post.h).
#include "midigenesis/orchestration/factory_post.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/analysis/factory_extra.h"
#include "midigenesis/analysis/factory_judge.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"

namespace mg::orch::factory {

namespace fs = std::filesystem;
namespace judge = mg::analysis::factory;

namespace {

template <class T>
Result<T> failR(const std::string& code, const std::string& message) { return Result<T>::fail(code, message); }

bool strictOutcomeText(const std::string& v) { return v == "strict pass" || v == "strict_pass"; }

Status guardPath(const std::string& path) {
    if (path.empty()) return okStatus();
    auto g = analysis::corpus::holdoutGuard(path);
    if (!g.ok()) return Status::fail("factory.holdout_path", g.error().message);
    return okStatus();
}

Result<std::string> readFile(const std::string& path, std::size_t limit = 64u * 1024u * 1024u) {
    auto r = platform::readLimited(pathFromUtf8(path), limit);
    if (!r.ok()) return failR<std::string>("factory.io", "cannot read " + path + ": " + r.error().message);
    return r.value();
}

// Writes a new file and never replaces one (placeNewFile: the name is taken only if nothing has it).
Status writeNew(const fs::path& target, const std::string& bytes) {
    static std::atomic<unsigned> counter{0};
    const fs::path tmp = target.parent_path() /
                         ("." + pathToUtf8(target.filename()) + ".new-" + std::to_string(++counter) + "-" +
                          std::to_string(std::chrono::steady_clock::now().time_since_epoch().count() % 1000000007));
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return Status::fail("factory.io", "cannot create " + pathToUtf8(tmp));
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        out.flush();
        if (!out) {
            out.close();
            std::error_code ec;
            fs::remove(tmp, ec);
            return Status::fail("factory.io", "cannot write " + pathToUtf8(tmp));
        }
    }
    auto st = platform::placeNewFile(tmp, target);
    if (!st.ok() && st.error().code != "io.folder_flush") {
        std::error_code ec;
        fs::remove(tmp, ec);
        return Status::fail(st.error().code == "io.exists" ? "factory.attempt_exists" : "factory.io",
                            "cannot place " + pathToUtf8(target) + ": " + st.error().message);
    }
    return okStatus();
}

// Civil date from days since 1970-01-01 (Howard Hinnant's algorithm), so no time-zone library is needed.
std::string isoTime(long long secs, int offsetHours) {
    secs += static_cast<long long>(offsetHours) * 3600;
    long long days = secs >= 0 ? secs / 86400 : -((-secs + 86399) / 86400);
    long long rem = secs - days * 86400;
    days += 719468;
    const long long era = (days >= 0 ? days : days - 146096) / 146097;
    const long long doe = days - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = yoe + era * 400;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    const long long d = doy - (153 * mp + 2) / 5 + 1;
    const long long m = mp < 10 ? mp + 3 : mp - 9;
    if (m <= 2) ++y;
    char buf[48];
    std::snprintf(buf, sizeof buf, "%04lld-%02lld-%02lldT%02lld:%02lld:%02lld%s", y, m, d, rem / 3600, rem % 3600 / 60, rem % 60,
                  offsetHours == 0 ? "Z" : "-05:00");
    return buf;
}

std::pair<std::string, std::string> nowTimes() {
    const long long secs = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    return {isoTime(secs, 0), isoTime(secs, -5)};
}

// The attempt numbers present in the song folder.
std::vector<int> attempts(const fs::path& dir) {
    std::vector<int> out;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return out;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const std::string name = pathToUtf8(e.path().filename());
        if (!e.is_directory() || name.rfind("attempt-", 0) != 0) continue;
        try {
            std::size_t used = 0;
            const int n = std::stoi(name.substr(8), &used);
            if (used == name.size() - 8 && n > 0) out.push_back(n);
        } catch (...) {
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

// A lock folder around event appends, so two writers never lose a line.
struct Lock {
    fs::path path;
    bool held = false;
    explicit Lock(const fs::path& dir) : path(dir / "events.lock") {
        std::error_code ec;
        held = fs::create_directory(path, ec);
    }
    ~Lock() {
        if (!held) return;
        std::error_code ec;
        fs::remove(path, ec);
    }
};

// Appends one canonical line to events.jsonl (atomic replace with the old bytes as an exact prefix). Caller holds the lock.
Result<Json> appendLine(const fs::path& dir, Json event) {
    auto events = readEvents(pathToUtf8(dir));
    if (!events.ok()) return events.error();
    const fs::path file = dir / kEventsFile;
    std::string old;
    std::error_code ec;
    if (fs::exists(file, ec)) {
        auto r = readFile(pathToUtf8(file));
        if (!r.ok()) return r.error();
        old = r.value();
    }
    std::string prev;
    if (!events.value().empty()) prev = sha256Hex(events.value().back().dump());
    const auto [utc, est] = nowTimes();
    event["schema"] = kEventSchema;
    event["seq"] = static_cast<std::int64_t>(events.value().size() + 1);
    event["prev_sha256"] = prev;
    event["time_utc"] = utc;
    event["time_est"] = est;
    const std::string line = event.dump();
    if (old.empty()) {
        if (auto st = writeNew(file, line + "\n"); !st.ok()) return st.error();
    } else {
        if (auto st = platform::saveAtomic(file, old + line + "\n"); !st.ok() && st.error().code != "io.folder_flush")
            return failR<Json>("factory.io", "cannot append to " + pathToUtf8(file) + ": " + st.error().message);
    }
    return event;
}

Json fileEntry(const std::string& rel, const std::string& before, const std::string& after) {
    Json f = Json::object();
    f["path"] = rel;
    f["before"] = before;
    f["after"] = after;
    return f;
}

// The last recorded after-hash of every path named by an event.
std::map<std::string, std::string> recorded(const std::vector<Json>& events) {
    std::map<std::string, std::string> out;
    for (const auto& e : events)
        for (const auto& f : e["files"].asArray()) out[f["path"].asString()] = f["after"].asString();
    return out;
}

bool safeRelative(const std::string& rel) {
    if (rel.empty()) return false;
    const fs::path p = pathFromUtf8(rel);
    if (p.is_absolute() || p.has_root_name() || p.has_root_directory()) return false;
    for (const auto& part : p)
        if (part == "..") return false;
    return true;
}

std::string genericRel(const fs::path& base, const fs::path& p) { return pathToGenericUtf8(fs::relative(p, base)); }

// The chart text of a reply: the lines between BEGIN CHART and END CHART when both are there, else the whole reply.
std::string chartOfReply(const std::string& reply) {
    std::vector<std::string> lines;
    std::string cur;
    std::istringstream in(reply);
    std::string line;
    int begin = -1, end = -1, i = 0;
    std::vector<std::string> all;
    while (std::getline(in, line)) {
        std::string t = line;
        if (!t.empty() && t.back() == '\r') t.pop_back();
        const auto a = t.find_first_not_of(" \t");
        const auto b = t.find_last_not_of(" \t");
        const std::string trimmed = a == std::string::npos ? "" : t.substr(a, b - a + 1);
        if (trimmed == "BEGIN CHART" && begin < 0) begin = i;
        else if (trimmed == "END CHART" && begin >= 0 && end < 0) end = i;
        all.push_back(line);
        ++i;
    }
    if (begin < 0 || end < 0) return reply;
    std::string out;
    for (int k = begin + 1; k < end; ++k) out += all[static_cast<std::size_t>(k)] + "\n";
    return out;
}

bool hasChartStatement(const std::string& text) {
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        const auto a = line.find_first_not_of(" \t");
        if (a == std::string::npos) continue;
        const std::string t = line.substr(a);
        auto word = [&](const char* w) {
            const std::size_t n = std::char_traits<char>::length(w);
            return t.compare(0, n, w) == 0 && (t.size() == n || t[n] == ' ' || t[n] == '\t' || t[n] == '\r');
        };
        if (word("SONG") || word("PAT")) return true;
    }
    return false;
}

Json reason(const std::string& code, const std::string& message) {
    Json r = Json::object();
    r["code"] = code;
    r["message"] = message;
    return r;
}

// Fingerprints from a file (number -> fingerprint) or a folder (every */fingerprint.json with its number).
Status loadCatalogue(const std::string& path, std::vector<std::pair<std::string, judge::Fingerprint>>& out, Json& inputs) {
    if (auto g = guardPath(path); !g.ok()) return g;
    std::error_code ec;
    const fs::path p = pathFromUtf8(path);
    if (fs::is_directory(p, ec)) {
        std::vector<fs::path> files;
        for (auto it = fs::recursive_directory_iterator(p, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            if (it->is_regular_file() && it->path().filename() == "fingerprint.json") files.push_back(it->path());
        }
        if (ec) return Status::fail("factory.io", "cannot list the catalogue folder " + path);
        std::sort(files.begin(), files.end());
        std::string listing;
        for (const auto& f : files) {
            auto bytes = readFile(pathToUtf8(f));
            if (!bytes.ok()) return bytes.error();
            auto j = Json::parse(bytes.value());
            if (!j.ok()) return Status::fail("factory.catalogue.bad", pathToUtf8(f) + ": " + j.error().message);
            auto fp = judge::fingerprintFromJson(j.value());
            if (!fp.ok()) return Status::fail(fp.error().code, pathToUtf8(f) + ": " + fp.error().message);
            out.emplace_back(j.value()["number"].asString(), fp.value());
            listing += genericRel(p, f) + " " + sha256Hex(bytes.value()) + "\n";
        }
        inputs["catalogue:" + path] = sha256Hex(listing);
        return okStatus();
    }
    auto bytes = readFile(path);
    if (!bytes.ok()) return bytes.error();
    auto j = Json::parse(bytes.value());
    if (!j.ok() || !j.value().isObject()) return Status::fail("factory.catalogue.bad", path + ": not a JSON object of fingerprints");
    for (const auto& [nr, v] : j.value().asObject()) {
        auto fp = judge::fingerprintFromJson(v);
        if (!fp.ok()) return Status::fail(fp.error().code, path + " " + nr + ": " + fp.error().message);
        out.emplace_back(nr, fp.value());
    }
    inputs["catalogue:" + path] = sha256Hex(bytes.value());
    return okStatus();
}

const std::set<std::string>& eventKinds() {
    static const std::set<std::string> k = {"join", "repair", "hand", "rebuild", "override", "render", "deliver", "listen"};
    return k;
}

}  // namespace

std::string toolAuthor() { return std::string("tool:midigenesis@") + MIDIGENESIS_VERSION; }

bool validAuthor(const std::string& a) {
    for (const char* p : {"person:", "agent:"})
        if (a.rfind(p, 0) == 0 && a.size() > std::char_traits<char>::length(p)) return true;
    if (a.rfind("tool:", 0) == 0) {
        const auto at = a.find('@');
        return at != std::string::npos && at > 5 && at + 1 < a.size();
    }
    return false;
}

Result<std::string> fileSha256(const std::string& path) {
    std::error_code ec;
    if (!fs::exists(pathFromUtf8(path), ec)) return std::string();
    auto h = sha256File(path);
    if (!h.ok()) return failR<std::string>("factory.io", "cannot read " + path + ": " + h.error().message);
    return h.value().first;
}

Result<std::vector<Json>> readEvents(const std::string& songDir) {
    const fs::path file = pathFromUtf8(songDir) / kEventsFile;
    std::vector<Json> out;
    std::error_code ec;
    if (!fs::exists(file, ec)) return out;
    auto bytes = readFile(pathToUtf8(file));
    if (!bytes.ok()) return bytes.error();
    std::istringstream in(bytes.value());
    std::string line, prev;
    std::int64_t seq = 0;
    while (std::getline(in, line)) {
        if (line.empty()) return failR<std::vector<Json>>("factory.event_chain_broken", "an empty line in events.jsonl after event " + std::to_string(seq));
        auto j = Json::parse(line);
        if (!j.ok() || !j.value().isObject())
            return failR<std::vector<Json>>("factory.event_chain_broken", "event " + std::to_string(seq + 1) + " is not a JSON object");
        const Json& e = j.value();
        if (e.dump() != line || e["schema"].asString() != kEventSchema || e["seq"].asInt(-1) != seq + 1 || e["prev_sha256"].asString() != prev ||
            !e["files"].isArray())
            return failR<std::vector<Json>>("factory.event_chain_broken", "event " + std::to_string(seq + 1) + " does not follow event " + std::to_string(seq) +
                                                                              " (changed, reordered or not canonical)");
        prev = sha256Hex(line);
        ++seq;
        out.push_back(e);
    }
    if (!bytes.value().empty() && bytes.value().back() != '\n')
        return failR<std::vector<Json>>("factory.event_chain_broken", "events.jsonl does not end with a whole line");
    return out;
}

Result<Json> songState(const std::string& songDir) {
    auto events = readEvents(songDir);
    if (!events.ok()) return events.error();
    Json s = Json::object();
    s["state"] = "empty";
    s["attempt"] = Json();
    s["reasons"] = Json::array();
    s["overrides"] = Json::array();
    int attempt = 0;
    for (const auto& e : events.value())
        if (e["kind"].asString() == "post") attempt = static_cast<int>(e["attempt"].asInt());
    if (!attempt) return s;
    s["attempt"] = attempt;
    auto bytes = readFile(pathToUtf8(pathFromUtf8(songDir) / ("attempt-" + std::to_string(attempt)) / "post.json"));
    if (!bytes.ok()) return bytes.error();
    auto post = Json::parse(bytes.value());
    if (!post.ok()) return failR<Json>("factory.record_mismatch", "attempt " + std::to_string(attempt) + " post.json is not JSON");
    std::set<std::string> waived;
    bool delivered = false;
    Json overrides = Json::array();
    for (const auto& e : events.value()) {
        if (e["attempt"].asInt() != attempt) continue;
        if (e["kind"].asString() == "override") {
            waived.insert(e["rule"].asString());
            Json o = Json::object();
            o["rule"] = e["rule"];
            o["author"] = e["author"];
            o["reason"] = e["reason"];
            o["seq"] = e["seq"];
            overrides.push(o);
        }
        if (e["kind"].asString() == "deliver") delivered = true;
    }
    Json reasons = Json::array();
    for (const auto& r : post.value()["reasons"].asArray()) {
        const std::string code = r["code"].asString();
        // An exemption never clears a repair without an owner order, nor a riff likeness above kOverrideRiffCap (owner 200).
        const bool capped = code == "factory.likeness.riff" && r["value"].asDouble() > kOverrideRiffCap;
        if (waived.count(code) && code != "factory.repair.no_owner_order" && !capped) continue;
        reasons.push(r);
    }
    s["reasons"] = reasons;
    s["overrides"] = overrides;
    s["state"] = delivered ? "delivered" : reasons.size() ? "held" : "ready";
    return s;
}

Result<Json> checkSong(const std::string& songDir, const std::vector<std::string>& ignore) {
    Json out = Json::object();
    out["schema"] = kCheckSchema;
    Json problems = Json::array();
    auto problem = [&](const std::string& code, const std::string& path, const std::string& rec, const std::string& act) {
        Json p = Json::object();
        p["code"] = code;
        p["path"] = path;
        p["recorded"] = rec;
        p["actual"] = act;
        problems.push(p);
    };
    const fs::path dir = pathFromUtf8(songDir);
    auto events = readEvents(songDir);
    if (!events.ok()) {
        if (events.error().code != "factory.event_chain_broken") return events.error();
        problem("factory.event_chain_broken", kEventsFile, "", events.error().message);
        out["ok"] = false;
        out["problems"] = problems;
        return out;
    }
    const std::set<std::string> skip(ignore.begin(), ignore.end());
    const auto rec = recorded(events.value());
    for (const auto& [path, after] : rec) {
        if (skip.count(path)) continue;
        auto now = fileSha256(pathToUtf8(dir / pathFromUtf8(path)));
        if (!now.ok()) return now.error();
        if (now.value() != after) problem("factory.record_mismatch", path, after, now.value());
    }
    std::error_code ec;
    if (fs::is_directory(dir, ec)) {
        for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            const std::string rel = genericRel(dir, it->path());
            if (it->is_directory()) {
                if (rel == "events.lock") it.disable_recursion_pending();
                continue;
            }
            if (rel == kEventsFile || skip.count(rel)) continue;
            if (!rec.count(rel)) {
                auto now = fileSha256(pathToUtf8(it->path()));
                problem("factory.record_mismatch", rel, "", now.ok() ? now.value() : "");
            }
        }
    }
    out["ok"] = problems.size() == 0;
    out["problems"] = problems;
    auto st = songState(songDir);
    if (st.ok()) {
        out["state"] = st.value()["state"];
        out["attempt"] = st.value()["attempt"];
        out["reasons"] = st.value()["reasons"];
        out["overrides"] = st.value()["overrides"];
    } else {
        problem(st.error().code, "", "", st.error().message);
        out["ok"] = false;
        out["problems"] = problems;
    }
    return out;
}

Result<Json> appendEvent(const EventOptions& o) {
    using R = Result<Json>;
    if (auto g = guardPath(o.songDir); !g.ok()) return g.error();
    if (!eventKinds().count(o.kind)) return R::fail("factory.usage", "--kind must be join, repair, hand, rebuild, override, render, deliver or listen");
    if (o.kind == "listen" && o.author.rfind("person:", 0) != 0)
        return R::fail("factory.usage", "only a person records listening (--author person:NAME); the note goes in --reason");
    if (!validAuthor(o.author)) return R::fail("factory.usage", "--author must be person:NAME, tool:NAME@VERSION or agent:SESSION");
    if (o.reason.empty()) return R::fail("factory.usage", "--reason is required");
    if (o.kind == "override" && o.rule.empty()) return R::fail("factory.usage", "an override names the rule it waives (--rule CODE)");
    if (o.kind == "repair" && o.ownerOrder.empty())
        return R::fail("factory.usage", "a repair names the owner's order (--owner-order: a decision number or a quote with its time)");
    if (o.kind == "rebuild" && (o.fromVersion.empty() || o.toVersion.empty()))
        return R::fail("factory.usage", "a rebuild names the old and new versions (--from-version, --to-version)");
    const fs::path dir = pathFromUtf8(o.songDir);
    const auto have = attempts(dir);
    if (std::find(have.begin(), have.end(), o.attempt) == have.end())
        return R::fail("factory.usage", "attempt " + std::to_string(o.attempt) + " does not exist in " + o.songDir);
    std::vector<std::string> rels;
    for (const auto& f : o.files) {
        const std::string rel = pathToGenericUtf8(pathFromUtf8(f).lexically_normal());
        if (!safeRelative(rel) || rel == kEventsFile) return R::fail("factory.usage", "--file must be a path inside the song folder: " + f);
        rels.push_back(rel);
    }
    Lock lock(dir);
    if (!lock.held) return R::fail("factory.busy", "another writer holds " + pathToUtf8(lock.path));
    auto check = checkSong(o.songDir, rels);
    if (!check.ok()) return check.error();
    if (!check.value()["ok"].asBool()) {
        const auto& p = check.value()["problems"].asArray().front();
        return R::fail(p["code"].asString(), "the song folder does not match its events: " + p["path"].asString() + " recorded " +
                                                 p["recorded"].asString() + ", actual " + p["actual"].asString());
    }
    auto events = readEvents(o.songDir);
    if (!events.ok()) return events.error();
    const auto rec = recorded(events.value());
    Json files = Json::array();
    for (const auto& rel : rels) {
        auto now = fileSha256(pathToUtf8(dir / pathFromUtf8(rel)));
        if (!now.ok()) return now.error();
        auto it = rec.find(rel);
        files.push(fileEntry(rel, it == rec.end() ? "" : it->second, now.value()));
    }
    Json e = o.extra.isObject() ? o.extra : Json::object();
    e["kind"] = o.kind;
    e["attempt"] = o.attempt;
    e["author"] = o.author;
    e["reason"] = o.reason;
    e["files"] = files;
    if (!o.rule.empty()) e["rule"] = o.rule;
    if (!o.ownerOrder.empty()) e["owner_order"] = o.ownerOrder;
    if (!o.fromVersion.empty()) e["from_version"] = o.fromVersion;
    if (!o.toVersion.empty()) e["to_version"] = o.toVersion;
    return appendLine(dir, e);
}

Result<PostResult> postReply(const PostOptions& o) {
    using R = Result<PostResult>;
    static const std::set<std::string> kinds = {"first", "join", "repair", "hand", "rebuild"};
    if (!kinds.count(o.kind)) return R::fail("factory.usage", "--kind must be first, join, repair, hand or rebuild");
    const auto ruleSet = judge::ruleSetFromName(o.rules);
    if (!ruleSet) return R::fail("factory.usage", "--rules must be judge-400 or judge-strict");
    const std::string author = o.author.empty() ? toolAuthor() : o.author;
    if (!validAuthor(author)) return R::fail("factory.usage", "--author must be person:NAME, tool:NAME@VERSION or agent:SESSION");
    if (o.kind != "first" && o.reason.empty()) return R::fail("factory.usage", "a " + o.kind + " attempt needs --reason");
    if (!o.binding.empty() && o.parentChart.empty()) return R::fail("factory.usage", "--binding belongs to a song with --parent");
    if (!o.coverage.empty() && o.parentChart.empty()) return R::fail("factory.usage", "--coverage belongs to a song with --parent");
    for (const auto& p : {o.reply, o.songDir, o.parentChart, o.binding, o.coverage})
        if (auto g = guardPath(p); !g.ok()) return g.error();
    for (const auto& [n, p] : o.pins) {
        if (n.empty()) return R::fail("factory.usage", "--pin needs NAME=FILE");
        if (auto g = guardPath(p); !g.ok()) return g.error();
    }

    // Every input is read and hashed before anything is written.
    auto reply = readFile(o.reply, 16u * 1024u * 1024u);
    if (!reply.ok()) return reply.error();
    Json inputs = Json::object();
    inputs["reply"] = sha256Hex(reply.value());
    for (const auto& [n, p] : o.pins) {
        auto h = fileSha256(p);
        if (!h.ok()) return h.error();
        if (h.value().empty()) return R::fail("factory.io", "pinned file not found: " + p);
        inputs["pin:" + n] = h.value();
    }
    std::vector<std::pair<std::string, judge::Fingerprint>> catalogue;
    for (const auto& c : o.catalogues)
        if (auto st = loadCatalogue(c, catalogue, inputs); !st.ok()) return st.error();
    Json binding;
    std::string bindingSha, coverageSha;
    Json coverageDoc;
    if (!o.parentChart.empty()) {
        auto h = fileSha256(o.parentChart);
        if (!h.ok()) return h.error();
        if (h.value().empty()) return R::fail("factory.io", "parent chart not found: " + o.parentChart);
        inputs["parent_chart"] = h.value();
        if (!o.binding.empty()) {
            auto b = readFile(o.binding);
            if (!b.ok()) return b.error();
            auto j = Json::parse(b.value());
            if (!j.ok() || !j.value().isObject()) return R::fail("factory.io", o.binding + " is not a JSON object");
            binding = j.value();
            bindingSha = sha256Hex(b.value());
            inputs["binding"] = bindingSha;
        }
        if (!o.coverage.empty()) {
            auto c = readFile(o.coverage);
            if (!c.ok()) return c.error();
            auto j = Json::parse(c.value());
            if (!j.ok() || !j.value().isObject()) return R::fail("factory.io", o.coverage + " is not a JSON object");
            coverageDoc = j.value();
            coverageSha = sha256Hex(c.value());
            inputs["coverage"] = coverageSha;
        }
    }

    const fs::path dir = pathFromUtf8(o.songDir);
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (!fs::is_directory(dir, ec)) return R::fail("factory.io", "cannot create the song folder " + o.songDir);
    const std::string number = o.number.empty() ? pathToUtf8(dir.filename().empty() ? dir.parent_path().filename() : dir.filename()) : o.number;

    Lock lock(dir);
    if (!lock.held) return R::fail("factory.busy", "another writer holds " + pathToUtf8(lock.path));
    {
        auto check = checkSong(o.songDir);
        if (!check.ok()) return check.error();
        if (!check.value()["ok"].asBool()) {
            const auto& p = check.value()["problems"].asArray().front();
            return R::fail(p["code"].asString(), "the song folder does not match its events: " + p["path"].asString() + " recorded " +
                                                     p["recorded"].asString() + ", actual " + p["actual"].asString());
        }
    }
    const auto have = attempts(dir);
    const int attempt = have.empty() ? 1 : have.back() + 1;
    std::optional<int> parent;
    if (attempt == 1 && o.kind != "first") return R::fail("factory.usage", "the first attempt of a song has --kind first");
    if (attempt > 1) {
        if (o.kind == "first") return R::fail("factory.usage", "attempt 1 exists: a later attempt names its kind (join, repair, hand, rebuild)");
        parent = o.parentAttempt.value_or(have.back());
        if (std::find(have.begin(), have.end(), *parent) == have.end())
            return R::fail("factory.usage", "parent attempt " + std::to_string(*parent) + " does not exist");
    }
    const fs::path adir = dir / ("attempt-" + std::to_string(attempt));
    if (!fs::create_directory(adir, ec)) return R::fail("factory.attempt_exists", pathToUtf8(adir) + " exists or cannot be created");
    const std::string arel = "attempt-" + std::to_string(attempt) + "/";

    Json files = Json::object(), outputs = Json::object();
    std::vector<std::pair<std::string, std::string>> written;  // relative path, sha256
    auto put = [&](const std::string& name, const std::string& bytes) -> Status {
        if (auto st = writeNew(adir / name, bytes); !st.ok()) return st;
        const std::string h = sha256Hex(bytes);
        files[name] = h;
        written.emplace_back(arel + name, h);
        return okStatus();
    };
    if (auto st = put("reply.txt", reply.value()); !st.ok()) return st.error();
    const std::string chartText = chartOfReply(reply.value());
    if (auto st = put("chart.mgchart", chartText); !st.ok()) return st.error();
    inputs["chart"] = sha256Hex(chartText);

    Json reasons = Json::array();
    Json record = Json::object();
    record["schema"] = kPostSchema;
    record["number"] = number;
    record["dialect"] = chart::dialectName(o.dialect);
    record["attempt"] = attempt;
    record["kind"] = o.kind;
    record["parent"] = parent ? Json(*parent) : Json();
    record["first_pass"] = o.kind == "first";
    record["credit"] = "none";
    if (!o.ownerOrder.empty()) record["owner_order"] = o.ownerOrder;
    record["title"] = "";
    record["built"] = false;
    const auto& profile = judge::profileFor(o.dialect);
    record["rule_set"] = judge::ruleSetName(*ruleSet);
    record["judge_constants_sha256"] = judge::judgeConstantsSha256(profile, *ruleSet);
    record["built_with_errors"] = 0;

    std::string midiSha;
    if (!hasChartStatement(chartText)) {
        reasons.push(reason("factory.reply.no_chart", "the reply holds no chart (no SONG or PAT line)"));
    } else {
        const auto check = chart::checkChart(chartText, o.dialect);
        Json c = Json::object();
        c["accepted"] = check.accepted;
        c["errors"] = check.errors;
        c["warnings"] = check.warnings;
        c["first_error"] = chart::firstErrorText(check);
        c["rules"] = check.version >= 3 ? chart::kCheckRulesV3 : check.version == 2 ? chart::kCheckRulesV2 : chart::kCheckRules;
        record["check"] = c;
        judge::ChartFindings findings;
        for (const auto& d : check.findings) {
            if (d.severity == chart::Severity::Error) findings.errors.push_back(d.code + ": " + d.text());
            else if (d.severity == chart::Severity::Warning) findings.warnings.push_back(d.code + ": " + d.text());
        }
        // judge-400 builds a chart with 1-4 unreadable lines, as the 400 were delivered (MG-3670 FR-004).
        const bool tolerated = *ruleSet == judge::RuleSet::Judge400 && !findings.errors.empty() && findings.errors.size() <= 4;
        if (!check.accepted && !tolerated) {
            std::string msg = chart::firstErrorText(check);
            for (const auto& d : check.findings)
                if (d.severity == chart::Severity::Error) {
                    msg += ": " + d.message;
                    break;
                }
            reasons.push(reason("factory.check.error", msg));
        } else {
            chart::ExpandOptions eo;
            eo.credit = o.credit.empty() ? "MG Chart" : o.credit;
            auto built = chart::compileChart(chartText, o.dialect, eo);
            if (!built.ok()) {
                reasons.push(reason("factory.build.failed", built.error().code + ": " + built.error().message));
            } else if (built.value().smf.empty()) {
                reasons.push(reason("factory.build.nothing_written", "the chart makes no sounding notes"));
            } else {
                const auto& out = built.value();
                const std::string smf(out.smf.begin(), out.smf.end());
                if (auto st = put("song.mid", smf); !st.ok()) return st.error();
                midiSha = sha256Hex(smf);
                outputs["midi"] = midiSha;
                record["built"] = true;
                record["title"] = out.doc.title;
                record["tempo"] = out.doc.tempo;
                record["timing_rules"] = out.song.timingRules;
                if (tolerated) record["built_with_errors"] = static_cast<std::int64_t>(findings.errors.size());
                const auto view = judge::songViewFromChart(out.song, out.doc);
                const auto jd = judge::judgeSong(view, profile, *ruleSet, findings);
                Json jj = judge::judgementJson(jd);
                jj["midi_sha256"] = midiSha;
                record["judge"] = jj;
                for (const auto* g : jd.holds()) reasons.push(reason(g->code, g->message));
                // MG-3671: unisons (written grid against the delivered build), answers, bend reset on the delivered bytes.
                Json extras = Json::object();
                extras["midi_sha256"] = midiSha;
                {
                    chart::ExpandOptions go = eo;
                    go.writtenGrid = true;
                    auto gridBuilt = chart::compileChart(chartText, o.dialect, go);
                    if (gridBuilt.ok()) extras["unisons"] = judge::unisonsJson(judge::unisonsOf(out.song, gridBuilt.value().song));
                }
                extras["answers"] = judge::answersJson(judge::answersOf(out.doc));
                auto bend = judge::bendResetOf(out.smf);
                if (bend.ok()) {
                    extras["bend_reset"] = judge::bendJson(bend.value());
                    if (bend.value().holds())
                        reasons.push(reason("factory.bend_reset", std::to_string(bend.value().lateReset) + " late bend resets and " +
                                                                      std::to_string(bend.value().leftBent) + " notes left bent"));
                } else {
                    reasons.push(reason(bend.error().code, bend.error().message));
                }
                record["extras"] = extras;
                const auto fp = judge::fingerprintOf(view, profile);
                Json fj = judge::fingerprintJson(fp);
                fj["number"] = number;
                fj["midi_sha256"] = midiSha;
                if (auto st = put("fingerprint.json", fj.dump(1) + "\n"); !st.ok()) return st.error();
                outputs["fingerprint"] = files["fingerprint.json"];
                const auto matches = judge::compareCatalogue(fp, catalogue, number);
                Json lk = Json::object();
                lk["compared"] = static_cast<std::int64_t>(catalogue.size());
                lk["midi_sha256"] = midiSha;
                Json ms = Json::array();
                for (const auto& m : matches) {
                    Json x = Json::object();
                    x["kind"] = m.kind;
                    x["number"] = m.number;
                    x["value"] = m.value;
                    ms.push(x);
                }
                lk["matches"] = ms;
                lk["verdict"] = matches.empty() ? "pass" : "hold";
                record["likeness"] = lk;
                for (const char* kind : {"riff", "hook"}) {
                    const judge::LikenessMatch* best = nullptr;
                    for (const auto& m : matches)
                        if (m.kind == kind && (!best || m.value > best->value)) best = &m;
                    if (best) {
                        char buf[96];
                        std::snprintf(buf, sizeof buf, "%g", best->value);
                        Json r = reason(std::string("factory.likeness.") + kind, std::string(kind) + " too close to " + best->number + " (" + buf + ")");
                        r["value"] = best->value;
                        r["match"] = best->number;
                        reasons.push(r);
                    }
                }
            }
        }
    }

    // Accept and coverage: read, never run (accept.py and coverage.py stay the independent tools, FR-013).
    Json acc = Json::object(), cov = Json::object();
    if (o.parentChart.empty()) {
        acc["state"] = "not_applicable";
        cov["state"] = "not_applicable";
    } else {
        if (o.binding.empty()) {
            acc["state"] = "missing";
            reasons.push(reason("factory.accept.missing", "a song made from a parent needs its mg.binding/1 record (accept.py --out)"));
        } else {
            acc["binding_sha256"] = bindingSha;
            // MG-3652: the same check as `factory binding-check`; a credited label must sit on a strict pass.
            BindingCheckOptions bo;
            bo.chartSha256 = inputs["chart"].asString();
            bo.midiSha256 = midiSha;
            bo.coverageSha256 = coverageSha;
            const BindingCheck bc = checkBinding(binding, bo);
            acc["verdict"] = bc.outcome;
            acc["credit_label"] = bc.label;
            if (bc.bound && !strictOutcomeText(bc.outcome)) {
                acc["state"] = "not_strict";
                reasons.push(reason("factory.accept.not_strict", "the acceptance verdict is " + (bc.outcome.empty() ? std::string("missing") : bc.outcome)));
            } else if (!bc.bound && bc.code == "binding.not_strict") {
                acc["state"] = "not_strict";
                reasons.push(reason("factory.accept.not_strict", bc.message));
            } else if (!bc.bound) {
                acc["state"] = "mismatch";
                acc["binding_code"] = bc.code;
                reasons.push(reason("factory.accept.mismatch", bc.code + ": " + bc.message));
            } else {
                acc["state"] = "strict_pass";
            }
        }
        if (o.coverage.empty()) {
            cov["state"] = "missing";
        } else {
            cov["state"] = "recorded";
            cov["receipt_sha256"] = coverageSha;
            cov["summary"] = coverageDoc["summary"].isString() ? coverageDoc["summary"] : Json(coverageDoc["summary"].dump());
        }
    }
    record["accept"] = acc;
    record["coverage"] = cov;
    if ((o.kind == "repair" || o.kind == "hand") && o.ownerOrder.empty())
        reasons.push(reason("factory.repair.no_owner_order", "an edit to model text needs a logged owner order (--owner-order); it cannot be delivered"));
    record["inputs"] = inputs;
    record["outputs"] = outputs;
    record["files"] = files;
    record["reasons"] = reasons;
    record["state"] = reasons.size() ? "held" : "ready";
    if (auto st = put("post.json", record.dump(1) + "\n"); !st.ok()) return st.error();

    Json e = Json::object();
    e["kind"] = "post";
    e["attempt"] = attempt;
    e["attempt_kind"] = o.kind;
    e["parent"] = parent ? Json(*parent) : Json();
    e["author"] = author;
    e["reason"] = o.reason.empty() ? "post-step of the first reply" : o.reason;
    if (!o.ownerOrder.empty()) e["owner_order"] = o.ownerOrder;
    Json fl = Json::array();
    for (const auto& [rel, h] : written) fl.push(fileEntry(rel, "", h));
    e["files"] = fl;
    auto appended = appendLine(dir, e);
    if (!appended.ok()) return appended.error();
    PostResult r;
    r.attempt = attempt;
    r.ready = reasons.size() == 0;
    r.record = record;
    return r;
}

}  // namespace mg::orch::factory

// ---------------- MG-3658 delivery ----------------
namespace mg::orch::factory {

namespace {

// Splits one CSV line (RFC 4180 quotes) into cells.
std::vector<std::string> csvCells(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool q = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (q) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
            else if (c == '"') q = false;
            else cur += c;
        } else if (c == '"') q = true;
        else if (c == ',') { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}
std::string csvCell(const std::string& v) {
    if (v.find_first_of(",\"\r\n") == std::string::npos) return v;
    std::string o = "\"";
    for (char c : v) o += c == '"' ? std::string("\"\"") : std::string(1, c);
    return o + "\"";
}
std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
std::string numberText(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

}  // namespace

std::string cleanName(const std::string& text, std::size_t limit) {
    std::string s;
    for (unsigned char c : text) s += (c < 0x20 || std::string("<>:\"/\\|?*").find(static_cast<char>(c)) != std::string::npos) ? ' ' : static_cast<char>(c);
    std::string w;
    bool space = false;
    for (char c : s) {
        const bool ws = c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
        if (ws) { space = true; continue; }
        if (space && !w.empty()) w += ' ';
        space = false;
        w += c;
    }
    auto trim = [](std::string x) {
        const auto a = x.find_first_not_of(" .");
        if (a == std::string::npos) return std::string();
        const auto b = x.find_last_not_of(" .");
        return x.substr(a, b - a + 1);
    };
    w = trim(w);
    if (w.size() > limit) w = w.substr(0, limit);
    return trim(w);
}

Result<DeliverResult> deliverSong(const DeliverOptions& o) {
    using R = Result<DeliverResult>;
    for (const auto& p : {o.songDir, o.album, o.index, o.indexRoot, o.prints, o.prompt})
        if (auto g = guardPath(p); !g.ok()) return g.error();
    if (o.songDir.empty() || o.album.empty()) return R::fail("factory.usage", "factory deliver needs SONGDIR and --album DIR");
    const std::string author = o.author.empty() ? toolAuthor() : o.author;
    if (!validAuthor(author)) return R::fail("factory.usage", "--author must be person:NAME, tool:NAME@VERSION or agent:SESSION");
    auto check = checkSong(o.songDir);
    if (!check.ok()) return check.error();
    const Json& c = check.value();
    if (!c["ok"].asBool()) {
        const auto& p = c["problems"].asArray().front();
        return R::fail(p["code"].asString(), "the song folder does not match its events: " + p["path"].asString());
    }
    const std::string state = c["state"].asString();
    if (state == "held" || state == "empty") {
        std::string why;
        for (const auto& r : c["reasons"].asArray()) why += (why.empty() ? "" : ", ") + r["code"].asString();
        return R::fail("factory.deliver.held", state == "empty" ? "the song has no attempt" : "the song is held: " + why);
    }
    const int attempt = static_cast<int>(c["attempt"].asInt());
    const fs::path sdir = pathFromUtf8(o.songDir);
    const fs::path adir = sdir / ("attempt-" + std::to_string(attempt));
    auto postBytes = readFile(pathToUtf8(adir / "post.json"));
    if (!postBytes.ok()) return postBytes.error();
    auto post = Json::parse(postBytes.value());
    if (!post.ok()) return R::fail("factory.record_mismatch", "post.json is not JSON");
    const Json& rec = post.value();
    const std::string number = rec["number"].asString();
    const auto dialect = chart::dialectFromName(rec["dialect"].asString());
    if (!dialect) return R::fail("factory.record_mismatch", "post.json names no dialect");
    const std::string title = cleanName(rec["title"].asString(), 40);
    const std::string idea = cleanName(o.idea.empty() ? rec["dialect"].asString() : o.idea, 34);
    const long long bpm = std::llround(rec["tempo"].asDouble(120));
    const std::string name = number + " " + title + " - " + std::to_string(bpm) + " bpm, " + idea;
    const std::size_t tracks = chart::dialectInfo(*dialect).lanes.size();

    // The files of this delivery, before anything is written.
    std::vector<std::pair<std::string, std::string>> want;  // base name, bytes
    auto add = [&](const std::string& n, const fs::path& from) -> Status {
        auto b = readFile(pathToUtf8(from));
        if (!b.ok()) return b.error();
        want.emplace_back(n, b.value());
        return okStatus();
    };
    std::error_code ec;
    auto midi = readFile(pathToUtf8(adir / "song.mid"));
    if (!midi.ok()) return midi.error();
    auto chartText = readFile(pathToUtf8(adir / "chart.mgchart"));
    if (!chartText.ok()) return chartText.error();
    auto reply = readFile(pathToUtf8(adir / "reply.txt"));
    if (!reply.ok()) return reply.error();

    // Album folder: ours (delivery.json of this number), foreign, or new.
    const fs::path albumDir = pathFromUtf8(o.album);
    fs::create_directories(albumDir, ec);
    fs::path folder;
    for (const auto& e : fs::directory_iterator(albumDir, ec)) {
        const std::string fn = pathToUtf8(e.path().filename());
        if (!e.is_directory() || fn.rfind(number + " ", 0) != 0) continue;
        auto d = readFile(pathToUtf8(e.path() / "delivery.json"));
        bool ours = false;
        if (d.ok()) {
            auto j = Json::parse(d.value());
            ours = j.ok() && j.value()["schema"].asString() == kDeliverySchema && j.value()["number"].asString() == number;
        }
        if (!ours) return R::fail("factory.folder_foreign", "the album folder " + fn + " was not delivered by the factory; it is left alone");
        folder = e.path();
    }
    int version = 1;
    std::string midiName = title + " - " + std::to_string(tracks) + " tracks.mid", sourceName = "source.txt", recName = "delivery.json";
    const std::string midiSha = sha256Hex(midi.value());
    if (!folder.empty()) {
        // Unchanged when any delivered MIDI of this folder has the same bytes.
        for (const auto& e : fs::directory_iterator(folder, ec)) {
            if (e.path().extension() != ".mid") continue;
            auto h = fileSha256(pathToUtf8(e.path()));
            if (h.ok() && h.value() == midiSha) {
                auto d = readFile(pathToUtf8(folder / "delivery.json"));
                DeliverResult r;
                r.state = "unchanged";
                r.folder = pathToUtf8(folder);
                if (d.ok()) {
                    auto j = Json::parse(d.value());
                    if (j.ok()) r.record = j.value();
                }
                return r;
            }
        }
        version = 2;
        while (fs::exists(folder / (title + " - version " + std::to_string(version) + ".mid"), ec)) ++version;
        midiName = title + " - version " + std::to_string(version) + ".mid";
        sourceName = "source - version " + std::to_string(version) + ".txt";
        recName = "delivery - version " + std::to_string(version) + ".json";
    } else {
        folder = albumDir / name;
    }
    want.emplace_back(midiName, midi.value());
    want.emplace_back(sourceName, chartText.value());
    // MG-3663: the notes, generated from the record (never hand-edited).
    auto notes = notesText(o.songDir, midiName);
    if (!notes.ok()) return notes.error();
    want.emplace_back(version == 1 ? "notes.txt" : "notes - version " + std::to_string(version) + ".txt", notes.value());
    if (!o.prompt.empty() && version == 1) {
        auto pr = readFile(o.prompt);
        if (!pr.ok()) return pr.error();
        if (sha256Hex(pr.value()) != rec["inputs"]["pin:prompt"].asString())
            return R::fail("factory.record_mismatch", "--prompt is not the file pinned as prompt when the reply was posted");
        want.emplace_back("prompt.txt", pr.value());
    }
    if (version == 1) {
        if (reply.value() != chartText.value()) want.emplace_back("reply-original.txt", reply.value());
        if (auto st = add("post.json", adir / "post.json"); !st.ok()) return st.error();
        if (fs::exists(adir / "fingerprint.json", ec))
            if (auto st = add("fingerprint.json", adir / "fingerprint.json"); !st.ok()) return st.error();
    } else {
        want.emplace_back("post - version " + std::to_string(version) + ".json", postBytes.value());
    }

    // The print store and the index are checked before the album is touched.
    Json prints = Json::object();
    bool addPrint = false;
    std::string printsOld;
    if (!o.prints.empty()) {
        auto fpBytes = readFile(pathToUtf8(adir / "fingerprint.json"));
        if (!fpBytes.ok()) return fpBytes.error();
        auto fpj = Json::parse(fpBytes.value());
        if (!fpj.ok()) return R::fail("factory.record_mismatch", "fingerprint.json is not JSON");
        auto fpv = judge::fingerprintFromJson(fpj.value());
        if (!fpv.ok()) return fpv.error();
        const Json mine = judge::fingerprintJson(fpv.value());
        if (fs::exists(pathFromUtf8(o.prints), ec)) {
            auto pb = readFile(o.prints);
            if (!pb.ok()) return pb.error();
            printsOld = pb.value();
            auto pj = Json::parse(printsOld);
            if (!pj.ok() || !pj.value().isObject()) return R::fail("factory.catalogue.bad", o.prints + " is not a JSON object of prints");
            prints = pj.value();
        }
        if (prints.contains(number)) {
            auto theirs = judge::fingerprintFromJson(prints[number]);
            if (!theirs.ok() || judge::fingerprintJson(theirs.value()).dump() != mine.dump())
                return R::fail("factory.prints.duplicate", "the print store holds a different print under " + number);
        } else {
            prints[number] = mine;
            addPrint = true;
        }
    }
    std::string indexOld, indexAdd, indexPath;
    if (!o.index.empty()) {
        auto ib = readFile(o.index);
        if (!ib.ok()) return R::fail("factory.index.bad", "cannot read the index " + o.index);
        indexOld = ib.value();
        std::string text = indexOld;
        if (text.rfind("\xEF\xBB\xBF", 0) == 0) text = text.substr(3);
        const std::string nl = indexOld.substr(0, 3000).find("\r\n") != std::string::npos ? "\r\n" : "\n";
        const auto eol = text.find_first_of("\r\n");
        const std::vector<std::string> head = csvCells(text.substr(0, eol));
        if (text.empty() || head.empty() || std::find(head.begin(), head.end(), "path") == head.end())
            return R::fail("factory.index.bad", o.index + " has no header with a path column");
        const fs::path root = o.indexRoot.empty() ? pathFromUtf8(o.index).parent_path() : pathFromUtf8(o.indexRoot);
        indexPath = pathToGenericUtf8(fs::absolute(folder / midiName, ec).lexically_normal().lexically_relative(
            fs::absolute(root.empty() ? fs::path(".") : root, ec).lexically_normal()));
        if (text.find(indexPath) == std::string::npos) {
            // The note: "not listened to" plus every likeness exemption of the delivered attempt.
            std::string note = "not listened to";
            auto events = readEvents(o.songDir);
            if (events.ok())
                for (const auto& e : events.value())
                    if (e["kind"].asString() == "override" && e["attempt"].asInt() == attempt && e["rule"].asString().rfind("factory.likeness.", 0) == 0)
                        note += "; likeness exemption: " + e["reason"].asString();
            const Json& facts = rec["judge"]["facts"];
            std::map<std::string, std::string> cells = {
                {"path", indexPath}, {"idea_in_words", (o.idea.empty() ? rec["dialect"].asString() : o.idea) + " - " + rec["title"].asString()},
                {"idea", o.idea.empty() ? rec["dialect"].asString() : o.idea}, {"brief", number}, {"form", "full-song"}, {"label", o.label},
                {"workflow", o.workflow}, {"model", o.model}, {"bars", facts.contains("bars") ? std::to_string(facts["bars"].asInt()) : ""},
                {"seconds", facts.contains("seconds") ? numberText(facts["seconds"].asDouble()) : ""}, {"note", note}, {"sha256", midiSha},
                {"arm", o.arm}};
            std::string row;
            for (std::size_t i = 0; i < head.size(); ++i) {
                auto it = cells.find(head[i]);
                row += (i ? "," : "") + csvCell(it == cells.end() ? "" : it->second);
            }
            indexAdd = (indexOld.empty() || indexOld.back() == '\n' ? "" : nl) + row + nl;
        }
    }

    // Write: every file once.
    fs::create_directories(folder, ec);
    if (!fs::is_directory(folder, ec)) return R::fail("factory.io", "cannot create " + pathToUtf8(folder));
    Json files = Json::object();
    for (const auto& [n, bytes] : want) {
        if (auto st = writeNew(folder / n, bytes); !st.ok())
            return R::fail(st.error().code == "factory.attempt_exists" ? "factory.io" : st.error().code, st.error().message);
        files[n] = sha256Hex(bytes);
    }
    // do-not-commit.txt: the audio files present (a new version when the list changes).
    std::string audio;
    for (const auto& e : fs::directory_iterator(folder, ec)) {
        const std::string ext = lower(pathToUtf8(e.path().extension()));
        if (ext == ".wav" || ext == ".flac" || ext == ".mp3" || ext == ".ogg" || ext == ".aif" || ext == ".aiff") audio += pathToUtf8(e.path().filename()) + "\n";
    }
    if (!audio.empty()) {
        const std::string dn = version == 1 ? "do-not-commit.txt" : "do-not-commit - version " + std::to_string(version) + ".txt";
        if (!fs::exists(folder / dn, ec) && writeNew(folder / dn, audio).ok()) files[dn] = sha256Hex(audio);
    }
    Json d = Json::object();
    d["schema"] = kDeliverySchema;
    d["number"] = number;
    d["title"] = rec["title"];
    d["attempt"] = attempt;
    d["rule_set"] = rec["rule_set"];
    d["credit"] = "none";
    d["folder"] = pathToUtf8(folder.filename());
    d["version"] = version;
    d["files"] = files;
    if (auto st = writeNew(folder / recName, d.dump(1) + "\n"); !st.ok()) return R::fail("factory.io", st.error().message);
    if (addPrint) {
        if (auto st = platform::saveAtomic(pathFromUtf8(o.prints), prints.dump(1) + "\n"); !st.ok() && st.error().code != "io.folder_flush")
            return R::fail("factory.io", "cannot write the print store: " + st.error().message);
    }
    if (!indexAdd.empty()) {
        if (auto st = platform::saveAtomic(pathFromUtf8(o.index), indexOld + indexAdd); !st.ok() && st.error().code != "io.folder_flush")
            return R::fail("factory.io", "cannot append to the index: " + st.error().message);
    }
    EventOptions ev;
    ev.songDir = o.songDir;
    ev.kind = "deliver";
    ev.attempt = attempt;
    ev.author = author;
    ev.reason = version == 1 ? "delivered to the album" : "delivered as version " + std::to_string(version);
    Json delivered = Json::object();
    delivered["folder"] = pathToUtf8(folder);
    delivered["version"] = version;
    Json all = files;
    all[recName] = sha256Hex(d.dump(1) + "\n");
    delivered["files"] = all;
    delivered["index_row"] = indexAdd.empty() ? Json() : Json(indexPath);
    delivered["prints"] = addPrint;
    ev.extra = Json::object();
    ev.extra["delivered"] = delivered;
    auto appended = appendEvent(ev);
    if (!appended.ok()) return appended.error();
    DeliverResult r;
    r.state = "delivered";
    r.folder = pathToUtf8(folder);
    r.record = d;
    return r;
}

}  // namespace mg::orch::factory

// ---------------- MG-3652 binding record ----------------
namespace mg::orch::factory {

Status writeNewFile(const std::string& path, const std::string& bytes) {
    if (auto g = guardPath(path); !g.ok()) return g;
    return writeNew(pathFromUtf8(path), bytes);
}

namespace {
bool isHex(const std::string& s, std::size_t n) {
    if (s.size() != n) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
bool strictOutcome(const std::string& v) { return v == "strict pass" || v == "strict_pass"; }
}  // namespace

BindingCheck checkBinding(const Json& b, const BindingCheckOptions& o) {
    BindingCheck r;
    auto refuse = [&](const std::string& code, const std::string& msg) {
        r.code = code;
        r.message = msg;
        return r;
    };
    auto shaOf = [&](const char* k) { return b.contains(k) && b[k].isObject() ? b[k]["sha256"].asString() : std::string(); };
    if (!b.isObject() || b["schema"].asString() != kBindingSchema) return refuse("binding.schema", "not an mg.binding/1 record");
    if (!isHex(shaOf("chart"), 64) || !isHex(shaOf("midi"), 64) || !isHex(shaOf("verdict"), 64) || !b["verdict"]["outcome"].isString() ||
        !b["rules_stamp"].isString() || !b["rule_hashes"].isObject() || !b["credit_label"].isString() || !b.contains("coverage") || !b.contains("trace") ||
        !b["build"].isObject())
        return refuse("binding.schema", "the binding lacks chart, midi, verdict, rules_stamp, rule_hashes, build, coverage, trace or credit_label");
    r.label = b["credit_label"].asString();
    r.outcome = b["verdict"]["outcome"].asString();
    static const char* labels[] = {"none", "strict", "first_pass", "grandfathered", "lead_hook_replaced", "prototype"};
    if (std::find(std::begin(labels), std::end(labels), r.label) == std::end(labels))
        return refuse("binding.label_invalid", "credit label " + r.label + " is not one of none, strict, first_pass, grandfathered, lead_hook_replaced, prototype");
    if (r.label == "prototype" && !isHex(b["drop_sha"].asString(), 40)) return refuse("binding.label_invalid", "the prototype label needs drop_sha (40 hex)");
    if (shaOf("chart") != o.chartSha256) return refuse("binding.chart_mismatch", "the binding names chart " + shaOf("chart").substr(0, 12) + ", not " + o.chartSha256.substr(0, 12));
    if (shaOf("midi") != o.midiSha256) return refuse("binding.midi_mismatch", "the binding names MIDI " + shaOf("midi").substr(0, 12) + ", not " + o.midiSha256.substr(0, 12));
    if (!o.verdictSha256.empty() && shaOf("verdict") != o.verdictSha256) return refuse("binding.verdict_mismatch", "the verdict file is not the one bound");
    if (r.label != "none" && !strictOutcome(r.outcome)) return refuse("binding.not_strict", "label " + r.label + " needs a strict pass; the verdict is " + r.outcome);
    if (!o.rulesStamp.empty() && b["rules_stamp"].asString() != o.rulesStamp)
        return refuse("binding.stamp_mismatch", "rules stamp " + b["rules_stamp"].asString() + ", expected " + o.rulesStamp);
    if (!o.constantsSha256.empty() && b["rule_hashes"]["constants_sha256"].asString() != o.constantsSha256)
        return refuse("binding.constants_changed", "the acceptance constants changed since the binding was written");
    const bool hasCov = b["coverage"].isObject() && isHex(b["coverage"]["sha256"].asString(), 64);
    if ((o.requireCoverage || !o.coverageSha256.empty()) && !hasCov) return refuse("binding.receipt_missing", "the binding names no coverage receipt");
    if (o.requireCoverage && o.coverageSha256.empty()) return refuse("binding.receipt_missing", "no coverage receipt in hand");
    if (!o.coverageSha256.empty() && b["coverage"]["sha256"].asString() != o.coverageSha256)
        return refuse("binding.receipt_mismatch", "the coverage receipt is not the one bound");
    r.bound = true;
    return r;
}

}  // namespace mg::orch::factory
