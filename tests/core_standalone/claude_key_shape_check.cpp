// MG-4060 Qt-free check. shape: the core, the key ring and the key file give one answer for every value, the limits and
// the old codes are kept, and no refusal repeats the value. sources: no studio or command source writes a key to a
// credential store around the common write step. Synthetic values only; no store and no network.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../support/wrong_claude_keys.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/core/fs.h"

namespace fs = std::filesystem;
using namespace mg::ai;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

struct Named {
    const char* name;
    mg::Result<std::string> (*validate)(std::string_view);
};
const Named kValidators[] = {{"claude_connect", validateClaudeKey}, {"key ring", validateKeySecret}, {"key file", validateApiKeyShape}};

std::string codeOf(const mg::Result<std::string>& r) { return r.ok() ? "ok" : r.error().code; }

// PLANT: the check before MG-4060, length and characters alone.
mg::Result<std::string> plantLengthOnly(std::string_view raw) {
    std::string k(raw);
    while (!k.empty() && k.back() == ' ') k.pop_back();
    while (!k.empty() && k.front() == ' ') k.erase(k.begin());
    if (k.size() < 20) return mg::Result<std::string>::fail("cred.too_short", "too short");
    if (k.size() > 512) return mg::Result<std::string>::fail("cred.too_long", "too long");
    return k;
}

int wrongValuesAccepted(mg::Result<std::string> (*validate)(std::string_view)) {
    int n = 0;
    for (const auto& w : mgtest::kWrongClaudeKeys) n += validate(w.value).ok();
    return n;
}

void shape() {
    const std::string working = "sk-ant-api03-fake-working-key-000000";
    const std::string file = "# keep\nana@example.com\n" + working + "\n";
    for (const auto& w : mgtest::kWrongClaudeKeys) {
        check(keyShapeIssueName(keyShapeIssue(w.value)) == w.reason, std::string("reason ") + w.reason);
        for (const auto& v : kValidators) {
            const auto r = v.validate(w.value);
            check(codeOf(r) == w.code, std::string(v.name) + ": expected " + w.code + ", got " + codeOf(r));
            check(r.ok() || !mgtest::holdsPartOf(r.error().message, w.value), std::string(v.name) + ": the message holds a part of the value");
        }
        // The key file: saving is refused, and a line with the value is left out and named by line and code.
        const auto saved = upsertKeyFileAccount(file, "ana@example.com", w.value);
        check(!saved.ok() && saved.error().code == w.code, std::string("key file save: ") + w.code);
        const auto parsed = parseKeyFile(file + "\nben@example.com\n" + w.value + "\n");
        check(parsed.accounts.size() == 1 && parsed.accounts.front().key == working, "key file load: the good account stays, the wrong one is left out");
        const std::string issues = describeIssues(parsed.issues);
        check(issues.find("line 6") != std::string::npos && issues.find(w.code) != std::string::npos, "key file load: line and code named: " + std::string(w.code));
        check(!mgtest::holdsPartOf(issues, w.value), "key file load: the value is not repeated");
    }
    // Today's console address in other forms, and short addresses: an address, not "too short".
    for (const char* v : {"PLATFORM.CLAUDE.COM/settings/keys", "http://platform.claude.com/settings/keys", "claude.com", "anthropic.com/api", "platform.claude.com"})
        for (const auto& n : kValidators) check(codeOf(n.validate(v)) == "cred.web_address", std::string(n.name) + ": address " + v);
    // The old codes and limits, and what stays accepted.
    const std::pair<std::string, const char*> kept[] = {{"", "cred.empty"},
                                                        {" \t\r\n", "cred.empty"},
                                                        {std::string(19, 'k'), "cred.too_short"},
                                                        {std::string(20, 'k'), "ok"},
                                                        {std::string(512, 'k'), "ok"},
                                                        {std::string(513, 'k'), "cred.too_long"},
                                                        {"sk-ant-has space-0123456789", "cred.bad_chars"},
                                                        {"sk-ant-\xc3\xa9-0123456789abcdef", "cred.bad_chars"},
                                                        {"sk-fake-legacy-shape-000000000000", "ok"},
                                                        {working, "ok"}};
    for (const auto& [value, code] : kept)
        for (const auto& v : kValidators) check(codeOf(v.validate(value)) == code, std::string(v.name) + ": " + code + " for a value of " + std::to_string(value.size()));
    for (const auto& v : kValidators) {
        const auto r = v.validate("  " + working + "\r\n");
        check(r.ok() && r.value() == working, std::string(v.name) + ": trimmed");
        check(wrongValuesAccepted(v.validate) == 0, std::string(v.name) + ": no wrong value accepted");
    }
    check(wrongValuesAccepted(plantLengthOnly) >= 14, "PLANT the length check alone is noticed");
}

struct Write {
    std::string file;
    std::string line;
};
// Calls that write a value to a credential store object (a member or variable named store or store_). A database store has
// write() without arguments and is not meant.
std::vector<Write> storeWrites(const std::string& file, const std::string& text) {
    std::vector<Write> out;
    std::size_t start = 0;
    while (start < text.size()) {
        const std::size_t nl = std::min(text.find('\n', start), text.size());
        const std::string line = text.substr(start, nl - start);
        start = nl + 1;
        const std::size_t code = line.find_first_not_of(" \t");
        if (code == std::string::npos || line.compare(code, 2, "//") == 0) continue;
        for (const char* call : {"store->write(", "store_->write(", "store.write(", "store_.write(", "credentialStore()->write("}) {
            const std::size_t at = line.find(call);
            if (at == std::string::npos) continue;
            const std::size_t arg = at + std::string(call).size();
            if (arg < line.size() && line[arg] != ')') {
                out.push_back({file, line});
                break;
            }
        }
    }
    return out;
}
bool allowed(const Write& w) {
    if (w.file == "credentials.cpp") return w.line.find("auto w = store.write(target, v.value());") != std::string::npos;  // writeClaudeKey
    // MG-4613: writeCompatibleToken, the one write step of a local server's token (another credential than the Claude key)
    if (w.file == "localserver.cpp") return w.line.find("auto w = store.write(target, t);") != std::string::npos;
    return w.file == "claude_connect_service.cpp" && w.line.find("*previousKey_);  // MG-4060: puts the previous value back") != std::string::npos;
}

void sources(const fs::path& src) {
    int files = 0;
    std::vector<Write> seen;
    for (const char* area : {"qt", "gui", "cli", "cli_ws", "mcp", "shell"})
        for (const auto& e : fs::recursive_directory_iterator(src / area)) {
            const auto ext = e.path().extension();
            if (!e.is_regular_file() || (ext != ".cpp" && ext != ".h")) continue;
            ++files;
            std::ifstream in(e.path(), std::ios::binary);
            const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            for (auto& w : storeWrites(e.path().filename().string(), text)) seen.push_back(std::move(w));
        }
    check(files > 200, "the sources were read: " + std::to_string(files));
    check(std::count_if(seen.begin(), seen.end(), allowed) == 3, "the common write step, the token write step and the one restore line are found");
    for (const auto& w : seen) check(allowed(w), "a write around writeClaudeKey in " + w.file + ": " + w.line);
    const auto plant = storeWrites("panels.cpp", "    auto r = store_->write(credentialTarget_, key);\n    auto tx = store_->write();\n    // store_->write(a, b)\n");
    check(plant.size() == 1 && !allowed(plant.front()), "PLANT a route that writes to the store itself is noticed");
}
}  // namespace

MG_TEST_MAIN_ARGS(claude_key_shape_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "shape") shape();
    else if (mode == "sources" && argc > 2) sources(mg::pathFromUtf8(argv[2]));
    else return 2;
    if (failures) {
        std::printf("claude_key_shape_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("claude_key_shape_check: OK %s\n", mode.c_str());
    return 0;
}
