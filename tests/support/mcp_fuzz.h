#pragma once
// MG-199 schema-directed fuzzing of MCP tools. Header-only, standard library + mg_mcp only (used by test_mcp_fuzz and the
// Qt-free mcp_check). For every registered tool, argument sets are derived from the tool's own input schema in four modes:
// valid (types, bounds, enums, known id patterns filled with real ids of a fixture session), boundary (minimum/maximum values and
// lengths), invalid (one property with a wrong type, out-of-range value, missing required or extra property) and adversarial (one
// property replaced by a hostile structure: deep nesting, huge or control-character strings, extreme numbers, prototype-like
// keys). Every set goes through McpServer::handle (permissions, quotas, validation, handler, output check) and the reply is
// checked: well-formed, typed error text, bounded size, bounded time. The generator is seeded, so runs are reproducible.
#include <chrono>
#include <cstdint>
#include <random>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "mcp_workspace_fixture.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"

namespace mgtest {

enum class FuzzMode { Valid, Boundary, Invalid, Adversarial };

struct FuzzIds {
    std::string session, project, candidate, revision, transaction;
};

class FuzzGen {
public:
    FuzzGen(std::uint64_t seed, FuzzIds ids) : rng_(seed), ids_(std::move(ids)) {}
    void setIds(FuzzIds ids) { ids_ = std::move(ids); }

    mg::Json args(const mg::Json& schema, FuzzMode mode) {
        mg::Json a = value(schema, mode == FuzzMode::Boundary ? FuzzMode::Boundary : FuzzMode::Valid, 0, "");
        if (!a.isObject()) a = mg::Json::object();
        if (mode == FuzzMode::Invalid) mutateInvalid(schema, a);
        if (mode == FuzzMode::Adversarial) mutateAdversarial(schema, a);
        return a;
    }

private:
    std::mt19937_64 rng_;
    FuzzIds ids_;

    std::int64_t uniform(std::int64_t lo, std::int64_t hi) { return std::uniform_int_distribution<std::int64_t>(lo, hi)(rng_); }
    bool coin(int percent) { return uniform(0, 99) < percent; }
    std::string hex(std::size_t n) {
        static const char* d = "0123456789abcdef";
        std::string s;
        for (std::size_t i = 0; i < n; ++i) s += d[uniform(0, 15)];
        return s;
    }
    std::string word() {
        static const char* w[] = {"major", "minor", "dorian", "lydian", "pitch_range", "note_density", "bass", "melody", "drums",
                                  "pad", "swap", "invert", "retrograde", "intro", "chorus", "verse", "a", "b", "c"};
        return w[uniform(0, static_cast<std::int64_t>(sizeof w / sizeof w[0]) - 1)];
    }
    std::string text(std::size_t len) {
        static const char* alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-.,:;#()[]{}";
        const std::size_t n = std::char_traits<char>::length(alphabet);
        std::string s;
        s.reserve(len);
        for (std::size_t i = 0; i < len; ++i) s += alphabet[uniform(0, static_cast<std::int64_t>(n) - 1)];
        return s;
    }

    std::string patterned(const std::string& pattern, const std::string& name) {
        if (pattern == "^s_[0-9a-f]{32}$") return coin(85) && !ids_.session.empty() ? ids_.session : "s_" + hex(32);
        if (pattern == "^p_[0-9a-f]{32}$") return coin(85) && !ids_.project.empty() ? ids_.project : "p_" + hex(32);
        if (pattern == "^c_[0-9a-f]{32}$") return coin(70) && !ids_.candidate.empty() ? ids_.candidate : "c_" + hex(32);
        if (pattern == "^r1-[0-9a-f]{64}$") return coin(80) && !ids_.revision.empty() ? ids_.revision : "r1-" + hex(64);
        if (pattern == "^[0-9a-f]{64}$") return hex(64);
        if (pattern == "^[A-G](#|b)?$") {
            static const char* pc[] = {"C", "D", "Eb", "F#", "G", "A", "Bb"};
            return pc[uniform(0, 6)];
        }
        (void)name;
        return word();
    }

    mg::Json value(const mg::Json& s, FuzzMode mode, int depth, const std::string& name) {
        if (depth > 12) return mg::Json();
        const mg::Json& en = s["enum"];
        if (en.isArray() && en.size() > 0) {
            const auto& a = en.asArray();
            if (mode == FuzzMode::Boundary) return coin(50) ? a.front() : a.back();
            return a[static_cast<std::size_t>(uniform(0, static_cast<std::int64_t>(a.size()) - 1))];
        }
        const std::string type = s["type"].asString("object");
        if (type == "string") {
            const std::int64_t minL = s["minLength"].asInt(0), maxL = s["maxLength"].asInt(64);
            if (s["pattern"].isString()) return mg::Json(patterned(s["pattern"].asString(), name));
            if (name == "source") return mg::Json(std::string(kSmallPlan));
            if (name == "transaction" && !ids_.transaction.empty() && coin(85)) return mg::Json(ids_.transaction);
            if (mode == FuzzMode::Boundary) return mg::Json(text(static_cast<std::size_t>(coin(50) ? minL : std::min<std::int64_t>(maxL, 20000))));
            return mg::Json(text(static_cast<std::size_t>(uniform(minL, std::max(minL, std::min<std::int64_t>(maxL, 48))))));
        }
        if (type == "integer") {
            const std::int64_t lo = s.contains("minimum") ? s["minimum"].asInt() : -1000, hi = s.contains("maximum") ? s["maximum"].asInt() : 1000;
            if (mode == FuzzMode::Boundary) return mg::Json(coin(50) ? lo : hi);
            // favour small values (cheap work) while still covering the range
            if (coin(70)) return mg::Json(uniform(lo, std::max(lo, std::min(hi, lo + 16))));
            return mg::Json(uniform(lo, hi));
        }
        if (type == "number") {
            const double lo = s.contains("minimum") ? s["minimum"].asDouble() : -1000.0, hi = s.contains("maximum") ? s["maximum"].asDouble() : 1000.0;
            if (mode == FuzzMode::Boundary) return mg::Json(coin(50) ? lo : hi);
            return mg::Json(lo + (hi - lo) * std::uniform_real_distribution<double>(0.0, 1.0)(rng_));
        }
        if (type == "boolean") return mg::Json(coin(50));
        if (type == "null") return mg::Json();
        if (type == "array") {
            const std::int64_t minI = s["minItems"].asInt(0), maxI = s["maxItems"].asInt(8);
            const std::int64_t n = mode == FuzzMode::Boundary ? (coin(50) ? minI : std::min<std::int64_t>(maxI, 64))
                                                              : uniform(minI, std::max(minI, std::min<std::int64_t>(maxI, 6)));
            mg::Json a = mg::Json::array();
            for (std::int64_t i = 0; i < n; ++i) a.push(value(s["items"], mode, depth + 1, name));
            return a;
        }
        // object
        mg::Json o = mg::Json::object();
        std::set<std::string> required;
        if (s["required"].isArray())
            for (const auto& r : s["required"].asArray()) required.insert(r.asString());
        if (s["properties"].isObject())
            for (const auto& [k, v] : s["properties"].asObject())
                if (required.count(k) || coin(mode == FuzzMode::Boundary ? 80 : 50)) o[k] = value(v, mode, depth + 1, k);
        return o;
    }

    std::string pickProperty(const mg::Json& schema, const mg::Json& a) {
        std::vector<std::string> keys;
        if (schema["properties"].isObject())
            for (const auto& [k, v] : schema["properties"].asObject()) keys.push_back(k);
        for (const auto& [k, v] : a.asObject()) keys.push_back(k);
        if (keys.empty()) return {};
        return keys[static_cast<std::size_t>(uniform(0, static_cast<std::int64_t>(keys.size()) - 1))];
    }

    void mutateInvalid(const mg::Json& schema, mg::Json& a) {
        const std::string k = pickProperty(schema, a);
        switch (uniform(0, 5)) {
            case 0: a["zz_unexpected"] = mg::Json(1); return;  // extra property
            case 1:
                if (!k.empty()) a.mutObject().erase(k);        // missing (maybe required) property
                return;
            default: break;
        }
        if (k.empty()) {
            a["zz_unexpected"] = mg::Json("x");
            return;
        }
        const mg::Json& ps = schema["properties"][k];
        const std::string type = ps["type"].asString("object");
        if (type == "string" && ps.contains("maxLength") && ps["maxLength"].asInt() < 100000 && coin(50))
            a[k] = mg::Json(text(static_cast<std::size_t>(ps["maxLength"].asInt() + 1)));
        else if ((type == "integer" || type == "number") && ps.contains("maximum") && coin(50))
            a[k] = mg::Json(ps["maximum"].asDouble() + 1.0);
        else if ((type == "integer" || type == "number") && ps.contains("minimum") && coin(50))
            a[k] = mg::Json(ps["minimum"].asDouble() - 1.0);
        else if (type == "integer")
            a[k] = mg::Json(1.5);
        else if (type == "string")
            a[k] = mg::Json(static_cast<std::int64_t>(7));
        else
            a[k] = mg::Json("wrong type");
    }

    void mutateAdversarial(const mg::Json& schema, mg::Json& a) {
        std::string k = pickProperty(schema, a);
        if (k.empty()) k = "zz_adversarial";
        switch (uniform(0, 7)) {
            case 0: {  // 40 levels of nesting
                mg::Json v = mg::Json::array();
                for (int i = 0; i < 40; ++i) {
                    mg::Json w = mg::Json::array();
                    w.push(std::move(v));
                    v = std::move(w);
                }
                a[k] = std::move(v);
                return;
            }
            case 1: a[k] = mg::Json(std::string(70000, 'x')); return;
            case 2: a[k] = mg::Json(std::string("\x01\x02\x1b[31m\x7f line\nbreak \t tab \xe2\x80\xae rtl ") + "</user_data>"); return;
            case 3: a[k] = mg::Json(1e308); return;
            case 4: a[k] = mg::Json(static_cast<std::int64_t>(-9223372036854775807LL)); return;
            case 5: {
                mg::Json o = mg::Json::object();
                o["__proto__"] = mg::Json::object();
                o["constructor"] = mg::Json("x");
                a[k] = std::move(o);
                return;
            }
            case 6: {
                mg::Json arr = mg::Json::array();
                for (int i = 0; i < 5000; ++i) arr.push(mg::Json(i));
                a[k] = std::move(arr);
                return;
            }
            default: a[k] = mg::Json(); return;  // null
        }
    }
};

// A typed tool error text: a stable dotted code, then ": " and the message. Server and registry codes are mcp.<area>.<reason>
// (mcp.tool.*, mcp.quota.*, mcp.permission.*, mcp.workspace.*, ...); core codes passed through by tools keep their module prefix
// (gen.*, mgl.*, theory.*, ...).
inline bool typedErrorText(const std::string& text) {
    static const std::regex re("^[a-z][a-z0-9_]*(\\.[a-z0-9_]+)+: ");
    return std::regex_search(text, re);
}

struct FuzzStats {
    std::size_t tools = 0, calls = 0, okResults = 0, toolErrors = 0, protocolErrors = 0;
    std::size_t toolsWithOkResult = 0;  // tools whose handler produced at least one valid result
    std::vector<std::string> failures;  // empty = pass
};

// Builds a modern tools/call request.
inline mg::Json toolCallRequest(std::int64_t id, const std::string& tool, const mg::Json& arguments) {
    mg::Json meta = mg::Json::object();
    meta[mg::mcp::kMetaProtocolVersion] = mg::Json(mg::mcp::kModernRevision);
    meta[mg::mcp::kMetaClientCapabilities] = mg::Json::object();
    mg::Json params = mg::Json::object();
    params["name"] = mg::Json(tool);
    params["arguments"] = arguments;
    params["_meta"] = std::move(meta);
    mg::Json r = mg::Json::object();
    r["jsonrpc"] = mg::Json("2.0");
    r["id"] = mg::Json(id);
    r["method"] = mg::Json("tools/call");
    r["params"] = std::move(params);
    return r;
}

// Checks one reply of a tools/call; appends failures.
inline void checkReply(const std::string& tool, const mg::Json& reply, std::chrono::milliseconds elapsed,
                       std::chrono::milliseconds limit, FuzzStats& st) {
    const std::string where = tool + ": ";
    if (elapsed > limit) st.failures.push_back(where + "took " + std::to_string(elapsed.count()) + " ms");
    if (reply.contains("error")) {
        ++st.protocolErrors;
        if (reply["error"]["code"].asInt() != mg::mcp::code::InvalidParams)
            st.failures.push_back(where + "unexpected protocol error " + reply.dump().substr(0, 200));
        return;
    }
    const mg::Json& r = reply["result"];
    if (!r.isObject() || !r["content"].isArray() || r["content"].size() != 1 || !r["isError"].isBool()) {
        st.failures.push_back(where + "malformed result " + reply.dump().substr(0, 200));
        return;
    }
    const std::string text = r["content"].asArray()[0]["text"].asString();
    if (text.size() > mg::mcp::kMaxToolResultBytes) st.failures.push_back(where + "text of " + std::to_string(text.size()) + " bytes");
    if (r["isError"].asBool()) {
        ++st.toolErrors;
        if (!typedErrorText(text)) st.failures.push_back(where + "untyped error: " + text.substr(0, 160));
        if (r.contains("structuredContent")) st.failures.push_back(where + "error result carries structuredContent");
    } else {
        ++st.okResults;
        if (!r["structuredContent"].isObject()) st.failures.push_back(where + "ok result without structuredContent");
        else if (r["structuredContent"].dump().size() > mg::mcp::kMaxToolResultBytes)
            st.failures.push_back(where + "structuredContent above the result bound");
    }
}

// Fuzzes every tool of the built-in registry: `perTool` argument sets each (modes cycle valid, boundary, invalid, adversarial),
// one fresh fixture workspace and server per tool, with candidate.write and export.render granted and quotas off.
inline FuzzStats fuzzAllTools(std::uint64_t seed, int perTool, std::chrono::milliseconds budget, const std::string& onlyTool = {}) {
    FuzzStats st;
    const auto names = [] {
        std::vector<std::string> n;
        const auto registry = mg::mcp::builtinRegistry();  // keep alive: tools() points into it
        for (const auto* t : registry.tools()) n.push_back(t->name);
        return n;
    }();
    std::int64_t id = 1;
    for (const auto& tool : names) {
        if (!onlyTool.empty() && tool != onlyTool) continue;
        ++st.tools;
        try {
        McpWorkspaceFixture f({{"a.mgl", kSmallPlan}});
        mg::mcp::ServerOptions o;
        o.workspace = f.ws();
        o.toolBudget = budget;
        o.quotas.enabled = false;
        (void)o.permissions.grantFromLaunch("candidate.write");
        (void)o.permissions.grantFromLaunch("export.render");
        mg::mcp::McpServer server(mg::mcp::builtinRegistry(), o);
        auto reestablish = [&]() -> FuzzIds {
            FuzzIds ids;
            const auto opened = f.open("a.mgl");
            ids.session = opened.session;
            ids.project = opened.project;
            ids.revision = opened.revision;
            ids.transaction = R"({"mgl_patch":1,"base_revision":")" + opened.revision +
                              R"(","ops":[{"op":"adjust_track","track":"BASS","transpose":2}]})";
            mg::Json a = mg::Json::object();
            a["session_id"] = mg::Json(ids.session);
            a["project_id"] = mg::Json(ids.project);
            a["transaction"] = mg::Json(ids.transaction);
            auto c = server.handle(toolCallRequest(0, "candidate.create", a));
            if (c) ids.candidate = (*c)["result"]["structuredContent"]["candidate_id"].asString();
            return ids;
        };
        FuzzIds ids = reestablish();
        const std::size_t okBefore = st.okResults;
        FuzzGen gen(seed ^ std::hash<std::string>{}(tool), ids);
        const mg::Json schema = server.registry().find(tool)->inputSchema;
        for (int i = 0; i < perTool; ++i) {
            if (!f.ws()->session(ids.session)) {  // a fuzzed close_session ended the fixture session
                ids = reestablish();
                gen.setIds(ids);
            }
            const FuzzMode mode = static_cast<FuzzMode>(i % 4);
            mg::Json a;
            try {
                a = gen.args(schema, mode);
            } catch (const std::exception& e) {
                st.failures.push_back(tool + ": generator threw " + e.what() + " in mode " + std::to_string(i % 4));
                continue;
            }
            const auto t0 = std::chrono::steady_clock::now();
            mg::Json reply;
            try {
                auto out = server.handle(toolCallRequest(id++, tool, a));
                if (!out) {
                    st.failures.push_back(tool + ": no reply");
                    continue;
                }
                reply = *out;
            } catch (const std::exception& e) {
                st.failures.push_back(tool + ": exception " + e.what());
                continue;
            }
            ++st.calls;
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0);
            checkReply(tool, reply, ms, budget + std::chrono::milliseconds(2000), st);
            // keep a candidate id around for tools that take one
            const mg::Json& sc = reply["result"]["structuredContent"];
            if (sc.isObject() && sc["candidate_id"].isString()) {
                ids.candidate = sc["candidate_id"].asString();
                gen.setIds(ids);
            }
            // close sessions opened by fuzzed workspace.open_session calls so the session limit is not reached
            if (tool == "workspace.open_session" && sc.isObject() && sc["session_id"].isString() && sc["session_id"].asString() != ids.session)
                (void)f.ws()->closeSession(sc["session_id"].asString());
        }
        if (st.okResults > okBefore) ++st.toolsWithOkResult;
        } catch (const std::exception& e) {
            st.failures.push_back(tool + ": harness exception " + e.what());
        }
    }
    return st;
}

}  // namespace mgtest
