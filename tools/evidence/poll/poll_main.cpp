// mg_evidence_poll (MG-915): the E15 endpoint poller of run_experiment.py (poll_process, endpoint_rows,
// bound_rows) as its own program, out of the measured process and outside mg_evidence (whose link guard refuses
// network libraries). It reads the connection tables through the offline probe's platform layer
// (tools/repo_check/checks/offline_probe_os.h): every TCP and UDP row, IPv4 and IPv6, by owner process id, every
// 100 ms while the command runs; and the bound-only TCP sockets once a second with the same PowerShell query
// run_experiment.py ran (Get-NetTCPConnection -State Bound), because the owner-pid tables do not list them. It opens
// no connection. An unobserved run is never reported as zero endpoints: a table read failure is poller_unavailable,
// a host without the tables is not_supported.
//
//   mg_evidence_poll run [--timeout S] -- <command...>   report JSON on stdout; exit 0, 2 usage, 3 command not started
//   mg_evidence_poll self-test                           loopback listener and bound-only children; exit 0 or 5
//   mg_evidence_poll run --spec FILE                     MG-951: the command, environment, folder, stdin file, stdout
//                                                        file and timeout from a launch spec (a studio call with poll)
//   mg_evidence_poll exec --spec FILE                    MG-951: the same launch without polling; report
//                                                        {"schema": "mg.evidence.exec/1", "exit_code": n | null}
// A launch spec (JSON) is {"argv": [...], "env_set": {name: value} | null, "path_append": dir | null, "cwd": dir | null,
// "stdin": file | null, "stdout": file, "stderr": file (exec, optional, MG-950), "timeout": seconds}: mg_evidence starts studio, MCP and legacy children through
// it because its own process helper has no timeout, environment or argument quoting for JSON values (MG-951 lead
// decision, reversible). exit_code null means the timeout ended the command (it was killed).
#include "offline_probe_os.h"

#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <atomic>
#include <fstream>
#include <sstream>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <optional>
#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace off = mg::repo_check::offline;
using mg::Json;

namespace {

constexpr int kIntervalMs = 100;        // frozen in E15
constexpr int kBoundIntervalMs = 1000;  // research review of MG-779
constexpr double kBoundTimeoutS = 120;
constexpr double kChildBoundMinS = 2.5;   // the self-test's bound-only child holds its socket at least this long
constexpr double kChildBoundMaxS = 40.0;  // and at most this long (the self-test polls each child for 60 s)
// MG-1027: the one-shot runs (bound query, non-Windows run, exec) use the platform seam's bounded runner. Each stream
// keeps up to 64 MiB (no recorded poller output comes near it); a timed-out run now also stops the child's descendants.
constexpr std::size_t kStreamLimit = std::size_t{64} << 20;

// The exit code as the records hold it: Windows reports the 32-bit unsigned code (as off::Child did), POSIX the code
// or the negated signal number.
long long recordedCode(int code) {
    return mg::platform::kWindows ? static_cast<long long>(static_cast<std::uint32_t>(code)) : code;
}
const char* const kMethod =
    "iphlpapi GetExtendedTcpTable/GetExtendedUdpTable (owner pid): the tables Get-NetTCPConnection and "
    "Get-NetUDPEndpoint -OwningProcess report, read directly because the cmdlets take longer than the interval";
const char* const kBoundMethod =
    "Get-NetTCPConnection -State Bound -OwningProcess <pid>, once a second while the process runs and once at its end: "
    "bound-only TCP sockets, which the owner-pid tables above do not list";

std::string lowerState(const std::string& s) {
    static const std::map<std::string, std::string> m = {
        {"CLOSED", "closed"},       {"LISTEN", "listen"},       {"SYN_SENT", "syn_sent"},     {"SYN_RCVD", "syn_received"},
        {"ESTABLISHED", "established"}, {"FIN_WAIT1", "fin_wait1"}, {"FIN_WAIT2", "fin_wait2"}, {"CLOSE_WAIT", "close_wait"},
        {"CLOSING", "closing"},     {"LAST_ACK", "last_ack"},   {"TIME_WAIT", "time_wait"},   {"DELETE_TCB", "delete_tcb"}};
    auto it = m.find(s);
    return it == m.end() ? s : it->second;
}

// endpoint_rows' endpoint dict of one table row
Json endpointOf(const off::Row& r) {
    const bool v6 = r.proto == "tcp6" || r.proto == "udp6";
    const bool tcp = r.proto == "tcp4" || r.proto == "tcp6";
    auto addr = [&](const std::string& a, int p) { return v6 ? "[" + a + "]:" + std::to_string(p) : a + ":" + std::to_string(p); };
    Json ep = Json::object();
    ep["local"] = Json(addr(r.local, r.lport));
    if (tcp) {
        ep["remote"] = Json(addr(r.remote, r.rport));
        ep["state"] = Json(lowerState(r.state));
    }
    ep["proto"] = Json(tcp ? "tcp" : "udp");
    ep["family"] = Json(v6 ? 6 : 4);
    return ep;
}

struct Sweep {
    bool ok = false;
    std::string failure;
    std::vector<Json> endpoints;
};

// bound_rows(pid): the PowerShell Bound query, `tries` starts at most, `waitS` apart; failures appended to retries
Sweep boundRows(unsigned long pid, int tries, double waitS, std::vector<std::string>* retries) {
    const std::string ps = "@(Get-NetTCPConnection -State Bound -OwningProcess " + std::to_string(pid) +
                           " -ErrorAction SilentlyContinue | ForEach-Object { \"$($_.LocalAddress)|$($_.LocalPort)\" }) "
                           "-join \"`n\"";
    Sweep s;
    for (int attempt = 1; attempt <= tries; ++attempt) {
        std::string out, failure;
        mg::platform::BoundedOptions o;
        o.timeoutSeconds = kBoundTimeoutS;
        o.maxOut = o.maxErr = kStreamLimit;
        mg::platform::BoundedResult c =
            mg::platform::runBounded("powershell.exe", {"-NoProfile", "-NonInteractive", "-Command", ps}, o);
        if (c.kind == mg::platform::RunKind::Timeout) {
            failure = "timed out after " + std::to_string(static_cast<int>(kBoundTimeoutS)) + " seconds";
        } else if (!c.exitCode) {
            failure = c.message;
        } else if (*c.exitCode != 0) {
            std::string err = c.err;
            if (err.size() > 200) err.resize(200);
            failure = "exit " + std::to_string(recordedCode(*c.exitCode)) + ": " + err;
        } else {
            out = c.out;
        }
        if (failure.empty()) {
            std::string line;
            for (char ch : out + "\n") {
                if (ch != '\n') {
                    if (ch != '\r') line.push_back(ch);
                    continue;
                }
                const auto bar = line.rfind('|');
                if (bar != std::string::npos && bar > 0) {
                    const std::string a = line.substr(0, bar), port = line.substr(bar + 1);
                    const bool v6 = a.find(':') != std::string::npos;
                    Json ep = Json::object();
                    ep["local"] = Json(v6 ? "[" + a + "]:" + port : a + ":" + port);
                    ep["remote"] = Json("");
                    ep["proto"] = Json("tcp");
                    ep["family"] = Json(v6 ? 6 : 4);
                    ep["state"] = Json("bound");
                    s.endpoints.push_back(ep);
                }
                line.clear();
            }
            s.ok = true;
            return s;
        }
        if (attempt == tries) {
            s.failure = "bound sweep: " + failure;
            return s;
        }
        if (retries) retries->push_back("try " + std::to_string(attempt) + ": " + failure);
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(waitS * 1000)));
    }
    return s;
}

// MG-951 launch spec (see the header comment); nullopt fields keep the plain run behaviour
struct Launch {
    std::optional<off::Env> env;
    std::filesystem::path cwd, stdinFile, stdoutFile, stderrFile;  // stderrFile: exec only, optional (MG-950)
};

bool writeFile(const std::filesystem::path& p, const std::string& data) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f.write(data.data(), static_cast<std::streamsize>(data.size()));
    return static_cast<bool>(f);
}

std::filesystem::path u8path(const std::string& s) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(s.data()), s.size()));
}

// The bounded-run options of a launch: its environment (the full environment the spec gives replaces the inherited
// entries of the same names), folder and stdin file.
mg::platform::BoundedOptions launchOptions(const Launch& l, double timeoutS) {
    mg::platform::BoundedOptions o;
    o.timeoutSeconds = timeoutS;
    o.maxOut = o.maxErr = kStreamLimit;
    if (l.env) o.env.assign(l.env->begin(), l.env->end());
    if (!l.cwd.empty()) o.cwd = l.cwd;
    if (!l.stdinFile.empty()) o.stdinFile = l.stdinFile;
    return o;
}

// One-shot run of cmd under the launch; nullopt (after the start-failure line on stderr) when it did not start.
std::optional<mg::platform::BoundedResult> runOnce(const std::vector<std::string>& cmd, double timeoutS,
                                                   const Launch& l) {
    mg::platform::BoundedResult r = mg::platform::runBounded(
        cmd[0], std::vector<std::string>(cmd.begin() + 1, cmd.end()), launchOptions(l, timeoutS));
    if (r.kind == mg::platform::RunKind::StartFailed && !r.exitCode) {
        std::cerr << "error: cannot start the command: " << r.message << "\n";
        return std::nullopt;
    }
    return r;
}

// reads a launch spec; false on any malformed field
bool readSpec(const std::string& file, std::vector<std::string>& argv, double& timeout, Launch& l) {
    std::ifstream in(u8path(file), std::ios::binary);
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    auto parsed = Json::parse(ss.str());
    if (!parsed.ok()) return false;
    const Json spec = parsed.value();
    if (!spec["argv"].isArray() || spec["argv"].size() == 0 || !spec["stdout"].isString()) return false;
    for (const auto& a : spec["argv"].asArray()) {
        if (!a.isString()) return false;
        argv.push_back(a.asString());
    }
    if (spec["timeout"].isNumber()) timeout = spec["timeout"].asDouble();
    if (spec["cwd"].isString()) l.cwd = u8path(spec["cwd"].asString());
    if (spec["stdin"].isString()) l.stdinFile = u8path(spec["stdin"].asString());
    l.stdoutFile = u8path(spec["stdout"].asString());
    if (spec["stderr"].isString()) l.stderrFile = u8path(spec["stderr"].asString());
    const bool setEnv = spec["env_set"].isObject() && spec["env_set"].size() > 0;
    if (setEnv || spec["path_append"].isString()) {
        off::Env env = off::currentEnvironment();
        auto put = [&](std::string k, const std::string& v, bool append) {
            if (mg::platform::kWindows)
                for (char& c : k)
                    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
            for (auto& [n, val] : env)
                if (n == k) {
                    val = append ? val + off::pathSeparator() + v : v;
                    return;
                }
            env.push_back({k, append ? std::string(1, off::pathSeparator()) + v : v});
        };
        if (spec["path_append"].isString()) put("PATH", spec["path_append"].asString(), true);
        if (setEnv)
            for (const auto& [k, v] : spec["env_set"].asObject()) put(k, v.isString() ? v.asString() : v.dump(), false);
        l.env = env;
    }
    return true;
}

struct PollResult {
    int exit = 0;  // 0 report made, 3 command not started
    Json report;
};

PollResult poll(const std::vector<std::string>& cmd, double timeoutS, const Launch& launch = {}) {
    Json r = Json::object();
    r["schema"] = Json("mg.evidence.poll/1");
    r["method"] = Json(kMethod);
    r["interval_ms"] = Json(kIntervalMs);
    r["bound_method"] = Json(kBoundMethod);
    r["bound_interval_ms"] = Json(kBoundIntervalMs);
    if (!mg::platform::kWindows) {  // the owner-pid tables and the Bound query are Windows interfaces
        const auto c = runOnce(cmd, timeoutS, launch);
        if (!c) return {3, Json()};
        const bool done = c->kind != mg::platform::RunKind::Timeout;
        if (!launch.stdoutFile.empty()) writeFile(launch.stdoutFile, done ? c->out : std::string());
        r["exit_code"] = done ? Json(static_cast<std::int64_t>(recordedCode(*c->exitCode))) : Json();
        r["outcome"] = Json("not_supported");
        r["reason"] = Json("the endpoint tables of E15 are read on Windows only");
        return {0, r};
    }
    std::vector<std::string> retries, errors;
    std::mutex mu;
    // chore C16: the poller is ready before the measured process starts
    // (run on pid 0: the check proves the cmdlet starts and answers; this program has no portable own-pid call)
    Sweep start = boundRows(0, 3, 2.0, &retries);
    if (!start.ok) errors.push_back("poller start: " + start.failure);
    std::unique_ptr<off::Observer> observer;
    try {
        observer = std::make_unique<off::Observer>();
    } catch (const std::exception& e) {
        errors.push_back(e.what());
    }
    std::unique_ptr<off::Child> child;
    try {
        child = std::make_unique<off::Child>(cmd, launch.env, launch.cwd, launch.stdinFile);
    } catch (const std::exception& e) {
        std::cerr << "error: cannot start the command: " << e.what() << "\n";
        return {3, Json()};
    }
    const unsigned long pid = child->pid();
    std::map<std::string, Json> seen;  // json.dumps(ep, sort_keys=True) -> ep
    auto note = [&](const Json& ep) {
        std::lock_guard<std::mutex> g(mu);
        seen[mg::analysis::pyjson::dumps(ep)] = ep;
    };
    std::vector<std::chrono::steady_clock::time_point> stamps;
    std::atomic<bool> stop{false};
    std::mutex cvMu;
    std::condition_variable cv;
    auto waitStop = [&](int ms) {
        std::unique_lock<std::mutex> lk(cvMu);
        return cv.wait_for(lk, std::chrono::milliseconds(ms), [&] { return stop.load(); });
    };
    int sweeps = 0;
    auto hasError = [&] {
        std::lock_guard<std::mutex> g(mu);
        return !errors.empty();
    };
    std::thread sampler([&] {
        if (!observer) return;
        while (!child->wait(0)) {
            const auto t = std::chrono::steady_clock::now();
            try {
                for (const auto& row : observer->rows())
                    if (row.pid == pid) note(endpointOf(row));
            } catch (const std::exception& e) {
                std::lock_guard<std::mutex> g(mu);
                errors.push_back(e.what());
                return;
            }
            stamps.push_back(t);
            if (waitStop(kIntervalMs)) return;
        }
    });
    auto sweep = [&] {
        Sweep s = boundRows(pid, 2, 0, nullptr);
        if (!s.ok) {
            std::lock_guard<std::mutex> g(mu);
            errors.push_back(s.failure);
            return;
        }
        for (const auto& ep : s.endpoints) note(ep);
        ++sweeps;
    };
    std::thread bound([&] {
        while (!child->wait(0) && !hasError()) {
            sweep();
            if (waitStop(kBoundIntervalMs)) return;
        }
    });
    const bool done = child->wait(timeoutS);
    if (!done) child->kill();
    if (!launch.stdoutFile.empty()) writeFile(launch.stdoutFile, done ? child->out() : std::string());
    {
        std::lock_guard<std::mutex> lk(cvMu);
        stop = true;
    }
    cv.notify_all();
    sampler.join();
    bound.join();
    if (!hasError()) sweep();  // unit end
    long long achieved = -1;
    for (std::size_t i = 1; i < stamps.size(); ++i)
        achieved = std::max<long long>(
            achieved, std::llround(std::chrono::duration<double, std::milli>(stamps[i] - stamps[i - 1]).count()));
    Json eps = Json::array();
    for (const auto& [k, ep] : seen) eps.push(ep);
    r["samples"] = Json(static_cast<std::int64_t>(stamps.size()));
    r["achieved_interval_ms"] = achieved < 0 ? Json() : Json(static_cast<std::int64_t>(achieved));
    r["bound_sweeps"] = Json(sweeps);
    r["endpoints"] = eps;
    r["exit_code"] = done ? Json(static_cast<std::int64_t>(child->exitCode())) : Json();
    Json ps = Json::object();
    ps["attempts"] = Json(static_cast<std::int64_t>(retries.size() + 1));
    Json rr = Json::array();
    for (const auto& x : retries) rr.push(Json(x));
    ps["retries"] = rr;
    r["poller_start"] = ps;
    if (!errors.empty()) {
        r["outcome"] = Json("poller_unavailable");
        r["reason"] = Json(errors.front());
        r["error"] = Json(errors.front());
    } else {
        r["outcome"] = Json("observed");
        r["reason"] = Json();
    }
    return {0, r};
}

bool hasEndpoint(const Json& report, const std::string& state) {
    for (const auto& ep : report["endpoints"].asArray())
        if (ep["state"] == Json(state)) return true;
    return false;
}

int selfTest(const std::string& self) {
    Json checks = Json::array();
    bool ok = true;
    std::string outcome = "passed";
    auto check = [&](const std::string& name, const std::vector<std::string>& cmd, const std::string& state) {
        PollResult p = poll(cmd, 60);
        Json c = Json::object();
        c["name"] = Json(name);
        if (p.exit != 0) {
            c["ok"] = Json(false);
            c["detail"] = Json("the child did not start");
            ok = false;
        } else if (p.report["outcome"] == Json("not_supported")) {
            c["ok"] = Json(true);
            c["detail"] = Json("not_supported on this host");
            outcome = "not_supported";
        } else {
            const bool seen = p.report["outcome"] == Json("observed") && hasEndpoint(p.report, state);
            c["ok"] = Json(seen);
            c["detail"] = Json(std::string(seen ? "saw" : "did not see") + " a " + state + " endpoint (outcome " +
                               p.report["outcome"].asString() + ", " + std::to_string(p.report["samples"].asInt()) +
                               " samples, " + std::to_string(p.report["bound_sweeps"].asInt()) + " bound sweeps)");
            ok = ok && seen;
        }
        checks.push(c);
    };
    check("loopback_listener", {self, "child-listen"}, "listen");
    // The bound-only child must outlive one Bound sweep, or every sweep's snapshot lands after its socket closed.
    // A sweep is one PowerShell Get-NetTCPConnection call, which took about 5.5 s on a loaded gate machine against the
    // old fixed 2.5 s hold (gate N, 2026-12-22: "did not see a bound endpoint, 24 samples, 2 bound sweeps", also alone).
    // So the hold is three measured sweeps plus 2.5 s, from 2.5 s up to 40 s (the poll's timeout is 60 s). The proof
    // is unchanged: a sweep has to report the child's bound-only socket while the child runs.
    double hold = kChildBoundMinS;
    if (mg::platform::kWindows) {
        const auto t0 = std::chrono::steady_clock::now();
        boundRows(0, 1, 0, nullptr);
        const double d = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        hold = std::min(kChildBoundMaxS, std::max(kChildBoundMinS, 3 * d + kChildBoundMinS));
    }
    std::ostringstream holdText;
    holdText.precision(3);
    holdText << hold;
    check("bound_only_socket", {self, "child-bound", holdText.str()}, "bound");
    Json r = Json::object();
    r["schema"] = Json("mg.evidence.poll.selftest/1");
    r["outcome"] = Json(ok ? outcome : "failed");
    r["checks"] = checks;
    std::cout << mg::analysis::pyjson::dumps(r, 2) << "\n";
    return ok ? 0 : 5;
}

}  // namespace

int main(int argc, char** argv) {
    mg::platform::suppressErrorDialogs();
    std::vector<std::string> args(argv + 1, argv + argc);
    auto usage = [] {
        std::cerr << "usage: mg_evidence_poll run [--timeout S] -- <command...> | self-test\n";
        return 2;
    };
    if (args.empty()) return usage();
    if (args[0] == "child-listen") return off::childSeeded();
    if (args[0] == "child-bound") {
        if (args.size() == 1) return off::childBound(kChildBoundMinS);
        try {
            const double seconds = std::stod(args[1]);
            if (args.size() == 2 && seconds >= kChildBoundMinS && seconds <= kChildBoundMaxS) return off::childBound(seconds);
        } catch (const std::exception&) {
        }
        return usage();
    }
    if (args[0] == "self-test") return args.size() == 1 ? selfTest(off::selfPath()) : usage();
    if ((args[0] == "run" || args[0] == "exec") && args.size() == 3 && args[1] == "--spec") {
        std::vector<std::string> cmd;
        double timeout = 3600;
        Launch launch;
        if (!readSpec(args[2], cmd, timeout, launch)) {
            std::cerr << "error: unreadable launch spec\n";
            return 2;
        }
        if (args[0] == "run") {
            PollResult p = poll(cmd, timeout, launch);
            if (p.exit != 0) return p.exit;
            std::cout << mg::analysis::pyjson::dumps(p.report, 2) << "\n";
            return 0;
        }
        Json r = Json::object();
        r["schema"] = Json("mg.evidence.exec/1");
        const auto c = runOnce(cmd, timeout, launch);
        if (!c) return 3;
        const bool done = c->kind != mg::platform::RunKind::Timeout;
        const std::string out = done ? c->out : std::string();
        if (!writeFile(launch.stdoutFile, out) ||
            (!launch.stderrFile.empty() && !writeFile(launch.stderrFile, done ? c->err : std::string()))) {
            std::cerr << "error: cannot write the stdout file\n";
            return 3;
        }
        r["exit_code"] = done ? Json(static_cast<std::int64_t>(recordedCode(*c->exitCode))) : Json();
        r["stderr_bytes"] = Json(static_cast<std::int64_t>(done ? c->err.size() : 0));
        std::cout << mg::analysis::pyjson::dumps(r, 2) << "\n";
        return 0;
    }
    if (args[0] != "run") return usage();
    double timeout = 3600;
    std::size_t i = 1;
    if (i + 1 < args.size() && args[i] == "--timeout") {
        try {
            timeout = std::stod(args[i + 1]);
        } catch (const std::exception&) {
            return usage();
        }
        i += 2;
    }
    if (i >= args.size() || args[i] != "--" || i + 1 >= args.size()) return usage();
    PollResult p = poll(std::vector<std::string>(args.begin() + static_cast<std::ptrdiff_t>(i + 1), args.end()), timeout);
    if (p.exit != 0) return p.exit;
    std::cout << mg::analysis::pyjson::dumps(p.report, 2) << "\n";
    return 0;
}
