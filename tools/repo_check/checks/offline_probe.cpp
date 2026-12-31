// offline-probe (CTest governance.offline_probe_selftest, governance.offline_probe_negative, release.offline_smoke,
// release.offline_pre_acceptance): MG-297 / MG-585 offline probe. Port of scripts/offline_probe.py (MG-857)
// with the same modes, options, report keys, lines and exit codes. Proves a program and its child processes open no
// network connection.
//   mg_repo_check offline-probe selftest
//   mg_repo_check offline-probe watch [--allow-loopback|--deny-loopback] [--deny-listeners] [--expect-exit N] [--timeout S] -- CMD...
//   mg_repo_check offline-probe mcp-listeners --core-tests EXE --mcp EXE [--timeout S]   (MG-3079, see below)
//   mg_repo_check offline-probe smoke [--origin build-tree|package] [--mcp-origin build-tree|package] --cli EXE
//                                     --mcp EXE --studio EXE --core-tests EXE [--qt-bin DIR] [--timeout S] [--out JSON]
//                                     (the MCP step runs `mg_core_tests mcp_end_to_end`, converted from the Python
//                                     harness by MG-968; --python is still accepted and ignored)
//   mg_repo_check offline-probe pre-acceptance --studio EXE [--qt-bin DIR] [--timeout S] [--out JSON]
//   mg_repo_check offline-probe --self-test           (classification, scrub and verdict planted cases)
//   mg_repo_check offline-probe child seeded|quiet|exit N|connect PORT   /   sink-check N   (helper programs for the tests)
// Observer: while the command runs, the connection tables (TCP IPv4/IPv6 with owner pid, UDP IPv4/IPv6) are sampled
// every 5 ms and every row owned by the process or one of its descendants is recorded. A process that names a watched one
// as its parent and started before the program is foreign (parent ids are reused). Where a start time cannot be read, or the
// parent has ended, the process and everything below it are in doubt: the record (pids_skipped) and the case lines (skipped=)
// count them, and their endpoints stand apart (skipped_endpoints) and fail the case only when one breaks the case's own rule.
// The start time of a process taken in is kept and read again before one of its endpoints is recorded for the first time, because
// its number can have passed to another process.
// The process tree is walked every 10 samples and at once when a sample shows a process that no earlier one showed. A process
// table that stays unreadable for 10 tries, 5 ms apart, makes the observer unavailable (observer_error), never a clean record.
// A non-loopback remote endpoint, a listener on a non-loopback address or a UDP socket bound to a non-loopback address is a violation (every endpoint is
// one with --deny-loopback). MG-3079 listener rule (--deny-listeners; on for the smoke's MCP step): every listening TCP
// socket and every bound UDP socket is a violation on any address, loopback included, because MG-184 promises the MCP
// server uses standard input and output only; a loopback client connection stays allowed. Blocking: the standard proxy variables point at a local sink that counts and refuses every
// connection; provider-key, token, secret and proxy variables are stripped from child environments (only their count
// is reported; values are never read out). Limit: a connection opened and closed entirely between two samples outside
// the proxy path can be missed, and one of a process that ends, or whose parent ends, before the tree is walked. A process whose
// parent started and ended between two walks cannot be told from the processes other programs leave behind (a compiler cache
// server, an updater), which would fail the case with their own listener or connection, so it is not put into doubt.
// The operating-system calls live in offline_probe_os_windows.cpp / _posix.cpp (plan A1).
// Exit codes: 0 clean, 1 violation/failed check, 2 observer unavailable or usage error.
// The smoke's --package-zip mode moved to cmake/release_regression.cmake (extraction with CMake, then --origin package).
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <thread>
#include <tuple>

#include "checks/offline_probe_os.h"
#include "helpers/py_json.h"
#include "repo_check.h"
#include "midigenesis/core/platform.h"

namespace mg::repo_check {
namespace {

using py::Value;
namespace off = offline;

constexpr double kSamplePeriodS = 0.005;
constexpr int kPidRefreshEvery = 10;
constexpr double kClientHoldS = 0.4;  // the client child holds its connection this long, as the seeded child does
const char* const kLimits =
    "polling observer: a connection opened and closed between two samples outside the proxy path can be missed, and so can one of "
    "a process that ends, or whose parent ends, before the process tree is walked (at once when a sample shows a new process, "
    "else every 10 samples), among them a process whose parent started and ended between two walks. A process with an ended, never "
    "seen parent is not put into doubt: other programs of the machine start such processes too";
const std::vector<std::string> kScrubFragments = {"API_KEY", "ANTHROPIC", "OPENAI", "LMSTUDIO", "TOKEN", "SECRET", "PROXY", "CLAUDE"};
const std::vector<std::string> kProxyNames = {"HTTP_PROXY", "HTTPS_PROXY", "ALL_PROXY", "http_proxy", "https_proxy", "all_proxy"};
const char* const kPreAcceptanceFlag = "--smoke-offer-pending";
const char* const kStatePrefix = "online-offer:";

struct UsageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// ---- classification ------------------------------------------------------------------------------------------------
std::optional<std::array<unsigned char, 4>> parseIp4(const std::string& s) {
    std::array<unsigned char, 4> b{};
    std::size_t pos = 0;
    for (int i = 0; i < 4; ++i) {
        if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos]))) return std::nullopt;
        int v = 0, digits = 0;
        while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
            v = v * 10 + (s[pos++] - '0');
            if (++digits > 3 || v > 255) return std::nullopt;
        }
        b[static_cast<std::size_t>(i)] = static_cast<unsigned char>(v);
        if (i < 3) {
            if (pos >= s.size() || s[pos] != '.') return std::nullopt;
            ++pos;
        }
    }
    if (pos != s.size()) return std::nullopt;
    return b;
}

std::optional<std::array<unsigned char, 16>> parseIp6(std::string s) {
    const auto pct = s.find('%');
    if (pct != std::string::npos) s = s.substr(0, pct);
    std::vector<unsigned> head, tail;
    bool dbl = false;
    std::vector<unsigned>* cur = &head;
    std::optional<std::array<unsigned char, 4>> v4;
    std::size_t i = 0;
    if (s.rfind("::", 0) == 0) {
        dbl = true;
        cur = &tail;
        i = 2;
    }
    while (i < s.size()) {
        std::size_t j = s.find(':', i);
        std::string part = s.substr(i, j == std::string::npos ? std::string::npos : j - i);
        if (part.find('.') != std::string::npos) {
            if (j != std::string::npos) return std::nullopt;
            v4 = parseIp4(part);
            if (!v4) return std::nullopt;
            break;
        }
        if (part.empty() || part.size() > 4) return std::nullopt;
        unsigned v = 0;
        for (char c : part) {
            if (!std::isxdigit(static_cast<unsigned char>(c))) return std::nullopt;
            v = v * 16 + static_cast<unsigned>(std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : (std::tolower(c) - 'a' + 10));
        }
        cur->push_back(v);
        if (j == std::string::npos) break;
        if (j + 1 < s.size() && s[j + 1] == ':') {
            if (dbl) return std::nullopt;
            dbl = true;
            cur = &tail;
            i = j + 2;
        } else {
            i = j + 1;
            if (i >= s.size()) return std::nullopt;
        }
    }
    const std::size_t groups = head.size() + tail.size() + (v4 ? 2 : 0);
    if (groups > 8 || (!dbl && groups != 8) || (dbl && groups == 8)) return std::nullopt;
    std::vector<unsigned> all = head;
    all.insert(all.end(), 8 - groups, 0);
    all.insert(all.end(), tail.begin(), tail.end());
    if (v4) {
        all.push_back((static_cast<unsigned>((*v4)[0]) << 8) | (*v4)[1]);
        all.push_back((static_cast<unsigned>((*v4)[2]) << 8) | (*v4)[3]);
    }
    std::array<unsigned char, 16> b{};
    for (std::size_t g = 0; g < 8; ++g) {
        b[2 * g] = static_cast<unsigned char>(all[g] >> 8);
        b[2 * g + 1] = static_cast<unsigned char>(all[g] & 0xFF);
    }
    return b;
}

// ipaddress.ip_address(addr).is_loopback, IPv4-mapped IPv6 judged by its IPv4 address (RFC 1122 / RFC 4291).
bool isLoopback(const std::string& addr) {
    if (auto v4 = parseIp4(addr)) return (*v4)[0] == 127;
    auto v6 = parseIp6(addr);
    if (!v6) throw std::invalid_argument("'" + addr + "' does not appear to be an IPv4 or IPv6 address");
    const auto& b = *v6;
    bool mapped = true;
    for (int k = 0; k < 10; ++k) mapped = mapped && b[static_cast<std::size_t>(k)] == 0;
    mapped = mapped && b[10] == 0xFF && b[11] == 0xFF;
    if (mapped) return b[12] == 127;
    for (int k = 0; k < 15; ++k)
        if (b[static_cast<std::size_t>(k)] != 0) return false;
    return b[15] == 1;
}

std::string classify(const std::string& proto, const std::string& state, const std::string& local, const std::string& remote) {
    if (proto.rfind("udp", 0) == 0) return isLoopback(local) ? "loopback" : "udp-external";
    if (state == "LISTEN") return isLoopback(local) ? "loopback" : "listener-external";
    return isLoopback(remote) ? "loopback" : "external";
}

// MG-3079: a row that accepts traffic: a TCP listener or any bound UDP socket.
bool isListener(const std::string& proto, const std::string& state) { return state == "LISTEN" || proto.rfind("udp", 0) == 0; }

bool isViolation(const std::string& cls, bool listener, bool allowLoopback, bool denyListeners) {
    return cls != "loopback" || !allowLoopback || (denyListeners && listener);
}

// What the seen endpoints say about the watched program. Pure, so the self-test can plant any list.
struct Findings {
    Value endpoints = Value::array();   // of the program and its descendants
    Value violations = Value::array();  // those of them that break the case's rule
    Value skippedEndpoints = Value::array();  // of processes that may belong to it (Walk::skipped)
    std::string undecided;              // set when a skipped process holds an endpoint that breaks the case's rule
};

// An endpoint that a sample showed, and whose it was at that moment.
struct Seen {
    Value endpoint;
    bool own = false;  // of the program and its descendants; otherwise of a process in doubt
};

Findings findingsOf(const std::vector<Seen>& seen, bool allowLoopback, bool denyListeners) {
    Findings f;
    for (const auto& [e, own] : seen) {
        const bool breaks = isViolation(e["class"].str(), isListener(e["proto"].str(), e["state"].str()), allowLoopback, denyListeners);
        (own ? f.endpoints : f.skippedEndpoints).push(e);
        if (breaks && own) f.violations.push(e);
        if (breaks && !own && f.undecided.empty())
            f.undecided = "could not tell whether process " + py::str(e["pid"]) + " belongs to the program; it held " + e["proto"].str() + " " +
                          e["state"].str() + " " + e["local"].str() + " -> " + e["remote"].str();
    }
    return f;
}

// Whether a sample shows a process that no earlier sample showed (known takes them in), so that the tree must be walked now.
bool showsNewProcess(const std::vector<off::Row>& rows, std::set<unsigned long>& known) {
    bool shown = false;
    for (const auto& r : rows) shown = known.insert(r.pid).second || shown;
    return shown;
}

// One sample. At a regular walk the tree comes first, so that a process that ends before the rows are read is known already.
// When the rows show a new process the tree is walked (again) at once, so that this process is judged with its own rows.
std::vector<off::Row> takeSample(bool regular, std::set<unsigned long>& known, const std::function<std::vector<off::Row>()>& read,
                                 const std::function<void()>& walk) {
    if (regular) walk();
    auto rows = read();
    if (showsNewProcess(rows, known)) walk();
    return rows;
}

// What the watch has found so far.
struct Record {
    off::Walk tree;  // all walks together
    std::vector<std::tuple<std::string, unsigned long, std::string, int, std::string, int>> keys;  // of the endpoints in seen
    std::vector<Seen> seen;
};

void addWalk(off::Walk& tree, const off::Walk& found) {
    tree.pids.insert(found.pids.begin(), found.pids.end());
    tree.skipped.insert(found.skipped.begin(), found.skipped.end());
    for (const auto& [pid, start] : found.started) tree.started[pid] = start;
}

enum class Owner { Ours, InDoubt, Foreign };

// Whose a row of this number is now. The number of a process that has ended can come back for another one, so a process taken in is
// ours only while its number still has the start time it had then. With another start time the number is dropped and the tree is
// walked once more, because the new process can be ours too. Without a readable one nobody can tell.
Owner ownerOf(unsigned long pid, off::Walk& tree, const std::function<off::StartTime(unsigned long)>& startOf,
              const std::function<void()>& walk) {
    if (const auto taken = tree.started.find(pid); taken != tree.started.end()) {
        const off::StartTime now = startOf(pid);
        if (!now) return Owner::InDoubt;
        if (*now == taken->second) return Owner::Ours;
        tree.pids.erase(pid);
        tree.started.erase(taken);
        walk();
    }
    // The program itself has no entry in started: its handle is held, so its number does not come back.
    return tree.pids.count(pid) ? Owner::Ours : tree.skipped.count(pid) ? Owner::InDoubt : Owner::Foreign;
}

// Adds the endpoints that no earlier sample showed, each with its owner at this moment.
void recordRows(const std::vector<off::Row>& rows, Record& rec, const std::function<off::StartTime(unsigned long)>& startOf,
                const std::function<void()>& walk) {
    for (const auto& r : rows) {
        if (!rec.tree.pids.count(r.pid) && !rec.tree.skipped.count(r.pid)) continue;
        auto key = std::make_tuple(r.proto, r.pid, r.local, r.lport, r.remote, r.rport);
        if (std::find(rec.keys.begin(), rec.keys.end(), key) != rec.keys.end()) continue;
        const Owner owner = ownerOf(r.pid, rec.tree, startOf, walk);
        if (owner == Owner::Foreign) continue;
        rec.keys.push_back(std::move(key));
        Value e = Value::object();
        e.set("proto", Value::string(r.proto));
        e.set("pid", Value::integer(static_cast<long long>(r.pid)));
        e.set("state", Value::string(r.state));
        e.set("local", Value::string(r.local + ":" + std::to_string(r.lport)));
        e.set("remote", Value::string(r.remote.empty() ? std::string() : r.remote + ":" + std::to_string(r.rport)));
        e.set("class", Value::string(classify(r.proto, r.state, r.local, r.remote)));
        rec.seen.push_back({std::move(e), owner == Owner::Ours});
    }
}

// ---- environment ---------------------------------------------------------------------------------------------------
std::string upper(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

void envSet(off::Env& env, const std::string& k, const std::string& v) {
    for (auto& kv : env)
        if (kv.first == k) {
            kv.second = v;
            return;
        }
    env.emplace_back(k, v);
}
void envPop(off::Env& env, const std::string& k) {
    env.erase(std::remove_if(env.begin(), env.end(), [&](const auto& kv) { return kv.first == k; }), env.end());
}
std::optional<std::string> envGet(const off::Env& env, const std::string& k) {
    for (const auto& kv : env)
        if (kv.first == k) return kv.second;
    return std::nullopt;
}

// Returns (child environment, sorted stripped names). Values are never returned or logged.
std::pair<off::Env, std::vector<std::string>> scrubEnv(const off::Env& env, int proxyPort) {
    off::Env out;
    std::vector<std::string> stripped;
    for (const auto& [k, v] : env) {
        const std::string ku = upper(k);
        if (std::any_of(kScrubFragments.begin(), kScrubFragments.end(), [&](const std::string& f) { return ku.find(f) != std::string::npos; }))
            stripped.push_back(k);
        else
            out.emplace_back(k, v);
    }
    for (const auto& name : kProxyNames) envSet(out, name, "http://127.0.0.1:" + std::to_string(proxyPort));
    envSet(out, "NO_PROXY", "");
    envSet(out, "no_proxy", "");
    std::sort(stripped.begin(), stripped.end());
    return {out, stripped};
}

// ---- text helpers --------------------------------------------------------------------------------------------------
// bytes.decode("utf-8", errors="replace")
std::string decodeReplace(const std::string& b) {
    std::string out;
    std::size_t i = 0;
    const auto cont = [&](std::size_t k) { return k < b.size() && (static_cast<unsigned char>(b[k]) & 0xC0) == 0x80; };
    while (i < b.size()) {
        const unsigned char c = static_cast<unsigned char>(b[i]);
        std::size_t n = c < 0x80 ? 1 : (c >= 0xC2 && c <= 0xDF) ? 2 : (c >= 0xE0 && c <= 0xEF) ? 3 : (c >= 0xF0 && c <= 0xF4) ? 4 : 0;
        bool ok = n > 0;
        for (std::size_t k = 1; ok && k < n; ++k) ok = cont(i + k);
        if (ok && n == 3) {
            const unsigned char d = static_cast<unsigned char>(b[i + 1]);
            ok = !(c == 0xE0 && d < 0xA0) && !(c == 0xED && d >= 0xA0);
        }
        if (ok && n == 4) {
            const unsigned char d = static_cast<unsigned char>(b[i + 1]);
            ok = !(c == 0xF0 && d < 0x90) && !(c == 0xF4 && d >= 0x90);
        }
        if (ok) {
            out.append(b, i, n);
            i += n;
        } else {
            out += "\xEF\xBF\xBD";
            ++i;
        }
    }
    return out;
}

std::string lastCodepoints(const std::string& s, std::size_t n) {
    const std::size_t len = py::cpLen(s);
    if (len <= n) return s;
    std::size_t skip = len - n, i = 0;
    while (skip > 0 && i < s.size()) {
        ++i;
        while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) ++i;
        --skip;
    }
    return s.substr(i);
}

std::string baseName(const std::string& p) {
    const auto pos = p.find_last_of("/\\");
    return pos == std::string::npos ? p : p.substr(pos + 1);
}

std::string nativeUtf8(fs::path p) {
    p.make_preferred();
    const std::u8string s = p.u8string();
    return std::string(s.begin(), s.end());
}

std::vector<std::string> pySplitlines(const std::string& s) { return splitLines(s); }

// ---- watcher -------------------------------------------------------------------------------------------------------
Value watch(const std::vector<std::string>& argv, bool allowLoopback, long long expectExit, double timeout,
            const std::optional<off::Env>& env = std::nullopt, const fs::path& cwd = {}, bool denyListeners = false,
            const off::ReadParents& plantedParents = {}) {
    off::Observer tables(plantedParents);
    tables.rows();  // fail early (Unavailable) before starting the program
    const auto t0 = std::chrono::steady_clock::now();
    off::Child proc(argv, env, cwd);
    std::mutex mu;
    Record rec;  // the sampler's alone until it has ended
    off::Walk& tree = rec.tree;
    tree.pids.insert(proc.pid());
    std::atomic<long long> samples{0};
    std::optional<std::string> error;
    std::condition_variable cv;
    bool stop = false;
    std::thread sampler([&] {
        std::set<unsigned long> known;  // every process that a sample showed
        for (int i = 0;; ++i) {
            {
                std::unique_lock<std::mutex> lk(mu);
                if (stop) return;
            }
            try {
                const auto walk = [&] { addWalk(tree, tables.descendants(proc.pid(), proc.startTime(), tree)); };
                const auto rows = takeSample(i % kPidRefreshEvery == 0, known, [&] { return tables.rows(); }, walk);
                recordRows(rows, rec, [&](unsigned long pid) { return tables.startOf(pid); }, walk);
                ++samples;
            } catch (const off::Unavailable& e) {
                std::lock_guard<std::mutex> lk(mu);
                error = e.what();
                return;
            }
            std::unique_lock<std::mutex> lk(mu);
            cv.wait_for(lk, std::chrono::duration<double>(kSamplePeriodS), [&] { return stop; });
        }
    });
    bool timedOut = false;
    if (!proc.wait(timeout)) {
        timedOut = true;
        proc.kill();
    }
    const std::string out = proc.out(), err = proc.err();
    {
        std::lock_guard<std::mutex> lk(mu);
        stop = true;
    }
    cv.notify_all();
    sampler.join();
    const long long exitCode = proc.exitCode();
    for (const auto p : tree.pids) tree.skipped.erase(p);  // taken in by another walk
    const Findings found = findingsOf(rec.seen, allowLoopback, denyListeners);
    const bool ok = !timedOut && !error && samples > 0 && exitCode == expectExit && found.violations.items().empty() &&
                    found.undecided.empty();
    Value argvOut = Value::array();
    for (std::size_t i = 0; i < argv.size(); ++i) argvOut.push(Value::string(i == 0 ? baseName(argv[0]) : argv[i]));
    const double dur = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    Value report = Value::object();
    report.set("argv", argvOut);
    report.set("exit_code", Value::integer(exitCode));
    report.set("expected_exit", Value::integer(expectExit));
    report.set("timed_out", Value::boolean(timedOut));
    report.set("samples", Value::integer(samples));
    report.set("observer_error", error ? Value::string(*error) : Value());
    report.set("root_pid", Value::integer(static_cast<long long>(proc.pid())));
    report.set("pids_seen", Value::integer(static_cast<long long>(tree.pids.size())));
    report.set("pids_skipped", Value::integer(static_cast<long long>(tree.skipped.size())));
    report.set("endpoints", found.endpoints);
    report.set("violations", found.violations);
    report.set("skipped_endpoints", found.skippedEndpoints);
    report.set("undecided", found.undecided.empty() ? Value() : Value::string(found.undecided));
    report.set("allow_loopback", Value::boolean(allowLoopback));
    if (denyListeners) report.set("deny_listeners", Value::boolean(true));  // MG-3079: absent when off (reports unchanged)
    report.set("duration_s", Value::real(py::round(dur, 3)));
    report.set("ok", Value::boolean(ok));
    report.set("stdout_tail", Value::string(lastCodepoints(decodeReplace(out), 400)));
    report.set("stderr_tail", Value::string(lastCodepoints(decodeReplace(err), 400)));
    return report;
}

void sleepS(double s) { std::this_thread::sleep_for(std::chrono::duration<double>(s)); }

struct TempDir {
    fs::path path;
    explicit TempDir(const std::string& prefix) {
        std::random_device rd;
        std::mt19937_64 gen((static_cast<std::uint64_t>(rd()) << 32) ^ rd());
        std::error_code ec;
        const fs::path base = fs::temp_directory_path(ec);
        for (int i = 0; i < 100; ++i) {
            std::ostringstream n;
            n << prefix << std::hex << gen();
            if (fs::create_directory(base / n.str(), ec) && !ec) {
                path = base / n.str();
                return;
            }
        }
        throw std::runtime_error("cannot create a temporary folder");
    }
    ~TempDir() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

bool writeReport(const std::string& out, const Value& report) {
    const fs::path p = pathFromUtf8(out);
    return writeText(p, py::dumps(report, 2) + "\n");
}

std::string tail200(const Value& rec, const char* key) { return py::strip(lastCodepoints(rec[key].str(), 200)); }

// ---- options -------------------------------------------------------------------------------------------------------
struct Opts {
    std::map<std::string, std::string> values;
    std::vector<std::string> rest;
};

Opts parseOpts(const std::vector<std::string>& args, std::size_t from, const std::set<std::string>& valued) {
    Opts o;
    for (std::size_t i = from; i < args.size(); ++i) {
        const std::string& a = args[i];
        if (valued.count(a)) {
            if (i + 1 >= args.size()) throw UsageError("argument " + a + ": expected one argument");
            o.values[a] = args[++i];
        } else {
            throw UsageError("unrecognized arguments: " + a);
        }
    }
    return o;
}

double toSeconds(const std::string& opt, const std::string& v) {
    auto d = py::parseFloat(v);
    if (!d) throw UsageError("argument " + opt + ": invalid float value: '" + v + "'");
    return *d;
}

long long toInt(const std::string& opt, const std::string& v) {
    auto d = py::parseInt(v);
    if (!d) throw UsageError("argument " + opt + ": invalid int value: '" + v + "'");
    return *d;
}

std::vector<std::string> childArgs(const Context& ctx, std::vector<std::string> extra) {
    std::vector<std::string> a = {off::selfPath(), "offline-probe", "--root", nativeUtf8(ctx.root)};
    a.insert(a.end(), extra.begin(), extra.end());
    return a;
}

// ---- smoke ---------------------------------------------------------------------------------------------------------
bool hasOffscreenPlugin(const fs::path& d) {
    std::error_code ec;
    const fs::path pl = d / "platforms";
    if (!fs::is_directory(pl, ec)) return false;
    for (fs::directory_iterator it(pl, ec), end; !ec && it != end; it.increment(ec)) {
        std::string n = utf8(it->path().filename());
        if constexpr (mg::platform::kCaseInsensitiveFileNames) n = asciiLower(n);
        if (n.rfind("qoffscreen", 0) == 0 && py::endsWith(n, ".dll")) return true;
    }
    return false;
}

int smoke(const Context& /*ctx*/, const Opts& o) {
    const auto opt = [&](const char* k, const char* def = "") {
        auto it = o.values.find(k);
        return it == o.values.end() ? std::string(def) : it->second;
    };
    const std::string origin = opt("--origin", "build-tree"), mcpOrigin = opt("--mcp-origin", "build-tree");
    for (const auto& v : {origin, mcpOrigin})
        if (v != "build-tree" && v != "package") throw UsageError("argument --origin: invalid choice: '" + v + "'");
    const double timeout = o.values.count("--timeout") ? toSeconds("--timeout", opt("--timeout")) : 180.0;
    if (opt("--cli").empty() || opt("--mcp").empty() || opt("--studio").empty() || opt("--core-tests").empty()) {
        std::cout << "offline smoke: FAILED (--cli, --mcp, --studio and --core-tests are required without --package-zip)\n";
        return kExitError;
    }
    std::error_code ec;
    const fs::path cli = fs::absolute(pathFromUtf8(opt("--cli")), ec).lexically_normal();
    const fs::path mcp = fs::absolute(pathFromUtf8(opt("--mcp")), ec).lexically_normal();
    const fs::path studio = fs::absolute(pathFromUtf8(opt("--studio")), ec).lexically_normal();
    const fs::path coreTests = fs::absolute(pathFromUtf8(opt("--core-tests")), ec).lexically_normal();
    for (const auto& p : {cli, mcp, studio, coreTests})
        if (!fs::is_regular_file(p, ec)) {
            std::cout << "offline smoke: FAILED (missing " << utf8(p.filename()) << ")\n";
            return kExitDefects;
        }
    const off::Env osEnv = off::currentEnvironment();
    const std::string sysroot = envGet(osEnv, "SYSTEMROOT").value_or("C:\\Windows");
    const std::optional<fs::path> qtBin =
        opt("--qt-bin").empty() ? std::nullopt : std::optional<fs::path>(fs::absolute(pathFromUtf8(opt("--qt-bin")), ec).lexically_normal());
    const std::string sep(1, off::pathSeparator());
    std::vector<Value> commands;
    int attempts = 0;
    std::size_t strippedCount = 0;
    {
        off::ProxySink sink;
        TempDir work("mg297_smoke_");
        auto [base, stripped] = scrubEnv(osEnv, sink.port());
        strippedCount = stripped.size();
        for (const char* k : {"QT_QPA_PLATFORM", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "QTDIR"}) envPop(base, k);
        if (origin == "package") {
            // Same rule as check_package.py --launch: only the package bin directory and the system directories.
            envSet(base, "PATH", nativeUtf8(cli.parent_path()) + sep + nativeUtf8(pathFromUtf8(sysroot) / "System32") + sep + sysroot);
        } else if (qtBin) {
            envSet(base, "PATH", nativeUtf8(*qtBin) + sep + nativeUtf8(cli.parent_path()) + sep + envGet(base, "PATH").value_or(""));
        }
        off::Env studioEnv = base;
        envSet(studioEnv, "QT_QPA_PLATFORM", "offscreen");
        std::string pluginOrigin = origin;
        const bool shipped = hasOffscreenPlugin(studio.parent_path()) || hasOffscreenPlugin(studio.parent_path() / "plugins") ||
                             hasOffscreenPlugin(studio.parent_path().parent_path() / "plugins");
        if (origin == "build-tree" && qtBin) {
            envSet(studioEnv, "QT_PLUGIN_PATH", nativeUtf8(qtBin->parent_path() / "plugins"));
            pluginOrigin = "developer-qt";
        } else if (!shipped) {
            if (!qtBin) {
                std::cout << "offline smoke: FAILED (package lacks the offscreen platform plugin and --qt-bin was not given)\n";
                return kExitDefects;
            }
            envSet(studioEnv, "QT_QPA_PLATFORM_PLUGIN_PATH", nativeUtf8(qtBin->parent_path() / "plugins" / "platforms"));
            pluginOrigin = "developer-qt";
        }
        const fs::path& w = work.path;
        const std::string c = nativeUtf8(cli);
        struct Step {
            std::string label, origin;
            std::vector<std::string> argv;
            const off::Env* env;
            bool denyListeners = false;  // MG-3079: on for the MCP step (MG-184: stdio only, no listener)
        };
        const std::vector<Step> plan = {
            {"cli.version", origin, {c, "--version"}, &base},
            {"cli.catalog", origin, {c, "catalog"}, &base},
            {"cli.generate", origin, {c, "generate", "--preset", "progressive_trance", "--tempo", "128", "--key", "D:minor", "--seed",
                                      "2026", "--out", nativeUtf8(w / "smoke.mid"), "--project", nativeUtf8(w / "smoke.mgproj")}, &base},
            {"cli.validate", origin, {c, "validate", nativeUtf8(w / "smoke.mid")}, &base},
            {"cli.export", origin, {c, "export", nativeUtf8(w / "smoke.mgproj"), "--dir", nativeUtf8(w), "--name", "Smoke"}, &base},
            {"mcp.end_to_end", mcpOrigin, {nativeUtf8(coreTests), "mcp_end_to_end", nativeUtf8(mcp)}, &base, true},
            {"studio.smoke_offscreen", origin, {nativeUtf8(studio), "--smoke-test", "--profile", nativeUtf8(w / "profile")}, &studioEnv},
        };
        for (const auto& s : plan) {
            Value rec = watch(s.argv, true, 0, timeout, *s.env, w, s.denyListeners);
            Value full = Value::object();
            full.set("label", Value::string(s.label));
            full.set("origin", Value::string(s.origin));
            for (std::size_t i = 0; i < rec.keys().size(); ++i) full.set(rec.keys()[i], rec.values()[i]);
            if (s.label.rfind("studio", 0) == 0) full.set("platform_plugin_origin", Value::string(pluginOrigin));
            const bool ok = full["ok"].boolean();
            std::cout << "[" << (ok ? "ok" : "FAIL") << "] " << s.label << " exit=" << py::str(full["exit_code"])
                      << " samples=" << py::str(full["samples"]) << " endpoints=" << full["endpoints"].items().size()
                      << " violations=" << full["violations"].items().size() << " skipped=" << py::str(full["pids_skipped"])
                      << " skipped_endpoints=" << full["skipped_endpoints"].items().size() << "\n";
            if (full["observer_error"].isStr()) std::cout << "  observer unavailable: " << full["observer_error"].str() << "\n";
            if (full["undecided"].isStr()) std::cout << "  " << full["undecided"].str() << "\n";
            if (!ok) {
                std::cout << "  stdout: " << tail200(full, "stdout_tail") << "\n";
                std::cout << "  stderr: " << tail200(full, "stderr_tail") << "\n";
            }
            commands.push_back(full);
        }
        sleepS(0.3);
        attempts = sink.attempts();
    }
    std::size_t violations = 0;
    bool allOk = true;
    Value cmds = Value::array();
    for (const auto& c : commands) {
        violations += c["violations"].items().size();
        allOk = allOk && c["ok"].boolean();
        cmds.push(c);
    }
    const std::string verdict = allOk && attempts == 0 ? "offline" : "failed";
    Value report = Value::object();
    report.set("schema", Value::string("midigenesis.offline-smoke"));
    report.set("version", Value::integer(1));
    report.set("origin", Value::string(origin));
    report.set("mcp_origin", Value::string(mcpOrigin));
    report.set("sample_period_ms", Value::real(kSamplePeriodS * 1000));
    report.set("proxy_sink_attempts", Value::integer(attempts));
    report.set("stripped_variable_count", Value::integer(static_cast<long long>(strippedCount)));
    report.set("commands", cmds);
    report.set("verdict", Value::string(verdict));
    report.set("limits", Value::string(kLimits));
    if (!opt("--out").empty()) writeReport(opt("--out"), report);
    if (verdict == "offline") {
        std::cout << "offline smoke: OFFLINE (" << commands.size() << " commands, 0 violations, 0 proxy attempts)\n";
        return kExitOk;
    }
    std::cout << "offline smoke: FAILED (" << commands.size() << " commands, " << violations << " violations, " << attempts
              << " proxy attempts)\n";
    return kExitDefects;
}

// ---- MG-585 pre-acceptance -----------------------------------------------------------------------------------------
// The studio is launched with the online offer pending (nothing accepted) and must open no non-loopback endpoint and
// make no proxy attempt, while printing the policy state line with contact=refused.
std::pair<bool, std::string> preAcceptanceVerdict(const Value& rec, long long proxyAttempts) {
    const Value err = rec.get("observer_error");
    if (err.truthy()) return {false, "observer error: " + py::str(err)};
    if (rec.get("timed_out").truthy()) return {false, "studio timed out"};
    if (!rec.get("samples").truthy()) return {false, "observer took no samples"};
    const Value ec = rec.get("exit_code");
    if (!py::eq(ec, Value::integer(0))) return {false, "studio exit code " + py::str(ec)};
    const Value v = rec.get("violations");
    if (v.truthy()) return {false, std::to_string(v.size()) + " outbound endpoint(s) before acceptance"};
    const Value undecided = rec.get("undecided");
    if (undecided.truthy()) return {false, py::str(undecided)};
    if (proxyAttempts) return {false, std::to_string(proxyAttempts) + " proxy attempt(s) before acceptance"};
    std::vector<std::string> lines;
    for (const auto& ln : pySplitlines(py::str(rec.get("stdout_tail", Value::string(""))))) {
        const std::string s = py::strip(ln);
        if (s.rfind(kStatePrefix, 0) == 0) lines.push_back(s);
    }
    if (lines.empty()) return {false, "online-offer state line missing"};
    const auto words = py::split(lines.back());
    if (std::find(words.begin(), words.end(), "contact=refused") == words.end())
        return {false, "policy reports contact not refused: " + lines.back()};
    return {true, ""};
}

int preAcceptance(const Opts& o) {
    const auto opt = [&](const char* k) {
        auto it = o.values.find(k);
        return it == o.values.end() ? std::string() : it->second;
    };
    if (opt("--studio").empty()) throw UsageError("the following arguments are required: --studio");
    const double timeout = o.values.count("--timeout") ? toSeconds("--timeout", opt("--timeout")) : 120.0;
    std::error_code ec;
    const fs::path studio = fs::absolute(pathFromUtf8(opt("--studio")), ec).lexically_normal();
    if (!fs::is_regular_file(studio, ec)) {
        std::cout << "pre-acceptance: FAILED (missing " << utf8(studio.filename()) << ")\n";
        return kExitDefects;
    }
    Value rec;
    int attempts = 0;
    std::size_t strippedCount = 0;
    bool choiceIsRead = false;
    {
        off::ProxySink sink;
        TempDir work("mg585_pre_");
        auto [env, stripped] = scrubEnv(off::currentEnvironment(), sink.port());
        strippedCount = stripped.size();
        for (const char* k : {"QT_QPA_PLATFORM", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "QTDIR"}) envPop(env, k);
        envSet(env, "QT_QPA_PLATFORM", "offscreen");
        if (!opt("--qt-bin").empty()) {
            const fs::path qtBin = fs::absolute(pathFromUtf8(opt("--qt-bin")), ec).lexically_normal();
            const std::string sep(1, off::pathSeparator());
            envSet(env, "PATH", nativeUtf8(qtBin) + sep + nativeUtf8(studio.parent_path()) + sep + envGet(env, "PATH").value_or(""));
            envSet(env, "QT_PLUGIN_PATH", nativeUtf8(qtBin.parent_path() / "plugins"));
        }
        // The studio has a profile of its own (MG-5234), so no stored offer choice, setting or key of the person is read.
        // In that profile an earlier session accepted the offer; nothing is accepted in this one, so the policy must
        // report contact=refused. A start before it, with "offline" stored in the same place, shows that the choice is read.
        const auto start = [&](const char* name, const char* storedChoice) {
            const fs::path settings = work.path / name / "MidiGenesis";
            fs::create_directories(settings);
            std::ofstream(settings / "MidiGenesis Studio.ini", std::ios::binary) << "[ai]\nonlineOffer\\choice=" << storedChoice << "\n";
            return watch({nativeUtf8(studio), kPreAcceptanceFlag, "--profile", nativeUtf8(work.path / name)}, true, 0, timeout, env, work.path);
        };
        const Value control = start("declined", "offline");
        choiceIsRead = py::str(control.get("stdout_tail", Value::string(""))).find(std::string(kStatePrefix) + " mode=offline ") != std::string::npos;
        rec = start("accepted", "ai");
        sleepS(0.3);
        attempts = sink.attempts();
    }
    auto [passed, why] = preAcceptanceVerdict(rec, attempts);
    if (passed && !choiceIsRead) std::tie(passed, why) = std::pair(false, std::string("the stored offer choice was not read"));
    Value report = Value::object();
    report.set("schema", Value::string("midigenesis.offline-pre-acceptance"));
    report.set("version", Value::integer(1));
    report.set("flag", Value::string(kPreAcceptanceFlag));
    report.set("sample_period_ms", Value::real(kSamplePeriodS * 1000));
    report.set("proxy_sink_attempts", Value::integer(attempts));
    report.set("stripped_variable_count", Value::integer(static_cast<long long>(strippedCount)));
    report.set("record", rec);
    report.set("verdict", Value::string(passed ? "pass" : "failed"));
    report.set("reason", Value::string(why));
    report.set("limits", Value::string(kLimits));
    if (!opt("--out").empty()) writeReport(opt("--out"), report);
    std::vector<std::string> state;
    for (const auto& ln : pySplitlines(rec["stdout_tail"].str()))
        if (ln.rfind(kStatePrefix, 0) == 0) state.push_back(ln);
    std::cout << "studio " << kPreAcceptanceFlag << ": exit=" << py::str(rec["exit_code"]) << " samples=" << py::str(rec["samples"])
              << " endpoints=" << rec["endpoints"].items().size() << " violations=" << rec["violations"].items().size()
              << " proxy_attempts=" << attempts << " skipped=" << py::str(rec["pids_skipped"])
              << " skipped_endpoints=" << rec["skipped_endpoints"].items().size() << "\n";
    if (!state.empty()) std::cout << state.back() << "\n";
    if (passed) {
        std::cout << "pre-acceptance: NO OUTBOUND CONNECTION (offer pending; 0 violations, 0 proxy attempts)\n";
        return kExitOk;
    }
    std::cout << "pre-acceptance: FAILED (" << why << ")\n";
    return kExitDefects;
}

// ---- MG-3079 mcp-listeners ---------------------------------------------------------------------------------------
// The MCP end-to-end exchange runs under the listener rule (loopback client use allowed, any listener a violation);
// the planted child (`child seeded`, a loopback listener plus a loopback connection) must be flagged under the rule and
// clean without it; a client-only child holding one connection to a sink the probe opens (outside the watched tree) must be
// clean under the rule, and its connection must have been seen. Loopback test sockets only.
bool hasListenerViolation(const Value& rec) {
    for (const auto& v : rec["violations"].items())
        if (isListener(v["proto"].str(), v["state"].str())) return true;
    return false;
}

// The client case, as a pure function over the watch record, the sink's count and the sink's port: "" when it passes.
std::string clientVerdict(const Value& rec, int attempts, int sinkPort) {
    if (!rec["violations"].items().empty()) return "a loopback client connection under the listener rule was flagged";
    if (!rec["ok"].boolean()) return "the client child did not run clean";
    if (attempts != 1) return "the sink counted " + std::to_string(attempts) + " connection(s), want 1";
    const std::string sink = "127.0.0.1:" + std::to_string(sinkPort);
    for (const auto& e : rec["endpoints"].items())
        if (py::eq(e["pid"], rec["root_pid"]) && e["remote"].str() == sink) return "";
    return "the child's own connection to the sink was not seen";
}

int mcpListeners(const Context& ctx, const Opts& o) {
    const auto opt = [&](const char* k) {
        auto it = o.values.find(k);
        return it == o.values.end() ? std::string() : it->second;
    };
    if (opt("--core-tests").empty() || opt("--mcp").empty()) throw UsageError("mcp-listeners needs --core-tests EXE and --mcp EXE");
    const double timeout = o.values.count("--timeout") ? toSeconds("--timeout", opt("--timeout")) : 120.0;
    std::error_code ec;
    const fs::path core = fs::absolute(pathFromUtf8(opt("--core-tests")), ec).lexically_normal();
    const fs::path mcp = fs::absolute(pathFromUtf8(opt("--mcp")), ec).lexically_normal();
    for (const auto& p : {core, mcp})
        if (!fs::is_regular_file(p, ec)) {
            std::cout << "mcp listeners: FAILED (missing " << utf8(p.filename()) << ")\n";
            return kExitDefects;
        }
    struct Result {
        std::string name;
        bool ok;
        std::string why;
        Value rec;
    };
    std::vector<Result> results;
    {
        const Value r = watch({nativeUtf8(core), "mcp_end_to_end", nativeUtf8(mcp)}, true, 0, timeout, std::nullopt, {}, true);
        results.push_back({"mcp", r["ok"].boolean(), "the MCP exchange under the listener rule was not clean", r});
    }
    {
        const Value r = watch(childArgs(ctx, {"child", "seeded"}), true, 0, 30, std::nullopt, {}, true);
        results.push_back({"planted", !r["ok"].boolean() && hasListenerViolation(r),
                           "a loopback listener under the listener rule was not flagged", r});
    }
    {
        const Value r = watch(childArgs(ctx, {"child", "seeded"}), true, 0, 30);
        results.push_back({"contrast", r["ok"].boolean(), "the planted child without the rule was not clean", r});
    }
    {
        off::ProxySink sink(true);
        const Value r = watch(childArgs(ctx, {"child", "connect", std::to_string(sink.port())}), true, 0, 30, std::nullopt, {}, true);
        const std::string why = clientVerdict(r, sink.attempts(), sink.port());
        results.push_back({"client", why.empty(), why, r});
    }
    std::string failed;
    for (const auto& r : results) {
        std::cout << "[" << (r.ok ? "ok" : "FAIL") << "] " << r.name << " exit=" << py::str(r.rec["exit_code"])
                  << " samples=" << py::str(r.rec["samples"]) << " endpoints=" << r.rec["endpoints"].items().size()
                  << " violations=" << r.rec["violations"].items().size() << " skipped=" << py::str(r.rec["pids_skipped"])
                  << " skipped_endpoints=" << r.rec["skipped_endpoints"].items().size() << "\n";
        if (!r.ok && failed.empty()) failed = r.name + ": " + (r.rec["undecided"].isStr() ? r.rec["undecided"].str() : r.why);
        if (r.rec["observer_error"].isStr()) throw off::Unavailable(r.rec["observer_error"].str());
    }
    if (!failed.empty()) {
        std::cout << "mcp listeners: FAILED (" << failed << ")\n";
        return kExitDefects;
    }
    std::cout << "mcp listeners: NONE (" << results.size() << " cases)\n";
    return kExitOk;
}

// ---- selftest ------------------------------------------------------------------------------------------------------
int selftest(const Context& ctx) {
    std::vector<std::string> problems;
    const Value seeded = watch(childArgs(ctx, {"child", "seeded"}), false, 0, 30);
    if (seeded["violations"].items().empty() || seeded["ok"].boolean())
        problems.push_back("seeded loopback connection not detected (" + py::str(seeded["samples"]) + " samples)");
    const Value quiet = watch(childArgs(ctx, {"child", "quiet"}), false, 0, 30);
    if (!quiet["ok"].boolean() || !quiet["endpoints"].items().empty())
        problems.push_back("quiet control not clean: " + py::str(quiet["endpoints"]));
    // The same quiet child, but the process table can never be read: its children would go unseen, so the record is not clean.
    const Value blind = watch(childArgs(ctx, {"child", "quiet"}), false, 0, 30, std::nullopt, {}, false,
                              [] { return std::optional<off::Parents>(); });
    if (blind["ok"].boolean() || !blind["observer_error"].isStr())
        problems.push_back("a process table that can never be read gave a clean record");
    {
        off::ProxySink sink;
        off::connectOnce(sink.port(), 5);
        sleepS(0.3);
        if (sink.attempts() != 1) problems.push_back("proxy sink counted " + std::to_string(sink.attempts()) + ", want 1");
    }
    for (const auto& p : problems) std::cout << "FAIL: " << p << "\n";
    if (!problems.empty()) {
        std::cout << "offline_probe selftest: FAILED\n";
        return kExitDefects;
    }
    std::cout << "offline_probe selftest: OK (seeded detected with " << seeded["violations"].items().size() << " violation(s) in "
              << py::str(seeded["samples"]) << " samples; quiet control " << py::str(quiet["samples"])
              << " samples, 0 endpoints; proxy sink 1/1)\n";
    return kExitOk;
}

void usage() {
    std::cerr << "usage: mg_repo_check offline-probe {selftest,watch,smoke,pre-acceptance} ...\n";
}

int run(const Context& ctx) {
    const auto& a = ctx.args;
    if (a.empty()) {
        usage();
        std::cerr << "offline-probe: error: the following arguments are required: cmd\n";
        return kExitError;
    }
    try {
        const std::string cmd = a[0];
        if (cmd == "child") {  // helper programs (no observer)
            const std::string kind = a.size() > 1 ? a[1] : "";
            if (kind == "seeded") return off::childSeeded();
            if (kind == "quiet") {
                sleepS(0.3);
                return 0;
            }
            if (kind == "exit" && a.size() > 2) return static_cast<int>(toInt("exit", a[2]));
            if (kind == "connect" && a.size() > 2) return off::connectHold(static_cast<int>(toInt("connect", a[2])), kClientHoldS) ? 0 : 1;
            throw UsageError("child needs seeded, quiet, exit N or connect PORT");
        }
        if (cmd == "sink-check") {
            const long long n = a.size() > 1 ? toInt("sink-check", a[1]) : 1;
            off::ProxySink sink;
            for (long long i = 0; i < n; ++i) off::connectOnce(sink.port(), 5);
            sleepS(0.3);
            std::cout << "proxy sink counted " << sink.attempts() << " of " << n << "\n";
            return sink.attempts() == n ? kExitOk : kExitDefects;
        }
        if (cmd == "selftest") {
            if (a.size() > 1) throw UsageError("unrecognized arguments: " + a[1]);
            return selftest(ctx);
        }
        if (cmd == "mcp-listeners") return mcpListeners(ctx, parseOpts(a, 1, {"--core-tests", "--mcp", "--timeout"}));
        if (cmd == "pre-acceptance") return preAcceptance(parseOpts(a, 1, {"--studio", "--qt-bin", "--timeout", "--out"}));
        if (cmd == "smoke")
            return smoke(ctx, parseOpts(a, 1, {"--origin", "--mcp-origin", "--cli", "--mcp", "--studio", "--core-tests", "--qt-bin",
                                               "--timeout", "--out", "--python"}));
        if (cmd == "watch") {
            bool allow = true, denyListeners = false;
            long long expect = 0;
            double timeout = 120.0;
            std::size_t i = 1;
            for (; i < a.size(); ++i) {
                if (a[i] == "--allow-loopback") allow = true;
                else if (a[i] == "--deny-loopback") allow = false;
                else if (a[i] == "--deny-listeners") denyListeners = true;
                else if ((a[i] == "--expect-exit" || a[i] == "--timeout") && i + 1 < a.size()) {
                    if (a[i] == "--expect-exit") expect = toInt(a[i], a[i + 1]);
                    else timeout = toSeconds(a[i], a[i + 1]);
                    ++i;
                } else break;
            }
            if (i < a.size() && a[i] == "--") ++i;
            std::vector<std::string> command(a.begin() + static_cast<std::ptrdiff_t>(i), a.end());
            if (command.empty()) throw UsageError("watch needs a command after --");
            const Value rec = watch(command, allow, expect, timeout, std::nullopt, {}, denyListeners);
            std::cout << py::dumps(rec, 2) << "\n";
            return rec["ok"].boolean() ? kExitOk : kExitDefects;
        }
        throw UsageError("argument cmd: invalid choice: '" + cmd + "'");
    } catch (const off::Unavailable& e) {
        std::cout << "offline_probe: observer unavailable: " << e.what() << "\n";
        return kExitError;
    } catch (const UsageError& e) {
        usage();
        std::cerr << "offline-probe: error: " << e.what() << "\n";
        return kExitError;
    }
}

// ---- planted cases (pure parts of the former tests/scripts/test_offline_probe.py) -----------------------------------
void selfTest(Cases& c, const Context&) {
    // 1. Classification fixtures (independent oracle: RFC 1122 / RFC 4291 loopback definitions).
    const std::vector<std::array<const char*, 5>> cases = {
        {"tcp4", "ESTABLISHED", "127.0.0.1", "127.0.0.1", "loopback"},
        {"tcp4", "ESTABLISHED", "127.0.0.1", "127.12.0.9", "loopback"},
        {"tcp6", "ESTABLISHED", "::1", "::1", "loopback"},
        {"tcp6", "ESTABLISHED", "::ffff:127.0.0.1", "::ffff:127.0.0.1", "loopback"},
        {"tcp4", "SYN_SENT", "10.0.0.5", "93.184.216.34", "external"},
        {"tcp6", "ESTABLISHED", "2001:db8::2", "2001:db8::1", "external"},
        {"tcp4", "LISTEN", "127.0.0.1", "0.0.0.0", "loopback"},
        {"tcp4", "LISTEN", "0.0.0.0", "0.0.0.0", "listener-external"},
        {"tcp6", "LISTEN", "::", "::", "listener-external"},
        {"udp4", "", "0.0.0.0", "", "udp-external"},
        {"udp4", "", "127.0.0.1", "", "loopback"},
        {"udp6", "", "::1", "", "loopback"},
    };
    for (const auto& k : cases) {
        const std::string got = classify(k[0], k[1], k[2], k[3]);
        c.expect(std::string("classify/") + k[0] + "/" + k[1] + "/" + k[2] + "/" + k[3], got == k[4],
                 "got " + got + ", want " + k[4]);
    }
    // MG-3079 listener rule (planted): a loopback listener or bound UDP socket is a violation only with the rule; a
    // loopback client connection never is while loopback is allowed; an external connection always is.
    struct LR {
        const char *name, *proto, *state, *local, *remote;
        bool withRule, withoutRule;
    };
    for (const LR& k : {LR{"tcp-listen-loopback", "tcp4", "LISTEN", "127.0.0.1", "0.0.0.0", true, false},
                        LR{"tcp6-listen-loopback", "tcp6", "LISTEN", "::1", "::", true, false},
                        LR{"udp-bound-loopback", "udp4", "", "127.0.0.1", "", true, false},
                        LR{"loopback-client", "tcp4", "ESTABLISHED", "127.0.0.1", "127.0.0.1", false, false},
                        LR{"external-client", "tcp4", "ESTABLISHED", "10.0.0.5", "93.184.216.34", true, true},
                        LR{"listen-any", "tcp4", "LISTEN", "0.0.0.0", "0.0.0.0", true, true}}) {
        const std::string cls = classify(k.proto, k.state, k.local, k.remote);
        const bool l = isListener(k.proto, k.state);
        c.expect(std::string("listener-rule/") + k.name + "/with-rule", isViolation(cls, l, true, true) == k.withRule, "wrong verdict with the rule");
        c.expect(std::string("listener-rule/") + k.name + "/without-rule", isViolation(cls, l, true, false) == k.withoutRule,
                 "wrong verdict without the rule");
    }
    // The process tree: only a process known to have started after its parent is taken in. A parent id is reused, so the
    // orphans of an older process can name the watched program. Only a start before the program proves a process foreign;
    // where the times leave a doubt, the process and everything below it are skipped, which means listed as undecided.
    {
        using Pairs = std::vector<std::pair<unsigned long, unsigned long>>;
        using Times = std::map<unsigned long, unsigned long long>;
        using Pids = std::set<unsigned long>;
        const auto walk = [](off::StartTime rootTime, const Pairs& parents, const Times& times, const off::Walk& earlier = {}) {
            return off::walkTree(100, rootTime, parents, [&](unsigned long p) {
                const auto it = times.find(p);
                return it == times.end() ? off::StartTime() : off::StartTime(it->second);
            }, earlier);
        };
        const auto tree = [&](const char* name, const off::Walk& got, const Pids& pids, const Pids& skipped) {
            const auto text = [](const Pids& s) {
                std::string t;
                for (const auto p : s) t += std::to_string(p) + " ";
                return t;
            };
            c.expect(std::string("tree/") + name, got.pids == pids && got.skipped == skipped,
                     "taken in: " + text(got.pids) + "; skipped: " + text(got.skipped));
        };
        // the grandchild stands before its parent in the table: the order of the table must not matter
        tree("child-and-grandchild", walk(50, {{102, 101}, {101, 100}, {7, 1}}, {{101, 60}, {102, 70}, {7, 80}}), {100, 101, 102}, {});
        tree("child-of-the-same-moment", walk(50, {{101, 100}}, {{101, 50}}), {100, 101}, {});
        tree("older-orphan-with-child", walk(50, {{201, 100}, {202, 201}}, {{201, 40}, {202, 60}}), {100}, {});
        tree("orphan-without-a-time", walk(50, {{203, 202}, {202, 201}, {201, 100}}, {{202, 60}, {203, 70}}), {100}, {201, 202, 203});
        tree("older-below-an-orphan-without-a-time", walk(50, {{201, 100}, {202, 201}, {203, 202}}, {{202, 40}, {203, 60}}), {100}, {201});
        tree("grandchild-without-a-time", walk(50, {{101, 100}, {102, 101}}, {{101, 60}}), {100, 101}, {102});
        // 102 started after the program but before the present holder of its parent's id: an ended child of ours may have held it
        tree("older-than-its-parent-only", walk(50, {{101, 100}, {102, 101}}, {{101, 60}, {102, 55}}), {100, 101}, {102});
        tree("grandchild-older-than-the-program", walk(50, {{101, 100}, {102, 101}}, {{101, 60}, {102, 40}}), {100, 101}, {});
        // 201 was found by an earlier walk and has ended; what it started still names it
        tree("child-of-an-ended-skipped-one", walk(50, {{202, 201}}, {{202, 60}}, {{100}, {201}}), {100}, {202});
        tree("child-of-an-ended-own-one", walk(50, {{202, 201}}, {{202, 60}}, {{100, 201}, {}}), {100}, {202});
        tree("older-child-of-an-ended-one", walk(50, {{202, 201}}, {{202, 40}}, {{100}, {201}}), {100}, {});
        // the id 201 belongs to another program's process now, so what names it says nothing about ours
        tree("ended-one-whose-id-is-reused", walk(50, {{201, 7}, {202, 201}}, {{201, 70}, {202, 80}}, {{100, 201}, {}}), {100}, {});
        tree("root-without-a-time", walk(std::nullopt, {{101, 100}, {102, 101}}, {{101, 60}, {102, 70}, {100, 50}}), {100}, {101, 102});
        tree("held-time-of-the-root-counts", walk(50, {{101, 100}}, {{101, 60}, {100, 90}}), {100, 101}, {});

        // From the tree to the verdict under the listener rule. 201 names the program and ended before its time was read; 202,
        // which it started, listens on loopback.
        const auto undecidedOf = [&](unsigned long long startOf202) {
            const Value listener = *py::loads(R"({"proto": "tcp4", "pid": 202, "state": "LISTEN", "local": "127.0.0.1:5000", "remote": "0.0.0.0:0",
                                                  "class": "loopback"})");
            const off::Walk w = walk(50, {{201, 100}, {202, 201}}, {{202, startOf202}});
            std::vector<Seen> held;
            if (w.pids.count(202) || w.skipped.count(202)) held.push_back({listener, w.pids.count(202) > 0});
            return findingsOf(held, true, true).undecided;
        };
        c.expect("tree-verdict/child-of-our-ended-child-listens",
                 undecidedOf(60).find("could not tell whether process 202 belongs to the program") != std::string::npos,
                 "passed, said: " + undecidedOf(60));
        c.expect("tree-verdict/older-foreign-tree-listens", undecidedOf(40).empty(), undecidedOf(40));
    }
    // A number of ours that comes back. The first walk takes in 101 (started at 60), a child of the program 100 (started at 50).
    // Then a row of 101 is recorded for the first time, after `later` became the process table and `now` the start time of 101.
    {
        using Times = std::map<unsigned long, unsigned long long>;
        struct Got {
            Findings found;
            int walks = 0;
        };
        const auto watchOne = [](const off::Parents& later, const Times& now, bool seenBefore) {
            off::Parents parents = {{101, 100}};
            Times times = {{101, 60}};
            const auto startOf = [&](unsigned long p) {
                const auto it = times.find(p);
                return it == times.end() ? off::StartTime() : off::StartTime(it->second);
            };
            Record rec;
            Got got;
            const auto walk = [&] {
                addWalk(rec.tree, off::walkTree(100, 50, parents, startOf, rec.tree));
                ++got.walks;
            };
            walk();
            off::Row r{"tcp4", 101, "LISTEN", "127.0.0.1", 4000, "0.0.0.0", 0};
            if (seenBefore) recordRows({r}, rec, startOf, walk);
            parents = later;
            times = now;
            r.lport = 5000;
            recordRows({r}, rec, startOf, walk);
            recordRows({r}, rec, startOf, walk);  // the next sample shows the same row
            got.found = findingsOf(rec.seen, true, true);
            return got;
        };
        const auto reused = [&](const char* name, const Got& got, std::size_t violations, std::size_t apart, int walks) {
            const std::size_t v = got.found.violations.items().size(), a = got.found.skippedEndpoints.items().size();
            c.expect(std::string("reused-number/") + name,
                     v == violations && a == apart && got.found.undecided.empty() == (apart == 0) && got.walks == walks,
                     "violations " + std::to_string(v) + ", apart " + std::to_string(a) + ", walks " + std::to_string(got.walks) + ", said: " +
                         got.found.undecided);
        };
        reused("same-process-listens", watchOne({{101, 100}}, {{101, 60}}, false), 1, 0, 1);
        reused("foreign-process-listens", watchOne({{101, 7}}, {{101, 90}}, false), 0, 0, 2);
        reused("foreign-after-our-own-listened", watchOne({{101, 7}}, {{101, 90}}, true), 1, 0, 2);
        reused("time-unreadable", watchOne({{101, 7}}, {}, false), 0, 1, 1);
        // the program itself started another child, which got the number of its first one
        reused("our-own-again", watchOne({{101, 100}}, {{101, 90}}, false), 1, 0, 2);
    }
    // The client case of mcp-listeners: it passes only when the child's own connection to the sink was seen, once.
    {
        const auto client = [](const std::string& endpoints, const std::string& violations, bool ok) {
            return *py::loads("{\"root_pid\": 100, \"ok\": " + std::string(ok ? "true" : "false") + ", \"endpoints\": [" + endpoints +
                              "], \"violations\": [" + violations + "]}");
        };
        const auto end = [](int pid, const std::string& remote) {
            return "{\"proto\": \"tcp4\", \"pid\": " + std::to_string(pid) +
                   ", \"state\": \"ESTABLISHED\", \"local\": \"127.0.0.1:5000\", \"remote\": \"" + remote + "\", \"class\": \"loopback\"}";
        };
        const std::string own = end(100, "127.0.0.1:4321");
        const auto passes = [&](const char* name, const Value& rec, int attempts, bool want) {
            const std::string why = clientVerdict(rec, attempts, 4321);
            c.expect(std::string("client/") + name, why.empty() == want, why.empty() ? "passed" : why);
        };
        passes("own-connection-passes", client(own, "", true), 1, true);
        passes("nothing-seen-fails", client("", "", true), 1, false);
        passes("no-attempt-fails", client(own, "", true), 0, false);
        passes("second-attempt-fails", client(own, "", true), 2, false);
        passes("only-another-process-fails", client(end(101, "127.0.0.1:4321"), "", true), 1, false);
        passes("only-another-port-fails", client(end(100, "127.0.0.1:4322"), "", true), 1, false);
        passes("violation-fails", client(own, own, true), 1, false);
        passes("not-ok-fails", client(own, "", false), 1, false);
    }
    // Endpoints of a skipped process (201; the program is 100): shown apart, and a fault only when they break the case's rule.
    {
        const auto row = [](int pid, const char* state, const char* cls) {
            return *py::loads("{\"proto\": \"tcp4\", \"pid\": " + std::to_string(pid) + ", \"state\": \"" + state +
                              "\", \"local\": \"127.0.0.1:5000\", \"remote\": \"127.0.0.1:4321\", \"class\": \"" + cls + "\"}");
        };
        const auto found = [&](const char* name, const std::vector<Value>& seen, bool denyListeners, std::array<std::size_t, 3> want,
                               bool undecided) {
            std::vector<Seen> held;
            for (const auto& e : seen) held.push_back({e, py::eq(e["pid"], Value::integer(100))});
            const Findings f = findingsOf(held, true, denyListeners);
            const std::array<std::size_t, 3> got = {f.endpoints.items().size(), f.violations.items().size(), f.skippedEndpoints.items().size()};
            const bool told = f.undecided.find("could not tell whether process 201 belongs to the program") != std::string::npos;
            c.expect(std::string("skipped/") + name, got == want && told == undecided && f.undecided.empty() != undecided,
                     "endpoints " + std::to_string(got[0]) + ", violations " + std::to_string(got[1]) + ", skipped " + std::to_string(got[2]) +
                         ", said: " + f.undecided);
        };
        found("client-is-no-fault", {row(201, "ESTABLISHED", "loopback")}, true, {0, 0, 1}, false);
        found("listener-without-the-rule-is-no-fault", {row(201, "LISTEN", "loopback")}, false, {0, 0, 1}, false);
        found("listener-under-the-rule-is-undecided", {row(201, "LISTEN", "loopback")}, true, {0, 0, 1}, true);
        found("external-is-undecided", {row(201, "ESTABLISHED", "external")}, false, {0, 0, 1}, true);
        found("own-violation-stays-its-own", {row(100, "LISTEN", "loopback"), row(201, "ESTABLISHED", "loopback")}, true, {1, 1, 1}, false);
    }
    // A process table that cannot be read is asked for again; when it stays unreadable the observer is unavailable.
    {
        const auto ask = [](int failures, const std::optional<off::Parents>& failed) {
            int reads = 0, pauses = 0;
            std::string end;
            try {
                const auto p = off::parentsOf(
                    [&]() -> std::optional<off::Parents> {
                        if (reads++ < failures) return failed;
                        return off::Parents{{101, 100}};
                    },
                    [&] { ++pauses; });
                end = std::to_string(p.size()) + " process(es)";
            } catch (const off::Unavailable&) {
                end = "unavailable";
            }
            return end + ", " + std::to_string(reads) + " reads, " + std::to_string(pauses) + " pauses";
        };
        const auto table = [&](const char* name, const std::string& got, const std::string& want) {
            c.expect(std::string("process-table/") + name, got == want, "got " + got + ", want " + want);
        };
        const std::string tries = std::to_string(off::kTableTries), fewer = std::to_string(off::kTableTries - 1);
        table("read-at-once", ask(0, std::nullopt), "1 process(es), 1 reads, 0 pauses");
        table("read-at-the-third-try", ask(2, std::nullopt), "1 process(es), 3 reads, 2 pauses");
        table("read-at-the-last-try", ask(off::kTableTries - 1, std::nullopt), "1 process(es), " + tries + " reads, " + fewer + " pauses");
        table("empty-is-unread", ask(1, off::Parents{}), "1 process(es), 2 reads, 1 pauses");
        table("never-read", ask(1000, std::nullopt), "unavailable, " + tries + " reads, " + fewer + " pauses");
    }
    // The tree is walked again at once when a sample shows an unknown process, and not again for the same one.
    {
        const auto row = [](unsigned long pid) {
            off::Row r;
            r.pid = pid;
            return r;
        };
        std::set<unsigned long> known;
        c.expect("refresh/first-sight", showsNewProcess({row(7), row(100)}, known), "no walk for the first processes seen");
        c.expect("refresh/nothing-new", !showsNewProcess({row(100), row(7), row(7)}, known), "a walk for known processes");
        c.expect("refresh/new-process", showsNewProcess({row(100), row(101)}, known), "no walk for a new process");
        c.expect("refresh/new-process-once", !showsNewProcess({row(101)}, known), "a second walk for the same process");
        const auto order = [&](const char* name, bool regular, unsigned long pid, const std::string& want) {
            std::string got;
            std::set<unsigned long> before = {7};
            takeSample(regular, before, [&] { got += "read "; return std::vector<off::Row>{row(pid)}; }, [&] { got += "walk "; });
            c.expect(std::string("refresh/order/") + name, got == want, "got " + got + ", want " + want);
        };
        order("regular", true, 7, "walk read ");
        order("regular-with-a-new-process", true, 8, "walk read walk ");
        order("between", false, 7, "read ");
        order("between-with-a-new-process", false, 8, "read walk ");
    }
    c.expect("classify/mapped-text-of-python-3.12", classify("tcp6", "ESTABLISHED", "::ffff:7f00:1", "::ffff:7f00:1") == "loopback",
             "::ffff:7f00:1 not loopback");
    // 7. Environment scrub: names stripped and recorded, values never in the record; proxies point at the sink.
    const std::string secret = "fake-value-not-a-key-0001";
    const off::Env in = {{"PATH", "x"}, {"ANTHROPIC_API_KEY", secret}, {"MY_OPENAI_TOKEN", secret}, {"https_proxy", "http://h:1"},
                         {"LMSTUDIO_HOST", secret}, {"HARMLESS", "1"}};
    const auto [out, stripped] = scrubEnv(in, 4321);
    c.expect("scrub/key-variables-removed",
             !envGet(out, "ANTHROPIC_API_KEY") && !envGet(out, "MY_OPENAI_TOKEN") && !envGet(out, "LMSTUDIO_HOST"), "key variables kept");
    c.expect("scrub/other-variables-kept", envGet(out, "HARMLESS") == std::optional<std::string>("1") &&
                                               envGet(out, "PATH") == std::optional<std::string>("x"), "other variables lost");
    c.expect("scrub/proxies-point-at-sink", envGet(out, "HTTPS_PROXY") == std::optional<std::string>("http://127.0.0.1:4321") &&
                                                envGet(out, "https_proxy") == std::optional<std::string>("http://127.0.0.1:4321"),
             "proxies not pointing at the sink");
    c.expect("scrub/no-proxy-emptied", envGet(out, "NO_PROXY") == std::optional<std::string>("") &&
                                           envGet(out, "no_proxy") == std::optional<std::string>(""), "NO_PROXY not emptied");
    std::string names;
    for (const auto& s : stripped) names += s + ",";
    c.expect("scrub/names-only-recorded", names.find(secret) == std::string::npos && names.find("ANTHROPIC_API_KEY") != std::string::npos,
             "stripped list wrong");
    // 10. MG-585 pre-acceptance verdict (pure function over a watch record, the proxy count and the state line).
    const auto rec = [](long long exitCode = 0, Value endpoints = Value::array(), Value violations = Value::array(), long long samples = 40,
                        Value error = Value(), bool timedOut = false,
                        std::string stdoutText = "online-offer: mode=offered contact=refused reason=offer.not_accepted\n") {
        Value r = Value::object();
        r.set("exit_code", Value::integer(exitCode));
        r.set("expected_exit", Value::integer(0));
        r.set("endpoints", endpoints);
        r.set("violations", violations);
        r.set("samples", Value::integer(samples));
        r.set("observer_error", error);
        r.set("timed_out", Value::boolean(timedOut));
        r.set("stdout_tail", Value::string(stdoutText));
        return r;
    };
    Value loopEp = *py::loads(R"({"proto": "tcp4", "class": "loopback", "remote": "127.0.0.1:1234"})");
    Value extEp = *py::loads(R"({"proto": "tcp4", "class": "external", "remote": "93.184.216.34:443"})");
    const auto one = [](const Value& v) { return Value::array({v}); };
    const auto check = [&](const char* name, const std::pair<bool, std::string>& got, bool wantOk, const char* needle) {
        c.expect(std::string("verdict/") + name, got.first == wantOk && (needle == nullptr || got.second.find(needle) != std::string::npos),
                 "got (" + std::string(got.first ? "pass" : "fail") + ", " + got.second + ")");
    };
    check("clean-passes", preAcceptanceVerdict(rec(), 0), true, nullptr);
    c.expect("verdict/clean-reason-empty", preAcceptanceVerdict(rec(), 0).second.empty(), "reason not empty");
    check("loopback-endpoint-allowed", preAcceptanceVerdict(rec(0, one(loopEp)), 0), true, nullptr);
    check("external-endpoint-fails", preAcceptanceVerdict(rec(0, one(extEp), one(extEp)), 0), false, "outbound");
    {
        Value r = rec();
        r.set("undecided", Value::string("could not tell whether process 201 belongs to the program"));
        check("undecided-fails", preAcceptanceVerdict(r, 0), false, "could not tell");
        r.set("undecided", Value());
        check("nothing-undecided-passes", preAcceptanceVerdict(r, 0), true, nullptr);
    }
    check("proxy-attempt-fails", preAcceptanceVerdict(rec(), 2), false, "proxy");
    check("missing-state-line-fails", preAcceptanceVerdict(rec(0, Value::array(), Value::array(), 40, Value(), false, "no state here\n"), 0),
          false, "state line");
    check("contact-allowed-fails",
          preAcceptanceVerdict(rec(0, Value::array(), Value::array(), 40, Value(), false,
                                   "online-offer: mode=connected contact=allowed reason=none\n"), 0),
          false, "contact");
    check("nonzero-exit-fails", preAcceptanceVerdict(rec(3), 0), false, "exit");
    check("no-samples-fails", preAcceptanceVerdict(rec(0, Value::array(), Value::array(), 0), 0), false, nullptr);
    check("timeout-fails", preAcceptanceVerdict(rec(0, Value::array(), Value::array(), 40, Value(), true), 0), false, nullptr);
}

}  // namespace

MG_REPO_CHECK(offline_probe, "offline-probe",
              "MG-297/MG-585 offline probe: a program and its children open no network connection (was scripts/offline_probe.py)",
              run, selfTest);

}  // namespace mg::repo_check
