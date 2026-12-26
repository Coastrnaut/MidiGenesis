// MG-3659: the per-song factory record. See include/midigenesis/orchestration/factory_record.h.
#include "midigenesis/orchestration/factory_record.h"

#include <cctype>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <thread>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

namespace mg::factory {

namespace fs = std::filesystem;

namespace {

bool isHex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
bool hashOrAbsent(const std::string& s) { return s == kAbsent || isHex64(s); }

struct RecordProblemLite {
    std::string code, detail;
    bool empty() const { return code.empty(); }
};

bool readAll(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

std::string fileHash(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return kAbsent;
    std::string bytes;
    if (!readAll(p, bytes)) return kAbsent;
    return sha256Hex(bytes);
}

// Civil date from days since 1970-01-01 (H. Hinnant's algorithm), so no platform time calls are needed.
std::string isoFromSeconds(long long secs, const char* suffix) {
    long long days = secs / 86400, rem = secs % 86400;
    if (rem < 0) {
        rem += 86400;
        --days;
    }
    const long long z = days + 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const long long doe = z - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = yoe + era * 400;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    const long long d = doy - (153 * mp + 2) / 5 + 1;
    const long long m = mp + (mp < 10 ? 3 : -9);
    if (m <= 2) ++y;
    char buf[192];  // room for six full-width long longs plus the suffix (GCC 15 -Werror=format-truncation)
    std::snprintf(buf, sizeof buf, "%04lld-%02lld-%02lldT%02lld:%02lld:%02lld%s", y, m, d, rem / 3600, (rem % 3600) / 60,
                  rem % 60, suffix);
    return buf;
}

std::optional<long long> secondsOf(std::string_view utc) {
    // YYYY-MM-DDTHH:MM:SSZ
    if (utc.size() != 20 || utc[4] != '-' || utc[7] != '-' || utc[10] != 'T' || utc[13] != ':' || utc[16] != ':' || utc[19] != 'Z')
        return std::nullopt;
    auto num = [&](std::size_t at, std::size_t n) -> long long {
        long long v = 0;
        for (std::size_t i = at; i < at + n; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(utc[i]))) return -1;
            v = v * 10 + (utc[i] - '0');
        }
        return v;
    };
    long long y = num(0, 4), m = num(5, 2), d = num(8, 2), hh = num(11, 2), mm = num(14, 2), ss = num(17, 2);
    if (y < 0 || m < 1 || m > 12 || d < 1 || d > 31 || hh < 0 || hh > 23 || mm < 0 || mm > 59 || ss < 0 || ss > 60) return std::nullopt;
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const long long yoe = y - era * 400;
    const long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = era * 146097 + doe - 719468;
    return days * 86400 + hh * 3600 + mm * 60 + ss;
}

bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-'; }

bool secretIn(const std::string& s) {
    if (s.find("sk-ant-") != std::string::npos) return true;
    std::string low;
    for (char c : s) low += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const char* w : {"key", "token", "secret"}) {
        const std::string word = w;
        for (std::size_t at = low.find(word); at != std::string::npos; at = low.find(word, at + 1)) {
            std::size_t k = at + word.size(), skipped = 0;
            while (k < s.size() && skipped < 3 && (s[k] == '=' || s[k] == ':' || s[k] == '"' || s[k] == ' ')) {
                ++k;
                ++skipped;
            }
            std::size_t run = 0;
            while (k + run < s.size() && wordChar(s[k + run])) ++run;
            if (run >= 40) return true;
        }
    }
    return false;
}

std::string secretWalk(const Json& v, const std::string& key) {
    if (key == "sha256" || (key.size() > 7 && key.compare(key.size() - 7, 7, "_sha256") == 0)) return {};
    if (v.isString()) return secretIn(v.asString()) ? (key.empty() ? std::string("a value") : key) : std::string{};
    if (v.isArray()) {
        for (const auto& x : v.asArray())
            if (auto s = secretWalk(x, key); !s.empty()) return s;
    } else if (v.isObject()) {
        for (const auto& [k, x] : v.asObject())
            if (auto s = secretWalk(x, k); !s.empty()) return s;
    }
    return {};
}

bool str(const Json& j, const char* k) { return j[k].isString() && !j[k].asString().empty(); }

Json withoutHash(const Json& j) {
    Json c = Json::parse(j.dump()).value();
    c.mutObject().erase("sha256");
    return c;
}

bool attemptOk(const std::string& a) {
    if (a == "first" || a == "join" || a == "hand") return true;
    for (const char* p : {"revise-", "repair-"}) {
        const std::string pre = p;
        if (a.rfind(pre, 0) == 0 && a.size() > pre.size()) {
            for (std::size_t i = pre.size(); i < a.size(); ++i)
                if (!std::isdigit(static_cast<unsigned char>(a[i]))) return false;
            return a[pre.size()] != '0';
        }
    }
    return false;
}

const std::set<std::string>& eventKinds() {
    static const std::set<std::string> k = {"send",     "result", "join", "repair",   "revise",   "hand_edit",
                                            "rebuild",  "rerender", "step", "override", "decision", "state",
                                            "listen"};  // MG-3663: a person's listening note
    return k;
}

// The kind-specific data rules (FR-004/FR-005); "" when fine.
std::string dataProblem(const std::string& kind, const Json& d) {
    if (!d.isObject()) return "data is not an object";
    if (kind == "send") {
        const std::string a = d["attempt"].asString();
        if (!attemptOk(a)) return "send: attempt '" + a + "' is not first, revise-n, repair-n, join or hand";
        if (a != "first" && !isHex64(d["parent"].asString())) return "send: attempt " + a + " needs parent (sha256)";
        if (a.rfind("revise-", 0) == 0 && !isHex64(d["critic_sha256"].asString())) return "send: a revise attempt needs critic_sha256";
        if (!isHex64(d["user_sha256"].asString())) return "send: user_sha256 is absent";
        if (!hashOrAbsent(d["system_sha256"].asString())) return "send: system_sha256 is absent";
    } else if (kind == "result") {
        static const std::set<std::string> outcomes = {"ok", "refused", "failed", "timeout", "uncertain"};
        const std::string o = d["outcome"].asString();
        if (!outcomes.count(o)) return "result: outcome '" + o + "' is not ok, refused, failed, timeout or uncertain";
        if (o == "ok" && !isHex64(d["reply_sha256"].asString())) return "result: an ok result needs reply_sha256";
        if (o != "ok") {
            const Json& f = d["failure"];
            if (!f.isObject() || !str(f, "code")) return "result: a " + o + " result needs failure {code, stream_sha256, partial_sha256, stderr_sha256}";
            for (const char* k : {"stream_sha256", "partial_sha256", "stderr_sha256"})
                if (!hashOrAbsent(f[k].asString())) return std::string("result: failure.") + k + " is not a sha256 or absent";
        }
    } else if (kind == "override") {
        if (!str(d, "rule")) return "override: name the rule it waives (data.rule)";
    } else if (kind == "decision") {
        if (!str(d, "rule") || d["value"].isNull()) return "decision: data.rule and data.value are required";
    } else if (kind == "state") {
        const std::string v = d["value"].asString();
        if (v != "delivered" && v != "held") return "state: value must be delivered or held";
        if (!d["reasons"].isArray()) return "state: reasons must be a list";
    } else if (kind == "listen") {  // MG-3663
        const std::string t = d["text"].asString();
        if (!d["text"].isString() || t.empty() || t.size() > 2000) return "listen: data.text must be 1 to 2000 characters";
        if (d.contains("where") && (!d["where"].isString() || d["where"].asString().size() > 200))
            return "listen: data.where must be text of at most 200 characters";
    } else if (kind == "step") {
        // MG-3686: "provenance" names an attempt's provenance.json (mg.provenance.forward/1).
        static const std::set<std::string> names = {"chart", "midi", "scores", "trace", "binding", "provenance"};
        if (!names.count(d["name"].asString())) return "step: name must be chart, midi, scores, trace, binding or provenance";
        if (!isHex64(d["input_sha256"].asString()) || !isHex64(d["output_sha256"].asString()))
            return "step: input_sha256 and output_sha256 are required";
    }
    return {};
}

// Event fields other than the chain (FR-003); "" when fine.
std::string eventProblem(const Json& e) {
    if (!e.isObject() || e["schema"].asString() != kEventSchema) return "schema is not mg.factory.event/1";
    const std::string kind = e["kind"].asString();
    if (!eventKinds().count(kind)) return "kind '" + kind + "' is unknown";
    const Json& a = e["author"];
    const std::string ak = a["kind"].asString();
    if (ak != "person" && ak != "tool" && ak != "agent") return "author.kind must be person, tool or agent";
    if (!str(a, "name")) return "author.name is required";
    if (ak == "tool" && !str(a, "version")) return "a tool author needs a version";
    if (ak == "agent" && !str(a, "session")) return "an agent author needs a session id";
    if (!e["reason"].isString()) return "reason must be text";
    const Json& t = e["time"];
    if (!secondsOf(t["utc"].asString()) || t["est"].asString() != estOf(t["utc"].asString())) return "time.utc and time.est are malformed";
    if (!e["files"].isArray()) return "files must be a list";
    if (kind == "listen" && (ak != "person" || e["files"].size() != 0))  // MG-3663: only a person listens
        return "listen: only a person author, and no files";
    for (const auto& f : e["files"].asArray()) {
        if (auto p = pathProblem(f["path"].asString()); !p.empty()) return p;
        if (!hashOrAbsent(f["before"].asString()) || !hashOrAbsent(f["after"].asString())) return "files: before and after must be sha256 or absent";
    }
    if (!e["seq"].isInt() || !isHex64(e["prev"].asString())) return "seq or prev is missing";
    return dataProblem(kind, e["data"]);
}

// MG-3689: an order stamp {seed, position, order_sha256} (MG-3690).
bool orderOk(const Json& o) {
    return o.isObject() && o["seed"].isInt() && o["position"].isInt() && o["position"].asInt() >= 1 && isHex64(o["order_sha256"].asString());
}

// MG-3689: the version 2 rules of one event, given the record's header; {} when fine, else {code, detail}.
RecordProblemLite v2Problem(const Json& h, const Json& e) {
    if (h["schema"].asString() != kSongSchemaV2) return {};
    const std::string kind = e["kind"].asString();
    const Json& d = e["data"];
    if (kind == "send" && h["arm"]["route"].asString() == "none")
        return {"factory.record_route_none", "a route none record never sends"};
    if ((kind == "hand_edit" || kind == "override") && h["purpose"].asString() == "study")
        return {"factory.record_study_edit", "a study record refuses a " + kind + " event"};
    if (kind == "result" && d["outcome"].asString() == "ok") {
        if (d.contains("served_model")) {
            if (!str(d, "served_model")) return {"factory.record_schema", "result: served_model must be non-empty text"};
            if (!str(d, "served_by")) return {"factory.record_schema", "result: served_by (the reporting route) goes with served_model"};
        } else if (d.contains("served_by")) {
            return {"factory.record_schema", "result: served_by without served_model"};
        }
        if (d.contains("requested_model") && !str(d, "requested_model")) return {"factory.record_schema", "result: requested_model must be text"};
        if (d.contains("attempt_record_sha256") && !isHex64(d["attempt_record_sha256"].asString()))
            return {"factory.record_schema", "result: attempt_record_sha256 must be a sha256"};
        if (d.contains("order") && !orderOk(d["order"])) return {"factory.record_schema", "result: order must be {seed, position, order_sha256}"};
    }
    if (d.contains("trace")) {
        const Json& t = d["trace"];
        const std::string st = t["state"].asString();
        if (st != "none" && st != "pending" && st != "recorded") return {"factory.record_schema", "trace.state must be none, pending or recorded"};
        if ((st == "recorded") != isHex64(t["sha256"].asString()))
            return {"factory.record_schema", "trace.sha256 is given exactly when the state is recorded"};
    }
    return {};
}

struct Log {
    Json header;
    std::string headerHash;
    std::vector<Json> events;
    std::map<std::string, std::string> after;  // path -> last after
    bool sendOpen = false;
    std::string state = "planned";
    std::vector<RecordProblem> problems;
    bool fileThere = false;       // MG-4757: the event file existed, with this many bytes
    std::uintmax_t fileBytes = 0;
};

void addP(Log& l, const std::string& code, const std::string& detail) { l.problems.push_back({code, detail}); }

void readEvents(const fs::path& file, const std::string& anchor, Log& l);

Log readLog(const fs::path& dir) {
    Log l;
    std::string text;
    if (!readAll(dir / kRecordFile, text)) {
        addP(l, "factory.record_schema", "record.json cannot be read");
        l.state = "unreadable";
        return l;
    }
    auto h = Json::parse(text);
    if (!h) {
        addP(l, "factory.record_schema", "record.json is not JSON: " + h.error().message);
        l.state = "unreadable";
        return l;
    }
    l.header = h.value();
    if (auto st = validateHeader(l.header); !st) addP(l, st.error().code, "header: " + st.error().message);
    l.headerHash = sha256Hex(withoutHash(l.header).dump());
    if (l.header["sha256"].asString() != l.headerHash) addP(l, "factory.record_schema", "header: the stored sha256 does not match");
    readEvents(dir / kEventsFile, l.headerHash, l);
    return l;
}

// Reads a chained event file from its anchor into l (events, after-hashes, send state, problems).
void readEvents(const fs::path& file, const std::string& anchor, Log& l) {
    std::string log;
    std::error_code ec;
    if (!fs::exists(file, ec)) return;
    if (!readAll(file, log)) {
        addP(l, "factory.record_chain", file.filename().string() + " cannot be read");
        return;
    }
    l.fileThere = true;
    l.fileBytes = log.size();
    std::string prev = anchor;
    std::size_t at = 0;
    int seq = 0;
    while (at < log.size()) {
        const auto nl = log.find('\n', at);
        ++seq;
        if (nl == std::string::npos) {
            addP(l, "factory.record_chain", "event " + std::to_string(seq) + ": the last line is cut off (no line end)");
            break;
        }
        const std::string line = log.substr(at, nl - at);
        at = nl + 1;
        auto e = Json::parse(line);
        if (!e || !e.value().isObject()) {
            addP(l, "factory.record_chain", "event " + std::to_string(seq) + ": not a JSON object");
            break;
        }
        const Json& ev = e.value();
        if (ev.dump() != line) {
            addP(l, "factory.record_chain", "event " + std::to_string(seq) + ": the line is not in canonical form (edited)");
        }
        if (ev["seq"].asInt() != seq) addP(l, "factory.record_chain", "event " + std::to_string(seq) + ": seq is " + std::to_string(ev["seq"].asInt()));
        if (ev["prev"].asString() != prev) addP(l, "factory.record_chain", "event " + std::to_string(seq) + ": prev does not name the event before it");
        const std::string own = sha256Hex(withoutHash(ev).dump());
        if (ev["sha256"].asString() != own) addP(l, "factory.record_chain", "event " + std::to_string(seq) + ": its sha256 does not match its fields");
        if (auto p = eventProblem(ev); !p.empty()) addP(l, "factory.record_schema", "event " + std::to_string(seq) + ": " + p);
        if (auto p = v2Problem(l.header, ev); !p.empty()) addP(l, p.code, "event " + std::to_string(seq) + ": " + p.detail);
        const std::string kind = ev["kind"].asString();
        if (kind == "send") {
            if (l.sendOpen) addP(l, "factory.record_chain", "event " + std::to_string(seq) + ": a send while another send is open");
            l.sendOpen = true;
            l.state = "uncertain";
        } else if (kind == "result") {
            if (!l.sendOpen) addP(l, "factory.record_chain", "event " + std::to_string(seq) + ": a result with no open send");
            l.sendOpen = false;
            {  // MG-3675 FR-006: an uncertain outcome stays uncertain (it may have reached the provider); never "failed"
                const std::string outcome = ev["data"]["outcome"].asString();
                l.state = outcome == "ok" ? "replied" : outcome == "uncertain" ? "uncertain" : "failed";
            }
        } else if (kind == "state") {
            l.state = ev["data"]["value"].asString();
        }
        for (const auto& f : ev["files"].asArray()) l.after[f["path"].asString()] = f["after"].asString();
        prev = ev["sha256"].asString();
        l.events.push_back(ev);
    }
}

// ---------------- one writer at a time (MG-4757) ----------------

// The lock of one log file, for every way to name that file. The name is the one of mg::recordLockName (MG-4774), so that a
// log never has two locks; call that function here once MG-4774 has joined.
class RecordLock {
public:
    Status take(const fs::path& file, int waitMs) {
        std::error_code ec;
        const fs::path full = fs::weakly_canonical(fs::absolute(file, ec), ec);
        std::string name = pathToUtf8(ec ? file : full);
        for (char& c : name)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        lock_.emplace("mg-record-" + sha256Hex(name).substr(0, 24));
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
        while (!lock_->acquire(false)) {
            if (lock_->createFailed())
                return Status::fail("factory.record_busy", "this record could not be reserved for writing; this entry was not added");
            if (std::chrono::steady_clock::now() >= until)
                return Status::fail("factory.record_busy", "another program is writing this record; this entry was not added, try again in a moment");
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return okStatus();
    }

private:
    std::optional<platform::NamedProcessLock> lock_;
};

// Takes away what this program's own failed append left: exactly the bytes it wrote, and only when the log ends with them
// right after what was read. A file that the append itself made goes again. Everything else stays. Between the look and the
// cut a program without the lock can still add a line; the spec names that gap.
bool cutBack(const fs::path& file, const std::string& line, const Log& l, const platform::AppendReport& own) {
    std::error_code ec;
    if (own.written == 0) {  // no byte of ours is there; at most an empty file that the append made
        if (own.created && fs::file_size(file, ec) == 0 && !ec) fs::remove(file, ec);
        return true;
    }
    std::string now;
    if (!readAll(file, now)) return false;
    const std::size_t before = static_cast<std::size_t>(l.fileBytes);
    if (now.size() != before + own.written || now.compare(before, own.written, line, 0, own.written) != 0) return false;
    if (own.created) return fs::remove(file, ec) && !ec;
    fs::resize_file(file, l.fileBytes, ec);
    return !ec;
}

// Adds one finished line to a log that was read into `l` under the lock.
Status addLine(const fs::path& file, const std::string& line, const Log& l, const RecordAppendOptions& o) {
    if (o.beforeWriteForTest) o.beforeWriteForTest();
    std::error_code ec;
    const bool there = fs::exists(file, ec);
    const std::uintmax_t bytes = there ? fs::file_size(file, ec) : 0;
    if (ec || there != l.fileThere || bytes != l.fileBytes)
        return Status::fail("factory.record_busy", "the record changed while this entry was being prepared; this entry was not added, try again");
    if (o.afterCheckForTest) o.afterCheckForTest();
    platform::AppendReport own;
    platform::AppendOptions append;
    append.failAt = o.failAtForTest;
    append.report = &own;
    const Status st = platform::appendDurable(file, line, append);
    if (st.ok()) return st;
    std::string why = st.error().message + "; the entry was not added";
    if (o.cutFailsForTest || !cutBack(file, line, l, own)) {
        why += ", but an unfinished line could not be removed from " + pathToUtf8(file);
        if (o.unfinishedLeft) *o.unfinishedLeft = true;
    }
    return Status::fail(st.error().code, why);
}

}  // namespace

// ---------------- public helpers ----------------

std::string pathProblem(std::string_view rel) {
    if (rel.empty()) return "a file path is empty";
    const fs::path p{std::string(rel)};
    if (p.is_absolute() || p.has_root_name() || p.has_root_directory()) return "path '" + std::string(rel) + "' must be relative to the song folder";
    if (rel.find('\\') != std::string_view::npos) return "path '" + std::string(rel) + "' must use / separators";
    for (const auto& part : p)
        if (part == "..") return "path '" + std::string(rel) + "' may not contain ..";
    if (rel == kRecordFile || rel == kEventsFile) return "path '" + std::string(rel) + "' is the record itself";
    return {};
}

std::string estOf(std::string_view utc) {
    const auto s = secondsOf(utc);
    return s ? isoFromSeconds(*s - 5 * 3600, "-05:00") : std::string{};
}

std::string utcNow() {
    const auto secs = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    return isoFromSeconds(static_cast<long long>(secs), "Z");
}

std::string findSecret(const Json& value) { return secretWalk(value, ""); }

// ---------------- header ----------------

Status validateHeader(const Json& h) {
    auto bad = [](const std::string& why) { return Status::fail("factory.record_schema", why); };
    if (!h.isObject() || !isSongSchema(h["schema"].asString())) return bad("schema is not mg.factory.song/1 or mg.factory.song/2");
    const bool v2 = h["schema"].asString() == kSongSchemaV2;
    if (!str(h, "run_id")) return bad("run_id is required");
    if (!h["cell"].isInt() || h["cell"].asInt() < 1) return bad("cell must be a whole number from 1");
    static const std::set<std::string> purposes = {"study", "pilot", "smoke", "dev"};
    if (v2) {
        if (!purposes.count(h["purpose"].asString()) && h["purpose"].asString() != "conformance")
            return bad("purpose must be study, pilot, smoke, dev or conformance");
    } else if (!purposes.count(h["purpose"].asString())) {
        return bad("purpose must be study, pilot, smoke or dev");
    }
    if (!h["mock"].isBool()) return bad("mock must be true or false");
    if (!str(h["build"], "version") || !str(h["build"], "commit")) return bad("build {version, commit} is required");
    if (!isHex64(h["brief"]["sha256"].asString()) || !h["brief"]["seed"].isString()) return bad("brief {sha256, seed} is required");
    if (h["prompt"]["schema"].asString() != "mg.factory.prompt/1" || !isHex64(h["prompt"]["sha256"].asString()))
        return bad("prompt must be the mg.factory.prompt/1 manifest");
    const Json& a = h["arm"];
    if (!str(a, "label") || !str(a, "model") || !a["effort"].isString()) return bad("arm {label, route, model, effort, tools} is required");
    if (a["tools"].asString() != "none") return bad("arm.tools must be none");
    const std::string route = a["route"].asString();
    if (route == "cli") {
        const Json& c = h["cli"];
        if (!str(c, "version") || !c["flags"].isArray() || !isHex64(c["argv_sha256"].asString()) || !str(c, "auth_mode"))
            return bad("route cli needs cli {version, flags, argv_sha256, auth_mode}");
    } else if (route == "api") {
        if (!str(h["api"], "model_id") || !str(h["api"], "key_label")) return bad("route api needs api {model_id, key_label}");
    } else if (v2 && route == "none") {  // MG-3689: a record that never sends
        if (h.contains("cli") || h.contains("api")) return bad("route none names no cli or api block");
        if (h["purpose"].asString() == "study") return bad("a study record cannot use route none");
    } else {
        return bad(v2 ? "arm.route must be cli, api or none" : "arm.route must be cli or api");
    }
    if (h["consent"].isNull()) return bad("consent is required");
    if (v2) {  // MG-3689 FR-002, FR-003
        const Json& b = h["build"];
        if (!isHex64(b["binary_sha256"].asString())) return bad("build.binary_sha256 (sha256 of the binary) is required");
        if (!b["gated"].isBool()) return bad("build.gated must be true or false");
        if (b["gated"].asBool() && !str(b, "gate_ref")) return bad("build.gated true needs build.gate_ref naming the gate record");
        if (!h.contains("protocol_sha256") || !(h["protocol_sha256"].isNull() || isHex64(h["protocol_sha256"].asString())))
            return bad("protocol_sha256 must be a sha256 or null");
        if (h.contains("order")) {
            const Json& o = h["order"];
            if (!o["seed"].isInt() || !o["position"].isInt() || o["position"].asInt() < 1 || !isHex64(o["order_sha256"].asString()))
                return bad("order must be {seed (whole number), position (from 1), order_sha256}");
        }
    }
    if (h.contains("created")) {
        const Json& c = h["created"];
        if (!secondsOf(c["utc"].asString()) || c["est"].asString() != estOf(c["utc"].asString())) return bad("created {utc, est} is malformed");
    }
    if (auto s = findSecret(h); !s.empty()) return Status::fail("factory.record_secret", "the header holds a secret-looking value in " + s);
    return okStatus();
}

Result<std::string> writeHeader(const std::string& dir, Json header, const platform::SaveOptions& save, std::string* written) {
    using R = Result<std::string>;
    const fs::path d{dir};
    std::error_code ec;
    if (fs::exists(d / kRecordFile, ec)) return R::fail("factory.record_exists", (d / kRecordFile).string() + " exists; a record is written once");
    header = Json::parse(header.dump()).value();
    header.mutObject().erase("sha256");
    if (!header.contains("created")) {
        Json c = Json::object();
        c["utc"] = utcNow();
        c["est"] = estOf(c["utc"].asString());
        header["created"] = c;
    }
    if (auto st = validateHeader(header); !st) return st.error();
    const std::string sha = sha256Hex(header.dump());
    header["sha256"] = sha;
    fs::create_directories(d, ec);
    RecordLock lock;  // MG-4757: on a disk that can't give a name exclusively, this still keeps two writers of ours apart
    if (auto st = lock.take(d / kEventsFile, RecordAppendOptions{}.waitMs); !st) return st.error();
    const std::string text = header.dump(1) + "\n";
    if (core::guardWrite("file.save")) return R::fail("gen.not_read_only", "a GEN tool call may not write files");  // as midi::writeFileAtomic
    if (auto st = platform::saveNew(d / kRecordFile, text, save); !st) {
        if (st.error().code == "io.exists") return R::fail("factory.record_exists", (d / kRecordFile).string() + " exists; a record is written once");
        return st.error();
    }
    if (written) *written = text;
    return sha;
}

// ---------------- events ----------------

Result<Json> appendEvent(const std::string& dir, const EventInput& in, const RecordAppendOptions& options) {
    using R = Result<Json>;
    const fs::path d{dir};
    RecordLock lock;  // MG-4757: from the read to the write
    if (auto st = lock.take(d / kEventsFile, options.waitMs); !st) return st.error();
    Log l = readLog(d);
    if (l.state == "unreadable") return R::fail("factory.record_schema", "no readable record.json in " + dir);
    for (const auto& p : l.problems)
        if (p.code == "factory.record_chain" || p.code == "factory.record_schema")
            return R::fail(p.code, "the record is broken; nothing is appended: " + p.detail);
    if (in.kind == "send" && l.sendOpen) return R::fail("factory.record_chain", "a send is already open; record its result first");
    if (in.kind == "result" && !l.sendOpen) return R::fail("factory.record_chain", "a result needs an open send");

    Json e = Json::object();
    e["schema"] = kEventSchema;
    e["seq"] = static_cast<std::int64_t>(l.events.size() + 1);
    e["kind"] = in.kind;
    Json a = Json::object();
    a["kind"] = in.authorKind;
    a["name"] = in.author;
    if (!in.authorVersion.empty()) a["version"] = in.authorVersion;
    if (!in.session.empty()) a["session"] = in.session;
    e["author"] = a;
    e["reason"] = in.reason;
    Json t = Json::object();
    t["utc"] = in.utc ? *in.utc : utcNow();
    t["est"] = estOf(t["utc"].asString());
    e["time"] = t;
    Json files = Json::array();
    std::set<std::string> seen;
    for (const auto& f : in.files) {
        if (auto p = pathProblem(f); !p.empty()) return R::fail("factory.record_schema", p);
        if (!seen.insert(f).second) return R::fail("factory.record_schema", "path '" + f + "' is named twice");
        Json x = Json::object();
        x["path"] = f;
        auto it = l.after.find(f);
        x["before"] = it == l.after.end() ? std::string(kAbsent) : it->second;
        x["after"] = fileHash(d / fs::path(f));
        files.push(x);
    }
    e["files"] = files;
    e["data"] = Json::parse(in.data.isNull() ? std::string("{}") : in.data.dump()).value();
    e["prev"] = l.events.empty() ? l.headerHash : l.events.back()["sha256"].asString();
    if (auto p = eventProblem(e); !p.empty()) return R::fail("factory.record_schema", p);
    if (auto p = v2Problem(l.header, e); !p.empty()) return R::fail(p.code, p.detail);
    if (auto s = findSecret(e); !s.empty()) return R::fail("factory.record_secret", "the event holds a secret-looking value in " + s);
    e["sha256"] = sha256Hex(e.dump());
    if (auto st = addLine(d / kEventsFile, e.dump() + "\n", l, options); !st) return st.error();
    return e;
}

OwnFilesRemoved removeOwnRecordFiles(const std::string& dir, const std::vector<OwnRecordFile>& own) {
    OwnFilesRemoved r;
    const fs::path d{dir};
    std::string ownLog = kAbsent;
    for (const auto& f : own)
        if (f.name == kEventsFile) ownLog = f.sha256;
    RecordLock lock;
    if (!lock.take(d / kEventsFile, RecordAppendOptions{}.waitMs)) r.kept = OwnFilesRemoved::Kept::Busy;
    else if (fileHash(d / kEventsFile) != ownLog) r.kept = OwnFilesRemoved::Kept::ForeignEntry;
    if (r.kept != OwnFilesRemoved::Kept::No) return r;
    for (auto it = own.rbegin(); it != own.rend(); ++it) {
        const fs::path p = d / fs::path(it->name);
        std::error_code ec;
        if (fileHash(p) == it->sha256) fs::remove(p, ec);
        if (fs::exists(p, ec)) r.left.push_back(it->name);
    }
    return r;
}

// ---------------- run decisions (MG-3672) ----------------

std::string decisionsAnchor() { return sha256Hex(std::string("mg.factory.decisions/1")); }

Result<Json> appendDecision(const std::string& runDir, const EventInput& input, const RecordAppendOptions& options) {
    using R = Result<Json>;
    EventInput in = input;
    in.kind = "decision";
    in.files.clear();
    const fs::path d{runDir};
    RecordLock lock;  // MG-4757: from the read to the write
    if (auto st = lock.take(d / kDecisionsFile, options.waitMs); !st) return st.error();
    Log l;
    readEvents(d / kDecisionsFile, decisionsAnchor(), l);
    if (!l.problems.empty()) return R::fail(l.problems.front().code, "the decision log is broken; nothing is appended: " + l.problems.front().detail);
    Json e = Json::object();
    e["schema"] = kEventSchema;
    e["seq"] = static_cast<std::int64_t>(l.events.size() + 1);
    e["kind"] = in.kind;
    Json a = Json::object();
    a["kind"] = in.authorKind;
    a["name"] = in.author;
    if (!in.authorVersion.empty()) a["version"] = in.authorVersion;
    if (!in.session.empty()) a["session"] = in.session;
    e["author"] = a;
    e["reason"] = in.reason;
    Json t = Json::object();
    t["utc"] = in.utc ? *in.utc : utcNow();
    t["est"] = estOf(t["utc"].asString());
    e["time"] = t;
    e["files"] = Json::array();
    e["data"] = Json::parse(in.data.isNull() ? std::string("{}") : in.data.dump()).value();
    e["prev"] = l.events.empty() ? decisionsAnchor() : l.events.back()["sha256"].asString();
    if (in.reason.empty()) return R::fail("factory.record_schema", "a decision needs a reason");
    if (auto p = eventProblem(e); !p.empty()) return R::fail("factory.record_schema", p);
    if (auto sct = findSecret(e); !sct.empty()) return R::fail("factory.record_secret", "the decision holds a secret-looking value in " + sct);
    e["sha256"] = sha256Hex(e.dump());
    std::error_code ec;
    fs::create_directories(d, ec);
    if (auto st = addLine(d / kDecisionsFile, e.dump() + "\n", l, options); !st) return st.error();
    return e;
}

RecordCheck checkDecisions(const std::string& runDir) {
    Log l;
    readEvents(fs::path(runDir) / kDecisionsFile, decisionsAnchor(), l);
    RecordCheck c;
    c.problems = l.problems;
    for (const auto& e : l.events) {
        if (e["kind"].asString() != "decision") c.problems.push_back({"factory.record_schema", "event " + std::to_string(e["seq"].asInt()) + " is not a decision"});
        if (auto sct = findSecret(e); !sct.empty()) c.problems.push_back({"factory.record_secret", "decision " + std::to_string(e["seq"].asInt()) + " holds a secret-looking value in " + sct});
    }
    c.events = static_cast<int>(l.events.size());
    c.state = "decisions";
    c.head = l.events.empty() ? decisionsAnchor() : l.events.back()["sha256"].asString();
    return c;
}

// ---------------- check ----------------

RecordCheck checkRecord(const std::string& dir, bool study) {
    const fs::path d{dir};
    Log l = readLog(d);
    RecordCheck c;
    c.problems = l.problems;
    c.state = l.state;
    c.events = static_cast<int>(l.events.size());
    c.head = l.events.empty() ? l.headerHash : l.events.back()["sha256"].asString();
    if (l.state == "unreadable") return c;
    for (const auto& e : l.events)
        if (auto s = findSecret(e); !s.empty())
            c.problems.push_back({"factory.record_secret", "event " + std::to_string(e["seq"].asInt()) + " holds a secret-looking value in " + s});
    for (const auto& [path, after] : l.after) {
        const std::string now = fileHash(d / fs::path(path));
        if (now != after)
            c.problems.push_back({"factory.record_mismatch", path + ": on disk " + now + ", last recorded " + after});
    }
    std::error_code ec;
    std::vector<std::string> unnamed;
    for (fs::recursive_directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        const std::string rel = fs::relative(it->path(), d, ec).generic_string();
        // MG-3663: notes.txt is derived from the record and checked by factory notes check, not logged.
        if (rel == kRecordFile || rel == kEventsFile || rel == "notes.txt") continue;
        if (!l.after.count(rel)) unnamed.push_back(rel);
    }
    std::stable_sort(unnamed.begin(), unnamed.end());
    for (const auto& u : unnamed) c.problems.push_back({"factory.record_unrecorded", u + ": no event names this file"});
    if (study && (l.header["purpose"].asString() != "study" || l.header["mock"].asBool(true)))
        c.problems.push_back({"factory.record_not_study", "purpose " + l.header["purpose"].asString() +
                                                              (l.header["mock"].asBool(true) ? ", mock" : "") +
                                                              "; only purpose study with mock false is a study sample"});
    if (l.header["schema"].asString() == kSongSchemaV2) {  // MG-3689
        const bool studyRecord = l.header["purpose"].asString() == "study";
        std::string trace;  // the latest chart event's trace state
        for (const auto& e : l.events) {
            const std::string kind = e["kind"].asString();
            const Json& ed = e["data"];
            if (ed.contains("trace")) trace = ed["trace"]["state"].asString();
            if (kind == "step" && ed["name"].asString() == "trace") trace = "recorded";
            if (kind == "result" && ed["outcome"].asString() == "ok" && !ed.contains("served_model")) {
                if (study) c.problems.push_back({"factory.record_no_served_model", "event " + std::to_string(e["seq"].asInt()) +
                                                                                       ": the ok result names no served model"});
            }
            if (!studyRecord && (kind == "hand_edit" || kind == "override"))
                c.flags.push_back({"factory.record_" + kind, "event " + std::to_string(e["seq"].asInt()) + ": " + e["reason"].asString()});
        }
        if (study && l.header["protocol_sha256"].isNull())
            c.problems.push_back({"factory.record_no_protocol", "the record names no protocol hash"});
        if (study && trace == "pending")
            c.problems.push_back({"factory.record_trace_pending", "the latest chart's edit trace is still pending"});
    }
    return c;
}

// ---------------- attempt import (MG-3689) ----------------

Result<Json> resultFromAttempt(const Json& h, const Json& a, const std::vector<std::pair<std::string, std::string>>& namedFiles,
                               const std::string& attemptFileSha256) {
    using R = Result<Json>;
    if (h["schema"].asString() != kSongSchemaV2) return R::fail("factory.record_schema", "importing an attempt needs a mg.factory.song/2 record");
    if (!a.isObject() || a["schema"].asString() != "mg.factory.attempt/1")
        return R::fail("factory.record_attempt", "the file is not a runner attempt record (mg.factory.attempt/1)");
    // MG-3912: the song is the text that the runner chose; a joined song is never imported by its last part.
    const Json& joined = a["joined"];
    if (joined.isObject() && !joined["resolved"].asBool(false))
        return R::fail("factory.joined_unresolved", "the attempt's replies could not be joined, so it holds no whole song");
    const std::string last = a["reply_sha256"].asString();
    const std::string reply = joined.isObject() ? joined["sha256"].asString() : last;
    if (const std::string why = ai::factory::unfinishedAnswer(a); !why.empty())  // MG-4119: only a finished answer is an ok result
        return R::fail("factory.record_attempt", "the attempt is not an ok result, " + why + "; record a non-ok result with --data");
    if (!isHex64(reply))
        return R::fail("factory.record_attempt", "the attempt names no sha256 of its reply; record a non-ok result with --data");
    auto mismatch = [](const std::string& why) { return R::fail("factory.record_attempt_mismatch", why); };
    if (!a["mock"].isBool() || a["mock"].asBool() != h["mock"].asBool(true))
        return mismatch(std::string("the attempt is ") + (a["mock"].asBool(false) ? "a mock" : "not a mock") + " but the record says otherwise");
    if (a["cell"].asInt() != h["cell"].asInt())
        return mismatch("the attempt is cell " + std::to_string(a["cell"].asInt()) + ", the record cell " + std::to_string(h["cell"].asInt()));
    if (h.contains("order") && h["order"].dump() != a["order"].dump()) return mismatch("the attempt's order stamp differs from the record's");
    if (a.contains("order") && !orderOk(a["order"])) return mismatch("the attempt's order stamp is malformed");
    bool named = false;
    for (const auto& [path, sha] : namedFiles)
        if (sha == reply) named = true;
    if (!named)
        return mismatch(std::string("no named file holds the attempt's ") + (joined.isObject() ? "joined text, joined.txt" : "reply") + " (sha256 " + reply + ")");
    Json d = Json::object();
    d["outcome"] = "ok";
    d["reply_sha256"] = reply;
    if (ai::factory::severalReplies(a)) {
        d["joined_reply"] = true;
        if (reply != last) d["last_reply_sha256"] = last;
    }
    if (const Json mark = ai::factory::safetyMark(a); !mark.isNull()) d["safety_stop"] = mark;  // MG-4119
    const std::string served = a["model_served"].asString();
    if (!served.empty()) {  // as the route reported it; nothing reported leaves both out
        d["served_model"] = served;
        d["served_by"] = a["route_actual"].asString("unknown").empty() ? std::string("unknown") : a["route_actual"].asString();
    }
    if (str(h["arm"], "model")) d["requested_model"] = h["arm"]["model"].asString();
    d["attempt_record_sha256"] = isHex64(attemptFileSha256) ? attemptFileSha256 : sha256Hex(a.dump());
    if (a.contains("order")) d["order"] = a["order"];
    return d;
}

}  // namespace mg::factory
