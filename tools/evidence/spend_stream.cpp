// See spend_stream.h. `mg_evidence stream create|show|lock-check|hold` (MG-1334). `stream` is a raw command: `hold` passes
// the words after `--` to its child unparsed, so this file parses its own options and runs the secret-like argument
// rule itself (every word, the child's included); a secret-like --key-label or --approval value is refused as
// stream.key_secret_like / stream.approval_secret_like (exit 7), any other as evidence.validation.secret_like (exit 5),
// and no value is ever echoed. Exit codes: 0 pass, 2 usage, 3 unreadable input, 7 refused with nothing written.
// Starts no program except the child of `hold`; never sends to a provider, reads a key or authorizes spend.
#include "spend_stream.h"

#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "experiments.h"
#include "proc.h"
#include "refusals.h"
#include "secret.h"

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/json.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <map>
#include <random>
#include <set>
#include <future>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kStreamFile = "stream.json";
constexpr const char* kCapFile = "cap.json";
constexpr const char* kLockPrefix = "MidiGenesisSpendStream-";

[[noreturn]] void refuse(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.stream." + code, code + ": " + message);
}
[[noreturn]] void usage(const std::string& message) {
    throw EvidenceError(kExitUsage, "evidence.usage.argument", message);
}

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}
bool blank(const std::string& s) { return s.find_first_not_of(" \t\r\n\f\v") == std::string::npos; }
bool secretValue(const std::string& v) { return secretLike({v}).has_value() || secretLikeText(v); }

std::string utcNow() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}
std::string usd2(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

// The sub-folders of a streams folder that hold a stream record (names starting with '.' are temporary), sorted.
std::vector<fs::path> streamDirs(const fs::path& streams) {
    std::vector<fs::path> out;
    std::error_code ec;
    if (!fs::is_directory(streams, ec)) return out;
    for (fs::directory_iterator it(streams, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (name.empty() || name.front() == '.' || !it->is_directory(ec)) continue;
        if (fs::exists(it->path() / kStreamFile, ec)) out.push_back(it->path());
    }
    std::sort(out.begin(), out.end());
    return out;
}

// Used and cap micro-USD of a ledger, replayed from a copy in a fresh temporary folder (run_preflight.cpp readSpend), so
// the stream's ledger and its lock are never touched.
std::optional<std::pair<std::int64_t, std::int64_t>> ledgerUse(const fs::path& ledger) {
    std::error_code ec;
    if (!fs::is_regular_file(ledger, ec)) return std::nullopt;
    std::random_device rd;
    const fs::path tmp = fs::temp_directory_path(ec) / ("mg-stream-show-" + std::to_string(rd()) + std::to_string(rd()));
    if (ec || !fs::create_directories(tmp, ec)) return std::nullopt;
    std::optional<std::pair<std::int64_t, std::int64_t>> out;
    const fs::path copy = tmp / kStreamLedgerFile;
    if (fs::copy_file(ledger, copy, ec) && !ec) {
        mg::ai::JournalOptions jo;
        jo.lockWait = std::chrono::milliseconds(2000);
        auto j = mg::ai::BudgetJournal::open(copy, jo);
        if (j.ok()) {
            auto r = j.value().readOut();
            if (r.ok()) {
                const auto& g = r.value().global;
                out = std::make_pair(g.settled + g.held + g.reserved, g.cap);
            }
        }
    }
    fs::remove_all(tmp, ec);
    return out;
}

// "free" when the lock could be taken (released at once), "busy" when another holder has it, else "unavailable".
std::string lockState(const std::string& lane) {
    mg::platform::NamedProcessLock probe(streamLockName(lane));
    if (probe.acquire(false)) return "free";
    return probe.createFailed() ? "unavailable" : "busy";
}

// ---- argument parsing (raw command) ----
struct Parsed {
    std::map<std::string, std::string> values;
    std::vector<std::string> lanes;  // lock-check: repeated --lane
    std::vector<std::string> child;  // hold: the words after --
    bool json = false;
};

Parsed parse(const std::string& sub, const std::vector<std::string>& words, const std::set<std::string>& valueOptions) {
    Parsed p;
    for (std::size_t i = 1; i < words.size(); ++i) {
        const std::string& w = words[i];
        if (w == "--" && sub == "hold") {
            p.child.assign(words.begin() + static_cast<std::ptrdiff_t>(i) + 1, words.end());
            break;
        }
        if (w == "--json") {
            p.json = true;
            continue;
        }
        if (w.size() <= 2 || w.compare(0, 2, "--") != 0) usage("stream " + sub + " takes no argument " + std::to_string(i + 1));
        std::string name = w.substr(2), val;
        const auto eq = name.find('=');
        if (eq != std::string::npos) {
            val = name.substr(eq + 1);
            name = name.substr(0, eq);
        }
        if (!valueOptions.count(name)) usage("unknown option --" + name + " for stream " + sub);
        if (eq == std::string::npos) {
            if (i + 1 >= words.size()) usage("option --" + name + " needs a value");
            val = words[++i];
        }
        if (sub == "lock-check" && name == "lane") p.lanes.push_back(val);
        else p.values[name] = val;
    }
    return p;
}

std::string need(const Parsed& p, const std::string& name) {
    const auto it = p.values.find(name);
    if (it == p.values.end() || it->second.empty()) usage("--" + name + " is required");
    return it->second;
}

fs::path streamsFolder(const Parsed& p) {
    const fs::path dir = fs::absolute(pathFromUtf8(need(p, "streams"))).lexically_normal();
    if (hasSealedName(pathToUtf8(dir))) refuse("sealed_boundary", "--streams lies in a sealed folder; it is never read");
    return dir;
}

// ---- stream create ----
Outcome create(const Parsed& p) {
    const fs::path streams = streamsFolder(p);
    const std::string lane = need(p, "lane");
    if (!validLaneName(lane)) refuse("lane_invalid", "a lane name is 1..32 characters of a-z, 0-9 and -");
    const std::string key = need(p, "key-label");
    if (secretValue(key)) refuse("key_secret_like", "the key label looks like a key; a stream names its key by its label only");
    if (key.size() > 64 || blank(key)) usage("--key-label is 1..64 characters");
    const auto ap = p.values.find("approval");
    if (ap == p.values.end() || blank(ap->second)) refuse("approval_missing", "a stream records the owner's approval words");
    const std::string approval = ap->second;
    if (approval.size() > 400) usage("--approval is at most 400 bytes");
    if (secretValue(approval)) refuse("approval_secret_like", "the approval words hold a secret-like value");
    const std::string capText = need(p, "cap-usd");
    double cap = 0;
    try {
        std::size_t pos = 0;
        cap = std::stod(capText, &pos);
        if (pos != capText.size()) cap = 0;
    } catch (const std::exception&) {
        cap = 0;
    }
    const auto dot = capText.find('.');
    if (!(cap > 0) || !std::isfinite(cap) || (dot != std::string::npos && capText.size() - dot - 1 > 2))
        refuse("cap_invalid", "--cap-usd is a positive amount with at most 2 decimal places");
    const std::int64_t capMicros = static_cast<std::int64_t>(std::llround(cap * 1e6));
    std::error_code ec;
    const fs::path dest = streams / pathFromUtf8(lane);
    if (fs::exists(dest, ec)) refuse("exists", "stream " + lane + " exists; a stream is never overwritten");
    // the key fence: no other stream of this streams folder holds the label (a stream that cannot be read fences
    // everything, so a damaged record never lets a key be fenced twice)
    for (const auto& dir : streamDirs(streams)) {
        std::string why;
        const auto other = readStream(dir, &why);
        const std::string name = pathToUtf8(dir.filename());
        if (!other) refuse("key_fenced", "stream " + name + " cannot be read (" + why + "), so its key fence cannot be checked");
        if (lowerAscii(other->key) == lowerAscii(key))
            refuse("key_fenced", "key " + key + " is fenced to stream " + other->lane + " (one key per stream)");
    }
    const std::string created = p.values.count("clock") ? p.values.at("clock") : utcNow();
    mg::Json rec = mg::Json::object();
    rec["schema"] = mg::Json(kSpendStreamSchema);
    rec["lane"] = mg::Json(lane);
    rec["key"] = mg::Json(key);
    rec["ledger"] = mg::Json(kStreamLedgerFile);
    rec["run_lock"] = mg::Json(streamLockName(lane));
    rec["created_utc"] = mg::Json(created);
    mg::Json capDoc = mg::Json::object();
    capDoc["schema"] = mg::Json(kStreamCapSchema);
    capDoc["cap_usd"] = mg::Json(cap);
    capDoc["approval"] = mg::Json(approval);
    capDoc["created_utc"] = mg::Json(created);
    // all three files in a temporary sibling, then one rename, so a failure leaves nothing half-made
    fs::create_directories(streams, ec);
    const fs::path tmp = streams / pathFromUtf8("." + lane + ".tmp-" + std::to_string(mg::platform::currentProcessId()));
    fs::remove_all(tmp, ec);
    bool ok = fs::create_directories(tmp, ec) && !ec;
    ok = ok && atomicWrite(tmp / kStreamFile, dumps(rec, Form::Pretty)) && atomicWrite(tmp / kCapFile, dumps(capDoc, Form::Pretty));
    if (ok) {
        mg::ai::JournalHeader h;
        h.kappa = {1, 1};
        h.globalCapMicros = capMicros;
        h.pots[lane] = capMicros;
        ok = mg::ai::BudgetJournal::create(tmp / kStreamLedgerFile, h).ok();
    }
    if (ok) {
        fs::rename(tmp, dest, ec);
        ok = !ec;
    }
    if (!ok) {
        fs::remove_all(tmp, ec);
        if (fs::exists(dest, ec)) refuse("exists", "stream " + lane + " appeared while it was created");
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot create stream " + lane);
    }
    Outcome o = Outcome::ok(rec);
    o.text = "stream create: " + lane + " key " + key + " cap " + usd2(cap) + " USD, ledger " +
             pathToUtf8(dest / kStreamLedgerFile) + ", lock " + streamLockName(lane) + "\n";
    return o;
}

// ---- stream show ----
Outcome show(const Parsed& p) {
    const fs::path streams = streamsFolder(p);
    std::error_code ec;
    if (!fs::is_directory(streams, ec)) throw EvidenceError(kExitIo, "evidence.io.read", "the streams folder does not exist");
    mg::Json list = mg::Json::array();
    std::string text;
    for (const auto& dir : streamDirs(streams)) {
        mg::Json s = mg::Json::object();
        std::string why;
        const auto rec = readStream(dir, &why);
        const auto cap = rec ? readStreamCap(dir, &why) : std::nullopt;
        if (!rec || !cap) {
            s["lane"] = mg::Json(pathToUtf8(dir.filename()));
            s["error"] = mg::Json(why);
            text += pathToUtf8(dir.filename()) + ": error " + why + "\n";
            list.push(s);
            continue;
        }
        const auto use = ledgerUse(dir / pathFromUtf8(rec->ledger));
        s["lane"] = mg::Json(rec->lane);
        s["key"] = mg::Json(rec->key);
        s["cap_usd"] = mg::Json(cap->capUsd);
        s["ledger"] = mg::Json(pathToUtf8(dir / pathFromUtf8(rec->ledger)));
        s["run_lock"] = mg::Json(rec->runLock);
        s["lock"] = mg::Json(lockState(rec->lane));
        if (use) {
            s["used_micros"] = mg::Json(use->first);
            s["remaining_micros"] = mg::Json(cap->capMicros - use->first);
        } else {
            s["error"] = mg::Json("the ledger cannot be read back");
        }
        text += rec->lane + ": key " + rec->key + " cap " + usd2(cap->capUsd) + " USD, lock " + rec->runLock + " " +
                s["lock"].asString() +
                (use ? ", used " + std::to_string(use->first) + " micro-USD" : std::string(", ledger unreadable")) + "\n";
        list.push(s);
    }
    mg::Json r = mg::Json::object();
    r["schema"] = mg::Json("mg.evidence.stream_show/1");
    r["streams"] = list;
    Outcome o = Outcome::ok(r);
    o.text = text.empty() ? std::string("stream show: no streams\n") : text;
    return o;
}

// ---- stream lock-check (research R5) ----
Outcome lockCheck(const Parsed& p) {
    const fs::path streams = streamsFolder(p);
    std::vector<std::string> lanes = p.lanes;
    if (lanes.empty())
        for (const auto& dir : streamDirs(streams)) lanes.push_back(pathToUtf8(dir.filename()));
    if (lanes.empty()) usage("stream lock-check needs at least one stream (--lane or a streams folder with streams)");
    std::set<std::string> names;
    mg::Json locks = mg::Json::array();
    std::vector<std::string> states;
    for (const auto& lane : lanes) {
        if (!validLaneName(lane)) refuse("lane_invalid", "a lane name is 1..32 characters of a-z, 0-9 and -");
        names.insert(streamLockName(lane));
        states.push_back(lockState(lane));
        mg::Json l = mg::Json::object();
        l["lane"] = mg::Json(lane);
        l["name"] = mg::Json(streamLockName(lane));
        l["state"] = mg::Json(states.back());
        locks.push(l);
    }
    const bool distinct = names.size() == lanes.size();
    // hold the first free lock on this thread; a second thread is a second holder (a named mutex is re-entrant per
    // thread, flock is per open file): it must be refused on that lock and get every other free lock
    bool exclusive = false, independent = false;
    for (std::size_t a = 0; a < lanes.size(); ++a) {
        if (states[a] != "free") continue;
        mg::platform::NamedProcessLock held(streamLockName(lanes[a]));
        if (!held.acquire(false)) break;
        // std::async, not std::thread: tools/ledger/process.h on this library's include path hides the CRT's
        // <process.h> that std::thread's constructor needs (runall.cpp uses std::async in the same library)
        auto second = std::async(std::launch::async, [&] {
            mg::platform::NamedProcessLock again(streamLockName(lanes[a]));
            exclusive = !again.acquire(false) && !again.createFailed();
            independent = true;
            for (std::size_t b = 0; b < lanes.size(); ++b) {
                if (b == a || states[b] != "free") continue;
                mg::platform::NamedProcessLock other(streamLockName(lanes[b]));
                independent = independent && other.acquire(false);
            }
        });
        second.get();
        break;
    }
    mg::Json r = mg::Json::object();
    r["schema"] = mg::Json("mg.evidence.stream_lock_check/1");
    r["locks"] = locks;
    r["distinct_names"] = mg::Json(distinct);
    r["exclusive"] = mg::Json(exclusive);
    r["independent"] = mg::Json(independent);
    Outcome o = Outcome::ok(r);
    o.exit = distinct && exclusive && independent ? kExitOk : kExitRefused;
    std::string text;
    for (std::size_t i = 0; i < lanes.size(); ++i) text += lanes[i] + ": " + streamLockName(lanes[i]) + " " + states[i] + "\n";
    text += std::string("distinct names ") + (distinct ? "yes" : "no") + ", one holder per lock " + (exclusive ? "yes" : "no") +
            ", streams independent " + (independent ? "yes" : "no") + "\n";
    o.text = text;
    return o;
}

// ---- stream hold ----
int hold(const Parsed& p, std::string& out, std::string& err) {
    const fs::path streams = streamsFolder(p);
    const std::string lane = need(p, "lane");
    if (!validLaneName(lane)) refuse("lane_invalid", "a lane name is 1..32 characters of a-z, 0-9 and -");
    if (p.child.empty()) usage("stream hold needs a command after --");
    std::string why;
    if (!readStream(streams / pathFromUtf8(lane), &why)) refuse("stream_unreadable", "stream " + lane + ": " + why);
    mg::platform::NamedProcessLock lock(streamLockName(lane));
    if (!lock.acquire(false)) {
        if (lock.createFailed()) refuse("stream_lock_unavailable", "the run lock of stream " + lane + " cannot be created");
        refuse("stream_busy", "stream " + lane + " is held by another run");
    }
    std::error_code ec;
    const ProcResult r = runProgram(p.child.front(), std::vector<std::string>(p.child.begin() + 1, p.child.end()),
                                    fs::current_path(ec));
    out += r.out;
    err += r.err;
    if (r.rc == -1) throw EvidenceError(kExitIo, "evidence.io.start", "the held command could not be started");
    return r.rc;
}

std::string envelopeOf(const std::string& command, bool ok, const mg::Json& body) {
    mg::Json e = mg::Json::object();
    e["schema"] = mg::Json(kEnvelopeSchema);
    e["command"] = mg::Json(command);
    e["ok"] = mg::Json(ok);
    e[ok ? "result" : "error"] = body;
    return dumps(e, Form::Pretty);
}

int streamRaw(const std::vector<std::string>& words, std::string& out, std::string& err) {
    const std::string sub = words.empty() ? std::string() : words.front();
    const std::string command = "stream " + sub;
    bool json = false;  // the stream command's own --json (a held child's words after -- are its own)
    for (const auto& w : words) {
        if (w == "--" && sub == "hold") break;
        json = json || w == "--json";
    }
    auto fail = [&](int code, const std::string& ecode, const std::string& msg) {
        if (json) {
            mg::Json b = mg::Json::object();
            b["code"] = mg::Json(ecode);
            b["message"] = mg::Json(msg);
            out = envelopeOf(command, false, b);
        } else {
            err += "error: " + msg + "\n";
        }
        return code;
    };
    // the secret-like rule (MG-908 FR-008), before anything else; a value is never echoed
    if (const auto pos = secretLike(words)) {
        const std::string& prev = *pos > 0 ? words[*pos - 1] : std::string();
        const std::string& word = words[*pos];
        if (prev == "--key-label" || word.rfind("--key-label=", 0) == 0)
            return fail(kExitRefused, "evidence.stream.key_secret_like",
                        "key_secret_like: the key label looks like a key; it was not used, recorded or echoed");
        if (prev == "--approval" || word.rfind("--approval=", 0) == 0)
            return fail(kExitRefused, "evidence.stream.approval_secret_like",
                        "approval_secret_like: the approval words hold a secret-like value; not used, recorded or echoed");
        return fail(kExitValidation, "evidence.validation.secret_like",
                    "argument " + std::to_string(*pos + 2) + " looks like a credential; it was not used, recorded or echoed");
    }
    static const std::map<std::string, std::set<std::string>> kOptions = {
        {"create", {"streams", "lane", "key-label", "cap-usd", "approval", "clock"}},
        {"show", {"streams"}},
        {"lock-check", {"streams", "lane"}},
        {"hold", {"streams", "lane"}}};
    try {
        const auto opts = kOptions.find(sub);
        if (opts == kOptions.end()) usage("stream needs create, show, lock-check or hold (see --help)");
        const Parsed p = parse(sub, words, opts->second);
        if (sub == "hold") return hold(p, out, err);
        const Outcome o = sub == "create" ? create(p) : sub == "show" ? show(p) : lockCheck(p);
        out = json ? envelopeOf(command, true, o.result) : o.text.value_or(dumps(o.result, Form::Pretty));
        return o.exit;
    } catch (const EvidenceError& e) {
        return fail(e.exit, e.code, e.what());
    } catch (const std::exception& e) {
        return fail(kExitInternal, "evidence.internal", e.what());
    }
}

}  // namespace

bool validLaneName(const std::string& lane) {
    if (lane.empty() || lane.size() > 32) return false;
    for (char c : lane)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
    return true;
}

std::string streamLockName(const std::string& lane) { return kLockPrefix + lane; }

std::optional<StreamRecord> readStream(const fs::path& streamDir, std::string* error) {
    auto bad = [&](const std::string& why) -> std::optional<StreamRecord> {
        if (error) *error = why;
        return std::nullopt;
    };
    const fs::path dir = fs::absolute(streamDir).lexically_normal();
    const auto doc = readJson(dir / kStreamFile);
    if (!doc || !doc->isObject()) return bad("stream.json is missing or not a JSON object");
    const mg::Json& d = *doc;
    if (!(d["schema"] == mg::Json(kSpendStreamSchema))) return bad(std::string("stream.json is not ") + kSpendStreamSchema);
    StreamRecord r;
    r.lane = d["lane"].asString();
    r.key = d["key"].asString();
    r.ledger = d["ledger"].asString();
    r.runLock = d["run_lock"].asString();
    r.createdUtc = d["created_utc"].asString();
    if (!d["lane"].isString() || !validLaneName(r.lane) || r.lane != pathToUtf8(dir.filename()))
        return bad("stream.json names lane '" + r.lane + "', not its folder's name");
    if (!d["key"].isString() || r.key.empty() || r.key.size() > 64 || blank(r.key) || secretValue(r.key))
        return bad("stream.json holds no valid key label");
    if (r.ledger != kStreamLedgerFile) return bad(std::string("stream.json's ledger is not ") + kStreamLedgerFile);
    if (r.runLock != streamLockName(r.lane)) return bad("stream.json's run_lock is not " + streamLockName(r.lane));
    if (!d["created_utc"].isString() || r.createdUtc.empty()) return bad("stream.json has no created_utc");
    return r;
}

std::optional<StreamCap> readStreamCap(const fs::path& streamDir, std::string* error) {
    auto bad = [&](const std::string& why) -> std::optional<StreamCap> {
        if (error) *error = why;
        return std::nullopt;
    };
    const auto doc = readJson(fs::absolute(streamDir).lexically_normal() / kCapFile);
    if (!doc || !doc->isObject()) return bad("cap.json is missing or not a JSON object");
    const mg::Json& d = *doc;
    if (!(d["schema"] == mg::Json(kStreamCapSchema))) return bad(std::string("cap.json is not ") + kStreamCapSchema);
    StreamCap c;
    c.capUsd = d["cap_usd"].asDouble();
    c.approval = d["approval"].asString();
    c.createdUtc = d["created_utc"].asString();
    if (!d["cap_usd"].isNumber() || !(c.capUsd > 0) || !std::isfinite(c.capUsd)) return bad("cap.json's cap_usd is not positive");
    if (!d["approval"].isString() || blank(c.approval) || c.approval.size() > 400 || secretValue(c.approval))
        return bad("cap.json holds no valid approval words");
    if (!d["created_utc"].isString() || c.createdUtc.empty()) return bad("cap.json has no created_utc");
    c.capMicros = static_cast<std::int64_t>(std::llround(c.capUsd * 1e6));
    return c;
}

std::unique_ptr<mg::platform::NamedProcessLock> takeStreamLock(const std::optional<fs::path>& profile, bool heldByParent) {
    std::optional<std::string> lane;
    if (profile && !hasSealedName(pathToUtf8(fs::absolute(*profile).lexically_normal()))) {
        const auto doc = readJson(*profile);
        if (doc && doc->isObject() && (*doc)["stream"].isString()) lane = (*doc)["stream"].asString();
    }
    if (!lane) {
        if (heldByParent) usage("--stream-held yes needs a --profile that names a stream");
        return nullptr;
    }
    if (!validLaneName(*lane))
        throw EvidenceError(kExitRefused, "evidence.refused.stream_unreadable",
                            "refused: stream_unreadable: the profile's stream is not a lane name (1..32 of a-z, 0-9 and -)");
    auto lock = std::make_unique<mg::platform::NamedProcessLock>(streamLockName(*lane));
    const bool got = lock->acquire(false);
    if (lock->createFailed())
        throw EvidenceError(kExitRefused, "evidence.refused.stream_lock_unavailable",
                            "refused: stream_lock_unavailable: the run lock of stream " + *lane + " cannot be created");
    if (heldByParent) {
        if (got)  // free: no parent holds it (released when `lock` ends here)
            throw EvidenceError(kExitRefused, "evidence.refused.stream_lock_not_held",
                                "refused: stream_lock_not_held: --stream-held yes, but nothing holds the run lock of stream " + *lane);
        return nullptr;
    }
    if (!got)
        throw EvidenceError(kExitRefused, "evidence.refused.stream_busy",
                            "refused: stream_busy: stream " + *lane + " is held by another run (one run per stream)");
    return lock;
}

Command spendStreamCommand() {
    Command c;
    c.name = "stream";
    c.summary = "MG-1334: one spend stream per paid lane: create, show, lock-check, hold (own ledger, cap file, run lock, key fence)";
    c.schema = kSpendStreamSchema;
    c.usage = "create --streams DIR --lane L --key-label LABEL --cap-usd C --approval TEXT [--clock T] | show --streams DIR | "
              "lock-check --streams DIR [--lane L]... | hold --streams DIR --lane L -- <command...>  [--json]";
    c.run = [](const Args&) -> Outcome {
        throw EvidenceError(kExitInternal, "evidence.internal", "stream is a raw command");
    };
    c.raw = streamRaw;
    return c;
}

}  // namespace mgevidence
