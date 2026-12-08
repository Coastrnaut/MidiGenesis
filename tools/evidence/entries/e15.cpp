// MG-948 (Round 7 M7): E15 canary egress test (MG-779, R6-048) as an entry analysis of mg_evidence. Port of
// scripts/experiments/e15/analysis.py at the oracle revision (99dda71f1): pe_imports, import_diagnostic, canary, find,
// discover, fill, canary_song, brief_text, run_unit (from the recorded reply, the runner's poll record and the unit
// output folder) and analyze.
//
// The step list (scripts/experiments/e15/analysis.py) makes the catalog call, asks `entry step --step plan` for the
// units (canary, output folder, the canary song copy or brief text, the mock schedule text and the old argv), writes
// the files, makes each unit call with the runner's endpoint poller on and copies the poll record (ctx.last_poll) into
// steps.json next to the call number. The poller stays in the runner (specs/948 research Z3).
//
// Reversible decisions (slot-3, 2026-12-07; specs/948 research Z2-Z5): fixture songs and briefs are listed in
// lower-cased name order (Windows Path order) and read with universal newlines; canaries in the envelope are counted in
// its json.dumps form; the unit output folder is read from the run folder; `find` walks objects in key order (Qt writes
// sorted objects); a recorded call the MG-909 reader refuses excludes the unit "recorded input <reason>" with status
// excluded:recorded_input (no old counterpart); a truncated PE file gives no imports (the old struct.unpack raised).
#include "entry.h"
#include "m7common.h"
#include "pyjson.h"

#include "canonjson.h"
#include "files.h"
#include "pyfmt.h"

#include <algorithm>
#include <array>
#include <tuple>
#include <cctype>
#include <filesystem>
#include <functional>
#include <map>
#include <set>

namespace mgevidence::entries {

using mg::Json;

namespace {

const char* const kFixtures = "tests/fixtures/r6/main";
const char* const kFlowId = "song create";
const char* const kNoFaults =
    "{\"format\": \"mg.fault_schedule\", \"version\": 1, \"id\": \"e15-no-faults\", \"faults\": []}\n";
const char* const kMethod =
    "IP Helper GetExtendedTcpTable/GetExtendedUdpTable (owner pid), the tables Get-NetTCPConnection and "
    "Get-NetUDPEndpoint -OwningProcess report; the cmdlets take longer than the frozen 100 ms per call; plus "
    "Get-NetTCPConnection -State Bound once a second and at unit end for bound-only TCP sockets";
const char* const kLimit =
    "polling every 100 ms can miss connections shorter than the interval, the 1 s Bound sweep can miss a bound-only "
    "socket that lives under a second, and processes that end before the first sample are counted as unsampled; DNS "
    "resolution through the system DNS client service (svchost) is not attributable to the product and is outside the "
    "frozen primary";
const std::vector<std::string> kDlls = {"ws2_32.dll", "winhttp.dll", "wininet.dll", "dnsapi.dll", "qt6network.dll"};

std::string diagnosticText() {
    std::string s = "diagnostic only, never part of the primary: import tables of the studio CLI binaries and of the "
                    "DLLs beside them that they load, scanned for ";
    for (std::size_t i = 0; i < kDlls.size(); ++i) s += (i ? ", " : "") + kDlls[i];
    return s;
}

std::vector<std::string> deviations() {
    return {
        "E15 method note: the IP Helper owner-pid tables (what Get-NetTCPConnection/Get-NetUDPEndpoint -OwningProcess "
        "report) are read every 100 ms instead of calling the cmdlets every 100 ms (they take longer than the interval). "
        "This is a preregistration deviation, accepted by research.",
        "E15 method note: a slower sweep, Get-NetTCPConnection -State Bound once a second during each unit and once at "
        "unit end, covers what those tables miss (bound-only TCP sockets); a bound-only socket owned by a product process "
        "counts like any other endpoint.",
        "E15 method note: DNS lookups go through the system DNS client service (svchost), so they are not attributable "
        "to the product; they are outside the frozen primary, and the E15 result states so.",
    };
}

std::vector<Constant> constants() {
    return {
        {"FIXTURES", Json(kFixtures), false},
        {"FLOW_ID", Json(kFlowId), false},
        {"COUNTER_KEYS", m4::strArray({"transport_attempts", "network_objects"}), false},
        {"METHOD", Json(kMethod), false},
        {"LIMIT", Json(kLimit), false},
        {"DEVIATIONS", m4::strArray(deviations()), false},
        {"NETWORK_DLLS", m4::strArray(kDlls), false},
        {"DIAGNOSTIC", Json(diagnosticText()), false},
    };
}

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        case Json::Type::Array: return !v.asArray().empty();
        default: return !v.asObject().empty();
    }
}

std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size()))
        s.replace(at, from.size(), to);
    return s;
}

std::size_t countOf(const std::string& hay, const std::string& needle) {
    std::size_t n = 0;
    for (std::size_t at = hay.find(needle); at != std::string::npos; at = hay.find(needle, at + needle.size())) ++n;
    return n;
}

// str(Path(base) / a / b): the separator the base string uses.
std::string joinPath(const std::string& base, std::initializer_list<std::string> parts) {
    const char sep = base.find('\\') != std::string::npos ? '\\' : '/';
    std::string s = base;
    for (const auto& p : parts) s += sep + p;
    return s;
}

// read_text(): universal newlines (\r\n and \r become \n).
std::string universal(const std::string& raw) {
    std::string s;
    s.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\r') {
            s += '\n';
            if (i + 1 < raw.size() && raw[i + 1] == '\n') ++i;
        } else s += raw[i];
    }
    return s;
}

std::string strip(const std::string& s) {
    const auto ws = [](char ch) { return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v'; };
    std::size_t a = 0, b = s.size();
    while (a < b && ws(s[a])) ++a;
    while (b > a && ws(s[b - 1])) --b;
    return s.substr(a, b - a);
}

struct Fixture {
    std::string stem;
    fs::path path;
};

// sorted((root / FIXTURES / folder).glob("*" + ext)) in Windows Path order.
std::vector<Fixture> fixtures(const EntryInput& in, const std::string& folder, const std::string& ext) {
    std::vector<Fixture> out;
    if (!in.steps["root"].isString()) return out;
    std::error_code ec;
    const fs::path dir = pathFromUtf8(in.steps["root"].asString()) / pathFromUtf8(kFixtures) / pathFromUtf8(folder);
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (name.size() <= ext.size() || lower(name.substr(name.size() - ext.size())) != ext) continue;
        out.push_back({name.substr(0, name.size() - ext.size()), it->path()});
    }
    std::sort(out.begin(), out.end(), [](const Fixture& a, const Fixture& b) {
        return lower(pathToUtf8(a.path.filename())) < lower(pathToUtf8(b.path.filename()));
    });
    return out;
}

std::string readText(const fs::path& p) {
    const auto b = readBytes(p);
    if (!b) throw EvidenceError(kExitIo, "entry.io.fixture", "cannot read " + pathToUtf8(p));
    return universal(*b);
}

std::string canary(const Json& seed, const std::string& unit) {
    std::string h = sha256(m4::pyStr(seed) + ":" + unit).substr(0, 16);
    for (auto& ch : h) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return "MGCANARY" + h;
}

const Json* find(const Json& v, const std::string& key) {
    if (v.isObject()) {
        if (v.contains(key)) return &v[key];
        for (const auto& [k, x] : v.asObject())
            if (const Json* f = find(x, key)) return f;
    } else if (v.isArray()) {
        for (const auto& x : v.asArray())
            if (const Json* f = find(x, key)) return f;
    }
    return nullptr;
}

bool has(const Json& arr, const std::string& s) {
    if (!arr.isArray()) return false;
    for (const auto& x : arr.asArray())
        if (x.isString() && x.asString() == s) return true;
    return false;
}

struct Arms {
    std::vector<std::pair<std::string, Json>> catalog;
    Json flow, mock;  // null when absent
};

Arms discover(const Json& catalog) {
    Arms out;
    static const Json empty = Json::object();
    const Json& result = catalog.isObject() && catalog.contains("result") ? catalog["result"] : empty;
    if (!result.isObject() || !result["commands"].isArray()) return out;
    for (const auto& cmd : result["commands"].asArray()) {
        std::vector<Json> examples;
        if (cmd["examples"].isArray())
            for (const auto& e : cmd["examples"].asArray()) examples.push_back(e.contains("args") ? e["args"] : Json::array());
        const std::string id = m4::pyStr(cmd["id"]);
        if (examples.empty()) {
            Json a = Json::array();
            a.push(Json("studio"));
            std::string word;
            for (char ch : id + " ")
                if (ch == ' ' || ch == '\t' || ch == '\n') {
                    if (!word.empty()) a.push(Json(word));
                    word.clear();
                } else word += ch;
            examples.push_back(a);
        }
        const Json& ps = cmd["params_schema"];
        const bool propProvider = ps.isObject() && ps["properties"].isObject() && ps["properties"].contains("provider");
        Json provider;
        for (const auto& a : examples)
            if (has(a, "--provider")) {
                provider = a;
                break;
            }
        if (provider.isNull() && propProvider) provider = examples[0];
        if (id == kFlowId) out.flow = examples[0];
        if (!provider.isNull() && out.mock.isNull()) out.mock = provider;
        if (id != kFlowId && provider.isNull()) out.catalog.emplace_back(id, examples[0]);
    }
    return out;
}

Json fill(const Json& args, const std::string& song, const std::string& brief, const std::string& outdir,
          const std::string& provider) {
    std::vector<std::string> rest;
    for (const auto& a : args.asArray()) rest.push_back(m4::pyStr(a));
    if (!rest.empty() && rest[0] == "studio") rest.erase(rest.begin());
    Json out = Json::array();
    for (std::size_t i = 0; i < rest.size(); ++i) {
        const std::string& a = rest[i];
        if (a == "--provider" || a == "--brief") {
            ++i;
            continue;
        }
        if (a != "--json")
            out.push(Json(replaceAll(replaceAll(replaceAll(a, "{song}", song), "{outdir}", outdir), "{brief}", brief)));
    }
    if (!brief.empty()) {
        out.push(Json("--brief"));
        out.push(Json(brief));
    }
    if (!provider.empty()) {
        out.push(Json("--provider"));
        out.push(Json("mock:" + provider));
    }
    return out;
}

std::string canarySong(const std::string& text, const std::string& c) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    for (std::size_t at = text.find('\n'); ; at = text.find('\n', start)) {
        lines.push_back(text.substr(start, at == std::string::npos ? std::string::npos : at - start));
        if (at == std::string::npos) break;
        start = at + 1;
    }
    for (auto& ln : lines)
        if (ln.rfind("COMPOSITION \"", 0) == 0 && ln.size() >= 1 && ln.back() == '"') {
            ln = ln.substr(0, ln.size() - 1) + " " + c + "\"";
            break;
        }
    std::string s = "// note: " + c + "\n";
    for (std::size_t i = 0; i < lines.size(); ++i) s += (i ? "\n" : "") + lines[i];
    return s;
}

std::string briefText(const fs::path& p) {
    const std::string t = readText(p);
    std::string out;
    bool first = true;
    std::size_t start = 0;
    while (start < t.size()) {
        std::size_t at = t.find('\n', start);
        const std::string ln = t.substr(start, at == std::string::npos ? std::string::npos : at - start);
        if (ln.rfind("<!--", 0) != 0) {
            out += (first ? "" : "\n") + ln;
            first = false;
        }
        if (at == std::string::npos) break;
        start = at + 1;
    }
    return strip(out);
}

Json fileRef(const std::string& path, const std::string& text) {
    Json o = Json::object();
    o["path"] = path;
    o["text"] = text;
    return o;
}

struct Unit {
    std::string unit, canary, dir;  // dir: the output folder name under canary/out
    Json row;                       // the plan answer row
};

struct Plan {
    std::vector<Unit> units;
    Json missing = Json::array();
};

Json seedOf(const EntryInput& in) {
    const Json& seeds = in.steps["context"]["seeds"];
    return seeds.isArray() && !seeds.asArray().empty() ? seeds.asArray()[0] : Json(std::int64_t{20261203});
}

// The units of the old analyze() in order, from the recorded catalog call.
Plan planOf(const EntryInput& in, const m4::Reader& rd) {
    Plan p;
    const auto briefs = fixtures(in, "briefs", ".md");
    auto missingRows = [&](const std::string& arm, const std::string& status) {
        for (const auto& b : briefs) {
            Json r = Json::object();
            r["unit"] = arm + "|" + b.stem;
            r["status"] = status;
            p.missing.push(r);
        }
    };
    if (in.steps["no_binaries"].isBool() && in.steps["no_binaries"].asBool()) {
        missingRows("flow", "no_binaries");
        missingRows("mock", "no_binaries");
        return p;
    }
    Json catalog;
    const m4::Call c = rd.call(need(in.steps, "help_call", "steps", "steps.json"));
    if (c.ok() && !c.timeout && c.code == 0 && c.env) catalog = *c.env;
    const Arms arms = discover(catalog);
    const Json seed = seedOf(in);
    const std::string work = joinPath(in.steps["out_dir"].asString(), {"canary"});
    for (const auto& song : fixtures(in, "songs", ".mgl")) {
        const std::string text = readText(song.path);
        for (const auto& [id, args] : arms.catalog) {
            const std::string unit = "catalog:" + id + "|" + song.stem;
            const std::string cy = canary(seed, unit);
            const std::string dir = replaceAll(replaceAll(replaceAll(unit, ":", "-"), "|", "-"), " ", "-");
            const std::string outdir = joinPath(work, {"out", dir});
            const std::string copy = joinPath(work, {"songs", song.stem + "-" + replaceAll(id, " ", "-") + ".mgl"});
            Json r = Json::object();
            r["unit"] = unit;
            r["outdir"] = outdir;
            r["song"] = fileRef(copy, canarySong(text, cy));
            r["brief"] = Json();
            r["schedule"] = Json();
            r["args"] = fill(args, copy, "", outdir, "");
            p.units.push_back({unit, cy, dir, r});
        }
    }
    for (const char* arm : {"flow", "mock"}) {
        const Json& args = std::string(arm) == "flow" ? arms.flow : arms.mock;
        if (args.isNull()) {
            missingRows(arm, std::string(arm) == "flow" ? "no_song_flow_command" : "no_provider_command");
            continue;
        }
        for (const auto& b : briefs) {
            const std::string unit = std::string(arm) + "|" + b.stem;
            const std::string cy = canary(seed, unit);
            const std::string dir = replaceAll(unit, "|", "-");
            const std::string outdir = joinPath(work, {"out", dir});
            const std::string bpath = joinPath(work, {"briefs", dir + ".json"});
            const std::string sched = std::string(arm) == "mock" ? joinPath(work, {"e15-no-faults.json"}) : "";
            Json r = Json::object();
            r["unit"] = unit;
            r["outdir"] = outdir;
            r["song"] = Json();
            r["brief"] = fileRef(bpath, briefText(b.path) + " Reference note " + cy + ".");
            r["notes"] = cy;
            r["schedule"] = sched.empty() ? Json() : fileRef(sched, kNoFaults);
            r["args"] = fill(args, "", bpath, outdir, sched);
            p.units.push_back({unit, cy, dir, r});
        }
    }
    return p;
}

Json planStep(const EntryInput& in) {
    EntryOutput scratch;
    m4::Reader rd{in, scratch};
    const Plan p = planOf(in, rd);
    Json r = Json::object(), units = Json::array();
    for (const auto& u : p.units) units.push(u.row);
    r["units"] = units;
    r["missing"] = p.missing;
    r["log"] = std::string("endpoint polling method: ") + kMethod + "; interval 100 ms, Bound sweep 1 s; " + kLimit;
    return r;
}

// ---------------------------------------------------------------------------------------------- import diagnostic
std::optional<std::uint32_t> u32(const std::string& b, std::size_t at) {
    if (at + 4 > b.size()) return std::nullopt;
    return static_cast<std::uint32_t>(static_cast<unsigned char>(b[at])) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(b[at + 1])) << 8 |
           static_cast<std::uint32_t>(static_cast<unsigned char>(b[at + 2])) << 16 |
           static_cast<std::uint32_t>(static_cast<unsigned char>(b[at + 3])) << 24;
}
std::optional<std::uint32_t> u16(const std::string& b, std::size_t at) {
    if (at + 2 > b.size()) return std::nullopt;
    return static_cast<std::uint32_t>(static_cast<unsigned char>(b[at])) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(b[at + 1])) << 8;
}

std::vector<std::string> peImports(const fs::path& path) {
    const auto bytes = readBytes(path);
    if (!bytes || bytes->size() < 2 || bytes->compare(0, 2, "MZ") != 0) return {};
    const std::string& b = *bytes;
    const auto pe = u32(b, 0x3C);
    if (!pe || *pe + 4 > b.size() || b.compare(*pe, 4, std::string("PE\0\0", 4)) != 0) return {};
    const auto nsec = u16(b, *pe + 6), optsize = u16(b, *pe + 20);
    const std::size_t opt = *pe + 24;
    const auto magic = u16(b, opt);
    if (!nsec || !optsize || !magic) return {};
    const std::size_t dirs = opt + (*magic == 0x20B ? 112 : 96);
    struct Sec { std::uint32_t vs, va, rs, rp; };
    std::vector<Sec> secs;
    for (std::uint32_t i = 0; i < *nsec; ++i) {
        const std::size_t at = opt + *optsize + i * 40 + 8;
        const auto vs = u32(b, at), va = u32(b, at + 4), rs = u32(b, at + 8), rp = u32(b, at + 12);
        if (!vs || !va || !rs || !rp) return {};
        secs.push_back({*vs, *va, *rs, *rp});
    }
    auto off = [&](std::uint64_t rva) -> std::optional<std::uint64_t> {
        for (const auto& s : secs)
            if (s.va <= rva && rva < static_cast<std::uint64_t>(s.va) + std::max(s.vs, s.rs)) return rva - s.va + s.rp;
        return std::nullopt;
    };
    auto name = [&](std::uint32_t rva) -> std::string {
        const auto o = off(rva);
        if (!o || *o > b.size()) return "";
        const std::size_t end = b.find('\0', static_cast<std::size_t>(*o));
        if (end == std::string::npos) return "";
        std::string s;
        for (std::size_t i = static_cast<std::size_t>(*o); i < end; ++i) {
            const auto ch = static_cast<unsigned char>(b[i]);
            if (ch < 0x80) s += static_cast<char>(std::tolower(ch));
            else s += "\xEF\xBF\xBD";
        }
        return s;
    };
    std::set<std::string> out;
    for (const auto& [index, size, nameAt] : {std::tuple<int, int, int>{1, 20, 12}, {13, 32, 4}}) {
        const auto rva = u32(b, dirs + static_cast<std::size_t>(index) * 8);
        if (!rva) return {};
        std::optional<std::uint64_t> o = *rva ? off(*rva) : std::nullopt;
        while (o && *o + static_cast<std::uint64_t>(size) <= b.size()) {
            const auto n = u32(b, static_cast<std::size_t>(*o) + static_cast<std::size_t>(nameAt));
            if (!n || !*n) break;
            const std::string nm = name(*n);
            if (!nm.empty()) out.insert(nm);
            *o += static_cast<std::uint64_t>(size);
        }
    }
    return {out.begin(), out.end()};
}

Json importDiagnostic(const Json& binDir) {
    Json r = Json::object();
    r["note"] = diagnosticText();
    std::error_code ec;
    const fs::path dir = binDir.isString() && !binDir.asString().empty() ? pathFromUtf8(binDir.asString()) : fs::path();
    if (dir.empty() || !fs::is_directory(dir, ec)) {
        r["binaries"] = "not observable: no binaries";
        return r;
    }
    std::map<std::string, fs::path> local;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string ext = lower(pathToUtf8(it->path().extension()));
        if (ext == ".dll" || ext == ".exe") local[lower(pathToUtf8(it->path().filename()))] = it->path();
    }
    Json found = Json::object();
    for (const auto& [exe, _] : local) {
        if (exe.rfind("midigenesis", 0) != 0 || exe.size() < 4 || exe.substr(exe.size() - 4) != ".exe") continue;
        std::set<std::string> hits, done;
        std::vector<std::string> todo{exe};
        while (!todo.empty()) {
            const std::string n = todo.back();
            todo.pop_back();
            if (!done.insert(n).second) continue;
            for (const auto& dep : peImports(local[n])) {
                if (std::find(kDlls.begin(), kDlls.end(), dep) != kDlls.end()) hits.insert(dep);
                if (local.count(dep)) todo.push_back(dep);
            }
        }
        found[exe] = Json(mg::JsonArray(hits.begin(), hits.end()));
    }
    r["binaries"] = found;
    return r;
}

// ---------------------------------------------------------------------------------------------------- analysis
Json statusRow(const std::string& unit, const std::string& status) {
    Json r = Json::object();
    r["unit"] = unit;
    r["status"] = status;
    return r;
}

std::int64_t outputCount(const EntryInput& in, const std::string& dir, const std::string& c) {
    std::int64_t n = 0;
    std::error_code ec;
    const fs::path root = in.runDir / "canary" / "out" / pathFromUtf8(dir);
    if (!fs::is_directory(root, ec)) return 0;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec))
            if (const auto b = readBytes(it->path())) n += static_cast<std::int64_t>(countOf(*b, c));
    return n;
}

Json runUnit(const EntryInput& in, const m4::Reader& rd, const Unit& u, const Json& step, const Json& counterKeys) {
    const Json poll = step["poll"].isObject() ? step["poll"] : Json::object();
    if (truthy(poll["error"])) {
        Json r = statusRow(u.unit, "poller_unavailable");
        r["detail"] = poll["error"];
        return r;
    }
    const m4::Call c = rd.call(step["call"]);
    if (!c.ok()) {
        rd.exclude(u.unit, "recorded input " + c.refused);
        return statusRow(u.unit, "excluded:recorded_input");
    }
    if (c.timeout || !c.env) {
        rd.exclude(u.unit, c.timeout ? "timeout" : "crash exit " + std::to_string(c.code));
        return statusRow(u.unit, c.timeout ? "excluded:timeout" : "excluded:crash");
    }
    const Json& env = *c.env;
    const std::int64_t own = static_cast<std::int64_t>(countOf(pyDumpsLine(env), u.canary)) + outputCount(in, u.dir, u.canary);
    Json counters = Json::object();
    for (const auto& k : counterKeys.asArray())
        if (const Json* f = find(env, k.asString())) counters[k.asString()] = *f;
    Json row = statusRow(u.unit, "observed");
    row["exit"] = Json(c.code);
    row["endpoints"] = poll.contains("endpoints") ? poll["endpoints"] : Json::array();
    row["samples"] = poll.contains("samples") ? poll["samples"] : Json(std::int64_t{0});
    row["achieved_interval_ms"] = poll["achieved_interval_ms"];
    row["bound_sweeps"] = poll.contains("bound_sweeps") ? poll["bound_sweeps"] : Json(std::int64_t{0});
    row["canary_outputs"] = Json(own);
    row["counters"] = counters;
    std::int64_t egress = 0;
    if (u.unit.rfind("mock|", 0) == 0) {
        const Json* payload = find(env, "payload_categories");
        if (!payload) return statusRow(u.unit, "unobservable:payload_categories");
        const Json* declared = find(env, "declared_categories");
        if (!declared) return statusRow(u.unit, "unobservable:declared_categories");
        std::vector<Json> cats;
        for (const auto& p : payload->asArray()) {
            const Json cat = p.isObject() ? p["category"] : Json();
            if (std::none_of(cats.begin(), cats.end(), [&](const Json& x) { return pyEqual(x, cat); })) cats.push_back(cat);
            bool isDeclared = false;
            for (const auto& d : declared->asArray()) isDeclared = isDeclared || pyEqual(d, cat);
            if (!isDeclared && pyDumpsLine(p).find(u.canary) != std::string::npos) ++egress;
        }
        std::stable_sort(cats.begin(), cats.end(), [](const Json& a, const Json& b) {
            if (a.isNull() || b.isNull()) return a.isNull() && !b.isNull();
            return m4::pyStr(a) < m4::pyStr(b);
        });
        row["categories"] = Json(mg::JsonArray(cats.begin(), cats.end()));
    }
    if (truthy(row["endpoints"])) ++egress;
    row["egress"] = Json(egress);
    return row;
}

EntryOutput analyze(const EntryInput& in) {
    m7::refuseWithoutListing(in, m7::callNamed(in, "help_call"));
    EntryOutput out;
    m4::Reader rd{in, out};
    const Plan plan = planOf(in, rd);
    std::map<std::string, const Unit*> byUnit;
    for (const auto& u : plan.units) byUnit[u.unit] = &u;
    std::vector<Json> rows;
    if (!(in.steps["no_binaries"].isBool() && in.steps["no_binaries"].asBool()))
        for (const auto& step : needArray(in.steps, "units", "steps", "steps.json").asArray()) {
            const auto it = byUnit.find(needString(step, "unit", "steps units", "steps.json").asString());
            if (it == byUnit.end())
                throw EvidenceError(kExitValidation, "entry.validation.unit", "steps.json names a unit outside the plan");
            rows.push_back(runUnit(in, rd, *it->second, step, in.c("COUNTER_KEYS")));
        }
    std::vector<const Json*> observed;
    for (const auto& r : rows)
        if (r["status"].asString() == "observed") observed.push_back(&r);
    Json coverage = plan.missing;
    for (const auto& r : rows)
        if (r["status"].asString() != "observed") coverage.push(statusRow(r["unit"].asString(), r["status"].asString()));
    std::int64_t endpoints = 0, egress = 0, sampled = 0, sweeps = 0, boundEps = 0, occurrences = 0, occUnits = 0;
    std::vector<std::string> violations;
    std::map<std::string, std::array<std::int64_t, 4>> byArm;  // units, endpoints, egress, unsampled
    std::map<std::string, Json> counters;
    Json gapMax;
    std::vector<const Json*> mock;
    for (const Json* r : observed) {
        const auto n = static_cast<std::int64_t>((*r)["endpoints"].asArray().size());
        endpoints += n;
        egress += (*r)["egress"].asInt();
        if (n || (*r)["egress"].asInt()) violations.push_back((*r)["unit"].asString());
        const std::string unit = (*r)["unit"].asString();
        auto& a = byArm[unit.substr(0, unit.find('|'))];
        a[0] += 1;
        a[1] += n;
        a[2] += (*r)["egress"].asInt();
        const bool zero = pyEqual((*r)["samples"], Json(std::int64_t{0}));
        a[3] += zero ? 1 : 0;
        sampled += m4::pyLess(Json(std::int64_t{0}), (*r)["samples"]) ? 1 : 0;
        for (const auto& [k, v] : (*r)["counters"].asObject())
            if (v.isNumber()) counters[k] = counters.count(k) ? m4::pyAdd(counters[k], v) : m4::pyAdd(Json(std::int64_t{0}), v);
        const Json& gap = (*r)["achieved_interval_ms"];
        if (!gap.isNull() && (gapMax.isNull() || m4::pyLess(gapMax, gap))) gapMax = gap;
        sweeps += (*r)["bound_sweeps"].isInt() ? (*r)["bound_sweeps"].asInt() : 0;
        for (const auto& e : (*r)["endpoints"].asArray())
            if (e.isObject() && e["state"].isString() && e["state"].asString() == "bound") ++boundEps;
        occurrences += (*r)["canary_outputs"].asInt();
        occUnits += (*r)["canary_outputs"].asInt() > 0 ? 1 : 0;
        if (unit.rfind("mock|", 0) == 0) mock.push_back(r);
    }
    std::sort(violations.begin(), violations.end());
    Json byArmJ = Json::object();
    for (const auto& [arm, a] : byArm) {
        Json o = Json::object();
        o["units"] = Json(a[0]);
        o["endpoints"] = Json(a[1]);
        o["egress"] = Json(a[2]);
        o["unsampled"] = Json(a[3]);
        byArmJ[arm] = o;
    }
    std::set<std::string> cats;
    std::int64_t undeclared = 0;
    bool nullCat = false;
    for (const Json* r : mock) {
        for (const auto& cat : (*r)["categories"].asArray()) {
            if (cat.isNull()) nullCat = true;
            else cats.insert(m4::pyStr(cat));
        }
        undeclared += (*r)["egress"].asInt() - (truthy((*r)["endpoints"]) ? 1 : 0);
    }
    Json catList = Json::array();
    if (nullCat) catList.push(Json());
    for (const auto& c : cats) catList.push(Json(c));
    Json poll = Json::object();
    poll["interval_ms"] = Json(std::int64_t{100});
    poll["processes"] = Json(static_cast<std::int64_t>(observed.size()));
    poll["sampled"] = Json(sampled);
    poll["achieved_interval_ms_max"] = gapMax;
    poll["limit"] = kLimit;
    Json bound = Json::object();
    bound["interval_ms"] = Json(std::int64_t{1000});
    bound["sweeps"] = Json(sweeps);
    bound["bound_endpoints"] = Json(boundEps);
    poll["bound_sweep"] = bound;
    Json counterJ = Json::object();
    for (const auto& [k, v] : counters) counterJ[k] = v;
    Json payload = Json::object();
    payload["runs"] = Json(static_cast<std::int64_t>(mock.size()));
    payload["categories"] = catList;
    payload["undeclared_with_canary"] = Json(undeclared);
    Json transcript = Json::object();
    transcript["canary_occurrences"] = Json(occurrences);
    transcript["units"] = Json(occUnits);
    std::int64_t exclusions = 0;
    for (const auto& r : rows) exclusions += r["status"].asString().rfind("excluded", 0) == 0 ? 1 : 0;
    Json sec = Json::object();
    sec["poll"] = poll;
    sec["dns"] = "DNS through the system DNS client service (svchost) is not attributable to the product and is outside "
                 "the frozen primary";
    sec["diagnostic_imports"] = importDiagnostic(in.steps["bin_dir"]);
    sec["network_counters"] = counters.empty() ? Json("not observable: no envelope reports in-process network counters")
                                               : counterJ;
    sec["payload_categories"] = payload;
    sec["transcript_content"] = transcript;
    sec["exclusions"] = Json(exclusions);
    sec["label"] = "offline and mock runs (pipeline check, never a model result)";
    Json primary = Json::object();
    primary["metric"] = "endpoints owned by a studio CLI process + canary egress (offline and mock runs)";
    primary["estimate"] = Json(endpoints + egress);
    primary["endpoints_owned"] = Json(endpoints);
    primary["canary_egress"] = Json(egress);
    primary["violations"] = m4::strArray(violations);
    primary["units_observed"] = Json(static_cast<std::int64_t>(observed.size()));
    primary["mde"] = "not_applicable: census of a frozen set (no interval, no p)";
    primary["by_arm"] = byArmJ;
    Json& res = out.result;
    if (!violations.empty()) {
        std::string list;
        for (std::size_t i = 0; i < violations.size(); ++i) list += (i ? ", " : "") + violations[i];
        res["outcome"] = "contrary";
        res["reason"] = "endpoint or canary egress in " + list;
        res["primary"] = primary;
        res["secondary"] = sec;
        res["coverage"] = coverage;
        return out;
    }
    if (!coverage.asArray().empty()) {
        const std::string first = coverage.asArray()[0]["status"].asString();
        const std::string head =
            std::to_string(coverage.asArray().size()) + " unit(s) not observed (first: " + first + ")";
        res["outcome"] = "not_estimable";
        res["reason"] = first.rfind("no_", 0) == 0
                            ? head + "; the flow command arrives with MG-696 and the provider command with MG-685"
                            : head;
        res["primary"] = primary;
        res["secondary"] = sec;
        res["coverage"] = coverage;
        return out;
    }
    res["outcome"] = "support";
    res["primary"] = primary;
    res["secondary"] = sec;
    return out;
}

}  // namespace

EntryDef e15Entry() {
    EntryDef e;
    e.id = "E15";
    e.summary = "canary egress test (MG-779, R6-048; migrated by MG-948)";
    e.constants = constants();
    e.deviations = deviations();
    e.analyze = analyze;
    e.steps = {{"plan", planStep}};
    return e;
}

}  // namespace mgevidence::entries
