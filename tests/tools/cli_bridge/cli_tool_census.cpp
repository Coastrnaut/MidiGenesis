// MG-1213: CLI tool census. See cli_tool_census.h.
#include "cli_tool_census.h"

#include <map>
#include <set>

#include "midigenesis/core/project.h"

namespace mg::clibridge {

namespace {
Json project(const Json& entry) {
    const Json& e = entry;
    Json o = Json::object();
    o["name"] = e.contains("name") ? e["name"] : Json("");
    o["description"] = e.contains("description") ? e["description"] : Json("");
    o["inputSchema"] = e.contains("inputSchema") ? e["inputSchema"] : Json::object();
    return o;
}
Json strings(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(s);
    return a;
}
// name -> digest; duplicates collected.
std::map<std::string, std::string> digests(const std::vector<Json>& projected, std::vector<std::string>& dup) {
    std::map<std::string, std::string> out;
    for (const auto& p : projected) {
        const std::string name = p["name"].asString();
        if (!out.emplace(name, toolDigest(p)).second) dup.push_back(name);
    }
    return out;
}
Json digestList(const std::map<std::string, std::string>& m) {
    Json a = Json::array();
    for (const auto& [name, d] : m) {
        Json o = Json::object();
        o["name"] = name;
        o["digest"] = d;
        a.push(o);
    }
    return a;
}
}  // namespace

std::string toolDigest(const Json& projected) { return sha256Hex(project(projected).dump()); }

Json cliToolCensus(const CensusInput& in) {
    std::vector<Json> api, bridge;
    for (const auto& d : in.apiTools) api.push_back(toolDefinitionJson(d));
    for (const auto& t : in.bridgeTools) bridge.push_back(project(t));
    std::vector<std::string> duplicate;
    const auto expected = digests(api, duplicate);
    const auto offered = digests(bridge, duplicate);
    std::vector<std::string> extra, missing, changed;
    for (const auto& [name, d] : offered) {
        const auto it = expected.find(name);
        if (it == expected.end()) extra.push_back(name);
        else if (it->second != d) changed.push_back(name);
    }
    for (const auto& [name, d] : expected)
        if (!offered.count(name)) missing.push_back(name);

    Json r = Json::object();
    r["backend"] = "cli";
    r["mock"] = in.mock;
    r["tools"] = static_cast<int>(offered.size());
    r["expected"] = digestList(expected);
    r["offered"] = digestList(offered);
    r["extra"] = strings(extra);
    r["missing"] = strings(missing);
    r["changed"] = strings(changed);
    r["duplicate"] = strings(duplicate);

    std::vector<std::string> unexpected;
    if (in.cliOffered) {
        std::set<std::string> allowed;
        for (const auto& [name, d] : offered) allowed.insert(cliToolName(name));
        for (const auto& n : *in.cliOffered)
            if (!allowed.count(n)) unexpected.push_back(n);
        r["cli_offered"] = strings(*in.cliOffered);
    } else {
        r["cli_offered"] = "not_reported";
    }
    r["cli_unexpected"] = strings(unexpected);

    std::vector<std::string> usedNotOffered;
    for (const auto& u : in.used)
        if (!offered.count(u)) usedNotOffered.push_back(u);
    r["used"] = strings(in.used);
    r["used_not_offered"] = strings(usedNotOffered);

    Json div = Json::object();
    div["strict"] = "not_enforced_by_cli; host validates every input";
    div["per_turn_call_limit"] = "whole-loop cap (MG-1211)";
    r["divergences"] = div;
    r["pass"] = extra.empty() && missing.empty() && changed.empty() && duplicate.empty() && unexpected.empty() && usedNotOffered.empty();
    return r;
}

}  // namespace mg::clibridge
