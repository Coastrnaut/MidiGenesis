// MG-1350 (contract: specs/1350-mg-1350-privacy-provider-experiment-runner-mg-evidence-system-guard/contracts/
// cap-prefix.md): `mg_evidence cap-prefix --capped FILE --uncapped FILE [--json]` checks that a spend cap changed
// nothing a run sent before the cap stopped it. Both files are fullsong checkpoints of the paid-run client (one settings
// line, then per request a dispatch line {key, request_hash} and an answer or failed line). The cap point is the
// dispatch position of the first failed line marked not sent with a cap code; every request dispatched before it must
// equal, by window key and recorded request digest, the uncapped run's request at the same position.
// Exit 0 pass, 5 fail, 7 refused, 3 unreadable, 2 usage. Reads the two files only; writes nothing; starts no program,
// reads no environment variable or credential and opens no connection. The report holds keys, digests, positions and
// codes only (file base names, never a path, prompt, response or request id).
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "refusals.h"
#include "midigenesis/core/json.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kSchema = "mg.evidence.cap_prefix/1";

[[noreturn]] void refuse(const std::string& rule, const std::string& why) {
    const std::string code = "evidence.cap_prefix." + rule;
    throw EvidenceError(kExitRefused, code, "cap-prefix: refused " + code + " (" + why + ")");
}

bool isDigest(const mg::Json& v) {
    if (!v.isString()) return false;
    const std::string s = v.asString();
    if (s.size() != 64) return false;
    for (const char ch : s)
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return false;
    return true;
}

bool startsWith(const std::string& s, const std::string& head) { return s.compare(0, head.size(), head) == 0; }

// Research R3: the refusal codes the wire guard and the GEN gate use for limits. Any other stop is not a cap.
bool isCapCode(const std::string& code) {
    return startsWith(code, "budget.") || startsWith(code, "keyring.") || code == "real.prompt_over_price_limit" ||
           code == "gen.cap_exceeded";
}

struct Request {
    std::string key;
    std::string digest;
};

struct Run {
    std::string name;  // file base name, for messages
    std::vector<mg::Json> lines;
    std::vector<Request> dispatches;  // in file order
    std::optional<std::size_t> capPoint;  // 1-based dispatch position
    std::string capCode;
};

// Step 3 of the contract: every line a JSON object, a final line break, and the fields this check reads well formed.
Run readRun(const fs::path& p) {
    Run run;
    run.name = pathToUtf8(p.filename());
    const auto bytes = readBytes(p);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + run.name);
    if (!bytes->empty() && bytes->back() != '\n') refuse("damaged", run.name + " does not end in a line break");
    std::set<std::string> dispatched;
    std::size_t start = 0, lineNo = 0;
    while (start < bytes->size()) {
        const std::size_t end = bytes->find('\n', start);
        const std::string line = bytes->substr(start, end - start);
        start = end + 1;
        ++lineNo;
        const std::string where = run.name + " line " + std::to_string(lineNo);
        auto parsed = mg::Json::parse(line);
        if (!parsed.ok() || !parsed.value().isObject()) refuse("damaged", where + " is not a JSON object");
        const mg::Json j = parsed.value();
        if (!j["event"].isString()) refuse("damaged", where + " has no event");
        const std::string ev = j["event"].asString();
        if (ev == "dispatch") {
            if (!j["key"].isString() || j["key"].asString().empty()) refuse("damaged", where + " is a dispatch without a key");
            if (!isDigest(j["request_hash"]))
                refuse("damaged", where + " is a dispatch without a request digest of 64 lowercase hex digits");
            dispatched.insert(j["key"].asString());
        } else if (ev == "failed") {
            if (!j["key"].isString() || !j["code"].isString() || !j["before_sending"].isBool())
                refuse("damaged", where + " is a failed line without key, code or before_sending");
            if (!dispatched.count(j["key"].asString())) refuse("damaged", where + " is a failed line for a request never dispatched");
        }
        run.lines.push_back(j);
    }
    return run;
}

// Step 4: a fullsong checkpoint that starts with its settings line and holds no tool loop.
void requireSupported(const Run& r) {
    if (r.lines.empty() || r.lines.front()["event"].asString() != "settings")
        refuse("unsupported", r.name + " does not start with a settings line (an older or another command's checkpoint)");
    const mg::Json& s = r.lines.front();
    if (!s.contains("windows") || !s.contains("variant") ||
        (s.contains("schema") && s["schema"].asString() != "mg.fullsong_checkpoint/1"))
        refuse("unsupported", r.name + " is not a fullsong checkpoint");
    for (const auto& j : r.lines)
        if (j["event"].asString() == "loop_dispatch")
            refuse("unsupported", r.name + " is a tool-loop checkpoint with no per-request digest");
}

// Step 5: one uninterrupted run. Fills the dispatch order and the cap point.
void requireSingleRun(Run& r) {
    std::map<std::string, std::size_t> position;
    std::size_t settings = 0;
    for (const auto& j : r.lines) {
        const std::string ev = j["event"].asString();
        if (ev == "settings" && ++settings > 1) refuse("resumed", r.name + " has more than one settings line");
        if (ev == "paused") refuse("resumed", r.name + " has a paused line");
        if (ev == "dispatch") {
            const std::string key = j["key"].asString();
            if (position.count(key)) refuse("resumed", r.name + " dispatches the key " + key + " twice");
            r.dispatches.push_back({key, j["request_hash"].asString()});
            position[key] = r.dispatches.size();
        } else if (ev == "failed" && !r.capPoint && j["before_sending"].asBool() && isCapCode(j["code"].asString())) {
            r.capPoint = position.at(j["key"].asString());
            r.capCode = j["code"].asString();
        }
    }
}

// Step 6: the names of the settings fields that differ, leaving out the cap-only fields (never their values).
std::vector<std::string> settingsDiff(const mg::Json& a, const mg::Json& b) {
    static const std::set<std::string> capOnly = {"event", "song_cap_usd", "budget_profile_sha256"};
    std::set<std::string> names;
    for (const auto& field : a.asObject()) names.insert(field.first);
    for (const auto& field : b.asObject()) names.insert(field.first);
    std::vector<std::string> out;
    for (const auto& k : names)
        if (!capOnly.count(k) && (a.contains(k) != b.contains(k) || !(a[k] == b[k]))) out.push_back(k);
    return out;
}

mg::Json side(const std::optional<Request>& r) {
    if (!r) return nullptr;
    mg::Json o = mg::Json::object();
    o["key"] = r->key;
    o["request_hash"] = r->digest;
    return o;
}

}  // namespace

Command capPrefixCommand() {
    Command c;
    c.name = "cap-prefix";
    c.summary = "MG-1350: check that a capped run sent the uncapped run's requests, unchanged, up to its cap point";
    c.schema = kSchema;
    c.usage = "--capped FILE --uncapped FILE [--json]";
    c.valueOptions = {"capped", "uncapped"};
    c.run = [](const Args& a) {
        const auto cappedArg = a.value("capped"), uncappedArg = a.value("uncapped");
        if (!cappedArg || cappedArg->empty() || !uncappedArg || uncappedArg->empty())
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--capped FILE and --uncapped FILE are both required");
        // Step 2: the registered-input refusals, on both paths, before anything is read.
        const fs::path base = fs::absolute(pathFromUtf8(".")).lexically_normal();
        const fs::path cappedPath = fs::absolute(pathFromUtf8(*cappedArg)).lexically_normal();
        const fs::path uncappedPath = fs::absolute(pathFromUtf8(*uncappedArg)).lexically_normal();
        if (auto r = refusedPath(cappedPath, base, "--capped")) throw EvidenceError(kExitRefused, r->code, r->message);
        if (auto r = refusedPath(uncappedPath, base, "--uncapped")) throw EvidenceError(kExitRefused, r->code, r->message);

        Run capped = readRun(cappedPath);
        Run uncapped = readRun(uncappedPath);
        requireSupported(capped);
        requireSupported(uncapped);
        requireSingleRun(capped);
        requireSingleRun(uncapped);
        const auto diff = settingsDiff(capped.lines.front(), uncapped.lines.front());
        if (!diff.empty()) {
            std::string names;
            for (const auto& n : diff) names += (names.empty() ? "" : ", ") + n;
            refuse("cell_mismatch", "the two runs are not one cell: the settings differ in " + names);
        }
        if (!capped.capPoint) refuse("no_cap_point", "the capped run did not stop on a cap");

        const std::size_t capPoint = *capped.capPoint, prefix = capPoint - 1;
        const bool mock = capped.lines.front()["mock"].asString() == "yes";
        mg::Json rep = mg::Json::object();
        rep["schema"] = kSchema;
        rep["cap_point"] = static_cast<std::int64_t>(capPoint);
        rep["cap_code"] = capped.capCode;
        rep["prefix"] = static_cast<std::int64_t>(prefix);
        rep["uncapped_dispatches"] = static_cast<std::int64_t>(uncapped.dispatches.size());
        rep["mock"] = mock;
        rep["note"] = mock ? mg::Json("mock: proves the code path only, never a real model's evidence") : mg::Json(nullptr);
        const std::string mockText = std::string(" mock=") + (mock ? "yes" : "no") + "\n";

        // Steps 8 and 9: the uncapped run must reach past the prefix, then every position must agree.
        std::string failCode;
        std::size_t position = 0;
        std::optional<Request> mine, theirs;
        if (uncapped.dispatches.size() < prefix) {
            failCode = "evidence.cap_prefix.longer";
            position = uncapped.dispatches.size() + 1;
            mine = capped.dispatches[position - 1];
        } else if (uncapped.capPoint && *uncapped.capPoint <= prefix) {
            failCode = "evidence.cap_prefix.longer";
            position = *uncapped.capPoint;
            mine = capped.dispatches[position - 1];
            theirs = uncapped.dispatches[position - 1];
            rep["uncapped_cap_point"] = static_cast<std::int64_t>(*uncapped.capPoint);
        } else {
            for (std::size_t i = 0; i < prefix; ++i) {
                const Request& x = capped.dispatches[i];
                const Request& y = uncapped.dispatches[i];
                if (x.key != y.key || x.digest != y.digest) {
                    failCode = "evidence.cap_prefix.differs";
                    position = i + 1;
                    mine = x;
                    theirs = y;
                    break;
                }
            }
        }

        Outcome o;
        if (failCode.empty()) {
            rep["verdict"] = "pass";
            o = Outcome::ok(rep);
            o.text = "cap-prefix: pass cap_point=" + std::to_string(capPoint) + " cap_code=" + capped.capCode +
                     " prefix=" + std::to_string(prefix) + " uncapped=" + std::to_string(uncapped.dispatches.size()) + mockText;
            if (prefix == 0) *o.text += "nothing was sent before the cap point (prefix 0): nothing to compare\n";
            return o;
        }
        rep["verdict"] = "fail";
        rep["code"] = failCode;
        rep["position"] = static_cast<std::int64_t>(position);
        rep["capped"] = side(mine);
        rep["uncapped"] = side(theirs);
        o = Outcome::ok(rep);
        o.exit = kExitValidation;
        const auto show = [](const std::optional<Request>& r) { return r ? r->key + " " + r->digest : std::string("none"); };
        o.text = "cap-prefix: fail " + failCode + " position=" + std::to_string(position) + " capped=" + show(mine) +
                 " uncapped=" + show(theirs) + " cap_point=" + std::to_string(capPoint) + " prefix=" + std::to_string(prefix) +
                 mockText;
        return o;
    };
    return c;
}

}  // namespace mgevidence
