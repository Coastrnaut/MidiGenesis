#pragma once
// Shared MCP test helpers (MG-182+), used by the QtTest suites and the Qt-free mcp_check. Header-only, standard library only.
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/protocol.h"

namespace mgtest {

inline std::string readText(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Revisions listed on the first "Supported revisions:" line of docs/mcp/README.md (comma separated, backticks ignored).
// With `after`, the first such line after that text: the protocol record folded into the page under
// kProtocolRecord (owner decision 97, phase 2 wave 1) carries its own line.
inline const char* const kProtocolRecord = "## Reference: MidiGenesis MCP protocol pin and compatibility matrix";
inline std::vector<std::string> documentedRevisions(const std::string& markdown, const std::string& after = "") {
    std::vector<std::string> out;
    if (!after.empty() && markdown.find(after) == std::string::npos) return out;
    std::istringstream in(after.empty() ? markdown : markdown.substr(markdown.find(after)));
    std::string line;
    const std::string key = "Supported revisions:";
    while (std::getline(in, line)) {
        auto p = line.find(key);
        if (p == std::string::npos) continue;
        std::string rest = line.substr(p + key.size());
        std::string cur;
        for (char c : rest + ",") {
            if (c == ',') {
                if (!cur.empty()) out.push_back(cur);
                cur.clear();
            } else if (c != ' ' && c != '`' && c != '\r' && c != '*' && c != '.') {
                cur += c;
            }
        }
        break;
    }
    return out;
}

// Runs every case of tests/fixtures/mcp/version_cases.json against mg::mcp; returns one message per failed expectation.
inline std::vector<std::string> runVersionCases(const mg::Json& fixture) {
    namespace mcp = mg::mcp;
    std::vector<std::string> fails;
    auto fail = [&](const std::string& name, const std::string& what) { fails.push_back(name + ": " + what); };
    const auto& supported = fixture["supported"];
    if (!supported.isArray() || supported.size() != mcp::supportedRevisions().size()) fail("fixture", "supported list size");
    for (std::size_t i = 0; supported.isArray() && i < supported.size() && i < mcp::supportedRevisions().size(); ++i)
        if (supported.asArray()[i].asString() != mcp::supportedRevisions()[i]) fail("fixture", "supported list order/content");
    if (!fixture["cases"].isArray() || fixture["cases"].size() < 20) fail("fixture", "too few cases");
    for (const auto& c : fixture["cases"].isArray() ? fixture["cases"].asArray() : mg::JsonArray{}) {
        const std::string name = c["name"].asString();
        const std::string kind = c["kind"].asString();
        const auto& in = c["input"];
        const auto& ex = c["expect"];
        if (kind == "modern") {
            auto d = mcp::selectModernVersion(in);
            const std::string want = ex["decision"].asString();
            if (want == "modern") {
                if (d.kind != mcp::VersionDecision::Kind::Modern || d.revision != ex["revision"].asString()) fail(name, "expected modern " + ex["revision"].asString());
            } else if (want == "nometa") {
                if (d.kind != mcp::VersionDecision::Kind::NoMeta) fail(name, "expected nometa");
            } else {
                if (d.kind != mcp::VersionDecision::Kind::Error || !d.error) { fail(name, "expected error"); continue; }
                if (d.error->code != ex["code"].asInt()) fail(name, "code " + std::to_string(d.error->code));
                if (ex["code"].asInt() == mcp::code::UnsupportedProtocolVersion) {
                    if (!(d.error->data["requested"] == ex["requested"])) fail(name, "requested echo " + d.error->data["requested"].dump());
                    if (!(d.error->data["supported"] == supported)) fail(name, "supported list in error");
                }
            }
        } else if (kind == "legacy") {
            auto d = mcp::negotiateLegacyVersion(in);
            if (ex.contains("revision")) {
                if (d.error || d.revision != ex["revision"].asString()) fail(name, "expected legacy " + ex["revision"].asString());
            } else if (!d.error || d.error->code != ex["code"].asInt()) {
                fail(name, "expected legacy error " + ex["code"].dump());
            }
        } else if (kind == "envelope") {
            auto e = mcp::parseMessageLine(in.asString());
            if (ex.contains("kind")) {
                if (!e.message || e.error) { fail(name, "expected a message"); continue; }
                const bool isReq = e.message->kind == mcp::MessageKind::Request;
                if (isReq != (ex["kind"].asString() == "request")) fail(name, "kind");
                if (ex.contains("id") && !(e.message->id == ex["id"])) fail(name, "id");
            } else {
                if (!e.error || e.error->code != ex["code"].asInt()) { fail(name, "expected envelope error " + ex["code"].dump()); continue; }
                if (ex.contains("id") && !(e.id == ex["id"])) fail(name, "error id " + e.id.dump());
                if (ex["silent"].asBool(false) == e.respond) fail(name, "respond flag");
                if (!mcp::isAllowedErrorCode(e.error->code)) fail(name, "code not allowed");
            }
        } else {
            fail(name, "unknown case kind");
        }
    }
    return fails;
}

}  // namespace mgtest
