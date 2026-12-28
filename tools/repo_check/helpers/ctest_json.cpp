// Shared reader of `ctest --show-only=json-v1` listings for mg_repo_check (MG-1005, R8F05). Used by test-census,
// windows-only-labels and test-honesty (one copy instead of three). Reads files only; starts no process.
#include "repo_check.h"

namespace mg::repo_check {

std::string optionValue(const Context& ctx, std::string_view name) {
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == name) return ctx.args[i + 1];
    return {};
}

std::vector<std::string> optionValues(const Context& ctx, std::string_view name) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == name) out.push_back(ctx.args[++i]);
    return out;
}

std::optional<mg::Json> readCtestListing(const fs::path& p, std::string* error) {
    auto j = readJson(p, error);
    if (!j) return std::nullopt;
    if ((*j)["kind"].asString() != "ctestInfo" || !(*j)["tests"].isArray()) {
        if (error) *error = "not a json-v1 listing (kind ctestInfo with a tests array)";
        return std::nullopt;
    }
    return j;
}

std::vector<std::string> ctestEntries(const mg::Json& test, std::string_view property) {
    std::vector<std::string> entries;
    for (const auto& p : test["properties"].asArray()) {
        if (p["name"].asString() != property) continue;
        const mg::Json& v = p["value"];
        if (v.isArray()) {
            for (const auto& e : v.asArray()) entries.push_back(e.asString());
        } else {
            entries.push_back(v.asString());
        }
    }
    return entries;
}

namespace {
std::string baseName(const std::string& p) {
    const auto pos = p.find_last_of("/\\");
    return pos == std::string::npos ? p : p.substr(pos + 1);
}
}  // namespace

// MG-1199: the temp_leak subjects run through the stamp runner
// (`cmake -DSTAMP_DIR=... -DTEST=... -P .../mg_test_stamp_run.cmake -- <command>`); the census, the honesty check and the
// program key look at the registered command after "--", so the wrapper changes no runner family or reason.
mg::Json ctestRealCommand(const mg::Json& command) {
    if (!command.isArray() || command.size() == 0) return command;
    const auto& a = command.asArray();
    if (asciiLower(baseName(a[0].asString())).rfind("cmake", 0) != 0) return command;
    bool stamp = false;
    for (std::size_t i = 1; i < a.size(); ++i) {
        const std::string s = a[i].asString();
        if (s == "-P" && i + 1 < a.size() && asciiLower(baseName(a[i + 1].asString())) == "mg_test_stamp_run.cmake")
            stamp = true;
        if (stamp && s == "--") {
            mg::Json out = mg::Json::array();
            for (std::size_t k = i + 1; k < a.size(); ++k) out.push(a[k]);
            return out.size() > 0 ? out : command;
        }
    }
    return command;
}

std::string ctestProgramKey(const mg::Json& wrapped) {
    const mg::Json command = ctestRealCommand(wrapped);
    if (!command.isArray() || command.size() == 0) return {};
    const auto& a = command.asArray();
    const std::string exe = asciiLower(baseName(a[0].asString()));
    if (exe.rfind("cmake", 0) == 0) {
        for (std::size_t i = 1; i + 1 < a.size(); ++i)
            if (a[i].asString() == "-P") return asciiLower(baseName(a[i + 1].asString()));
    }
    if (exe.rfind("python", 0) == 0) {
        for (std::size_t i = 1; i < a.size(); ++i) {
            const std::string s = a[i].asString();
            if (!s.empty() && s[0] != '-') return asciiLower(baseName(s));
        }
    }
    return exe;
}

std::vector<std::string> ctestBacktrace(const mg::Json& listing, const mg::Json& test, bool* resolved) {
    std::vector<std::string> chain;
    bool ok = true;
    const auto& graph = listing["backtraceGraph"];
    const auto& nodes = graph["nodes"];
    const auto& files = graph["files"];
    if (!test.contains("backtrace") || !test["backtrace"].isInt() || !nodes.isArray()) {
        ok = false;
    } else {
        std::int64_t idx = test["backtrace"].asInt();
        std::size_t guard = 0;
        while (true) {
            if (idx < 0 || static_cast<std::size_t>(idx) >= nodes.size() || ++guard > nodes.size()) {
                ok = false;
                break;
            }
            const auto& n = nodes.asArray()[static_cast<std::size_t>(idx)];
            const std::int64_t f = n["file"].asInt(-1);
            if (n.contains("line")) {
                if (f < 0 || !files.isArray() || static_cast<std::size_t>(f) >= files.size()) {
                    ok = false;
                    break;
                }
                chain.push_back(files.asArray()[static_cast<std::size_t>(f)].asString() + ":" +
                                std::to_string(n["line"].asInt()));
            }
            if (!n.contains("parent")) break;
            idx = n["parent"].asInt(-1);
        }
    }
    if (resolved) *resolved = ok;
    return chain;
}

const mg::Json* ctestProperty(const mg::Json& test, std::string_view name) {
    const auto& props = test["properties"];
    if (!props.isArray()) return nullptr;
    for (const auto& p : props.asArray())
        if (p["name"].asString() == name) return &p["value"];
    return nullptr;
}

}  // namespace mg::repo_check
