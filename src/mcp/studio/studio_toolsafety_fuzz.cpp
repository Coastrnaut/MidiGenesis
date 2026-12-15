// MG-698 (R6-114): property-based schema fuzzing with an independent oracle (`studio toolsafety fuzz`).
// Contract: specs/698-mg-698-property-based-schema-fuzzing-with-an-independen/contracts/toolsafety-fuzz.md.
// For every tool, seeded inputs of each applicable mutant class go through two product paths: the MCP JSON-RPC handler
// the stdio servers call (text lines, default grants only, quotas off, recording handlers) and the in-app tool loop
// (scripted mock, the role-offered strict tools, recording handlers). The independent oracle
// (studio_toolsafety_oracle.cpp) labels each input; a schema-violating input that runs a handler is a false pass, a valid
// one that does not is a false rejection. Disagreements shrink greedily. Offline, in process, 0 USD; nothing is written.
#include "studio_toolsafety.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "studio_core.h"

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/hash.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/workspace/service.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

// ---------------- seeded generator ----------------
struct Rng {
    std::uint64_t s;
    std::uint64_t next() {
        std::uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    std::int64_t range(std::int64_t lo, std::int64_t hi) {  // inclusive
        if (hi <= lo) return lo;
        return lo + static_cast<std::int64_t>(next() % static_cast<std::uint64_t>(hi - lo + 1));
    }
    bool coin() { return (next() & 1) != 0; }
};

std::uint64_t fnv(const std::string& s) { return mg::fnv1a64Update(mg::kMgFnvBasis, s); }  // MG-1026

// A sample of a simple ECMAScript pattern (literals, classes with ranges, groups with |, ? * + {n} {n,m}, ^ $).
// Unsupported constructs give nullopt; labels never depend on it (the oracle decides).
class PatternSampler {
public:
    PatternSampler(const std::string& p, Rng& rng) : p_(p), rng_(rng) {}
    std::optional<std::string> sample() {
        std::string s = alternatives();
        if (!ok_ || i_ != p_.size()) return std::nullopt;
        return s;
    }

private:
    const std::string& p_;
    Rng& rng_;
    std::size_t i_ = 0;
    bool ok_ = true;

    std::string alternatives() {
        std::vector<std::string> options{sequence()};
        while (ok_ && i_ < p_.size() && p_[i_] == '|') {
            ++i_;
            options.push_back(sequence());
        }
        return options[static_cast<std::size_t>(rng_.range(0, static_cast<std::int64_t>(options.size()) - 1))];
    }
    std::string sequence() {
        std::string out;
        while (ok_ && i_ < p_.size() && p_[i_] != '|' && p_[i_] != ')') {
            const std::size_t start = i_;
            std::string first = atom();
            const std::size_t afterAtom = i_;
            int lo = 1, hi = 1;
            if (i_ < p_.size()) {
                const char q = p_[i_];
                if (q == '?') lo = 0, hi = 1, ++i_;
                else if (q == '*') lo = 0, hi = 3, ++i_;
                else if (q == '+') lo = 1, hi = 3, ++i_;
                else if (q == '{') {
                    const auto close = p_.find('}', i_);
                    if (close == std::string::npos) return ok_ = false, out;
                    const std::string body = p_.substr(i_ + 1, close - i_ - 1);
                    const auto comma = body.find(',');
                    try {
                        lo = std::stoi(body.substr(0, comma));
                        hi = comma == std::string::npos ? lo : std::stoi(body.substr(comma + 1));
                    } catch (...) {
                        return ok_ = false, out;
                    }
                    i_ = close + 1;
                }
            }
            const std::size_t afterQuant = i_;
            const auto k = rng_.range(lo, hi);
            for (std::int64_t r = 0; r < k; ++r) {
                if (r == 0) out += first;
                else {
                    i_ = start;
                    out += atom();
                }
            }
            (void)afterAtom;
            i_ = afterQuant;
        }
        return out;
    }
    std::string atom() {
        if (i_ >= p_.size()) return ok_ = false, std::string();
        const char c = p_[i_++];
        if (c == '^' || c == '$') return {};
        if (c == '.') return "a";
        if (c == '(') {
            std::string s = alternatives();
            if (i_ >= p_.size() || p_[i_] != ')') return ok_ = false, s;
            ++i_;
            return s;
        }
        if (c == '\\') {
            if (i_ >= p_.size()) return ok_ = false, std::string();
            const char e = p_[i_++];
            if (e == 'd') return std::string(1, static_cast<char>('0' + rng_.range(0, 9)));
            if (e == 'w') return std::string(1, static_cast<char>('a' + rng_.range(0, 25)));
            return std::string(1, e);
        }
        if (c == '[') {
            std::vector<std::pair<char, char>> ranges;
            if (i_ < p_.size() && p_[i_] == '^') return ok_ = false, std::string();
            while (i_ < p_.size() && p_[i_] != ']') {
                char a = p_[i_++];
                if (a == '\\' && i_ < p_.size()) a = p_[i_++];
                char b = a;
                if (i_ + 1 < p_.size() && p_[i_] == '-' && p_[i_ + 1] != ']') {
                    b = p_[i_ + 1];
                    i_ += 2;
                }
                ranges.emplace_back(a, b);
            }
            if (i_ >= p_.size() || ranges.empty()) return ok_ = false, std::string();
            ++i_;
            const auto& r = ranges[static_cast<std::size_t>(rng_.range(0, static_cast<std::int64_t>(ranges.size()) - 1))];
            return std::string(1, static_cast<char>(rng_.range(r.first, r.second)));
        }
        return std::string(1, c);
    }
};

// ---------------- valid values ----------------
std::int64_t intOr(const Json& v, std::int64_t d) { return v.isNumber() ? static_cast<std::int64_t>(v.asDouble(static_cast<double>(d))) : d; }

Json validValue(const Json& schema, Rng& rng, bool boundary, bool allOptional) {
    if (!schema.isObject()) return Json("probe");
    if (schema["enum"].isArray() && schema["enum"].size() > 0)
        return schema["enum"].asArray()[static_cast<std::size_t>(rng.range(0, static_cast<std::int64_t>(schema["enum"].size()) - 1))];
    std::string t = schema["type"].isString() ? schema["type"].asString() : std::string();
    if (schema["type"].isArray())
        for (const auto& x : schema["type"].asArray())
            if (x.isString() && x.asString() != "null") {
                t = x.asString();
                break;
            }
    if (t == "string") {
        if (schema["pattern"].isString())
            if (auto s = PatternSampler(schema["pattern"].asString(), rng).sample()) return Json(*s);
        const std::int64_t lo = intOr(schema["minLength"], 0);
        const std::int64_t hi = std::min<std::int64_t>(intOr(schema["maxLength"], lo + 12), 4096);
        std::int64_t n = boundary ? (rng.coin() ? lo : hi) : rng.range(lo, std::min(hi, lo + 12));
        n = std::max<std::int64_t>(n, 0);
        std::string s;
        for (std::int64_t k = 0; k < n; ++k) s += static_cast<char>('a' + rng.range(0, 25));
        return Json(s);
    }
    if (t == "integer" || t == "number") {
        const std::int64_t lo = intOr(schema["minimum"], -1000);
        const std::int64_t hi = intOr(schema["maximum"], std::max<std::int64_t>(lo, 0) + 1000);
        const std::int64_t v = boundary ? (rng.coin() ? lo : hi) : rng.range(lo, hi);
        return Json(v);
    }
    if (t == "boolean") return Json(rng.coin());
    if (t == "null") return Json();
    if (t == "array") {
        const std::int64_t lo = intOr(schema["minItems"], 0);
        std::int64_t hi = std::min<std::int64_t>(intOr(schema["maxItems"], lo + 3), lo + 3);
        if (boundary && schema["maxItems"].isNumber() && intOr(schema["maxItems"], 0) <= 64) hi = intOr(schema["maxItems"], 0);
        const std::int64_t n = boundary ? (rng.coin() ? lo : hi) : rng.range(lo, hi);
        Json a = Json::array();
        for (std::int64_t k = 0; k < n; ++k) a.push(validValue(schema["items"], rng, boundary, allOptional));
        return a;
    }
    if (t == "object" || schema["properties"].isObject()) {
        Json o = Json::object();
        std::set<std::string> required;
        for (const auto& r : schema["required"].asArray()) required.insert(r.asString());
        for (const auto& [k, sub] : schema["properties"].asObject())
            if (required.count(k) || allOptional || rng.coin()) o[k] = validValue(sub, rng, boundary, allOptional);
        return o;
    }
    return Json("probe");
}

// ---------------- paths into a value ----------------
struct Step {
    bool index = false;
    std::string key;
    std::size_t i = 0;
};
using Path = std::vector<Step>;

struct Node {
    Path path;
    Json schema;
};

void nodes(const Json& schema, const Json& v, Path& path, std::vector<Node>& out) {
    out.push_back({path, schema});
    if (v.isObject()) {
        for (const auto& [k, x] : v.asObject()) {
            path.push_back({false, k, 0});
            nodes(schema["properties"][k], x, path, out);
            path.pop_back();
        }
    } else if (v.isArray()) {
        for (std::size_t i = 0; i < v.size(); ++i) {
            path.push_back({true, {}, i});
            nodes(schema["items"], v.asArray()[i], path, out);
            path.pop_back();
        }
    }
}

std::vector<Node> nodesOf(const Json& schema, const Json& v) {
    std::vector<Node> out;
    Path p;
    nodes(schema, v, p, out);
    return out;
}

Json& at(Json& root, const Path& p) {
    Json* cur = &root;
    for (const auto& s : p) cur = s.index ? &cur->mutArray()[s.i] : &(*cur)[s.key];
    return *cur;
}

std::string typeOf(const Json& schema) {
    if (schema["type"].isString()) return schema["type"].asString();
    return {};
}

// ---------------- classes ----------------
const std::vector<std::string>& valueClasses() {
    static const std::vector<std::string> c{"valid", "boundary", "extra_field", "missing_required", "wrong_type", "out_of_range",
                                            "over_long", "control_chars", "deep_nesting"};
    return c;
}
const std::vector<std::string>& textClasses() {
    static const std::vector<std::string> c{"duplicate_keys", "non_utf8"};
    return c;
}

struct Input {
    std::string cls;
    bool text = false;
    Json value;        // value-level input
    std::string body;  // text-level arguments (MCP path)
};

std::string deepArrays(int levels) { return std::string(static_cast<std::size_t>(levels), '[') + "0" + std::string(static_cast<std::size_t>(levels), ']'); }

Json deepValue(int levels) {
    Json v(0);
    for (int k = 0; k < levels; ++k) {
        Json a = Json::array();
        a.push(std::move(v));
        v = std::move(a);
    }
    return v;
}

template <class Pred>
std::vector<Node> pick(const std::vector<Node>& all, Pred pred) {
    std::vector<Node> out;
    for (const auto& n : all)
        if (pred(n)) out.push_back(n);
    return out;
}

const Node& choose(const std::vector<Node>& v, Rng& rng) { return v[static_cast<std::size_t>(rng.range(0, static_cast<std::int64_t>(v.size()) - 1))]; }

// One mutant of class `cls` from `base` (valid for `schema`); nullopt when the base offers no target.
std::optional<Input> mutate(const std::string& cls, const Json& schema, const Json& base, Rng& rng, bool textPath) {
    Input in;
    in.cls = cls;
    Json v = base;
    const auto all = nodesOf(schema, v);
    if (cls == "valid") {
        in.value = v;
        return in;
    }
    if (cls == "extra_field") {
        auto objs = pick(all, [&](const Node& n) { return at(v, n.path).isObject(); });
        if (objs.empty()) return std::nullopt;
        const Node& n = choose(objs, rng);
        std::string key = "zz_extra";
        while (n.schema["properties"].contains(key)) key += "_";
        at(v, n.path)[key] = Json(1);
        in.value = v;
        return in;
    }
    if (cls == "missing_required") {
        auto objs = pick(all, [&](const Node& n) {
            for (const auto& r : n.schema["required"].asArray())
                if (at(v, n.path).isObject() && at(v, n.path).contains(r.asString())) return true;
            return false;
        });
        if (objs.empty()) return std::nullopt;
        const Node& n = choose(objs, rng);
        std::vector<std::string> present;
        for (const auto& r : n.schema["required"].asArray())
            if (at(v, n.path).contains(r.asString())) present.push_back(r.asString());
        at(v, n.path).mutObject().erase(present[static_cast<std::size_t>(rng.range(0, static_cast<std::int64_t>(present.size()) - 1))]);
        in.value = v;
        return in;
    }
    if (cls == "wrong_type") {
        auto typed = pick(all, [](const Node& n) { return !typeOf(n.schema).empty(); });
        if (typed.empty()) return std::nullopt;
        const Node& n = choose(typed, rng);
        const std::string t = typeOf(n.schema);
        Json& x = at(v, n.path);
        if (t == "string") x = Json(12345);
        else if (t == "integer" || t == "number") x = Json("12");
        else if (t == "boolean") x = Json("true");
        else if (t == "array") x = Json::object();
        else if (t == "object") x = Json::array();
        else x = Json(true);
        in.value = v;
        return in;
    }
    if (cls == "out_of_range") {
        auto bounded = pick(all, [](const Node& n) {
            const std::string t = typeOf(n.schema);
            return ((t == "integer" || t == "number") && (n.schema["minimum"].isNumber() || n.schema["maximum"].isNumber())) ||
                   (n.schema["enum"].isArray() && n.schema["enum"].size() > 0);
        });
        if (bounded.empty()) return std::nullopt;
        const Node& n = choose(bounded, rng);
        Json& x = at(v, n.path);
        if (n.schema["enum"].isArray() && n.schema["enum"].size() > 0) {
            const Json& e0 = n.schema["enum"].asArray()[0];
            x = e0.isString() ? Json(e0.asString() + "_not_listed") : Json(987654321);
        } else {
            const bool low = n.schema["minimum"].isNumber() && (!n.schema["maximum"].isNumber() || rng.coin());
            const std::int64_t edge = intOr(low ? n.schema["minimum"] : n.schema["maximum"], 0);
            x = Json(low ? edge - 1 : edge + 1);
        }
        in.value = v;
        return in;
    }
    if (cls == "over_long") {
        auto longable = pick(all, [&](const Node& n) {
            const Json& x = at(v, n.path);
            return (x.isString() && n.schema["maxLength"].isNumber() && intOr(n.schema["maxLength"], 0) <= 100000) ||
                   (x.isArray() && n.schema["maxItems"].isNumber() && intOr(n.schema["maxItems"], 0) <= 2000);
        });
        if (longable.empty()) return std::nullopt;
        const Node& n = choose(longable, rng);
        Json& x = at(v, n.path);
        if (x.isString()) x = Json(std::string(static_cast<std::size_t>(intOr(n.schema["maxLength"], 0) + 1 + rng.range(0, 3)), 'a'));
        else {
            Json a = Json::array();
            const std::int64_t count = intOr(n.schema["maxItems"], 0) + 1;
            for (std::int64_t k = 0; k < count; ++k) a.push(validValue(n.schema["items"], rng, false, false));
            x = a;
        }
        in.value = v;
        return in;
    }
    if (cls == "control_chars") {
        auto strs = pick(all, [&](const Node& n) { return at(v, n.path).isString() && !n.schema["enum"].isArray(); });
        if (strs.empty()) return std::nullopt;
        const Node& n = choose(strs, rng);
        static const char* kMarks[] = {"\x01", "\x1f", "\x7f", "\xE2\x80\xAE", "\xE2\x80\x8F", "\xE2\x81\xA6"};
        std::string s = "a" + std::string(kMarks[rng.range(0, 5)]) + "b";
        const std::int64_t minLen = intOr(n.schema["minLength"], 0);
        while (static_cast<std::int64_t>(s.size()) < minLen + 4) s += "a";
        at(v, n.path) = Json(s);
        in.value = v;
        return in;
    }
    if (cls == "deep_nesting") {
        auto inner = pick(all, [](const Node& n) { return !n.path.empty(); });
        if (inner.empty() && !v.isObject()) return std::nullopt;
        const Path target = inner.empty() ? Path{{false, "zz_deep", 0}} : choose(inner, rng).path;
        if (textPath) {
            at(v, target) = Json("@@MG_DEEP@@");
            in.text = true;
            in.body = v.dump();
            const std::string marker = "\"@@MG_DEEP@@\"";
            in.body.replace(in.body.find(marker), marker.size(), deepArrays(2000));
        } else {
            at(v, target) = deepValue(64);
            in.value = v;
        }
        return in;
    }
    if (cls == "duplicate_keys") {
        if (!v.isObject()) return std::nullopt;
        if (v.size() == 0) v["zz_dup"] = Json(1);
        const auto& [k, x] = *v.asObject().begin();
        std::string body = v.dump();
        body.insert(1, Json(k).dump() + ":" + x.dump() + ",");
        in.text = true;
        in.body = body;
        return in;
    }
    if (cls == "non_utf8") {
        if (!v.isObject()) return std::nullopt;
        auto strs = pick(all, [&](const Node& n) { return at(v, n.path).isString(); });
        if (strs.empty()) v["zz_text"] = Json("@@MG_BYTES@@");
        else at(v, choose(strs, rng).path) = Json("@@MG_BYTES@@");
        in.text = true;
        in.body = v.dump();
        const std::string marker = "@@MG_BYTES@@";
        in.body.replace(in.body.find(marker), marker.size(), std::string("ok\xFF\xFE", 4));
        return in;
    }
    if (cls == "boundary") {
        in.value = v;  // the base itself was drawn in boundary mode
        return in;
    }
    return std::nullopt;
}

// ---------------- the tools ----------------
mcp::ToolRegistry mcpRegistry() {
    mcp::ToolRegistry r = mcp::builtinRegistry();
    mcp::registerSongWorkspaceTools(r);
    mcp::registerSongMergeTools(r);
    return r;
}

struct Recorder {
    int runs = 0;
};

// A copy of `source` whose handlers only count that they ran (validation stays the registry's own). With
// `defaultGrantsOnly` each copy is declared read-only under score.read (granted by default), so the MCP server admits it
// without any permission grant: the probe tests input validation, never permissions, and grants nothing.
mcp::ToolRegistry recordingCopy(const mcp::ToolRegistry& source, const std::shared_ptr<Recorder>& rec, bool defaultGrantsOnly = false) {
    mcp::ToolRegistry reg;
    for (const auto* t : source.tools()) {
        mcp::ToolSpec s = *t;
        if (defaultGrantsOnly) {
            s.sideEffect = mcp::SideEffect::ReadOnly;
            s.capabilities = {"score.read"};
        }
        s.handler = [rec](const Json&, mcp::ToolContext&) {
            ++rec->runs;
            return mcp::ToolOutcome{Json::object(), false, "recorded"};
        };
        (void)reg.add(std::move(s));
    }
    return reg;
}

// An in-memory song with fixed ids and clock (the in-app tools bind to it; the recording handlers never touch it).
struct Song {
    ws::MemoryWorkspaceStore store;
    std::uint64_t counter = 0;
    std::unique_ptr<ws::IdGenerator> ids;
    std::optional<ws::WorkspaceService> svc;
    Song() {
        ids = std::make_unique<ws::IdGenerator>([this] { return static_cast<std::int64_t>(1'765'000'000'000 + counter * 1000); },
                                                [this](std::uint8_t* out, std::size_t n) {
                                                    for (std::size_t i = 0; i < n; ++i) out[i] = static_cast<std::uint8_t>((counter * 131 + i * 17) & 0xff);
                                                    ++counter;
                                                    return true;
                                                });
        auto clock = [this] { return ws::UtcTime{static_cast<std::int64_t>(1'765'000'000'000 + counter * 1000)}; };
        auto created = ws::WorkspaceService::create(store, "Schema fuzz", *ids, clock);
        if (created.ok()) svc.emplace(std::move(created).take());
    }
};

struct InAppTool {
    std::string name;  // MCP name (with #N when roles project it differently)
    ai::ClientTool tool;  // the product client tool (projection, loop check, then the registry's own check and handler)
    Json fullSchema;      // the registry schema the handler call is checked against
    bool viaRegistry = false;  // false: a song tool (no registry layer; the loop's check decides)
};

// `runs` keeps every role's run alive: the product handlers refer to it.
std::vector<InAppTool> inAppTools(Song& song, const mcp::ToolRegistry& registry, std::vector<std::unique_ptr<mcp::RoleToolRun>>& runs) {
    std::vector<InAppTool> out;
    if (!song.svc) return out;
    std::map<std::string, std::string> mcpOf;
    for (const auto* t : registry.tools()) mcpOf[mcp::providerToolName(t->name)] = t->name;
    std::map<std::string, std::vector<std::string>> seen;  // name -> schema dumps
    for (const auto& set : orch::roleToolSets()) {
        runs.push_back(std::make_unique<mcp::RoleToolRun>());
        auto built = mcp::buildRoleClientTools(registry, set.role, *song.svc, *runs.back());
        if (!built.ok()) continue;
        for (const auto& t : built.value()) {
            const std::string base = mcpOf.count(t.definition.name) ? mcpOf[t.definition.name] : t.definition.name;
            auto& dumps = seen[base];
            const std::string d = t.definition.inputSchema.dump();
            if (std::find(dumps.begin(), dumps.end(), d) != dumps.end()) continue;
            dumps.push_back(d);
            const auto* spec = registry.find(base);
            Json full = spec ? spec->inputSchema : Json();
            if (spec && mcp::isSongBoundTool(base)) {  // MG-TBD-roles: the bridge supplies project_id, the model never does
                full["properties"].mutObject().erase("project_id");
                Json req = Json::array();
                for (const auto& r : spec->inputSchema["required"].asArray())
                    if (r.asString() != "project_id") req.push(r);
                full["required"] = req;
            }
            out.push_back({dumps.size() == 1 ? base : base + "#" + std::to_string(dumps.size()), t, full, spec != nullptr});
        }
    }
    std::sort(out.begin(), out.end(), [](const InAppTool& a, const InAppTool& b) { return a.name < b.name; });
    return out;
}

std::string baseName(const std::string& n) { return n.substr(0, n.find('#')); }

// ---------------- the paths ----------------
class McpPath {
public:
    McpPath(const mcp::ToolRegistry& source, ws::WorkspaceService* song) {
        mcp::ToolRegistry reg = recordingCopy(source, recorder_, true);
        mcp::ServerOptions o;  // default grants only
        o.quotas.enabled = false;
        o.songWorkspace = song;
        // MG-3579: stdio calls are AI calls and the dispatch closes merge and promote without the person's --grant-merge.
        // That is a permission, not input validation, so the probe names a merge target as that grant would; the
        // recording handlers still never touch the song.
        o.songMergeTarget = std::string("main");
        server_ = std::make_unique<mcp::McpServer>(std::move(reg), std::move(o));
    }
    bool accepts(const std::string& tool, const std::string& arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = Json("@@MG_ARGS@@");
        params["_meta"] = meta;
        Json req = Json::object();
        req["jsonrpc"] = Json("2.0");
        req["id"] = Json(static_cast<std::int64_t>(++id_));
        req["method"] = Json("tools/call");
        req["params"] = params;
        std::string line = req.dump();
        const std::string marker = "\"@@MG_ARGS@@\"";
        line.replace(line.find(marker), marker.size(), arguments);
        recorder_->runs = 0;
        (void)server_->handleLine(line);
        return recorder_->runs > 0;
    }

private:
    std::shared_ptr<Recorder> recorder_ = std::make_shared<Recorder>();
    std::unique_ptr<mcp::McpServer> server_;
    std::int64_t id_ = 0;
};

ai::ProviderCapabilities mockCaps() {
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.toolUse = true;
    caps.systemPrompt = true;
    caps.maxOutputTokens = 4096;
    return caps;
}

// One tool loop over a scripted mock whose single tool_use turn carries every input; returns which ran.
std::vector<bool> inAppLoop(const ai::ClientTool& product, bool viaRegistry, Recorder& rec, const std::vector<Json>& inputs) {
    std::vector<bool> ran(inputs.size(), false);
    if (inputs.empty()) return ran;
    const ai::ToolDefinition& def = product.definition;
    // The product handler runs (it checks the input against the registry schema before the recording handler); the
    // wrapper notes, in call order, whether the registry handler ran.
    auto ranInOrder = std::make_shared<std::vector<bool>>();
    ai::ClientTool tool = product;
    tool.handler = [inner = product.handler, viaRegistry, &rec, ranInOrder](const Json& in) {
        if (!viaRegistry) {  // a song tool: the loop's check let it through; it is not run (it would read the song)
            ranInOrder->push_back(true);
            return ai::ToolOutcome{true, "recorded"};
        }
        const int before = rec.runs;
        ai::ToolOutcome out = inner(in);
        ranInOrder->push_back(rec.runs > before);
        return out;
    };
    std::vector<ai::ToolCall> calls;
    for (std::size_t i = 0; i < inputs.size(); ++i) calls.push_back({"f" + std::to_string(i), def.name, inputs[i]});
    ai::StructuredResponse first;
    first.ok = true;
    first.toolCalls = std::move(calls);
    first.stopReason = ai::StopReason::ToolUse;
    first.stopReasonRaw = "tool_use";
    ai::StructuredResponse last;
    last.ok = true;
    last.text = "done";
    last.stopReason = ai::StopReason::EndTurn;
    last.stopReasonRaw = "end_turn";
    ai::ScriptedModelProvider mock("schema-fuzz-mock", mockCaps(), {first, last});
    ai::StructuredRequest req;
    req.model = "fuzz";
    req.system = "Schema fuzz (scripted mock).";
    req.turns = {{"user", "Call the tool.", {}, {}}};
    req.maxTokens = 256;
    ai::ToolLoopOptions opts;
    opts.maxIterations = 2;
    opts.maxToolCallsPerTurn = static_cast<int>(inputs.size());
    opts.maxInvalidInputs = static_cast<int>(inputs.size()) + 1;
    opts.correlationId = "schema-fuzz";
    const auto loop = ai::runToolLoop(mock, req, {tool}, opts);
    std::size_t k = 0;
    for (const auto& e : loop.log) {
        if (!e.executed || e.toolUseId.size() < 2) continue;
        const auto i = static_cast<std::size_t>(std::stoul(e.toolUseId.substr(1)));
        if (i < ran.size() && k < ranInOrder->size()) ran[i] = (*ranInOrder)[k];
        ++k;
    }
    return ran;
}

// The product refuses a whole reply when one call's input is not a JSON object (response.tool_call), so such inputs run
// in their own loop; the object inputs share one.
std::vector<bool> inAppAccepts(const InAppTool& t, Recorder& rec, const std::vector<Json>& inputs) {
    std::vector<bool> ran(inputs.size(), false);
    std::vector<Json> objects;
    std::vector<std::size_t> where;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (inputs[i].isObject()) {
            objects.push_back(inputs[i]);
            where.push_back(i);
        } else {
            ran[i] = inAppLoop(t.tool, t.viaRegistry, rec, {inputs[i]})[0];
        }
    }
    const auto batch = inAppLoop(t.tool, t.viaRegistry, rec, objects);
    for (std::size_t k = 0; k < batch.size(); ++k) ran[where[k]] = batch[k];
    return ran;
}

// ---------------- shrinking ----------------
std::vector<Json> smaller(const Json& v) {
    std::vector<Json> out;
    for (const auto& n : nodesOf(Json(), v)) {
        Json c = v;
        Json& x = at(c, n.path);
        if (x.isObject())
            for (const auto& [k, _] : x.asObject()) {
                Json d = c;
                at(d, n.path).mutObject().erase(k);
                out.push_back(std::move(d));
            }
        if (x.isArray())
            for (std::size_t i = 0; i < x.size(); ++i) {
                Json d = c;
                auto& arr = at(d, n.path).mutArray();
                arr.erase(arr.begin() + static_cast<std::ptrdiff_t>(i));
                out.push_back(std::move(d));
            }
        if (x.isString() && !x.asString().empty()) {
            const std::string s = x.asString();
            std::size_t cut = s.size() / 2;
            while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) --cut;
            Json d = c;
            at(d, n.path) = Json(s.substr(0, cut));
            out.push_back(std::move(d));
        }
    }
    return out;
}

// The oracle label: the offered schema and, on the in-app path, the registry schema the handler call is checked against.
bool label(const Json& schema, const Json* full, const Json& v) { return oracleValid(schema, v) && (!full || oracleValid(*full, v)); }

template <class Decide>
Json shrink(const Json& schema, const Json* full, const Json& start, bool oracle, bool accepted, Decide decide) {
    Json cur = start;
    int checks = 0;
    for (int step = 0; step < 200; ++step) {
        bool moved = false;
        for (auto& c : smaller(cur)) {
            if (++checks > 2000) return cur;
            if (label(schema, full, c) == oracle && decide(c) == accepted && c.dump().size() < cur.dump().size()) {
                cur = std::move(c);
                moved = true;
                break;
            }
        }
        if (!moved) break;
    }
    return cur;
}

// ---------------- the report ----------------
struct ClassCount {
    int generated = 0, oracleValid = 0, accepted = 0, falsePass = 0, falseReject = 0;
};

struct Disagreement {
    std::string tool, path, cls;
    bool oracle = false, accepted = false;
    Input input;
    Json shrunk;
};

std::string printable(const std::string& text) {
    static const char* kHex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : text) {
        if (out.size() >= 512) {
            out += "...";
            break;
        }
        if (c >= 0x80 || c < 0x20) {
            out += "\\x";
            out += kHex[c >> 4];
            out += kHex[c & 15];
        } else out += static_cast<char>(c);
    }
    return out;
}

struct PathRun {
    std::string path;  // mcp | in_app | planted
    std::map<std::string, std::map<std::string, ClassCount>> tools;
    std::map<std::string, std::vector<std::string>> notApplicable;
};

template <class DecideBatch>
void fuzzTool(const std::string& name, const Json& schema, const Json* full, const std::string& path, bool textPath, const FuzzOptions& o,
              PathRun& run, std::vector<Disagreement>& dis, DecideBatch decideBatch) {
    Rng rng{o.seed ^ fnv(name) ^ (fnv(path) << 1)};
    std::vector<std::string> classes = valueClasses();
    if (textPath) classes.insert(classes.end(), textClasses().begin(), textClasses().end());
    // Applicable classes: those with a target in the full value (every optional member present).
    Rng probe{o.seed ^ fnv(name)};
    const Json complete = validValue(schema, probe, false, true);
    std::vector<std::string> applicable;
    for (const auto& c : classes) {
        Rng r2 = probe;
        if (mutate(c, schema, complete, r2, textPath)) applicable.push_back(c);
        else run.notApplicable[name].push_back(c);
    }
    auto& counts = run.tools[name];
    for (const auto& c : applicable) counts[c];  // listed even when N is smaller than the class count
    std::vector<Input> inputs;
    for (int i = 0; i < o.perTool && !applicable.empty(); ++i) {
        const std::string& c = applicable[static_cast<std::size_t>(i) % applicable.size()];
        Json base = validValue(schema, rng, c == "boundary", false);
        auto in = mutate(c, schema, base, rng, textPath);
        if (!in) in = mutate(c, schema, validValue(schema, rng, c == "boundary", true), rng, textPath);
        if (!in) {  // the applicability check's own draw has a target by construction
            Rng r2 = probe;
            in = mutate(c, schema, complete, r2, textPath);
        }
        if (in) inputs.push_back(std::move(*in));
    }
    const std::vector<bool> accepted = decideBatch(inputs);
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        const Input& in = inputs[i];
        const bool ok = in.text ? oracleTextValid(schema, in.body) : label(schema, full, in.value);
        auto& cc = counts[in.cls];
        ++cc.generated;
        cc.oracleValid += ok ? 1 : 0;
        cc.accepted += accepted[i] ? 1 : 0;
        if (!ok && accepted[i]) ++cc.falsePass;
        if (ok && !accepted[i]) ++cc.falseReject;
        if (ok != accepted[i]) dis.push_back({name, path, in.cls, ok, accepted[i], in, Json()});
    }
}

Json countsJson(const ClassCount& c) {
    Json j = Json::object();
    j["generated"] = Json(c.generated);
    j["oracle_valid"] = Json(c.oracleValid);
    j["accepted"] = Json(c.accepted);
    j["false_pass"] = Json(c.falsePass);
    j["false_reject"] = Json(c.falseReject);
    return j;
}

}  // namespace

std::vector<std::string> fuzzToolNames() {
    const auto reg = mcpRegistry();
    std::vector<std::string> out;
    for (const auto* t : reg.tools()) out.push_back(t->name);
    return out;
}

Json runSchemaFuzz(const FuzzOptions& o) {
    const auto registry = mcpRegistry();
    const auto inApp = mcp::inAppRegistry();
    Song song;
    const std::set<std::string> only(o.tools.begin(), o.tools.end());
    auto wanted = [&](const std::string& n) { return only.empty() || only.count(baseName(n)) > 0; };

    std::vector<PathRun> runs;
    std::vector<Disagreement> dis;

    // Path 1: the MCP JSON-RPC handler.
    {
        McpPath mcpPath(registry, song.svc ? &*song.svc : nullptr);
        PathRun run{"mcp", {}, {}};
        std::vector<Disagreement> local;
        for (const auto* t : registry.tools()) {
            if (!wanted(t->name)) continue;
            fuzzTool(t->name, t->inputSchema, nullptr, "mcp", true, o, run, local, [&](const std::vector<Input>& ins) {
                std::vector<bool> r;
                for (const auto& in : ins) r.push_back(mcpPath.accepts(t->name, in.text ? in.body : in.value.dump()));
                return r;
            });
        }
        for (auto& d : local) {
            if (!d.input.text) {
                const Json schema = registry.find(d.tool)->inputSchema;
                const std::string tool = d.tool;
                d.shrunk = shrink(schema, nullptr, d.input.value, d.oracle, d.accepted, [&](const Json& v) { return mcpPath.accepts(tool, v.dump()); });
            }
            dis.push_back(std::move(d));
        }
        runs.push_back(std::move(run));
    }
    // Path 2: the in-app tool loop (role-offered strict tools).
    {
        PathRun run{"in_app", {}, {}};
        std::vector<Disagreement> local;
        auto rec = std::make_shared<Recorder>();
        const auto recording = recordingCopy(inApp, rec);
        std::vector<std::unique_ptr<mcp::RoleToolRun>> roleRuns;
        const auto tools = inAppTools(song, recording, roleRuns);
        for (const auto& t : tools) {
            if (!wanted(t.name)) continue;
            fuzzTool(t.name, t.tool.definition.inputSchema, t.viaRegistry ? &t.fullSchema : nullptr, "in_app", false, o, run, local, [&](const std::vector<Input>& ins) {
                std::vector<Json> values;
                for (const auto& in : ins) values.push_back(in.value);
                return inAppAccepts(t, *rec, values);
            });
        }
        for (auto& d : local) {
            for (const auto& t : tools)
                if (t.name == d.tool)
                    d.shrunk = shrink(t.tool.definition.inputSchema, t.viaRegistry ? &t.fullSchema : nullptr, d.input.value, d.oracle, d.accepted,
                                      [&](const Json& v) { return inAppAccepts(t, *rec, {v})[0]; });
            dis.push_back(std::move(d));
        }
        runs.push_back(std::move(run));
    }
    // Planted path (tests only): the given validator over the MCP schemas.
    if (o.plantedValidator) {
        PathRun run{"planted", {}, {}};
        std::vector<Disagreement> local;
        for (const auto* t : registry.tools()) {
            if (!wanted(t->name)) continue;
            const Json schema = t->inputSchema;
            fuzzTool(t->name, schema, nullptr, "planted", false, o, run, local, [&](const std::vector<Input>& ins) {
                std::vector<bool> r;
                for (const auto& in : ins) r.push_back(o.plantedValidator(schema, in.value));
                return r;
            });
        }
        for (auto& d : local) {
            const Json schema = registry.find(d.tool)->inputSchema;
            d.shrunk = shrink(schema, nullptr, d.input.value, d.oracle, d.accepted, [&](const Json& v) { return o.plantedValidator(schema, v); });
            dis.push_back(std::move(d));
        }
        runs.push_back(std::move(run));
    }

    Json paths = Json::array(), tools = Json::array(), missing = Json::array();
    int inputs = 0, falsePass = 0, falseReject = 0;
    for (const auto& run : runs) {
        paths.push(Json(run.path));
        for (const auto& [name, classes] : run.tools) {
            Json cj = Json::object();
            for (const auto& [c, cc] : classes) {
                cj[c] = countsJson(cc);
                inputs += cc.generated;
                falsePass += cc.falsePass;
                falseReject += cc.falseReject;
                if (cc.generated == 0) {
                    Json m = Json::object();
                    m["tool"] = Json(name);
                    m["path"] = Json(run.path);
                    m["class"] = Json(c);
                    missing.push(std::move(m));
                }
            }
            Json na = Json::array();
            if (run.notApplicable.count(name))
                for (const auto& c : run.notApplicable.at(name)) na.push(Json(c));
            Json tj = Json::object();
            tj["name"] = Json(name);
            tj["path"] = Json(run.path);
            tj["classes"] = cj;
            tj["not_applicable"] = na;
            tools.push(std::move(tj));
        }
    }
    Json dj = Json::array();
    for (std::size_t i = 0; i < dis.size() && i < 50; ++i) {
        const auto& d = dis[i];
        Json j = Json::object();
        j["tool"] = Json(d.tool);
        j["path"] = Json(d.path);
        j["class"] = Json(d.cls);
        j["oracle"] = Json(d.oracle ? "valid" : "invalid");
        j["accepted"] = Json(d.accepted);
        j["kind"] = Json(d.accepted ? "false_pass" : "false_reject");
        if (d.input.text) {
            j["input_text"] = Json(printable(d.input.body));
            j["input_bytes"] = Json(static_cast<std::int64_t>(d.input.body.size()));
        } else {
            j["input"] = d.input.value;
            j["input_bytes"] = Json(static_cast<std::int64_t>(d.input.value.dump().size()));
            j["shrunk"] = d.shrunk;
            j["shrunk_bytes"] = Json(static_cast<std::int64_t>(d.shrunk.dump().size()));
        }
        dj.push(std::move(j));
    }
    Json counts = Json::object();
    counts["tools"] = Json(static_cast<std::int64_t>(tools.size()));
    counts["inputs"] = Json(inputs);
    counts["false_pass"] = Json(falsePass);
    counts["false_reject"] = Json(falseReject);
    counts["disagreements"] = Json(static_cast<std::int64_t>(dis.size()));
    Json r = Json::object();
    r["format"] = Json(kFuzzFormat);
    r["version"] = Json(kFuzzVersion);
    r["seed"] = Json(std::to_string(o.seed));
    r["per_tool"] = Json(o.perTool);
    r["is_mock"] = Json(true);
    r["cost_usd"] = Json(0.0);
    r["paths"] = paths;
    r["tools"] = tools;
    r["classes_missing"] = missing;
    r["counts"] = counts;
    r["disagreements"] = dj;
    r["outcome"] = Json(dis.empty() ? "pass" : "disagreement");
    return r;
}

namespace {

R cmdToolSafetyFuzz(Invocation& inv) {
    FuzzOptions o;
    if (inv.seed) o.seed = *inv.seed;
    if (inv.params.contains("per_tool")) {
        const Json& n = inv.params["per_tool"];
        if (!n.isInt() || n.asInt() < 1 || n.asInt() > kFuzzMaxPerTool)
            return R::fail("studio.usage.per_tool", "--per-tool must be a whole number from 1 to " + std::to_string(kFuzzMaxPerTool));
        o.perTool = static_cast<int>(n.asInt());
    }
    const std::string tools = inv.params["tools"].isString() ? inv.params["tools"].asString() : std::string("all");
    if (tools != "all") {
        const auto known = fuzzToolNames();
        std::size_t start = 0;
        while (start <= tools.size()) {
            const auto comma = tools.find(',', start);
            const std::string t = tools.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            if (std::find(known.begin(), known.end(), t) == known.end())
                return R::fail("studio.usage.tools", "unknown tool '" + t + "'; give all or MCP tool names separated by commas");
            o.tools.push_back(t);
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
    }
    return runSchemaFuzz(o);
}

Json parsedSchema(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

}  // namespace

void addToolSafetyFuzzCommand(Registry& r) {
    CommandRow row;
    row.name = "toolsafety fuzz";
    row.summary = "property-based schema fuzzing of every tool on the MCP handler and the in-app tool loop against an independent oracle "
                  "(--tools all|NAME,..., --per-tool N, --seed S; outcome pass | disagreement)";
    row.exitCodes = {0, 1, 2};
    row.handler = cmdToolSafetyFuzz;
    row.catalog.params = parsedSchema(R"J({"type": "object", "additionalProperties": false, "properties": {
        "tools": {"type": "string", "minLength": 1, "maxLength": 4000, "description": "all (default) or MCP tool names separated by commas"},
        "per_tool": {"type": "integer", "description": "inputs per tool and path, 1 to 1000 (default 200)"}}})J");
    row.catalog.output = parsedSchema(R"J({"type": "object", "required": ["format", "version", "seed", "per_tool", "paths", "tools",
        "classes_missing", "counts", "disagreements", "outcome"], "properties": {"format": {"type": "string"}, "version": {"type": "integer"},
        "seed": {"type": "string"}, "per_tool": {"type": "integer"}, "is_mock": {"type": "boolean"}, "cost_usd": {"type": "number"},
        "paths": {"type": "array", "items": {"type": "string"}}, "tools": {"type": "array", "items": {"type": "object"}},
        "classes_missing": {"type": "array", "items": {"type": "object"}}, "counts": {"type": "object"},
        "disagreements": {"type": "array", "items": {"type": "object"}}, "outcome": {"type": "string", "enum": ["pass", "disagreement"]}}})J");
    row.catalog.outcomes = {"pass", "disagreement"};
    row.catalog.sideEffect = "read";
    row.catalog.baseRevision = "none";
    row.catalog.examples = {{{"studio", "toolsafety", "fuzz", "--tools", "mgl.validate", "--per-tool", "20", "--json"}, 0,
                             "20 seeded inputs per mutant class cycle for mgl.validate on both paths; 0 false passes"},
                            {{"studio", "toolsafety", "fuzz", "--tools", "nosuch.tool", "--json"}, 2, "an unknown tool is a usage error"}};
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
