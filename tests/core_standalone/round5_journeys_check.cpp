// the album plan scripted journeys (MG-641). Qt-free: links mg_mcp/mg_core and runs in every preset including core-only.
// Contract: specs/641-mg-641-round-5-scripted-journeys/contracts/round5-journeys.md.
//
// Five end-to-end journeys walk the the album plan song and album stages (brief to plan, lint, compile, metrics, critique,
// revision, album sequencing, export) through the product's public surfaces: the MG-593 song planner and MG-592 flow
// helper, the real McpServer (built-in registry plus the song workspace tools) answering JSON-RPC tools/call messages,
// the workspace service, the MG-281/MG-625 independent critic and the MG-629/MG-630 album service and metrics.
//
// SCRIPTED MOCKS ONLY. Every model reply comes from an ai::ScriptedModelProvider (isMock true); the MCP "client" of the
// agent journey is a fixed call sequence in this file, not a model; the person's approvals are TEST SIMULATIONS through
// the same service call the studio makes. Nothing contacts a network or a provider, nothing is spent, and no record
// counts a mock as a real model: every record carries evidence_class "scripted-mock", mock true, counts_as_real false,
// and each provider-backed step takes its mock flag from the product's own provenance (the journey fails when false).
//
// Each journey builds a canonical record (mg.round5.journey/1) and compares it with the committed oracle
// tests/fixtures/round5_journeys/oracles/<journey>.json. Records hold statuses, refusal codes, request counts, mock
// labels, content hashes and metric values rounded to 4 decimals; never identifiers, tokens, times or paths.
// Usage: round5_journeys_check <tests/fixtures/round5_journeys> [--write-oracles DIR] [--actual-dir DIR] [--only ID]
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace {

using namespace mg;
namespace fs = std::filesystem;

constexpr const char* kSchema = "mg.round5.journey/1";
constexpr const char* kProgram = "round5_journeys_check";
const std::vector<std::string> kStages = {"brief_to_plan", "lint", "compile", "metrics", "critique", "revision", "album_sequencing", "export"};

fs::path gFixtures;

// ---------------- failure, files, canonical JSON ----------------
struct JourneyFail : std::runtime_error {
    using std::runtime_error::runtime_error;
};
std::string gStep = "(setup)";
void need(bool cond, const std::string& what) {
    if (!cond) throw JourneyFail("step " + gStep + ": " + what);
}

std::string readText(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    need(static_cast<bool>(f), "cannot read fixture " + p.filename().string());
    std::stringstream ss;
    ss << f.rdbuf();
    std::string s = ss.str(), out;
    out.reserve(s.size());
    for (char c : s)
        if (c != '\r') out.push_back(c);  // checkouts may convert line endings; inputs are LF
    return out;
}
std::string input(const std::string& name) { return readText(gFixtures / "inputs" / name); }

double round4(double v) {
    const double r = std::round(v * 10000.0) / 10000.0;
    return r == 0.0 ? 0.0 : r;  // no negative zero
}

void escapeJson(std::string& out, const std::string& s) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('"');
}

std::string formatDouble(double d) {
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, d);
    std::string s(buf, r.ptr);
    if (s.find_first_of(".eE") == std::string::npos) s += ".0";
    return s;
}

// Python json.dumps(obj, indent=2, sort_keys=True, ensure_ascii=False) layout (the oracle checker re-dumps and compares).
void dumpCanonical(std::string& out, const Json& j, int depth) {
    const std::string pad(static_cast<std::size_t>(depth + 1) * 2, ' '), end(static_cast<std::size_t>(depth) * 2, ' ');
    switch (j.type()) {
        case Json::Type::Null: out += "null"; break;
        case Json::Type::Bool: out += j.asBool() ? "true" : "false"; break;
        case Json::Type::Int: out += std::to_string(j.asInt()); break;
        case Json::Type::Double: out += formatDouble(j.asDouble()); break;
        case Json::Type::String: escapeJson(out, j.asString()); break;
        case Json::Type::Array: {
            const auto& a = j.asArray();
            if (a.empty()) { out += "[]"; break; }
            out += "[\n";
            for (std::size_t i = 0; i < a.size(); ++i) {
                out += pad;
                dumpCanonical(out, a[i], depth + 1);
                out += i + 1 < a.size() ? ",\n" : "\n";
            }
            out += end + "]";
            break;
        }
        case Json::Type::Object: {
            const auto& o = j.asObject();
            if (o.empty()) { out += "{}"; break; }
            out += "{\n";
            std::size_t i = 0;
            for (const auto& [k, v] : o) {
                out += pad;
                escapeJson(out, k);
                out += ": ";
                dumpCanonical(out, v, depth + 1);
                out += ++i < o.size() ? ",\n" : "\n";
            }
            out += end + "}";
            break;
        }
    }
}
std::string canonical(const Json& j) {
    std::string s;
    dumpCanonical(s, j, 0);
    return s + "\n";
}

std::string brief(const Json& j) {
    std::string s = j.dump();
    return s.size() > 160 ? s.substr(0, 157) + "..." : s;
}

// First difference between the oracle and the actual record ("" when equal). Numbers compare by value.
std::string firstDiff(const Json& want, const Json& got, const std::string& path) {
    if (want.isNumber() && got.isNumber()) {
        if (want.asDouble() == got.asDouble()) return {};
        return path + ": expected " + brief(want) + " actual " + brief(got);
    }
    if (want.type() != got.type()) return path + ": expected " + brief(want) + " actual " + brief(got);
    if (want.isArray()) {
        const auto& a = want.asArray();
        const auto& b = got.asArray();
        for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) {
            auto d = firstDiff(a[i], b[i], path + "[" + std::to_string(i) + "]");
            if (!d.empty()) return d;
        }
        if (a.size() != b.size())
            return path + ": expected " + std::to_string(a.size()) + " items actual " + std::to_string(b.size());
        return {};
    }
    if (want.isObject()) {
        for (const auto& [k, v] : want.asObject()) {
            if (!got.contains(k)) return path + "." + k + ": missing in actual";
            auto d = firstDiff(v, got[k], path + "." + k);
            if (!d.empty()) return d;
        }
        for (const auto& [k, v] : got.asObject())
            if (!want.contains(k)) return path + "." + k + ": not in oracle (actual " + brief(v) + ")";
        return {};
    }
    return want == got ? std::string() : path + ": expected " + brief(want) + " actual " + brief(got);
}

// ---------------- record ----------------
struct Record {
    std::string id, story, title;
    std::vector<std::string> stages;
    Json steps = Json::array();
    int n = 0;

    Record(std::string i, std::string s, std::string t) : id(std::move(i)), story(std::move(s)), title(std::move(t)) {}

    Json& step(const std::string& stage, const std::string& name, const std::string& surface, const std::string& actor, const std::string& status) {
        gStep = name;
        Json s = Json::object();
        s["n"] = Json(++n);
        s["stage"] = Json(stage);
        s["name"] = Json(name);
        s["surface"] = Json(surface);
        s["actor"] = Json(actor);
        s["status"] = Json(status);
        s["obs"] = Json::object();
        bool known = false;
        for (const auto& k : kStages) known = known || k == stage;
        if (known) {
            bool have = false;
            for (const auto& k : stages) have = have || k == stage;
            if (!have) stages.push_back(stage);
        }
        steps.push(std::move(s));
        return steps.mutArray().back();
    }

    Json toJson() const {
        Json r = Json::object();
        r["schema"] = Json(kSchema);
        r["journey"] = Json(id);
        r["story"] = Json(story);
        r["title"] = Json(title);
        r["evidence_class"] = Json("scripted-mock");
        r["mock"] = Json(true);
        r["counts_as_real"] = Json(false);
        Json st = Json::array();
        for (const auto& s : stages) st.push(Json(s));
        r["stages"] = std::move(st);
        r["steps"] = steps;
        r["regenerate"] = Json(std::string("mg_core_tests ") + kProgram + " tests/fixtures/round5_journeys --write-oracles tests/fixtures/round5_journeys/oracles");
        return r;
    }
};

Json providerJson(const std::string& name, const std::string& kind, bool mock) {
    need(mock, "provider '" + name + "' is not labelled mock by the product: a journey never counts a model as real");
    Json p = Json::object();
    p["name"] = Json(name);
    p["kind"] = Json(kind);
    p["mock"] = Json(mock);
    return p;
}

// ---------------- labelled mock provider ----------------
ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.inputTokens = 1000;
    r.usage.outputTokens = 200;
    r.usage.reported = true;
    r.model = "scripted-mock-model";
    return r;
}
ai::StructuredResponse failure(ai::FailureKind k, std::string code) {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(k, std::move(code), "scripted mock failure");
    return r;
}

// Forwards to a ScriptedModelProvider and counts sends; a send past the script is a journey failure (no hidden resend).
class LabelledMock : public ai::ModelProvider {
public:
    LabelledMock(std::string name, ai::ProviderCapabilities caps, std::vector<ai::StructuredResponse> script)
        : scripted_(script.size()), inner_(std::move(name), caps, std::move(script)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++sends_;
        if (static_cast<std::size_t>(sends_) > scripted_) overflow_ = true;
        return inner_.send(req);
    }
    int sends() const { return sends_; }
    bool overflow() const { return overflow_; }
    const ai::StructuredRequest& lastRequest() const { return inner_.lastRequest(); }

private:
    std::size_t scripted_;
    ai::ScriptedModelProvider inner_;
    int sends_ = 0;
    bool overflow_ = false;
};

// ---------------- deterministic ids and clock ----------------
std::unique_ptr<ws::IdGenerator> fixedIds() {
    auto ms = std::make_shared<std::int64_t>(1764720000000);
    auto state = std::make_shared<std::uint64_t>(0x641641641641ULL);
    return std::make_unique<ws::IdGenerator>([ms] { return ++*ms; },
                                             [state](std::uint8_t* out, std::size_t n) {
                                                 for (std::size_t i = 0; i < n; ++i) {
                                                     *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
                                                     out[i] = static_cast<std::uint8_t>(*state >> 56);
                                                 }
                                                 return true;
                                             });
}
struct StepClock {
    std::int64_t ms = 1764720000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

// ---------------- harness: one song workspace, one MCP server, one temporary session root ----------------
struct Harness {
    std::unique_ptr<ws::IdGenerator> ids = fixedIds();
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;  // the studio side
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    fs::path root;
    int rpc = 1;
    std::vector<std::string> calls;
    std::vector<Json> callArgs;

    explicit Harness(const std::string& title) {
        auto s = ws::WorkspaceService::create(store, title, *ids);
        need(s.ok(), "workspace create: " + (s.ok() ? std::string() : s.error().code));
        svc.emplace(std::move(s).take());
        auto b = ws::DocumentBridge::attach(*svc);
        need(b.ok(), "attach the person's document");
        person.emplace(std::move(b).take());
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_round5_journey_" + std::to_string(rd()) + std::to_string(rd()));
        fs::create_directories(root);
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ToolRegistry r = mcp::builtinRegistry();
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        o.workspace = sessions.get();
        (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(std::move(r), std::move(o));
    }
    ~Harness() {
        server.reset();
        sessions.reset();
        mgtest::cleanupTemp(root);  // chore C11: read-only files and brief holds no longer leave the folder behind
    }
    Harness(const Harness&) = delete;
    Harness& operator=(const Harness&) = delete;

    Json call(const char* tool, Json arguments) {
        calls.emplace_back(tool);
        callArgs.push_back(arguments);
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = std::move(arguments);
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(rpc++);
        msg["method"] = Json("tools/call");
        msg["params"] = std::move(params);
        auto r = server->handle(msg);
        need(r.has_value(), std::string("no response to ") + tool);
        return *r;
    }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string errText(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    const auto& c = r["result"]["content"].asArray();
    return c.empty() ? std::string() : c[0]["text"].asString();
}
const Json& sc(const Json& r) { return r["result"]["structuredContent"]; }
Json okCall(Harness& h, const char* tool, Json args) {
    Json r = h.call(tool, std::move(args));
    need(!isError(r), std::string(tool) + " failed: " + errText(r));
    return sc(r);
}
// The refusal code (first "mcp."/"ws." token of the error text).
std::string refusalCode(const Json& r) {
    const std::string t = errText(r);
    for (const char* p : {"mcp.", "ws.", "orch."}) {
        auto i = t.find(p);
        if (i == std::string::npos) continue;
        auto j = i;
        while (j < t.size() && (std::isalnum(static_cast<unsigned char>(t[j])) || t[j] == '.' || t[j] == '_')) ++j;
        return t.substr(i, j - i);
    }
    return "unknown";
}

bool hasPathLikeArgument(const Json& args) {
    if (!args.isObject()) return false;
    for (const auto& [k, v] : args.asObject()) {
        for (const char* bad : {"path", "file", "dir", "folder", "destination"})
            if (k.find(bad) != std::string::npos) return true;
        if (v.isString()) {
            const std::string s = v.asString();
            if (s.find(":\\") != std::string::npos || s.rfind("/", 0) == 0 || s.find("\\\\") != std::string::npos) return true;
        }
    }
    return false;
}
void noPathArguments(const Harness& h) {
    for (std::size_t i = 0; i < h.callArgs.size(); ++i) need(!hasPathLikeArgument(h.callArgs[i]), "path-like argument in call " + h.calls[i]);
}

std::vector<std::uint8_t> base64Decode(const std::string& in) {
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    std::vector<std::uint8_t> out;
    int buf = 0, bits = 0;
    for (char c : in) {
        const int v = val(c);
        if (v < 0) continue;
        buf = (buf << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<std::uint8_t>((buf >> bits) & 0xFF));
        }
    }
    return out;
}

// ---------------- shared stage helpers (one per stage; later features add steps here) ----------------
Json lintObs(const Json& out) {
    Json o = Json::object();
    o["ok"] = Json(out["ok"].asBool(false));
    o["errors"] = Json(out["errors"].asInt());
    o["warnings"] = Json(out["warnings"].asInt());
    std::set<std::string> rules;
    for (const auto& f : out["findings"].asArray())
        if (f["severity"].asString() == "error") rules.insert(f["rule"].asString());
    Json r = Json::array();
    for (const auto& s : rules) r.push(Json(s));
    o["error_rules"] = std::move(r);
    return o;
}

void lintStep(Record& rec, Harness& h, const std::string& name, const std::string& actor, const std::string& source, bool expectClean) {
    gStep = name;
    Json a = Json::object();
    a["source"] = Json(source);
    Json out = okCall(h, "mgl.lint", a);
    Json& s = rec.step("lint", name, "mcp", actor, out["ok"].asBool(false) ? "ok" : "findings");
    s["obs"] = lintObs(out);
    s["obs"]["source_sha256"] = Json(sha256Hex(source));
    if (expectClean) need(out["ok"].asBool(false) && out["errors"].asInt() == 0, "lint errors in a plan that must be clean");
    else need(out["errors"].asInt() > 0, "the lint error was not found");
}

struct SessionCandidate {
    std::string session, project, candidate;
};

std::string openSession(Record& rec, Harness& h) {
    Json out = okCall(h, "workspace.open_session", Json::object());
    rec.step("compile", "open_session", "mcp", rec.id == "mcp_agent_song" ? "scripted-client" : "system", "ok");
    return out["session_id"].asString();
}

SessionCandidate compileSession(Record& rec, Harness& h, const std::string& name, const std::string& actor, const std::string& session,
                                const std::string& source, const std::string& project = {}) {
    gStep = name;
    Json a = Json::object();
    a["session_id"] = Json(session);
    if (!project.empty()) a["project_id"] = Json(project);
    a["source"] = Json(source);
    a["seed"] = Json(7);
    Json out = okCall(h, "mgl.compile_candidate", a);
    Json& s = rec.step("compile", name, "mcp", actor, "ok");
    s["obs"]["target"] = Json(out["target"].asString());
    s["obs"]["notes"] = Json(out["notes"].asInt());
    s["obs"]["revision"] = Json(out["revision"].asString());
    need(out["target"].asString() == "session", "session target");
    need(out["notes"].asInt() > 0, "the compiled candidate has no notes");
    return {session, out["project_id"].asString(), out["candidate_id"].asString()};
}

Json targetOf(const SessionCandidate& c) {
    Json a = Json::object();
    a["session_id"] = Json(c.session);
    a["project_id"] = Json(c.project);
    a["candidate_id"] = Json(c.candidate);
    return a;
}

void metricsStep(Record& rec, Harness& h, const std::string& name, const std::string& actor, const SessionCandidate& c) {
    gStep = name;
    Json a = targetOf(c);
    a["family"] = Json("song");
    a["limit"] = Json(50);
    Json out = okCall(h, "evaluate.metrics", a);
    Json values = Json::object();
    int known = 0;
    for (const auto& it : out["items"].asArray()) {
        const std::string id = it["id"].asString();
        if (it["unknown"].asBool(false) || !it.contains("value")) values[id] = Json("unknown");
        else {
            values[id] = Json(round4(it["value"].asDouble()));
            ++known;
        }
    }
    Json& s = rec.step("metrics", name, "mcp", actor, "ok");
    s["obs"]["family"] = Json("song");
    s["obs"]["known"] = Json(known);
    s["obs"]["values"] = std::move(values);
    need(known > 0, "no song metric was measured");
}

void gateStep(Record& rec, Harness& h, const std::string& name, const std::string& actor, const SessionCandidate& c) {
    gStep = name;
    Json out = okCall(h, "evaluate.gate", targetOf(c));
    Json& s = rec.step("metrics", name, "mcp", actor, out["passed"].asBool(false) ? "passed" : "failed");
    s["obs"]["passed"] = Json(out["passed"].asBool(false));
    s["obs"]["errors"] = Json(out["errors"].asInt());
    s["obs"]["warnings"] = Json(out["warnings"].asInt());
}

// Before/after of one metric on two session candidates (each session-only compile is its own project, so the revision
// is compared metric by metric through evaluate.metrics rather than evaluate.compare, which needs one project).
std::optional<double> metricValue(Harness& h, const SessionCandidate& c, const std::string& metric) {
    Json a = targetOf(c);
    Json ids = Json::array();
    ids.push(Json(metric));
    a["ids"] = ids;
    Json out = okCall(h, "evaluate.metrics", a);
    for (const auto& it : out["items"].asArray())
        if (it["id"].asString() == metric && !it["unknown"].asBool(false) && it.contains("value")) return round4(it["value"].asDouble());
    return std::nullopt;
}

void compareStep(Record& rec, Harness& h, const std::string& name, const std::string& actor, const SessionCandidate& a,
                 const SessionCandidate& b, const std::string& metric) {
    gStep = name;
    const auto va = metricValue(h, a, metric);
    const auto vb = metricValue(h, b, metric);
    Json& s = rec.step("revision", name, "mcp", actor, "ok");
    s["obs"]["metric"] = Json(metric);
    s["obs"]["before"] = va ? Json(*va) : Json("unknown");
    s["obs"]["after"] = vb ? Json(*vb) : Json("unknown");
    s["obs"]["changed"] = Json(va != vb);
    need(va.has_value() && vb.has_value(), "metric " + metric + " measured before and after");
}

struct SongCandidate {
    std::string revision, hash, origin;
};

SongCandidate compileSong(Record& rec, Harness& h, const std::string& name, const std::string& actor, const std::string& source) {
    gStep = name;
    const std::string mainBefore = h.person->token();
    Json rd = okCall(h, "song.read", Json::object());
    Json a = Json::object();
    a["source"] = Json(source);
    a["base_revision"] = Json(rd["revision_token"].asString());
    a["reason"] = Json("compile the reviewed plan");
    Json out = okCall(h, "mgl.compile_candidate", a);
    Json& s = rec.step("compile", name, "mcp", actor, out["approval"].asString());
    s["obs"]["target"] = Json(out["target"].asString());
    s["obs"]["approval"] = Json(out["approval"].asString());
    s["obs"]["main_unchanged"] = Json(h.person->token() == mainBefore);
    need(out["target"].asString() == "song" && out["approval"].asString() == "pending", "song candidate awaits approval");
    need(h.person->token() == mainBefore, "the song's main branch changed before approval");
    auto snap = h.svc->snapshotAt(out["candidate_revision"].asString());
    need(snap.ok(), "candidate revision readable");
    s["obs"]["author"] = Json(snap->revision.author);
    s["obs"]["draft_branch"] = Json(snap->branch.kind == ws::BranchKind::Draft);
    need(snap->branch.kind == ws::BranchKind::Draft, "candidate on a draft branch");
    return {out["candidate_revision"].asString(), out["candidate_hash"].asString(), out["origin_branch"].asString()};
}

Json exportArgs(const SongCandidate& c) {
    Json a = Json::object();
    a["candidate_revision"] = Json(c.revision);
    a["candidate_hash"] = Json(c.hash);
    return a;
}

void exportRefusedStep(Record& rec, Harness& h, const std::string& actor, const SongCandidate& c) {
    gStep = "export_before_approval";
    const std::string mainBefore = h.person->token();
    Json r = h.call("song.export", exportArgs(c));
    Json& s = rec.step("export", "export_before_approval", "mcp", actor, isError(r) ? "refused" : "ok");
    s["obs"]["code"] = Json(refusalCode(r));
    s["obs"]["unchanged"] = Json(h.person->token() == mainBefore);
    need(isError(r) && refusalCode(r) == "mcp.song.not_approved", "export before approval must be refused");
    need(h.person->token() == mainBefore, "refused export changed the song");
}

void approveStep(Record& rec, Harness& h, const SongCandidate& c) {
    gStep = "person_approval_simulated";
    const std::string token = h.person->token();
    auto rev = ws::RevisionId::parse(c.revision);
    auto origin = ws::BranchId::parse(c.origin);
    need(rev.ok() && origin.ok(), "candidate ids parse");
    // TEST SIMULATION of the person's approval: the studio calls the same service API (user actor) when the person
    // accepts the stored candidate. This is not an MCP call and not an agent action.
    auto acc = ws::acceptStoredCandidate(*h.person, rev.value(), c.hash, token, "TEST: simulated person approval", origin.value());
    need(acc.ok(), "simulated approval: " + (acc.ok() ? std::string() : acc.error().code));
    Json& s = rec.step("approval", "person_approval_simulated", "workspace", "person-simulated", "ok");
    s["obs"]["label"] = Json("TEST: simulated person approval");
    s["obs"]["main_author"] = Json(h.person->head().revision.author);
    need(h.person->head().revision.author == "user", "approval recorded as the person");
}

void exportStep(Record& rec, Harness& h, const std::string& actor, const SongCandidate& c) {
    gStep = "song_export";
    Json out = okCall(h, "song.export", exportArgs(c));
    const auto midi = base64Decode(out["midi_base64"].asString());
    auto parsed = midi::readSmf(midi);
    Json& s = rec.step("export", "song_export", "mcp", actor, "ok");
    s["obs"]["written_to_disk"] = Json(out["written_to_disk"].asBool(true));
    s["obs"]["mgl_sha256"] = Json(out["mgl_sha256"].asString());
    s["obs"]["midi_sha256"] = Json(out["midi_sha256"].asString());
    s["obs"]["midi_bytes"] = Json(out["midi_bytes"].asInt());
    s["obs"]["smf_parses"] = Json(parsed.ok());
    s["obs"]["smf_tracks"] = Json(static_cast<std::int64_t>(parsed.ok() ? parsed->tracks.size() : 0));
    need(!out["written_to_disk"].asBool(true), "export wrote to disk");
    need(out["mgl_sha256"].asString() == sha256Hex(out["mgl"].asString()), "MGL hash matches its text");
    need(out["midi_sha256"].asString() == sha256Hex(midi), "MIDI hash matches its bytes");
    need(parsed.ok() && midi.size() > 14, "exported SMF parses");
}

// The person applies a checked critic change (the product checks diffs and never applies them, MG-625 contract).
std::string applyChange(const std::string& plan, const orch::CriticDiffChange& ch) {
    std::istringstream in(plan);
    std::string line, out;
    bool done = false;
    while (std::getline(in, line)) {
        const bool match = !done && (line == ch.statement || line.rfind(ch.statement + " ", 0) == 0);
        if (match && ch.op == "replace") {
            out += ch.newText + "\n";
            done = true;
        } else if (match && ch.op == "remove") {
            done = true;
        } else {
            out += line + "\n";
        }
    }
    if (ch.op == "add") {
        out += ch.newText + "\n";
        done = true;
    }
    need(done, "critic change names no statement of the plan: " + ch.statement);
    return out;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (auto i = s.find(from); i != std::string::npos; i = s.find(from, i + to.size())) s.replace(i, from.size(), to);
    return s;
}

orch::PlanDraft briefDraft(const std::string& name) {
    orch::PlanDraft d = orch::defaultPlanDraft();
    d.name = name;
    d.brief.prompt = input("brief_evening.txt");
    while (!d.brief.prompt.empty() && d.brief.prompt.back() == '\n') d.brief.prompt.pop_back();
    return d;
}

void planProvenanceObs(Json& s, const orch::LlmPlanOutcome& out, const LabelledMock& p) {
    s["obs"]["requests"] = Json(p.sends());
    s["obs"]["attempts"] = Json(out.provenance.attempts);
    s["obs"]["repair_turns"] = Json(out.provenance.repairTurns);
    // The product's plan source is "model" for any provider reply; the provider here is a scripted mock (never a real model).
    s["obs"]["plan_source"] = Json(out.provenance.source == orch::kPlanSourceModel && out.provenance.mock ? std::string("model reply from a scripted mock (not a real model)")
                                                                                                          : out.provenance.source);
    s["provider"] = providerJson(out.provenance.provider, out.provenance.providerKind, out.provenance.mock);
    need(!p.overflow(), "the mock received more requests than scripted replies");
}

// ---------------- journey 1: in-app song with a mocked Claude (US1) ----------------
Json journeySongClaude() {
    Record rec("song_claude_mock", "US1", "Brief to exported song with a mocked Claude: plan with one lint repair turn, critic diff, revision");
    Harness h("Evening Lantern");
    StepClock clock;
    orch::SongSessionPlanner planner(*h.svc, *h.ids, clock);
    const orch::PlanDraft base = briefDraft("Evening song");

    // brief to plan: the first mocked reply fails plan lint, the planner sends one repair turn, the second is clean.
    LabelledMock claude("mock-claude-planner", ai::claudeCapabilities(),
                        {reply("```mgl\n" + input("plan_lint_error.mgl") + "```"), reply("```mgl\n" + input("plan_kit.mgl") + "```")});
    auto planned = planner.run(claude, base, sha256Hex(base.brief.prompt));
    gStep = "plan_attempt";
    need(planned.ok(), "planner run: " + (planned.ok() ? std::string() : planned.error().code));
    const auto& out = planned.value();
    {
        Json& s = rec.step("brief_to_plan", "plan_attempt", "planner", "mock-model", std::string(orch::llmPlanStatusName(out.status)));
        planProvenanceObs(s, out, claude);
        s["obs"]["prompt"] = Json(std::string("plan.system v") + std::to_string(planner.promptOptions().version));
        const std::string repair = claude.lastRequest().turns.empty() ? std::string() : claude.lastRequest().turns.back().text;
        s["obs"]["repair_names_lint_rule"] = Json(repair.find("lint.range") != std::string::npos);
        s["obs"]["mgl_sha256"] = Json(sha256Hex(out.mgl));
        need(out.status == orch::LlmPlanStatus::Proposed, "plan proposed");
        need(claude.sends() == 2 && out.provenance.repairTurns == 1, "exactly one repair turn");
    }
    auto flow = composer::flowSnapshot(*h.svc, "main");
    need(flow.ok(), "flow snapshot");
    rec.step("brief_to_plan", "flow_step", "flow", "system", std::string(composer::aiFlowStepName(flow->step)));
    auto text = composer::generationPlanText(out.mgl, out.draft);
    need(text.ok(), "generation plan text: " + (text.ok() ? std::string() : text.error().code));
    const std::string plan = text.value();
    rec.step("brief_to_plan", "generation_plan_text", "flow", "system", "ok")["obs"]["sha256"] = Json(sha256Hex(plan));

    lintStep(rec, h, "lint_plan", "system", plan, true);
    const SongCandidate first = compileSong(rec, h, "compile_song_candidate", "system", plan);
    const std::string session = openSession(rec, h);
    const SessionCandidate a = compileSession(rec, h, "compile_session_candidate", "system", session, plan);
    metricsStep(rec, h, "song_metrics", "system", a);
    gateStep(rec, h, "gate", "system", a);

    // critique: the independent critic asks the mocked Claude for an MGL diff citing its findings; the product checks it.
    auto snap = h.svc->snapshotAt(first.revision);
    need(snap.ok(), "candidate snapshot");
    orch::CriticInput ci;
    ci.score = snap->envelope.score;
    orch::CriticOptions co;
    co.planMgl = plan;
    co.planRevision = first.revision;
    LabelledMock critic("mock-claude-critic", ai::claudeCapabilities(), {reply(replaceAll(input("critic_diff.json"), "{{BASE_REVISION}}", first.revision))});
    orch::RoleContext ctx;
    ctx.provider = &critic;
    ctx.budget.maxCalls = 1;
    ctx.budget.maxOutputTokens = 1024;
    ctx.budget.maxPromptBytes = 65536;
    gStep = "critic_diff";
    const orch::CriticReport report = orch::critique(ci, co, ctx);
    {
        Json& s = rec.step("critique", "critic_diff", "critic", "mock-model", report.diff.empty() ? "not_used" : "accepted");
        s["obs"]["findings"] = Json(static_cast<std::int64_t>(report.findings.size()));
        s["obs"]["diff_requested"] = Json(report.diffRequested);
        s["obs"]["changes"] = Json(static_cast<std::int64_t>(report.diff.size()));
        s["obs"]["requests"] = Json(critic.sends());
        s["obs"]["provenance_source"] = Json(orch::provenanceSourceName(report.provenance.source));
        Json reasons = Json::array();
        for (const auto& r : report.diffReasons) reasons.push(Json(r));
        s["obs"]["diff_reasons"] = std::move(reasons);
        if (!report.diff.empty()) {
            s["obs"]["op"] = Json(report.diff[0].op);
            s["obs"]["statement"] = Json(report.diff[0].statement);
        }
        s["provider"] = providerJson(report.provenance.provider, "claude", report.provenance.source == orch::ProvenanceSource::Mock);
        need(report.error.empty(), "critic error " + report.error);
        need(report.diffRequested && report.diff.size() == 1, "critic diff accepted (" + (report.diffReasons.empty() ? std::string("none") : report.diffReasons[0]) + ")");
        need(report.provenance.label().find("not a real model") != std::string::npos, "critic provenance labelled as a mock");
        need(!critic.overflow(), "critic mock over-asked");
    }

    // revision: the person applies the checked change; the revised plan is linted, compiled and compared.
    const std::string revised = applyChange(plan, report.diff[0]);
    rec.step("revision", "person_applies_diff", "workspace", "person-simulated", "ok")["obs"]["sha256"] = Json(sha256Hex(revised));
    lintStep(rec, h, "lint_revised", "system", revised, true);
    const SessionCandidate b = compileSession(rec, h, "compile_revised_session_candidate", "system", session, revised);
    compareStep(rec, h, "compare_revision", "system", a, b, "song.melody_chord_tone_time");
    const SongCandidate second = compileSong(rec, h, "compile_revised_song_candidate", "system", revised);

    exportRefusedStep(rec, h, "system", second);
    approveStep(rec, h, second);
    exportStep(rec, h, "system", second);
    noPathArguments(h);
    return rec.toJson();
}

// ---------------- journey 2: refused local plan repaired by the person (US4) ----------------
Json journeyLocalRefusedRepair() {
    Record rec("song_local_refused_repair", "US4", "Mocked local model: two invalid replies refused with the text kept, repaired by the person offline");
    Harness h("Evening Lantern local");
    StepClock clock;
    orch::SongSessionPlanner planner(*h.svc, *h.ids, clock);
    const orch::PlanDraft base = briefDraft("Evening song");
    LabelledMock qwen("mock-local-qwen", ai::localCompatibleCapabilities(false),
                      {reply(input("plan_lint_error.mgl")), reply(input("plan_lint_error.mgl"))});
    auto planned = planner.run(qwen, base, sha256Hex(base.brief.prompt));
    gStep = "plan_attempt";
    need(planned.ok(), "planner run");
    const auto& out = planned.value();
    {
        Json& s = rec.step("brief_to_plan", "plan_attempt", "planner", "mock-model", std::string(orch::llmPlanStatusName(out.status)));
        planProvenanceObs(s, out, qwen);
        std::set<std::string> codes;
        for (const auto& r : out.reasons) codes.insert(r.code);
        Json c = Json::array();
        for (const auto& x : codes) c.push(Json(x));
        s["obs"]["reason_codes"] = std::move(c);
        s["obs"]["code"] = Json(out.reasons.empty() ? std::string("none") : out.reasons.front().code);
        s["obs"]["kept_text_sha256"] = Json(sha256Hex(out.refusedMgl));
        need(out.status == orch::LlmPlanStatus::Refused && qwen.sends() == 2, "refused after exactly two requests");
        need(!out.refusedMgl.empty(), "refused text kept");
    }
    auto repaired = planner.repairRefused(out.attempt, input("plan_kit.mgl"), base, orch::TaskActor::user());
    need(repaired.ok(), "person repair: " + (repaired.ok() ? std::string() : repaired.error().code));
    {
        Json& s = rec.step("brief_to_plan", "person_repair", "planner", "person-simulated", std::string(orch::llmPlanStatusName(repaired->status)));
        s["obs"]["person_repaired"] = Json(repaired->provenance.personRepaired);
        s["obs"]["requests_after_repair"] = Json(qwen.sends());
        s["obs"]["mgl_sha256"] = Json(sha256Hex(repaired->mgl));
        need(repaired->status == orch::LlmPlanStatus::Proposed && repaired->provenance.personRepaired, "repair proposed");
        need(qwen.sends() == 2, "the repair contacted the provider");
    }
    auto text = composer::generationPlanText(repaired->mgl, repaired->draft);
    need(text.ok(), "generation plan text");
    lintStep(rec, h, "lint_plan", "system", text.value(), true);
    const std::string session = openSession(rec, h);
    compileSession(rec, h, "compile_session_candidate", "system", session, text.value());
    noPathArguments(h);
    return rec.toJson();
}

// ---------------- journey 3: provider failure, no resend, announced offline fallback (US4) ----------------
Json journeyProviderFailureOffline() {
    Record rec("provider_failure_offline", "US4", "Mocked provider failure: no resend, offline plan only after a shown announcement");
    Harness h("Evening Lantern offline");
    StepClock clock;
    orch::SongSessionPlanner planner(*h.svc, *h.ids, clock);
    const orch::PlanDraft base = briefDraft("Evening song");
    LabelledMock failing("mock-claude-unreachable", ai::claudeCapabilities(),
                         {failure(ai::FailureKind::Network, "net.unreachable"), reply(input("plan_kit.mgl"))});
    auto planned = planner.run(failing, base, sha256Hex(base.brief.prompt));
    gStep = "plan_attempt";
    need(planned.ok(), "planner run");
    {
        const auto& out = planned.value();
        Json& s = rec.step("brief_to_plan", "plan_attempt", "planner", "mock-model", std::string(orch::llmPlanStatusName(out.status)));
        s["obs"]["requests"] = Json(failing.sends());
        s["obs"]["failure_kind"] = Json(out.failureKind);
        s["obs"]["failure_code"] = Json(out.failureCode);
        s["provider"] = providerJson(out.provenance.provider, out.provenance.providerKind, out.provenance.mock);
        need(out.status == orch::LlmPlanStatus::ProviderFailed && failing.sends() == 1, "provider failure is never resent");
    }
    const std::string reason = "Claude is not reachable; composing offline";
    {
        auto hidden = planner.planOffline(base, sha256Hex(base.brief.prompt), orch::FallbackAnnouncement{reason, false});
        Json& s = rec.step("brief_to_plan", "offline_without_announcement", "planner", "system", hidden.ok() ? "ok" : "refused");
        s["obs"]["code"] = Json(hidden.ok() ? std::string() : hidden.error().code);
        need(!hidden.ok() && hidden.error().code == "orch.llmplan.fallback_not_shown", "offline fallback refused until announced");
    }
    auto shown = planner.planOffline(base, sha256Hex(base.brief.prompt), orch::FallbackAnnouncement{reason, true});
    need(shown.ok(), "offline plan with the announcement shown");
    {
        Json& s = rec.step("brief_to_plan", "offline_announced", "planner", "system", std::string(orch::llmPlanStatusName(shown->status)));
        s["obs"]["source"] = Json(shown->provenance.source);
        s["obs"]["fallback_reason"] = Json(shown->provenance.fallbackReason);
        s["obs"]["requests"] = Json(failing.sends());
        s["obs"]["mgl_sha256"] = Json(sha256Hex(shown->mgl));
        need(shown->status == orch::LlmPlanStatus::OfflineFallback && failing.sends() == 1, "offline fallback contacts nobody");
    }
    auto text = composer::generationPlanText(shown->mgl, shown->draft);
    need(text.ok(), "generation plan text");
    const std::string session = openSession(rec, h);
    const SessionCandidate c = compileSession(rec, h, "compile_session_candidate", "system", session, text.value());
    metricsStep(rec, h, "song_metrics", "system", c);
    noPathArguments(h);
    return rec.toJson();
}

// ---------------- journey 4: agent over MCP, a scripted mock client (US3) ----------------
Json journeyMcpAgent() {
    Record rec("mcp_agent_song", "US3", "Scripted mock MCP client (stands in for Claude Code; not a model): lint, compile, measure, diagnose, revise, export");
    Harness h("Harbour Lights");
    const std::string actor = "scripted-client";
    okCall(h, "song.read", Json::object());
    rec.step("compile", "song_read", "mcp", actor, "ok");
    lintStep(rec, h, "lint_draft", actor, input("agent_draft.mgl"), false);
    const std::string fixed = input("agent_fixed.mgl");
    lintStep(rec, h, "lint_fixed", actor, fixed, true);
    const std::string session = openSession(rec, h);
    const SessionCandidate a = compileSession(rec, h, "compile_session_candidate", actor, session, fixed);
    metricsStep(rec, h, "song_metrics", actor, a);
    gateStep(rec, h, "gate", actor, a);
    {
        Json args = targetOf(a);
        args["metric"] = Json("melody.stepwise_ratio");
        Json out = okCall(h, "evaluate.diagnose", args);
        Json& s = rec.step("critique", "diagnose", "mcp", actor, "ok");
        s["obs"]["metric"] = Json("melody.stepwise_ratio");
        s["obs"]["slices"] = Json(out["slices"].asInt());
        s["obs"]["flagged_total"] = Json(out["flagged_total"].asInt());
        s["obs"]["aesthetic_judgement"] = Json(out["assessment"]["aesthetic_judgement"].asBool(true));
        need(!out["assessment"]["aesthetic_judgement"].asBool(true), "diagnosis claims an aesthetic judgement");
    }
    const std::string revised = input("agent_revised.mgl");
    lintStep(rec, h, "lint_revised", actor, revised, true);
    const SessionCandidate b = compileSession(rec, h, "compile_revised_session_candidate", actor, session, revised);
    compareStep(rec, h, "compare_revision", actor, a, b, "melody.stepwise_ratio");

    // stale base revision: the person edits the song first; the agent's compile against the old token is refused.
    const std::string oldToken = okCall(h, "song.read", Json::object())["revision_token"].asString();
    {
        Composition c = h.person->score();
        c.title = "Harbour Lights (person edit)";
        need(h.person->edit(c, "person renames the song").ok(), "person edit");
        rec.step("guard", "person_edit", "workspace", "person-simulated", "ok");
        const std::string before = h.person->token();
        Json args = Json::object();
        args["source"] = Json(revised);
        args["base_revision"] = Json(oldToken);
        args["reason"] = Json("compile against an old revision");
        Json r = h.call("mgl.compile_candidate", args);
        Json& s = rec.step("guard", "stale_compile_refused", "mcp", actor, isError(r) ? "refused" : "ok");
        s["obs"]["code"] = Json(refusalCode(r));
        s["obs"]["unchanged"] = Json(h.person->token() == before);
        need(isError(r) && refusalCode(r).find("stale") != std::string::npos, "stale compile refused (" + errText(r) + ")");
        need(h.person->token() == before, "stale refusal changed the song");
    }
    const SongCandidate song = compileSong(rec, h, "compile_song_candidate", actor, revised);
    exportRefusedStep(rec, h, actor, song);
    approveStep(rec, h, song);
    exportStep(rec, h, actor, song);
    noPathArguments(h);
    rec.steps.mutArray().back()["obs"]["mcp_calls"] = Json(static_cast<std::int64_t>(h.calls.size()));
    return rec.toJson();
}

// ---------------- journey 5: album sequencing and export (US2) ----------------
Result<ws::RevisionEnvelope> compiledEnvelope(const std::string& text) {
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return Error{"journey.parse", "album track does not parse"};
    mgl::CompileOptions o;
    o.seed = 1;
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.composition) return Error{"journey.compile", "album track does not compile"};
    return ws::envelopeFromProject(mgl::Project{*parsed.document, *compiled.composition});
}

Json journeyAlbum() {
    Record rec("album_sequence_export", "US2", "Album: person saves the album, four linted tracks added, sequenced (stale apply refused), checked, measured, exported");
    Harness h("Lantern Hours");
    const fs::path albumDir = gFixtures.parent_path() / "album";
    auto parsedAlbum = Json::parse(readText(albumDir / "album.json"));
    need(parsedAlbum.ok(), "album.json parses");
    auto al = album::albumFromJson(parsedAlbum.value());
    need(al.ok(), "album.json is a valid album");
    ws::AlbumService alb(*h.svc, *h.ids);
    const ws::Actor person = ws::Actor::user();
    auto r1 = alb.commit(al.value(), "", "bible and planned tracks", person);
    need(r1.ok(), "album commit");
    {
        Json& s = rec.step("album_sequencing", "album_committed", "album", "person-simulated", "ok");
        s["obs"]["number"] = Json(static_cast<std::int64_t>(r1->number));
        s["obs"]["tracks"] = Json(static_cast<std::int64_t>(al->tracks.size()));
    }
    std::string token = r1->token();
    const std::vector<std::pair<std::string, std::string>> files = {
        {"first-light", "04_first_light.mgl"}, {"ignition", "01_ignition.mgl"}, {"squall-line", "03_squall_line.mgl"}, {"long-watch", "02_long_watch.mgl"}};
    for (const auto& [id, file] : files) {
        const std::string text = readText(albumDir / file);
        lintStep(rec, h, "lint_" + id, "system", text, true);
        auto env = compiledEnvelope(text);
        need(env.ok(), "compile " + file);
        album::Track t;
        for (const auto& x : al->tracks)
            if (x.id == id) t = x;
        auto added = alb.addTrack(token, t, env.value(), "add " + id, person);
        need(added.ok(), "addTrack " + id + ": " + (added.ok() ? std::string() : added.error().code));
        Json& s = rec.step("compile", "add_track_" + id, "album", "person-simulated", "ok");
        s["obs"]["album_revision"] = Json(static_cast<std::int64_t>(added->album.number));
        s["obs"]["branch_name"] = Json(added->branch.name);
        token = added->album.token();
    }
    auto head = alb.head();
    need(head.ok() && head->has_value(), "album head");
    const album::Album stored = head.value()->album;
    auto readings = alb.readings(stored);
    need(readings.ok(), "readings");
    const album::SequenceResult seq = album::sequenceAlbum(stored, readings.value());
    const album::Album ordered = album::applySequence(stored, seq);
    {
        Json& s = rec.step("album_sequencing", "sequence_preview", "album", "system", "ok");
        Json order = Json::array();
        for (const auto& t : ordered.tracks) order.push(Json(t.id));
        s["obs"]["order"] = std::move(order);
        s["obs"]["method"] = Json(seq.method);
        auto still = alb.head();
        s["obs"]["unchanged"] = Json(still.ok() && still->has_value() && still.value()->token() == token);
        need(still.ok() && still->has_value() && still.value()->token() == token, "preview stored nothing");
    }
    {
        auto stale = alb.commit(ordered, r1->token(), "sequence (stale)", person);
        Json& s = rec.step("album_sequencing", "stale_apply_refused", "album", "person-simulated", stale.ok() ? "ok" : "refused");
        s["obs"]["code"] = Json(stale.ok() ? std::string() : stale.error().code);
        auto still = alb.head();
        s["obs"]["unchanged"] = Json(still.ok() && still->has_value() && still.value()->token() == token);
        need(!stale.ok() && stale.error().code == "ws.album.stale", "stale apply refused");
    }
    auto applied = alb.commit(ordered, token, "sequence by classic-v1", person);
    need(applied.ok(), "apply sequence");
    rec.step("album_sequencing", "sequence_applied", "album", "person-simulated", "ok")["obs"]["album_revision"] =
        Json(static_cast<std::int64_t>(applied->number));
    auto measured = alb.readings(applied->album);
    need(measured.ok(), "readings after apply");
    const album::ArcReport arc = album::checkArc(applied->album, measured.value());
    {
        Json& s = rec.step("album_sequencing", "arc_check", "album", "system", arc.pass ? "pass" : "fail");
        s["obs"]["template"] = Json(arc.arcTemplate);
        s["obs"]["violations"] = Json(static_cast<std::int64_t>(arc.violations));
        s["obs"]["findings"] = Json(static_cast<std::int64_t>(arc.findings));
        Json slots = Json::array();
        for (const auto& x : arc.slots) slots.push(Json(x));
        s["obs"]["slots"] = std::move(slots);
        Json energy = Json::array();
        for (const auto& r : arc.readings) energy.push(Json(round4(r.energy)));
        s["obs"]["energy"] = std::move(energy);
    }
    auto sources = alb.trackSources(applied->album);
    need(sources.ok(), "track sources");
    std::vector<const Composition*> scores;
    for (const auto& src : sources.value()) scores.push_back(src.snapshot ? &src.snapshot->envelope.score : nullptr);
    auto metrics = album::measureAlbum(applied->album, measured.value(), scores);
    need(metrics.ok(), "album metrics");
    {
        Json& s = rec.step("metrics", "album_metrics", "album", "system", "ok");
        Json motifs = Json::object();
        for (const auto& m : metrics->motifs) {
            Json o = Json::object();
            o["recurring"] = Json(m.recurring);
            o["tracks_with"] = Json(static_cast<std::int64_t>(m.tracksWith));
            motifs[m.name] = std::move(o);
        }
        s["obs"]["motifs"] = std::move(motifs);
        Json curves = Json::object();
        for (const auto& c : metrics->curves) {
            Json v = Json::array();
            for (const auto& x : c.values) v.push(x ? Json(round4(*x)) : Json(nullptr));
            curves[c.id] = std::move(v);
        }
        s["obs"]["curves"] = std::move(curves);
    }
    auto inputs = alb.exportInputs(applied->album);
    need(inputs.ok(), "export inputs");
    auto bundle = album::exportBundle(applied->album, applied->token(), inputs.value(), arc);
    need(bundle.ok(), "export bundle: " + (bundle.ok() ? std::string() : bundle.error().code));
    {
        Json& s = rec.step("export", "album_export", "album", "system", "ok");
        Json filesJson = Json::object();
        Json manifest;
        for (const auto& f : bundle.value()) {
            need(f.sha256 == sha256Hex(f.bytes), "file hash of " + f.name);
            if (f.name == "manifest.json") {
                auto m = Json::parse(f.bytes);
                need(m.ok(), "manifest parses");
                manifest = std::move(m).take();
                filesJson[f.name] = Json("(contains workspace ids; checked, not recorded)");
            } else {
                filesJson[f.name] = Json(f.sha256);
            }
        }
        s["obs"]["files"] = std::move(filesJson);
        s["obs"]["manifest_schema"] = Json(manifest["schema"].asString());
        bool match = true;
        for (const auto& t : manifest["tracks"].asArray())
            for (const char* kind : {"mid", "mgl"}) {
                bool found = false;
                for (const auto& f : bundle.value())
                    if (f.name == t[kind].asString()) found = f.sha256 == t[std::string(kind) + "_sha256"].asString();
                match = match && found;
            }
        s["obs"]["manifest_hashes_match"] = Json(match);
        need(match && manifest["tracks"].size() == 4u, "manifest names and hashes match the files");
    }
    noPathArguments(h);
    return rec.toJson();
}

// ---------------- driver ----------------
struct JourneyDef {
    const char* id;
    Json (*run)();
};
const std::vector<JourneyDef>& journeys() {
    static const std::vector<JourneyDef> j = {{"song_claude_mock", journeySongClaude},
                                              {"song_local_refused_repair", journeyLocalRefusedRepair},
                                              {"provider_failure_offline", journeyProviderFailureOffline},
                                              {"mcp_agent_song", journeyMcpAgent},
                                              {"album_sequence_export", journeyAlbum}};
    return j;
}

bool writeFile(const fs::path& p, const std::string& text) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::ofstream f(p, std::ios::binary);
    f << text;
    return static_cast<bool>(f);
}

}  // namespace

MG_TEST_MAIN_ARGS(round5_journeys_check, int argc, char** argv) {
    std::optional<fs::path> writeDir, actualDir;
    std::string only;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--write-oracles" && i + 1 < argc) writeDir = fs::path(argv[++i]);
        else if (a == "--actual-dir" && i + 1 < argc) actualDir = fs::path(argv[++i]);
        else if (a == "--only" && i + 1 < argc) only = argv[++i];
        else if (gFixtures.empty() && a.rfind("--", 0) != 0) gFixtures = fs::path(a);
        else {
            std::fprintf(stderr, "usage: %s <tests/fixtures/round5_journeys> [--write-oracles DIR] [--actual-dir DIR] [--only ID]\n", kProgram);
            return 2;
        }
    }
    if (gFixtures.empty()) {
        std::fprintf(stderr, "usage: %s <tests/fixtures/round5_journeys> [--write-oracles DIR] [--actual-dir DIR] [--only ID]\n", kProgram);
        return 2;
    }
    int failed = 0, ran = 0;
    std::int64_t steps = 0;
    std::set<std::string> covered;
    for (const auto& j : journeys()) {
        if (!only.empty() && only != j.id) continue;
        ++ran;
        gStep = "(setup)";
        Json rec;
        try {
            rec = j.run();
        } catch (const JourneyFail& e) {
            std::printf("FAIL %s %s\n", j.id, e.what());
            ++failed;
            continue;
        } catch (const std::exception& e) {
            std::printf("FAIL %s step %s: unexpected exception: %s\n", j.id, gStep.c_str(), e.what());
            ++failed;
            continue;
        }
        const std::string text = canonical(rec);
        const std::string file = std::string(j.id) + ".json";
        if (writeDir) {
            if (!writeFile(*writeDir / file, text)) {
                std::printf("FAIL %s: cannot write oracle\n", j.id);
                ++failed;
                continue;
            }
        } else {
            const fs::path oraclePath = gFixtures / "oracles" / file;
            std::error_code ec;
            if (!fs::exists(oraclePath, ec)) {
                std::printf("ORACLE %s: missing oracles/%s\nregenerate: %s\n", j.id, file.c_str(), rec["regenerate"].asString().c_str());
                ++failed;
                if (actualDir) writeFile(*actualDir / file, text);
                continue;
            }
            std::string oracleText;
            try {
                oracleText = readText(oraclePath);
            } catch (const std::exception&) {
            }
            auto want = Json::parse(oracleText);
            const std::string diff = want.ok() ? firstDiff(want.value(), rec, "$") : std::string("$: oracle is not JSON");
            if (!diff.empty()) {
                std::printf("ORACLE %s: %s\nregenerate: %s\n", j.id, diff.c_str(), rec["regenerate"].asString().c_str());
                if (actualDir) writeFile(*actualDir / file, text);
                ++failed;
                continue;
            }
        }
        std::string stageList;
        for (const auto& s : rec["stages"].asArray()) {
            stageList += (stageList.empty() ? "" : ",") + s.asString();
            covered.insert(s.asString());
        }
        steps += static_cast<std::int64_t>(rec["steps"].size());
        std::printf("journey %s: OK steps=%zu stages=%s (scripted mock providers; not a real model)\n", j.id, rec["steps"].size(),
                    stageList.c_str());
    }
    if (ran == 0) {
        std::printf("FAIL no journey named %s\n", only.c_str());
        return 1;
    }
    if (failed) {
        std::printf("round5_journeys_check: FAILED %d of %d journeys\n", failed, ran);
        return 1;
    }
    std::printf("round5_journeys_check: OK journeys=%d steps=%lld stages=%zu%s\n", ran, static_cast<long long>(steps), covered.size(),
                writeDir ? " (oracles written)" : "");
    return 0;
}
