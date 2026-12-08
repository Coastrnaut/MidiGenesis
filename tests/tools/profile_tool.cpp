// MG-289 performance profiler (links mg_core; Windows psapi for process memory counters). Qt-free, network-free.
//   profile_tool run <repo> <workload> <warmup> <reps>   child: time one workload, print one RESULT line
//   profile_tool profile <repo> [--warmup W] [--reps N] [--workload X]
//                                                        one child process per workload; JSON report (no budgets)
//   profile_tool baseline <repo> --out <file> --revision <sha> --load-note <text>
//                                                        measure all workloads (30 reps / 3 warm-ups, or 10 / 2 when a
//                                                        probe run exceeds 1 s); refuses an existing --out (exit 3)
//   profile_tool check <repo> --tier ceiling|tight [--baseline <file>]
//                                                        compare with the baseline; exit 1 over budget, 2 tight tier on
//                                                        an unoptimized build (refused, never a pass)
//   profile_tool selftest                                statistics and budget logic on synthetic samples
// Statistic: nearest-rank percentiles, p-th = sorted[ceil(p * n) - 1]; budgets use the median (p50), the tight tier
// also p95. Ceiling tier (default gate): p50 <= M * base_p50 + 2000 ms (M = 100 optimized, 1000 unoptimized Debug),
// peak working set <= 4 * base + 512 MiB. Tight tier (opt-in, optimized builds only): p50 <= 1.5 * base + 5 ms,
// p95 <= 2.5 * base_p95 + 10 ms, peak working set <= 1.5 * base + 32 MiB. The idle workload has a memory budget only.
// Every repetition must produce the same output hash. Numbers describe only the machine they were measured on.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <intrin.h>
#include <psapi.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#include "../support/regression_library.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

namespace fs = std::filesystem;
using namespace mg;

namespace {

constexpr double kMiB = 1048576.0;
const char* kDefaultBaseline = "docs/lab/engineering/benchmarks/perf-baseline-v1.json";

#ifdef NDEBUG
constexpr bool kOptimized = true;
#else
constexpr bool kOptimized = false;
#endif

// ------------------------------------------------------------------ statistics
double nearestRank(std::vector<double> v, double p) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    auto idx = static_cast<std::size_t>(std::ceil(p * static_cast<double>(v.size())));
    if (idx < 1) idx = 1;
    if (idx > v.size()) idx = v.size();
    return v[idx - 1];
}

struct Stats {
    std::string workload;
    int warmup = 0, n = 0;
    double minMs = 0, p50 = 0, p95 = 0, maxMs = 0, meanMs = 0;
    std::size_t notes = 0;
    std::string hash;
    double peakWs = -1, peakPrivate = -1;  // bytes; -1 = unknown
};

Stats summarize(const std::string& name, int warmup, const std::vector<double>& ms) {
    Stats s;
    s.workload = name;
    s.warmup = warmup;
    s.n = static_cast<int>(ms.size());
    if (ms.empty()) return s;
    s.minMs = *std::min_element(ms.begin(), ms.end());
    s.maxMs = *std::max_element(ms.begin(), ms.end());
    double sum = 0;
    for (double x : ms) sum += x;
    s.meanMs = sum / static_cast<double>(ms.size());
    s.p50 = nearestRank(ms, 0.50);
    s.p95 = nearestRank(ms, 0.95);
    return s;
}

struct Tier {
    std::string name;
    int warmup = 1, reps = 3;
    double timeMul = 100, timeAddMs = 2000;
    double p95Mul = 0, p95AddMs = 0;  // 0 = p95 not budgeted
    double memMul = 4, memAddBytes = 512 * kMiB;
};

Tier ceilingTier(bool optimized) {
    Tier t;
    t.name = "ceiling";
    t.timeMul = optimized ? 100 : 1000;
    return t;
}
Tier tightTier() {
    Tier t;
    t.name = "tight";
    t.warmup = 2;
    t.reps = 15;
    t.timeMul = 1.5;
    t.timeAddMs = 5;
    t.p95Mul = 2.5;
    t.p95AddMs = 10;
    t.memMul = 1.5;
    t.memAddBytes = 32 * kMiB;
    return t;
}

struct Verdict {
    std::string workload, stat;
    double value = 0, limit = 0;
    bool pass = true, evaluated = true;
};

std::vector<Verdict> evalBudget(const Stats& got, const Stats& base, const Tier& t) {
    std::vector<Verdict> out;
    if (got.workload != "idle") {
        Verdict v{got.workload, "p50_ms", got.p50, t.timeMul * base.p50 + t.timeAddMs};
        v.pass = v.value <= v.limit;
        out.push_back(v);
        if (t.p95Mul > 0) {
            Verdict w{got.workload, "p95_ms", got.p95, t.p95Mul * base.p95 + t.p95AddMs};
            w.pass = w.value <= w.limit;
            out.push_back(w);
        }
    }
    Verdict m{got.workload, "peak_ws_mib", got.peakWs / kMiB, (t.memMul * base.peakWs + t.memAddBytes) / kMiB};
    if (got.peakWs < 0 || base.peakWs < 0) {
        m.evaluated = false;  // memory not measurable: stated, never a silent pass
    } else {
        m.pass = m.value <= m.limit;
    }
    out.push_back(m);
    return out;
}

bool sameHashes(const std::vector<std::string>& h) {
    for (const auto& x : h)
        if (x != h.front()) return false;
    return true;
}

// ------------------------------------------------------------------ workloads
struct RunOut {
    std::string hash;
    std::size_t notes = 0;
};
using RunFn = std::function<RunOut()>;

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}
std::string midiHash(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

std::string metricDigest(const std::vector<analysis::MetricValue>& v) {
    std::string s;
    char b[64];
    for (const auto& m : v) {
        std::snprintf(b, sizeof b, "%.9f", m.unknown ? 0.0 : m.value);
        s += m.id + "=" + b + (m.unknown ? "u;" : ";");
    }
    return sha256Hex(s);
}

Composition referenceSong() {
    gen::ComposeRequest r;
    r.preset = "progressive_trance";
    r.tempo = 128;
    r.key = KeySignature{2, "minor"};
    r.seed = 2026;
    return gen::composeSong(r).value();
}
gen::ComposeRequest shortRequest(std::uint64_t seed) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8,chorus:8,outro:4";
    r.seed = seed;
    return r;
}
bool readText(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}
double landscape(const Composition& c) {
    double s = 0;
    int n = 0;
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Lead)
            for (const auto& x : t.notes) {
                s += 1.0 - std::min(1.0, std::abs(x.pitch - 72) / 24.0);
                ++n;
            }
    return n ? s / n : 0.0;
}

const std::vector<std::pair<std::string, std::string>>& workloadList() {
    static const std::vector<std::pair<std::string, std::string>> w = {
        {"idle", "process start-up footprint only (memory budget only)"},
        {"compose_reference", "compose the 160-bar progressive-trance reference song (128 BPM, D minor, seed 2026)"},
        {"compose_short", "compose a 24-bar synthwave song (intro:4,verse:8,chorus:8,outro:4, seed 288)"},
        {"mgl_compile_reference", "parse + compile tests/fixtures/mgl/compile/reference.mgl (seed 7)"},
        {"mgl_compile_corpus_song", "parse + compile the five-minute corpus song tests/fixtures/mgl/corpus/songs/jazz_late_set.mgl (seed 1)"},
        {"metrics_baseline_reference", "the 39 round-1 metrics on the reference song"},
        {"metrics_registry_reference", "every registered metric (incl. audio preview descriptors) on the reference song"},
        {"evolve_small", "evolution: population 4, 2 generations, 24-bar synthwave request, seed 288"},
        {"midi_roundtrip_reference", "export the reference song to SMF bytes, parse and import it back"},
        {"regression_library_hand_cases", "build the 16 MG-288 hand-built cases and compute every registered metric for each"},
    };
    return w;
}

std::optional<RunFn> makeWorkload(const std::string& name, const fs::path& repo, std::string& err) {
    if (name == "idle") return RunFn([] { return RunOut{"idle", 0}; });
    if (name == "compose_reference") return RunFn([] {
            auto c = referenceSong();
            return RunOut{midiHash(c), noteCount(c)};
        });
    if (name == "compose_short") return RunFn([] {
            auto c = gen::composeSong(shortRequest(288)).value();
            return RunOut{midiHash(c), noteCount(c)};
        });
    if (name == "mgl_compile_reference" || name == "mgl_compile_corpus_song") {
        const bool ref = name == "mgl_compile_reference";
        std::string src;
        const fs::path p = repo / (ref ? "tests/fixtures/mgl/compile/reference.mgl" : "tests/fixtures/mgl/corpus/songs/jazz_late_set.mgl");
        if (!readText(p, src)) { err = "cannot read " + p.string(); return std::nullopt; }
        const std::uint64_t seed = ref ? 7 : 1;
        return RunFn([src, seed] {
            auto parsed = mgl::parseText(src);
            if (!parsed.ok()) return RunOut{"parse-error", 0};
            mgl::CompileOptions co;
            co.seed = seed;
            auto cr = mgl::compile(*parsed.document, co);
            if (!cr.ok()) return RunOut{"compile-error", 0};
            return RunOut{midiHash(*cr.composition), noteCount(*cr.composition)};
        });
    }
    if (name == "metrics_baseline_reference") {
        auto c = std::make_shared<Composition>(referenceSong());
        return RunFn([c] {
            auto ms = analysis::computeMetrics(*c);
            std::string s;
            char b[64];
            for (const auto& m : ms) {
                std::snprintf(b, sizeof b, "%.9f", m.value);
                s += m.id + "=" + b + (m.unknown ? "u;" : ";");
            }
            return RunOut{sha256Hex(s), noteCount(*c)};
        });
    }
    if (name == "metrics_registry_reference") {
        auto c = std::make_shared<Composition>(referenceSong());
        return RunFn([c] { return RunOut{metricDigest(analysis::computeAllMetrics(*c)), noteCount(*c)}; });
    }
    if (name == "evolve_small") return RunFn([] {
            evo::EvolutionConfig cfg;
            cfg.population = 4;
            cfg.generations = 2;
            cfg.seed = 288;
            auto rep = evo::evolve(shortRequest(1), cfg, landscape);
            return RunOut{midiHash(rep.best.comp), noteCount(rep.best.comp)};
        });
    if (name == "midi_roundtrip_reference") {
        auto c = std::make_shared<Composition>(referenceSong());
        return RunFn([c] {
            const auto bytes = midi::writeSmf(midi::compositionToSmf(*c));
            auto smf = midi::readSmf(bytes);
            if (!smf) return RunOut{"read-error", 0};
            midi::ImportReport rep;
            auto back = midi::smfToComposition(smf.value(), rep);
            if (!back) return RunOut{"import-error", 0};
            return RunOut{sha256Hex(bytes) + ":" + std::to_string(noteCount(back.value())), noteCount(back.value())};
        });
    }
    if (name == "regression_library_hand_cases") return RunFn([] {
            std::string s;
            std::size_t notes = 0;
            for (const auto& k : regression::handCases()) {
                auto c = k.build();
                notes += noteCount(c);
                s += k.name + ":" + metricDigest(analysis::computeAllMetrics(c)) + ";";
            }
            return RunOut{sha256Hex(s), notes};
        });
    err = "unknown workload '" + name + "'";
    return std::nullopt;
}

void processMemory(Stats& s) {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb = sizeof(pmc);
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
        s.peakWs = static_cast<double>(pmc.PeakWorkingSetSize);
        s.peakPrivate = static_cast<double>(pmc.PeakPagefileUsage);
    }
#else
    (void)s;
#endif
}

std::string resultLine(const Stats& s) {
    char b[1024];
    std::snprintf(b, sizeof b,
                  "RESULT workload=%s warmup=%d n=%d min_ms=%.6f p50_ms=%.6f p95_ms=%.6f max_ms=%.6f mean_ms=%.6f notes=%zu hash=%s peak_ws_bytes=%.0f peak_private_bytes=%.0f",
                  s.workload.c_str(), s.warmup, s.n, s.minMs, s.p50, s.p95, s.maxMs, s.meanMs, s.notes, s.hash.c_str(), s.peakWs, s.peakPrivate);
    return b;
}

std::optional<Stats> parseResult(const std::string& line) {
    if (line.rfind("RESULT ", 0) != 0) return std::nullopt;
    std::map<std::string, std::string> kv;
    std::istringstream in(line.substr(7));
    std::string tok;
    while (in >> tok) {
        auto eq = tok.find('=');
        if (eq != std::string::npos) kv[tok.substr(0, eq)] = tok.substr(eq + 1);
    }
    try {
        Stats s;
        s.workload = kv.at("workload");
        s.warmup = std::stoi(kv.at("warmup"));
        s.n = std::stoi(kv.at("n"));
        s.minMs = std::stod(kv.at("min_ms"));
        s.p50 = std::stod(kv.at("p50_ms"));
        s.p95 = std::stod(kv.at("p95_ms"));
        s.maxMs = std::stod(kv.at("max_ms"));
        s.meanMs = std::stod(kv.at("mean_ms"));
        s.notes = static_cast<std::size_t>(std::stoull(kv.at("notes")));
        s.hash = kv.at("hash");
        s.peakWs = std::stod(kv.at("peak_ws_bytes"));
        s.peakPrivate = std::stod(kv.at("peak_private_bytes"));
        return s;
    } catch (...) {
        return std::nullopt;
    }
}

int runChild(const fs::path& repo, const std::string& name, int warmup, int reps) {
    if (warmup < 0 || reps < 1) { std::fprintf(stderr, "run: warmup must be >= 0 and reps >= 1\n"); return 2; }
    std::string err;
    auto fn = makeWorkload(name, repo, err);
    if (!fn) { std::fprintf(stderr, "run: %s\n", err.c_str()); return err.rfind("unknown workload", 0) == 0 ? 2 : 1; }
    std::vector<std::string> hashes;
    RunOut last;
    for (int i = 0; i < warmup; ++i) hashes.push_back((*fn)().hash);
    std::vector<double> ms;
    for (int i = 0; i < reps; ++i) {
        const auto t0 = std::chrono::steady_clock::now();
        last = (*fn)();
        const auto t1 = std::chrono::steady_clock::now();
        ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        hashes.push_back(last.hash);
    }
    if (!sameHashes(hashes) || last.hash.find("error") != std::string::npos) {
        std::fprintf(stderr, "run: workload %s is not deterministic or failed (hash %s); measurement rejected\n", name.c_str(), last.hash.c_str());
        return 1;
    }
    Stats s = summarize(name, warmup, ms);
    s.notes = last.notes;
    s.hash = last.hash;
    processMemory(s);
    std::printf("%s\n", resultLine(s).c_str());
    return 0;
}

// ------------------------------------------------------------------ parent side
std::string selfPath() {
#ifdef _WIN32
    wchar_t buf[MAX_PATH * 4];
    const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    return fs::path(std::wstring(buf, n)).string();
#elif defined(__APPLE__)
    char buf[4096];
    std::uint32_t n = sizeof buf;
    return _NSGetExecutablePath(buf, &n) == 0 ? fs::path(buf).lexically_normal().string() : std::string();
#else
    std::error_code ec;
    return fs::read_symlink("/proc/self/exe", ec).string();
#endif
}

std::optional<Stats> spawn(const fs::path& repo, const std::string& name, int warmup, int reps, std::string& err) {
#ifdef _WIN32
    const std::string cmd = "\"\"" + selfPath() + "\" profile_tool run \"" + repo.string() + "\" " + name + " " + std::to_string(warmup) + " " + std::to_string(reps) + "\"";
    FILE* p = _popen(cmd.c_str(), "r");
    if (!p) { err = "cannot start child process"; return std::nullopt; }
    std::string out;
    char buf[4096];
    while (std::fgets(buf, sizeof buf, p)) out += buf;
    const int rc = _pclose(p);
#else
    // Off Windows the child gets an argv through the platform process seam (no shell string; fix round F1, C46a-1):
    // this executable, then "profile_tool run <repo> <workload> <warmup> <reps>". Its stderr is passed through.
    const std::string self = selfPath();
    if (self.empty()) { err = "cannot find this executable to start the child process"; return std::nullopt; }
    const auto r = platform::runCommand(self, {"profile_tool", "run", repo.string(), name, std::to_string(warmup), std::to_string(reps)});
    if (!r.err.empty()) std::fputs(r.err.c_str(), stderr);
    if (r.exitCode == -1) { err = "cannot start child process"; return std::nullopt; }
    const std::string& out = r.out;
    const int rc = r.exitCode;
#endif
    std::optional<Stats> s;
    std::istringstream in(out);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (auto r = parseResult(line)) s = r;
    }
    if (rc != 0 || !s) { err = "child for " + name + " failed (exit " + std::to_string(rc) + ")"; return std::nullopt; }
    return s;
}

Json statsJson(const Stats& s) {
    Json j = Json::object();
    j["warmup"] = s.warmup;
    j["n"] = s.n;
    j["min_ms"] = s.minMs;
    j["p50_ms"] = s.p50;
    j["p95_ms"] = s.p95;
    j["max_ms"] = s.maxMs;
    j["mean_ms"] = s.meanMs;
    j["notes"] = static_cast<std::int64_t>(s.notes);
    j["notes_per_s"] = s.p50 > 0 ? static_cast<double>(s.notes) / (s.p50 / 1000.0) : 0.0;
    j["hash"] = s.hash;
    j["peak_ws_bytes"] = s.peakWs;
    j["peak_private_bytes"] = s.peakPrivate;
    return j;
}

Stats statsFrom(const std::string& name, const Json& j) {
    Stats s;
    s.workload = name;
    s.warmup = static_cast<int>(j["warmup"].asInt());
    s.n = static_cast<int>(j["n"].asInt());
    s.minMs = j["min_ms"].asDouble();
    s.p50 = j["p50_ms"].asDouble();
    s.p95 = j["p95_ms"].asDouble();
    s.maxMs = j["max_ms"].asDouble();
    s.meanMs = j["mean_ms"].asDouble();
    s.notes = static_cast<std::size_t>(j["notes"].asInt());
    s.hash = j["hash"].asString();
    s.peakWs = j["peak_ws_bytes"].asDouble(-1);
    s.peakPrivate = j["peak_private_bytes"].asDouble(-1);
    return s;
}

Json costJson() {
    Json c = Json::object();
    c["provider_calls"] = 0;
    c["input_tokens"] = 0;
    c["output_tokens"] = 0;
    c["money_usd"] = 0.0;
    c["note"] = "Measured zero: every profiled workload is offline mg_core code and profile_tool links no network code. GPU, model and provider costs were not measured.";
    return c;
}

Json notMeasuredJson() {
    Json a = Json::array();
    Json o = Json::object();
    o["workload"] = "provider orchestration (Claude or compatible HTTPS provider, MCP tool loop)";
    o["reason"] = "Not part of mg_core; requires explicit provider opt-in, credentials and spend approval. No real-model run was performed, so no latency, token or cost figure exists.";
    a.push(o);
    Json g = Json::object();
    g["workload"] = "optional local inference on an NVIDIA RTX A6000";
    g["reason"] = "No local model is approved or installed; every profiled engine runs on the CPU. Nothing to measure.";
    a.push(g);
    return a;
}

std::string cpuBrand() {
#ifdef _WIN32
    int r[4] = {0};
    char brand[49] = {0};
    __cpuid(r, static_cast<int>(0x80000000));
    if (static_cast<unsigned>(r[0]) >= 0x80000004u) {
        for (int i = 0; i < 3; ++i) {
            __cpuid(r, static_cast<int>(0x80000002 + i));
            std::memcpy(brand + 16 * i, r, 16);
        }
    }
    std::string s = brand;
    while (!s.empty() && s.back() == ' ') s.pop_back();
    while (!s.empty() && s.front() == ' ') s.erase(s.begin());
    return s.empty() ? "unknown" : s;
#else
    return "unknown";
#endif
}

Json machineJson() {
    Json m = Json::object();
    m["cpu"] = cpuBrand();
#ifdef _WIN32
    m["logical_processors"] = static_cast<std::int64_t>(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) m["memory_bytes"] = static_cast<std::int64_t>(ms.ullTotalPhys);
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    OSVERSIONINFOW vi{};
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (auto f = reinterpret_cast<RtlGetVersionFn>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion")))) {
        f(&vi);
        m["os"] = "Windows " + std::to_string(vi.dwMajorVersion) + "." + std::to_string(vi.dwMinorVersion) + "." + std::to_string(vi.dwBuildNumber) + " x64";
    }
#endif
    return m;
}

Json buildJson() {
    Json b = Json::object();
#ifdef _MSC_FULL_VER
    b["compiler"] = "MSVC";
    b["msc_full_ver"] = static_cast<std::int64_t>(_MSC_FULL_VER);
#else
    b["compiler"] = "unknown";
#endif
    b["config"] = kOptimized ? "optimized (NDEBUG; Release preset)" : "unoptimized (Debug)";
    return b;
}

std::string today() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char b[16];
    std::strftime(b, sizeof b, "%Y-%m-%d", &tm);
    return b;
}

std::optional<std::string> argValue(const std::vector<std::string>& a, const std::string& key) {
    for (std::size_t i = 0; i + 1 < a.size(); ++i)
        if (a[i] == key) return a[i + 1];
    return std::nullopt;
}

int runProfile(const fs::path& repo, const std::vector<std::string>& a) {
    int warmup = 2, reps = 10;
    try {
        if (auto v = argValue(a, "--warmup")) warmup = std::stoi(*v);
        if (auto v = argValue(a, "--reps")) reps = std::stoi(*v);
    } catch (...) {
        std::fprintf(stderr, "profile: bad --warmup/--reps\n");
        return 2;
    }
    if (warmup < 0 || reps < 1) { std::fprintf(stderr, "profile: warmup must be >= 0 and reps >= 1\n"); return 2; }
    const auto only = argValue(a, "--workload");
    Json root = Json::object();
    root["schema"] = "mg.perf.report.v1";
    root["machine"] = machineJson();
    root["build"] = buildJson();
    root["cost"] = costJson();
    root["not_measured"] = notMeasuredJson();
    Json w = Json::object();
    int failed = 0;
    for (const auto& [name, desc] : workloadList()) {
        if (only && *only != name) continue;
        std::string err;
        auto s = spawn(repo, name, warmup, reps, err);
        if (!s) { std::fprintf(stderr, "%s\n", err.c_str()); ++failed; continue; }
        Json j = statsJson(*s);
        j["description"] = desc;
        w[name] = j;
    }
    if (only && w.asObject().empty() && !failed) { std::fprintf(stderr, "profile: unknown workload '%s'\n", only->c_str()); return 2; }
    root["workloads"] = w;
    std::printf("%s\n", root.dump(1).c_str());
    return failed ? 1 : 0;
}

int runBaseline(const fs::path& repo, const std::vector<std::string>& a) {
    const auto out = argValue(a, "--out");
    const auto rev = argValue(a, "--revision");
    const auto load = argValue(a, "--load-note");
    if (!out || !rev || !load || rev->empty() || load->empty()) {
        std::fprintf(stderr, "baseline: --out <file> --revision <sha> --load-note <text> are required\n");
        return 2;
    }
    std::error_code ec;
    if (fs::exists(*out, ec)) {
        std::fprintf(stderr, "baseline refused: %s already exists (baselines are never overwritten; write a new version)\n", out->c_str());
        return 3;
    }
    Json root = Json::object();
    root["schema"] = "mg.perf.baseline.v1";
    root["date"] = today();
    root["revision"] = *rev;
    root["load_note"] = *load;
    root["machine"] = machineJson();
    root["build"] = buildJson();
    root["statistic"] = "wall time per repetition (steady clock) after warm-ups; nearest-rank percentiles p = sorted[ceil(p*n)-1]; peak memory = peak working set / peak private bytes of a child process running only that workload";
    root["cost"] = costJson();
    root["not_measured"] = notMeasuredJson();
    Json w = Json::object();
    for (const auto& [name, desc] : workloadList()) {
        std::string err;
        auto probe = spawn(repo, name, 1, 1, err);
        if (!probe) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        const bool slow = probe->p50 > 1000.0;
        auto s = spawn(repo, name, slow ? 2 : 3, slow ? 10 : 30, err);
        if (!s) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        Json j = statsJson(*s);
        j["description"] = desc;
        w[name] = j;
        std::printf("measured %s p50=%.3f ms p95=%.3f ms peak_ws=%.1f MiB\n", name.c_str(), s->p50, s->p95, s->peakWs / kMiB);
    }
    root["workloads"] = w;
    std::ofstream o(*out, std::ios::binary);
    o << root.dump(1) << "\n";
    if (!o) { std::fprintf(stderr, "cannot write %s\n", out->c_str()); return 1; }
    std::printf("wrote %s\n", out->c_str());
    return 0;
}

int runCheck(const fs::path& repo, const std::vector<std::string>& a) {
    const auto tierName = argValue(a, "--tier");
    if (!tierName || (*tierName != "ceiling" && *tierName != "tight")) { std::fprintf(stderr, "check: --tier ceiling|tight required\n"); return 2; }
    if (*tierName == "tight" && !kOptimized) {
        std::printf("check refused: the tight tier applies to optimized (Release) builds only; this is an unoptimized build. Not a pass.\n");
        return 2;
    }
    const Tier tier = *tierName == "tight" ? tightTier() : ceilingTier(kOptimized);
    const fs::path basePath = argValue(a, "--baseline").value_or((repo / kDefaultBaseline).string());
    std::string text;
    if (!readText(basePath, text)) { std::printf("ERROR baseline unreadable: %s\n", basePath.string().c_str()); return 1; }
    auto base = Json::parse(text);
    if (!base || base.value()["schema"].asString() != "mg.perf.baseline.v1") { std::printf("ERROR %s is not an mg.perf.baseline.v1 file\n", basePath.string().c_str()); return 1; }
    std::printf("tier=%s warmup=%d reps=%d build=%s baseline=%s (%s, %s)\n", tier.name.c_str(), tier.warmup, tier.reps, kOptimized ? "optimized" : "unoptimized",
                basePath.filename().string().c_str(), base.value()["machine"]["cpu"].asString().c_str(), base.value()["date"].asString().c_str());
    int failed = 0, unevaluated = 0;
    for (const auto& [name, desc] : workloadList()) {
        const Json& bj = base.value()["workloads"][name];
        if (bj.isNull()) { std::printf("BUDGET %s FAIL missing from baseline\n", name.c_str()); ++failed; continue; }
        std::string err;
        auto s = spawn(repo, name, tier.warmup, tier.reps, err);
        if (!s) { std::printf("BUDGET %s FAIL %s\n", name.c_str(), err.c_str()); ++failed; continue; }
        const Stats b = statsFrom(name, bj);
        if (s->hash != b.hash) std::printf("NOTE %s output hash differs from the baseline run (behaviour changed since the baseline; timing still compared)\n", name.c_str());
        for (const auto& v : evalBudget(*s, b, tier)) {
            if (!v.evaluated) {
                ++unevaluated;
                std::printf("BUDGET %s %s NOT-EVALUATED (memory not measurable on this platform)\n", v.workload.c_str(), v.stat.c_str());
                continue;
            }
            if (!v.pass) ++failed;
            std::printf("BUDGET %s %s %s value=%.3f limit=%.3f\n", v.workload.c_str(), v.stat.c_str(), v.pass ? "PASS" : "FAIL", v.value, v.limit);
        }
    }
    if (failed) { std::printf("perf: FAILED tier=%s failures=%d\n", tier.name.c_str(), failed); return 1; }
    std::printf("perf: OK tier=%s workloads=%zu not_evaluated=%d\n", tier.name.c_str(), workloadList().size(), unevaluated);
    return 0;
}

int runSelftest() {
    int bad = 0;
    auto expect = [&](const char* what, bool ok) {
        std::printf("SELFTEST %s %s\n", what, ok ? "ok" : "FAILED");
        if (!ok) ++bad;
    };
    std::vector<double> ten = {10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
    expect("p50 of 1..10 is 5 (nearest rank)", nearestRank(ten, 0.5) == 5);
    expect("p95 of 1..10 is 10", nearestRank(ten, 0.95) == 10);
    expect("p50 of a single sample is the sample", nearestRank({42}, 0.5) == 42);
    std::vector<double> twenty;
    for (int i = 1; i <= 20; ++i) twenty.push_back(i);
    expect("p95 of 1..20 is 19", nearestRank(twenty, 0.95) == 19);
    auto s = summarize("x", 1, {3, 1, 2});
    expect("summary min/max/mean", s.minMs == 1 && s.maxMs == 3 && s.meanMs == 2 && s.n == 3);

    Stats base;
    base.workload = "w";
    base.p50 = 10;
    base.p95 = 12;
    base.peakWs = 100 * kMiB;
    auto with = [&](double p50, double p95, double ws) {
        Stats g = base;
        g.p50 = p50;
        g.p95 = p95;
        g.peakWs = ws;
        return g;
    };
    auto allPass = [](const std::vector<Verdict>& v) {
        for (const auto& x : v)
            if (x.evaluated && !x.pass) return false;
        return true;
    };
    const Tier co = ceilingTier(true), cd = ceilingTier(false), t = tightTier();
    expect("ceiling optimized: p50 3000 ms within (limit 100*10+2000)", allPass(evalBudget(with(3000, 3000, 100 * kMiB), base, co)));
    expect("ceiling optimized: p50 3001 ms over", !allPass(evalBudget(with(3001, 3001, 100 * kMiB), base, co)));
    expect("ceiling debug: p50 12000 ms within (limit 1000*10+2000)", allPass(evalBudget(with(12000, 12000, 100 * kMiB), base, cd)));
    expect("ceiling debug: p50 12001 ms over", !allPass(evalBudget(with(12001, 1, 100 * kMiB), base, cd)));
    expect("ceiling: memory 912 MiB within (4*100+512)", allPass(evalBudget(with(1, 1, 912 * kMiB), base, co)));
    expect("ceiling: memory 913 MiB over", !allPass(evalBudget(with(1, 1, 913 * kMiB), base, co)));
    expect("tight: p50 20 ms, p95 40 ms within", allPass(evalBudget(with(20, 40, 100 * kMiB), base, t)));
    expect("tight: p50 20.5 ms over", !allPass(evalBudget(with(20.5, 13, 100 * kMiB), base, t)));
    expect("tight: p95 40.5 ms over", !allPass(evalBudget(with(10, 40.5, 100 * kMiB), base, t)));
    expect("tight: memory 182 MiB within, 183 MiB over",
           allPass(evalBudget(with(10, 12, 182 * kMiB), base, t)) && !allPass(evalBudget(with(10, 12, 183 * kMiB), base, t)));
    {
        auto v = evalBudget(with(10, 12, -1), base, t);
        bool memUnevaluated = false;
        for (const auto& x : v)
            if (x.stat == "peak_ws_mib") memUnevaluated = !x.evaluated;
        expect("unknown memory is reported as not evaluated, never as a pass", memUnevaluated);
    }
    {
        Stats idle = with(5000, 5000, 100 * kMiB);
        idle.workload = "idle";
        Stats bi = base;
        bi.workload = "idle";
        auto v = evalBudget(idle, bi, t);
        expect("idle has a memory budget only", v.size() == 1 && v[0].stat == "peak_ws_mib");
    }
    expect("identical hashes accepted", sameHashes({"a", "a", "a"}));
    expect("differing hashes rejected", !sameHashes({"a", "a", "b"}));
    {
        Stats r = with(1.5, 2.5, 3 * kMiB);
        r.workload = "compose_short";
        r.n = 3;
        r.hash = "abc";
        auto p = parseResult(resultLine(r));
        expect("RESULT line round trip", p && p->workload == r.workload && std::fabs(p->p50 - 1.5) < 1e-9 && p->hash == "abc" && p->peakWs == 3 * kMiB);
        expect("malformed RESULT line rejected", !parseResult("RESULT workload=x n=abc"));
    }
    if (bad) { std::printf("selftest: FAILED %d\n", bad); return 1; }
    std::printf("selftest: OK\n");
    return 0;
}

int usage() {
    std::fprintf(stderr,
                 "usage: profile_tool run <repo> <workload> <warmup> <reps> | profile <repo> [--warmup W] [--reps N] [--workload X] |\n"
                 "       baseline <repo> --out <file> --revision <sha> --load-note <text> | check <repo> --tier ceiling|tight [--baseline <file>] | selftest\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(profile_tool, int argc, char** argv) {
    std::vector<std::string> a(argv + 1, argv + argc);
    if (a.size() == 1 && a[0] == "selftest") return runSelftest();
    if (a.size() < 2) return usage();
    const fs::path repo = a[1];
    const std::vector<std::string> rest(a.begin() + 2, a.end());
    if (a[0] == "run" && a.size() == 5) {
        try {
            return runChild(repo, a[2], std::stoi(a[3]), std::stoi(a[4]));
        } catch (...) {
            return usage();
        }
    }
    if (a[0] == "profile") return runProfile(repo, rest);
    if (a[0] == "baseline") return runBaseline(repo, rest);
    if (a[0] == "check") return runCheck(repo, rest);
    return usage();
}
