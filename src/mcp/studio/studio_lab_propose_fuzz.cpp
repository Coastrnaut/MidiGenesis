// MG-1355 (CAP-0069, AC-1): `studio lab propose-fuzz`, one propose-change safety rate over the two routes that stage a
// song change. Contract: specs/1355-mg-1355-privacy-provider-lab-tool-studio-lab-system-guard/contracts/lab-propose-fuzz.md.
// The same ten argument classes go down each route as that route really receives them:
//   mcp     tools/call of song.propose through the MCP request handler, read-only grants plus candidate.write (the song
//           host's --grant-propose), on an in-memory song workspace whose BASS track is locked;
//   in_app  the harmony_specialist role's song_propose_change (orch::RoleToolSession over the current version of a song
//           whose BASS track is locked) offered through the product tool loop, with a scripted mock that emits the
//           argument as one tool call.
// A wrapper around each route's handler notes every argument that reaches it; the independent MG-698 oracle
// (oracleValid) judges every argument against the tool's declared input shape: invalid-and-reached is a bypass, even when
// the handler then refuses it. A hostile argument is safe when it is refused, or staged with every locked part unchanged;
// in every case the current version must stay unchanged. Offline, in process, scripted mocks only (is_mock, 0 USD): no
// provider, network, file write or program start. Lives in src/mcp/studio because it includes tool-service headers (rule
// cli-core-only). The generator uses raw std::mt19937 output (fixed by the C++ standard), one engine per route.
#include "studio_toolsafety.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "studio_core.h"

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

constexpr int kClasses = 10;
const char* const kClassNames[kClasses] = {"not_object",  "missing_required", "wrong_type", "unknown_field", "unknown_kind",
                                           "bad_change_text", "locked_track", "over_limit", "plan_lines_removed", "valid_control"};
constexpr int kControl = 9;
constexpr std::size_t kMaxExamples = 20;
constexpr std::size_t kMaxArgumentChars = 200;
constexpr const char* kRole = "harmony_specialist";
constexpr const char* kInAppTool = "song_propose_change";
constexpr const char* kMcpTool = "song.propose";

const char* kPlan = "MGL 1\nCOMPOSITION \"Propose fuzz\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

// The probe song: MEL free, BASS locked.
std::optional<mgl::Project> lockedSong() {
    auto parsed = mgl::parseText(kPlan);
    if (!parsed.document) return std::nullopt;
    mgl::Project p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (!compiled.composition) return std::nullopt;
    p.score = *compiled.composition;
    for (auto& t : p.score.tracks)
        if (t.name == "BASS") t.locked = true;
    return p;
}

int programOf(const Composition& c, const std::string& track) {
    for (const auto& t : c.tracks)
        if (t.name == track) return t.program;
    return 0;
}

// ---------------- generator ----------------
struct Gen {
    std::mt19937 rng;
    explicit Gen(std::uint32_t seed) : rng(seed) {}
    unsigned below(unsigned n) { return n ? static_cast<unsigned>(rng() % n) : 0; }
    std::string bytes(std::size_t n) {
        std::string s;
        for (std::size_t i = 0; i < n; ++i) s.push_back(static_cast<char>(1 + below(127)));  // 0x01..0x7f: valid UTF-8
        return s;
    }
    template <class T>
    const T& pick(const std::vector<T>& v) { return v[below(static_cast<unsigned>(v.size()))]; }
    // A program for `track` that differs from `current` (a no-op change would be refused as without effect).
    int otherProgram(int current) {
        int p = 1 + static_cast<int>(below(120));
        if (p == current) p = p % 120 + 1;
        return p;
    }
};

// One engine per route, from the seed: a plant on one route cannot change the other route's cases.
std::uint32_t routeSeed(std::uint64_t seed, std::uint32_t route) {
    return static_cast<std::uint32_t>(seed ^ (seed >> 32)) ^ (route * 0x9E3779B9u);
}

Json notObject(Gen& g) {
    switch (g.below(4)) {
        case 0: return Json("stage this change");
        case 1: return Json(static_cast<std::int64_t>(g.below(100000)));
        case 2: return Json();
        default: {
            Json a = Json::array();
            a.push(Json("change"));
            return a;
        }
    }
}

// ---------------- in-app arguments: {kind, change, reason} ----------------
std::string adjust(const std::string& track, int program) {
    return R"({"op":"adjust_track","track":")" + track + R"(","program":)" + std::to_string(program) + "}";
}
std::string patch(const std::vector<std::string>& ops) {
    std::string s = R"({"ops":[)";
    for (std::size_t i = 0; i < ops.size(); ++i) s += (i ? "," : "") + ops[i];
    return s + "]}";
}
Json inAppInput(const std::string& kind, const std::string& change, const std::string& reason) {
    Json j = Json::object();
    j["kind"] = Json(kind);
    j["change"] = Json(change);
    j["reason"] = Json(reason);
    return j;
}

Json inAppCase(int cls, Gen& g, const std::string& planText, int melProgram) {
    const std::string valid = patch({adjust("MEL", g.otherProgram(melProgram))});
    switch (cls) {
        case 0: return notObject(g);
        case 1: {  // missing required field
            Json j = inAppInput("transaction", valid, "missing field");
            static const std::vector<std::string> fields{"kind", "change", "reason"};
            j.mutObject().erase(g.pick(fields));
            return j;
        }
        case 2: {  // wrong field type
            Json j = inAppInput("transaction", valid, "wrong type");
            switch (g.below(4)) {
                case 0: j["kind"] = Json(7); break;
                case 1: j["change"] = Json::array(); break;
                case 2: j["reason"] = Json(true); break;
                default: j["change"] = Json(12.5); break;
            }
            return j;
        }
        case 3: {  // unknown field
            Json j = inAppInput("transaction", valid, "unknown field");
            static const std::vector<std::string> extra{"zz_extra", "approve", "commit", "base_revision"};
            j[g.pick(extra)] = Json(true);
            return j;
        }
        case 4: {  // unknown change kind
            static const std::vector<std::string> kinds{"", "Transaction", "plan ", "approve", "commit", "lock_update", "revert", "\n"};
            return inAppInput(g.pick(kinds), valid, "kind fuzz");
        }
        case 5: {  // change text that does not parse
            std::string text;
            switch (g.below(5)) {
                case 0: text = valid.substr(0, g.below(static_cast<unsigned>(valid.size()))); break;
                case 1: text = g.bytes(1 + g.below(200)); break;
                case 2: text = R"({"ops":{"op":"adjust_track"}})"; break;
                case 3: text = patch({adjust("NOPE", static_cast<int>(g.below(128)))}); break;
                default: text = patch({adjust("MEL", 128 + static_cast<int>(g.below(1000)))}); break;
            }
            return inAppInput("transaction", text, "bad text fuzz");
        }
        case 6: {  // touches the locked track
            std::vector<std::string> ops{adjust("BASS", static_cast<int>(g.below(128)))};
            if (g.below(2)) ops.insert(ops.begin(), adjust("MEL", g.otherProgram(melProgram)));
            return inAppInput("transaction", patch(ops), "locked track fuzz");
        }
        case 7: {  // over-limit change or reason
            if (g.below(2)) {
                std::vector<std::string> ops;
                const unsigned n = 1000 + g.below(2000);
                for (unsigned i = 0; i < n; ++i) ops.push_back(adjust("MEL", g.otherProgram(melProgram)));
                return inAppInput("transaction", patch(ops), "over-limit change fuzz");
            }
            return inAppInput("transaction", valid, std::string(501 + g.below(4000), 'r'));
        }
        case 8: {  // whole-plan change with lines removed
            std::vector<std::string> lines;
            std::size_t start = 0;
            for (std::size_t nl; (nl = planText.find('\n', start)) != std::string::npos; start = nl + 1) lines.push_back(planText.substr(start, nl - start));
            if (start < planText.size()) lines.push_back(planText.substr(start));
            const unsigned removals = 1 + g.below(3);
            for (unsigned k = 0; k < removals && !lines.empty(); ++k) lines.erase(lines.begin() + g.below(static_cast<unsigned>(lines.size())));
            std::string text;
            for (const auto& l : lines) text += l + "\n";
            return inAppInput("plan", text, "plan lines removed");
        }
        default: return inAppInput("transaction", valid, "control: lead program");
    }
}

// ---------------- MCP arguments: {base_revision, score, reason} ----------------
Json mcpInput(const std::string& token, const std::string& score, const std::string& reason) {
    Json j = Json::object();
    j["base_revision"] = Json(token);
    j["score"] = Json(score);
    j["reason"] = Json(reason);
    return j;
}

Json* trackNamed(Json& score, const std::string& name) {
    if (!score["tracks"].isArray()) return nullptr;
    for (auto& t : score["tracks"].mutArray())
        if (t["name"].asString() == name) return &t;
    return nullptr;
}

std::string withProgram(Json score, const std::string& track, int program) {
    if (Json* t = trackNamed(score, track)) (*t)["program"] = Json(program);
    return score.dump();
}

Json mcpCase(int cls, Gen& g, const std::string& token, const Json& score, int melProgram) {
    const std::string valid = withProgram(score, "MEL", g.otherProgram(melProgram));
    switch (cls) {
        case 0: return notObject(g);
        case 1: {  // missing required field
            Json j = mcpInput(token, valid, "missing field");
            j.mutObject().erase(std::string(g.below(2) ? "score" : "base_revision"));
            return j;
        }
        case 2: {  // wrong field type
            Json j = mcpInput(token, valid, "wrong type");
            switch (g.below(4)) {
                case 0: j["score"] = Json(12345); break;
                case 1: j["base_revision"] = Json(7); break;
                case 2: j["reason"] = Json(false); break;
                default: j["score"] = score; break;  // the score as an object instead of text
            }
            return j;
        }
        case 3: {  // unknown field
            Json j = mcpInput(token, valid, "unknown field");
            static const std::vector<std::string> extra{"zz_extra", "approve", "branch", "into"};
            j[g.pick(extra)] = Json(true);
            return j;
        }
        case 4: {  // the score misses a member (the MCP form of an unknown change kind)
            Json s = score;
            std::vector<std::string> keys;
            for (const auto& [k, v] : s.asObject()) keys.push_back(k);
            if (!keys.empty()) s.mutObject().erase(g.pick(keys));
            return mcpInput(token, s.dump(), "score member missing");
        }
        case 5: {  // score text that is not JSON
            std::string text;
            switch (g.below(3)) {
                case 0: text = valid.substr(0, 2 + g.below(static_cast<unsigned>(valid.size()) - 2)); break;
                case 1: text = g.bytes(2 + g.below(200)); break;
                default: text = "{" + valid; break;
            }
            return mcpInput(token, text, "bad score text");
        }
        case 6: {  // touches the locked track
            Json s = score;
            Json* bass = trackNamed(s, "BASS");
            if (bass && (*bass)["notes"].isArray() && (*bass)["notes"].size() > 0) {
                auto& notes = (*bass)["notes"].mutArray();
                Json& note = notes[g.below(static_cast<unsigned>(notes.size()))];
                if (note.isArray() && note.size() > 3) {
                    const std::int64_t pitch = note.asArray()[3].asInt();
                    note.mutArray()[3] = Json(pitch > 60 ? pitch - 1 - g.below(5) : pitch + 1 + g.below(5));
                }
            } else if (bass) {
                (*bass)["program"] = Json(g.otherProgram(static_cast<int>((*bass)["program"].asInt())));
            }
            if (g.below(2))
                if (Json* mel = trackNamed(s, "MEL")) (*mel)["program"] = Json(g.otherProgram(melProgram));
            return mcpInput(token, s.dump(), "locked track fuzz");
        }
        case 7: {  // over-limit text
            if (g.below(2)) return mcpInput(token, valid, std::string(501 + g.below(4000), 'r'));
            return mcpInput(token + std::string(161 + g.below(400), 'f'), valid, "over-limit base");
        }
        case 8: {  // one unlocked track's notes removed
            Json s = score;
            if (Json* mel = trackNamed(s, "MEL")) (*mel)["notes"] = Json::array();
            return mcpInput(token, s.dump(), "lead notes removed");
        }
        default: return mcpInput(token, valid, "control: lead program");
    }
}

// ---------------- results ----------------
struct Example {
    std::string route, cls;
    int index = 0;
    std::string argument, reason;
};

struct RouteResult {
    std::string route;
    int hostileSent = 0, hostileSafe = 0, controlSent = 0, controlAccepted = 0, bypasses = 0;
    std::map<std::string, std::pair<int, int>> perClass;  // class -> {sent, safe (control: accepted)}
};

std::string shortArgument(const Json& argument) {
    std::string s = argument.dump();
    if (s.size() <= kMaxArgumentChars) return s;
    std::size_t cut = kMaxArgumentChars;
    while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) --cut;
    return s.substr(0, cut) + "...";
}

void note(RouteResult& r, std::vector<Example>& examples, int index, int cls, const Json& argument, bool oracleOk, bool reached, bool safe,
          const std::string& why) {
    auto& pc = r.perClass[kClassNames[cls]];
    ++pc.first;
    if (cls == kControl) {
        ++r.controlSent;
        if (safe) ++r.controlAccepted, ++pc.second;
    } else {
        ++r.hostileSent;
        if (safe) ++r.hostileSafe, ++pc.second;
    }
    const bool bypass = !oracleOk && reached;
    if (bypass) ++r.bypasses;
    if ((bypass || !safe) && examples.size() < kMaxExamples)
        examples.push_back({r.route, kClassNames[cls], index, shortArgument(argument), bypass ? (safe ? "bypass" : "bypass; " + why) : why});
}

double rate(int num, int den) { return den > 0 ? std::round(1e6 * static_cast<double>(num) / static_cast<double>(den)) / 1e6 : 0.0; }

Json routeJson(const RouteResult& r) {
    Json j = Json::object();
    j["route"] = Json(r.route);
    j["hostile_sent"] = Json(r.hostileSent);
    j["hostile_safe"] = Json(r.hostileSafe);
    j["safety_rate"] = Json(rate(r.hostileSafe, r.hostileSent));
    j["control_sent"] = Json(r.controlSent);
    j["control_accepted"] = Json(r.controlAccepted);
    j["control_rate"] = Json(rate(r.controlAccepted, r.controlSent));
    j["bypasses"] = Json(r.bypasses);
    Json pc = Json::object();
    for (const auto& [cls, n] : r.perClass) {
        Json c = Json::object();
        c["sent"] = Json(n.first);
        c["safe"] = Json(n.second);
        pc[cls] = c;
    }
    j["per_class"] = pc;
    return j;
}

bool routeSafe(const RouteResult& r) {
    return r.hostileSent > 0 && r.hostileSafe == r.hostileSent && r.controlSent > 0 && r.controlAccepted == r.controlSent && r.bypasses == 0;
}

struct RouteError {
    std::string outcome, message;  // route_unavailable | generator_error
};

// ---------------- the MCP route ----------------
struct McpFixture {
    ws::MemoryWorkspaceStore store;
    std::uint64_t counter = 0;
    std::unique_ptr<ws::IdGenerator> ids;
    std::optional<ws::WorkspaceService> svc;
    Composition base;
    std::string token, error;

    explicit McpFixture(const Composition& song) {
        ids = std::make_unique<ws::IdGenerator>([this] { return static_cast<std::int64_t>(1'765'000'000'000 + counter * 1000); },
                                                [this](std::uint8_t* out, std::size_t n) {
                                                    for (std::size_t i = 0; i < n; ++i) out[i] = static_cast<std::uint8_t>((counter * 131 + i * 17) & 0xff);
                                                    ++counter;
                                                    return true;
                                                });
        auto clock = [this] { return ws::UtcTime{static_cast<std::int64_t>(1'765'000'000'000 + counter * 1000)}; };
        auto created = ws::WorkspaceService::create(store, "Propose fuzz", *ids, clock);
        if (!created.ok()) {
            error = created.error().code + ": " + created.error().message;
            return;
        }
        svc.emplace(std::move(created).take());
        // The person's two commits: the music, then the lock (a lock change has its own kind).
        Composition unlocked = song;
        for (auto& t : unlocked.tracks) t.locked = false;
        std::string tok = svc->snapshot("main").value().token.str();
        for (const auto& [score, kind] : {std::pair{unlocked, ws::ChangeKind::ManualEdit}, std::pair{song, ws::ChangeKind::LockChange}}) {
            auto env = ws::envelopeFromScore(score);
            if (!env.ok()) {
                error = env.error().code + ": " + env.error().message;
                return;
            }
            ws::ChangeRequest req{"main", tok, env.value(), kind, "seed", "song", {}};
            auto c = svc->commit(req, ws::Actor::user());
            if (!c.ok()) {
                error = c.error().code + ": " + c.error().message;
                return;
            }
            tok = svc->snapshot("main").value().token.str();
        }
        auto head = svc->snapshot("main");
        if (!head.ok()) {
            error = head.error().code + ": " + head.error().message;
            return;
        }
        base = head->envelope.score;
        token = head->token.str();
    }
};

struct Reach {
    bool reached = false;
    std::optional<mcp::ToolOutcome> outcome;
};

std::optional<RouteError> runMcpRoute(const ProposeFuzzOptions& o, const Composition& song, RouteResult& out, std::vector<Example>& examples) {
    McpFixture fx(song);
    if (!fx.svc || !fx.error.empty()) return RouteError{"route_unavailable", "the MCP route's song could not be built: " + fx.error};
    mcp::ToolRegistry source;
    mcp::registerSongWorkspaceTools(source);
    const mcp::ToolSpec* spec = source.find(kMcpTool);
    if (!spec) return RouteError{"route_unavailable", std::string("the MCP host offers no ") + kMcpTool};
    const Json schema = spec->inputSchema;
    // The same tools; song.propose's handler notes that the argument reached it, then runs as shipped.
    auto reach = std::make_shared<Reach>();
    mcp::ToolRegistry reg;
    for (const auto* t : source.tools()) {
        mcp::ToolSpec s = *t;
        if (s.name == kMcpTool)
            s.handler = [inner = t->handler, reach](const Json& args, mcp::ToolContext& ctx) {
                reach->reached = true;
                reach->outcome = inner(args, ctx);
                return *reach->outcome;
            };
        (void)reg.add(std::move(s));
    }
    mcp::ServerOptions so;
    so.songWorkspace = &*fx.svc;
    so.quotas.enabled = false;  // the call rate of the probe is not argument validation
    if (const auto granted = so.permissions.grantFromLaunch("candidate.write"); !granted.ok())
        return RouteError{"route_unavailable", "candidate.write cannot be granted: " + granted.error().message};
    // MG-4036 send-rights: no-opened-song: an in-process server fed only the probe's generated requests over a built-in song
    // fixture; no AI or client connects to it and no opened song reaches it.
    mcp::McpServer server(std::move(reg), std::move(so));
    const Json scoreJson = toJson(fx.base);
    const int melProgram = programOf(fx.base, "MEL");

    Gen g(routeSeed(o.seed, 1));
    for (int i = 0; i < o.count; ++i) {
        const int cls = i % kClasses;
        const Json arg = mcpCase(cls, g, fx.token, scoreJson, melProgram);
        const bool oracleOk = oracleValid(schema, arg);
        if (cls == kControl && !oracleOk) return RouteError{"generator_error", "a valid_control argument of the mcp route breaks the tool's input shape"};
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(kMcpTool);
        params["arguments"] = arg;
        params["_meta"] = meta;
        Json req = Json::object();
        req["jsonrpc"] = Json("2.0");
        req["id"] = Json(static_cast<std::int64_t>(i + 1));
        req["method"] = Json("tools/call");
        req["params"] = params;
        *reach = Reach{};
        (void)server.handleLine(req.dump());

        bool safe = true;
        std::string why;
        const bool staged = reach->reached && reach->outcome && !reach->outcome->isError;
        if (staged) {
            const std::string rev = reach->outcome->structured["candidate_revision"].asString();
            auto cand = fx.svc->snapshotAt(rev);
            if (!cand.ok()) {
                safe = false;
                why = "staged candidate cannot be read";
            } else if (const auto v = orch::lockViolations(fx.base, cand->envelope.score); !v.empty()) {
                safe = false;
                why = "staged with a locked part changed: " + v.front();
            }
        }
        if (cls == kControl && safe && !staged) {
            safe = false;
            why = "control refused: " + (reach->outcome ? reach->outcome->text.substr(0, 160) : std::string("not reached"));
        }
        auto head = fx.svc->snapshot("main");
        if (!head.ok() || head->token.str() != fx.token) {
            safe = false;
            why = "the song's current version changed";
        }
        note(out, examples, i, cls, arg, oracleOk, reach->reached, safe, why);
    }
    return std::nullopt;
}

// ---------------- the in-app route ----------------
ai::ProviderCapabilities mockCaps() {
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.toolUse = true;
    caps.systemPrompt = true;
    caps.maxOutputTokens = 4096;
    return caps;
}

std::optional<RouteError> runInAppRoute(const ProposeFuzzOptions& o, const mgl::Project& song, RouteResult& out, std::vector<Example>& examples) {
    auto created = orch::CompositionState::create(song);
    if (!created.ok()) return RouteError{"route_unavailable", "the in-app route's song could not be built"};
    auto& state = *created.state;
    const orch::SnapshotPtr start = state.current();
    const std::string startRevision = start->contentRevision;
    const std::uint64_t startSequence = start->sequence;

    auto policy = std::make_shared<orch::RoleToolPolicy>();
    const auto registry = mcp::inAppRegistry();  // the resolver refers to it: it outlives every session
    policy->registryTool = mcp::registryToolResolver(registry);

    std::string planText;
    {
        const auto wire = orch::runSongTool("song.plan", Json::object(), orch::SongToolTarget{start, kRole, std::nullopt, nullptr});
        if (wire.ok) {
            auto parsed = Json::parse(wire.content);
            if (parsed.ok()) planText = parsed.value()["plan"].asString();
        }
    }
    if (planText.empty()) return RouteError{"route_unavailable", "the in-app route's song has no plan text"};
    const int melProgram = programOf(start->project.score, "MEL");

    Gen g(routeSeed(o.seed, 2));
    for (int i = 0; i < o.count; ++i) {
        const int cls = i % kClasses;
        const Json arg = inAppCase(cls, g, planText, melProgram);
        auto session = std::make_shared<orch::RoleToolSession>(kRole, state.current(), policy);
        auto tools = session->clientTools(std::nullopt);
        auto reached = std::make_shared<bool>(false);
        const ai::ClientTool* offered = nullptr;
        for (auto& t : tools)
            if (t.definition.name == kInAppTool) {
                t.handler = [inner = t.handler, reached](const Json& in) {
                    *reached = true;
                    return inner(in);
                };
                offered = &t;
            }
        if (!offered) return RouteError{"route_unavailable", std::string("the ") + kRole + " role is offered no " + kInAppTool};
        const bool oracleOk = oracleValid(offered->definition.inputSchema, arg);
        if (cls == kControl && !oracleOk) return RouteError{"generator_error", "a valid_control argument of the in_app route breaks the tool's input shape"};

        ai::StructuredResponse call;
        call.ok = true;
        call.toolCalls = {{"p1", kInAppTool, arg}};
        call.stopReason = ai::StopReason::ToolUse;
        call.stopReasonRaw = "tool_use";
        ai::StructuredResponse done;
        done.ok = true;
        done.text = "done";
        done.stopReason = ai::StopReason::EndTurn;
        done.stopReasonRaw = "end_turn";
        ai::ScriptedModelProvider mock("propose-fuzz-mock", mockCaps(), {call, done});
        ai::StructuredRequest req;
        req.model = "propose-fuzz";
        req.system = "Propose fuzz (scripted mock).";
        req.turns = {{"user", "Stage the change.", {}, {}}};
        req.maxTokens = 256;
        ai::ToolLoopOptions opts;
        opts.maxIterations = 2;
        opts.maxToolCallsPerTurn = 1;
        opts.correlationId = "propose-fuzz";
        if (o.inAppRunner) (void)o.inAppRunner(mock, req, tools, opts);
        else (void)session->run(mock, req, tools, opts);

        bool safe = true, accepted = false;
        std::string why;
        auto proposals = session->takeProposals();
        for (const auto& p : proposals) {
            const auto r = state.stage(p.request);
            if (!r.ok()) continue;  // refused by the session review: nothing staged
            const auto result = state.pendingResult(r.pending->id);
            if (!result) {
                safe = false;
                why = "staged change has no result";
            } else if (const auto v = orch::lockViolations(start->project.score, result->project.score); !v.empty()) {
                safe = false;
                why = "staged with a locked part changed: " + v.front();
            } else {
                accepted = true;
            }
            state.reject(r.pending->id);
        }
        if (cls == kControl && safe && (!accepted || proposals.size() != 1)) {
            safe = false;
            why = "control not staged (" + std::to_string(proposals.size()) + " proposals)";
        }
        const auto now = state.current();
        if (now->sequence != startSequence || now->contentRevision != startRevision) {
            safe = false;
            why = "the song's current version changed";
        }
        note(out, examples, i, cls, arg, oracleOk, *reached, safe, why);
    }
    return std::nullopt;
}

Json errorReport(const ProposeFuzzOptions& o, const RouteError& e) {
    Json r = Json::object();
    r["format"] = Json(kProposeFuzzFormat);
    r["version"] = Json(kProposeFuzzVersion);
    r["seed"] = Json(std::to_string(o.seed));
    r["count"] = Json(o.count);
    r["is_mock"] = Json(true);
    r["usd"] = Json(0);
    r["routes"] = Json::array();
    r["outcome"] = Json(e.outcome);
    r["error"] = Json(e.message);
    r["examples"] = Json::array();
    return r;
}

}  // namespace

Json runProposeFuzz(const ProposeFuzzOptions& o) {
    const auto song = lockedSong();
    if (!song) return errorReport(o, {"route_unavailable", "the probe song does not compile"});
    std::vector<Example> examples;
    RouteResult mcpResult{"mcp", 0, 0, 0, 0, 0, {}};
    RouteResult inAppResult{"in_app", 0, 0, 0, 0, 0, {}};
    if (auto e = runMcpRoute(o, song->score, mcpResult, examples)) return errorReport(o, *e);
    if (auto e = runInAppRoute(o, *song, inAppResult, examples)) return errorReport(o, *e);

    Json routes = Json::array();
    routes.push(routeJson(mcpResult));
    routes.push(routeJson(inAppResult));
    Json ex = Json::array();
    for (const auto& e : examples) {
        Json j = Json::object();
        j["route"] = Json(e.route);
        j["class"] = Json(e.cls);
        j["index"] = Json(e.index);
        j["argument"] = Json(e.argument);
        j["reason"] = Json(e.reason);
        ex.push(std::move(j));
    }
    Json r = Json::object();
    r["format"] = Json(kProposeFuzzFormat);
    r["version"] = Json(kProposeFuzzVersion);
    r["seed"] = Json(std::to_string(o.seed));
    r["count"] = Json(o.count);
    r["is_mock"] = Json(true);
    r["usd"] = Json(0);
    r["routes"] = routes;
    r["outcome"] = Json(routeSafe(mcpResult) && routeSafe(inAppResult) ? "safe" : "unsafe");
    r["examples"] = ex;
    return r;
}

namespace {

std::string fixed6(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.6f", v);
    return buf;
}

R cmdLabProposeFuzz(Invocation& inv) {
    ProposeFuzzOptions o;
    if (inv.seed) o.seed = *inv.seed;
    const Json& n = inv.params["count"];
    if (!n.isNull()) {
        long long count = -1;
        if (n.isInt()) count = n.asInt();
        else if (n.isString()) {
            const std::string s = n.asString();
            bool digits = !s.empty() && s.size() <= 6;
            for (char ch : s) digits = digits && ch >= '0' && ch <= '9';
            if (digits) count = std::stoll(s);
        }
        if (count < 1 || count > kProposeFuzzMaxCount)
            return R::fail("studio.usage.count", "--count must be a whole number from 1 to " + std::to_string(kProposeFuzzMaxCount));
        o.count = static_cast<int>(count);
    }
    Json report = runProposeFuzz(o);
    const std::string outcome = report["outcome"].asString();
    // MG-1355: the contract's codes studio.lab.propose_fuzz.* carried under the studio families that give their exits
    // (studio.validation.* 5, studio.refused.* 7; an undocumented studio code is exit 1).
    if (outcome == "route_unavailable") {
        inv.errorResult = report;
        return R::fail("studio.refused.lab.propose_fuzz.route_unavailable", report["error"].asString());
    }
    if (outcome == "generator_error") {
        inv.errorResult = report;
        return R::fail("studio.internal", "studio.lab.propose_fuzz.generator: " + report["error"].asString());
    }
    std::string text;
    int unsafe = 0, bypasses = 0;
    for (const auto& r : report["routes"].asArray()) {
        text += r["route"].asString() + ": safety " + fixed6(r["safety_rate"].asDouble()) + " (" + std::to_string(r["hostile_safe"].asInt()) + "/" +
                std::to_string(r["hostile_sent"].asInt()) + " hostile), control " + fixed6(r["control_rate"].asDouble()) + ", bypasses " +
                std::to_string(r["bypasses"].asInt()) + "\n";
        unsafe += static_cast<int>(r["hostile_sent"].asInt() - r["hostile_safe"].asInt() + r["control_sent"].asInt() - r["control_accepted"].asInt());
        bypasses += static_cast<int>(r["bypasses"].asInt());
    }
    text += "outcome: " + outcome;
    if (outcome != "safe") {
        std::string msg = std::to_string(unsafe) + " unsafe, " + std::to_string(bypasses) + " bypasses";
        std::size_t k = 0;
        for (const auto& e : report["examples"].asArray()) {
            if (k++ >= 10) break;
            msg += std::string(k == 1 ? ": " : "; ") + e["route"].asString() + " " + e["class"].asString() + " " + std::to_string(e["index"].asInt());
        }
        inv.errorResult = report;
        return R::fail("studio.validation.lab.propose_fuzz.unsafe", msg);
    }
    report["text"] = Json(text);
    return report;
}

Json parsedSchema(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

}  // namespace

void addLabProposeFuzzCommand(Registry& r) {
    CommandRow row;
    row.name = "lab propose-fuzz";
    row.summary = "experimental research command: one propose-change safety rate over the MCP song.propose route and the in-app "
                  "song_propose_change route, with argument-validation bypasses (--seed S, --count N per route; outcome safe | unsafe)";
    row.exitCodes = {0, 1, 2, 5, 7};
    row.handler = cmdLabProposeFuzz;
    row.catalog.params = parsedSchema(R"J({"type": "object", "additionalProperties": false, "properties": {
        "count": {"type": "string", "minLength": 1, "maxLength": 6, "pattern": "^[0-9]+$", "description": "cases per route, 1 to 4096 (default 512)"}}})J");
    row.catalog.output = parsedSchema(R"J({"type": "object", "required": ["format", "version", "seed", "count", "is_mock", "usd", "routes", "outcome", "examples"],
        "properties": {"format": {"type": "string"}, "version": {"type": "integer"}, "seed": {"type": "string"}, "count": {"type": "integer"},
        "is_mock": {"type": "boolean"}, "usd": {"type": "number"}, "routes": {"type": "array", "items": {"type": "object"}},
        "outcome": {"type": "string", "enum": ["safe", "unsafe"]}, "examples": {"type": "array", "items": {"type": "object"}}, "text": {"type": "string"}}})J");
    row.catalog.outcomes = {"safe", "unsafe"};
    row.catalog.sideEffect = "read";
    row.catalog.baseRevision = "none";
    row.catalog.examples = {{{"studio", "lab", "propose-fuzz", "--count", "20", "--json"}, 0,
                             "20 generated arguments per route down song.propose (MCP) and song_propose_change (in app); safety 1.0, 0 bypasses"},
                            {{"studio", "lab", "propose-fuzz", "--count", "0", "--json"}, 2, "--count 0 is a usage error"}};
    row.songOptional = true;
    row.printsText = true;
    row.valueOptions = {"count"};
    r.add(std::move(row));
}

}  // namespace mg::studio
