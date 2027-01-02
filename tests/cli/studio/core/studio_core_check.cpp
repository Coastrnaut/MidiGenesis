// MG-662 Qt-free checks of the studio command family core (mg_studio_cli), run in every preset including the
// core-only one. Usage:
//   r6_studio_core_check envelope    <schema.json> <fixture-song> <scratch-dir>
//   r6_studio_core_check exit_codes  <fixture-song> <scratch-dir>
//   r6_studio_core_check dry_run     <fixture-song> <scratch-dir>
//   r6_studio_core_check core_host   <fixture-song> <scratch-dir>
//   r6_studio_core_check exit_table  <docs/cli/README.md>
//   r6_studio_core_check request_read <fixture-song> <scratch-dir>   (MG-2215: bounded standard-input request read)
// Prints "r6_studio_core_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <cctype>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "stalled_stream.h"
#include "studio_core.h"
#include "studio_request_read.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;

namespace {

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    bool parsed = false;
};

RunOut runStudio(std::vector<std::string> args, const st::Host& host, const st::Registry& reg = st::builtinRegistry(),
                 const std::string& stdinText = {}) {
    std::ostringstream out, err;
    std::istringstream in(stdinText);
    RunOut r;
    r.code = st::run(args, host, out, err, in, reg);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

st::Host memoryHost() {
    st::Host h;
    h.program = "r6_studio_core_check";
    return h;
}

// Minimal JSON-schema validator for the keywords docs/cli/schema/studio-envelope.schema.json uses.
bool typeMatches(const Json& v, const std::string& t) {
    if (t == "object") return v.isObject();
    if (t == "array") return v.isArray();
    if (t == "string") return v.isString();
    if (t == "boolean") return v.isBool();
    if (t == "null") return v.isNull();
    if (t == "integer") return v.isInt();
    if (t == "number") return v.isNumber();
    return false;
}

bool validate(const Json& v, const Json& schema, const std::string& at, std::string& why) {
    if (schema.contains("const") && !(v == schema["const"])) {
        why = at + ": const mismatch";
        return false;
    }
    if (schema.contains("type")) {
        bool any = false;
        if (schema["type"].isString()) any = typeMatches(v, schema["type"].asString());
        else
            for (const auto& t : schema["type"].asArray()) any = any || typeMatches(v, t.asString());
        if (!any) {
            why = at + ": wrong type";
            return false;
        }
    }
    if (schema.contains("enum")) {
        bool any = false;
        for (const auto& e : schema["enum"].asArray()) any = any || v == e;
        if (!any) {
            why = at + ": not in enum";
            return false;
        }
    }
    if (v.isObject()) {
        if (schema.contains("required"))
            for (const auto& k : schema["required"].asArray())
                if (!v.contains(k.asString())) {
                    why = at + ": missing " + k.asString();
                    return false;
                }
        const Json& props = schema["properties"];
        for (const auto& [k, sub] : v.asObject()) {
            if (props.isObject() && props.contains(k)) {
                if (!validate(sub, props[k], at + "." + k, why)) return false;
            } else if (schema.contains("additionalProperties") && schema["additionalProperties"].isBool() &&
                       !schema["additionalProperties"].asBool()) {
                why = at + ": unexpected key " + k;
                return false;
            }
        }
    }
    if (v.isArray() && schema.contains("items"))
        for (std::size_t i = 0; i < v.size(); ++i)
            if (!validate(v.asArray()[i], schema["items"], at + "[" + std::to_string(i) + "]", why)) return false;
    return true;
}

// Schema plus the ok/result/error exclusivity the schema subset cannot express.
bool validEnvelope(const RunOut& r, const Json& schema, std::string& why) {
    if (!r.parsed) {
        why = "stdout is not one JSON document: " + r.out;
        return false;
    }
    if (r.out.empty() || r.out.back() != '\n' || r.out.find("\n}\n") + 3 != r.out.size()) {
        why = "stdout must hold exactly one document and one trailing newline";
        return false;
    }
    if (!validate(r.env, schema, "$", why)) return false;
    const bool ok = r.env["ok"].asBool();
    if (ok != r.env.contains("result") || ok == r.env.contains("error")) {
        why = "ok must come with result and without error (and the reverse)";
        return false;
    }
    return true;
}

int modeEnvelope(const fs::path& schemaPath, const std::string& song, const fs::path& scratch) {
    auto schema = Json::parse(readFile(schemaPath));
    CHECK(schema.ok());
    const st::Host host = memoryHost();
    std::string why;
    // ok
    auto info = runStudio({"studio", "info", "--input", song, "--json", "--clock", "2026-01-01T00:00:00Z", "--seed", "7"}, host);
    CHECK_MSG(info.code == 0, info.err + info.out);
    CHECK_MSG(validEnvelope(info, schema.value(), why), why);
    CHECK(info.env["ok"].asBool() && info.env["command"].asString() == "info");
    CHECK(info.env["revision"].isString() && info.env["content_hash"].isString());
    CHECK(info.env["result"]["head"]["branch"].asString() == "main");
    // Diagnostics go to stderr only: no error line, and every warning of the envelope is also printed there.
    CHECK(info.err.find("error:") == std::string::npos);
    for (const auto& w : info.env["warnings"].asArray()) CHECK(info.err.find(w.asString()) != std::string::npos);
    CHECK(info.out.find("warning:") == std::string::npos);
    auto snap = runStudio({"studio", "snapshot", "--input", song, "--json"}, host);
    CHECK_MSG(snap.code == 0, snap.err);
    CHECK_MSG(validEnvelope(snap, schema.value(), why), why);
    CHECK(snap.env["result"]["notes"].asInt() > 0);
    // unknown command -> usage 2
    auto unknown = runStudio({"studio", "nope", "--input", song, "--json"}, host);
    CHECK(unknown.code == 2);
    CHECK_MSG(validEnvelope(unknown, schema.value(), why), why);
    CHECK(unknown.env["error"]["code"].asString() == "studio.usage.unknown_command");
    CHECK(unknown.env["command"].isNull() && unknown.env["revision"].isNull());
    CHECK(unknown.err.find("studio.usage.unknown_command") != std::string::npos);
    // malformed request -> parse 4
    auto bad = runStudio({"studio", "--request", "-", "--input", song, "--json"}, host, st::builtinRegistry(), "{not json");
    CHECK(bad.code == 4);
    CHECK_MSG(validEnvelope(bad, schema.value(), why), why);
    CHECK(bad.env["error"]["code"].asString() == "studio.parse.json");
    // wrong schema -> 4
    auto wrong = runStudio({"studio", "--request", "-", "--input", song, "--json"}, host, st::builtinRegistry(),
                           R"({"schema":"mg.studio.cli/9","command":"info"})");
    CHECK(wrong.code == 4 && wrong.env["error"]["code"].asString() == "studio.parse.schema");
    // non-object params -> 4
    auto params = runStudio({"studio", "--request", "-", "--input", song, "--json"}, host, st::builtinRegistry(),
                            R"({"command":"info","params":[1]})");
    CHECK(params.code == 4 && params.env["error"]["code"].asString() == "studio.parse.params");
    CHECK_MSG(validEnvelope(params, schema.value(), why), why);
    // a valid request document on stdin
    auto req = runStudio({"studio", "--request", "-", "--input", song, "--json"}, host, st::builtinRegistry(),
                         R"({"schema":"mg.studio.cli/1","command":"do","params":{"command":"branch.list"}})");
    CHECK_MSG(req.code == 0, req.err + req.out);
    CHECK_MSG(validEnvelope(req, schema.value(), why), why);
    CHECK(req.env["result"]["branches"].isArray());
    // request command words mismatch -> 2
    auto mismatch = runStudio({"studio", "snapshot", "--request", "-", "--input", song, "--json"}, host, st::builtinRegistry(),
                              R"({"command":"info"})");
    CHECK(mismatch.code == 2 && mismatch.env["error"]["code"].asString() == "studio.usage.request_mismatch");
    // a request larger than 1 MiB -> 4, nothing executed
    std::string big = R"({"command":"info","params":{"pad":")" + std::string(st::kMaxRequestBytes, 'x') + "\"}}";
    auto large = runStudio({"studio", "--request", "-", "--input", song, "--json"}, host, st::builtinRegistry(), big);
    CHECK(large.code == 4 && large.env["error"]["code"].asString() == "ws.command.size");
    (void)scratch;
    std::printf("r6_studio_core_check: OK envelope\n");
    return 0;
}

int modeExitCodes(const std::string& song, const fs::path& scratch) {
    // The built-in registry validates.
    CHECK(st::builtinRegistry().validate().ok());
    // A row declaring a code outside the table fails registration.
    {
        st::Registry r;
        st::addBuiltinCommands(r);
        r.add({"lab bad", "declares 11", nullptr, false, {0, 1, 2, 11}, [](st::Invocation&) { return mg::Result<Json>(Json::object()); }});
        auto v = r.validate();
        CHECK(!v.ok() && v.error().code == "studio.registry.exit_code");
        // ... and run() refuses to execute anything with an invalid table (internal error, exit 1).
        std::ostringstream o, e;
        std::istringstream in;
        CHECK(st::run({"studio", "info", "--input", song, "--json"}, memoryHost(), o, e, in, r) == 1);
    }
    {
        st::Registry r;
        r.add({"lab nozero", "misses 1", nullptr, false, {0, 2}, [](st::Invocation&) { return mg::Result<Json>(Json::object()); }});
        CHECK(r.validate().error().code == "studio.registry.exit_code");
        st::Registry d;
        d.add({"x", "", nullptr, false, {0, 1, 2}, [](st::Invocation&) { return mg::Result<Json>(Json::object()); }});
        d.add({"x", "", nullptr, false, {0, 1, 2}, [](st::Invocation&) { return mg::Result<Json>(Json::object()); }});
        CHECK(d.validate().error().code == "studio.registry.name");
    }
    // Every documented studio error code maps to its documented exit code (families tested with a member).
    for (const auto& row : st::studioErrorCodes()) {
        std::string code(row.code);
        if (code.size() > 2 && code.substr(code.size() - 2) == ".*") code = code.substr(0, code.size() - 1) + "example";
        CHECK_MSG(st::exitCodeFor(code) == row.exit, code);
        CHECK(st::inExitTable(row.exit));
    }
    CHECK(st::exitCodeFor("studio.song.attempts_failed") == st::exitCodeFor("studio.song.plan"));  // MG-5330
    CHECK(st::exitCodeFor("send.rights_record_failed") == 8);  // MG-4616: as the other consent refusals; nothing was sent
    // Workspace codes keep the numbers midigenesis_ws always gave them (golden list).
    const std::map<std::string, int> golden = {
        {"ws.service.stale", 7}, {"ws.cli.in_use", 7}, {"ws.store.busy", 7},     {"ws.import.not_empty", 7}, {"ws.cli.usage", 2},
        {"ws.service.branch", 2}, {"ws.command.parse", 4}, {"ws.command.size", 4}, {"ws.blob.hash", 5},     {"ws.envelope.x", 5},
        {"ws.cli.export", 6},     {"ws.import.format", 2}, {"ws.import.plan", 5},  {"ws.health.low_space", 7}, {"ws.album.parse", 4},
        {"ws.album.export.io", 6}, {"ws.album.stale", 7},  {"ws.album.other", 5},  {"ws.store.open", 3},     {"ws.cli.not_found", 3},
        {"ws.merge.conflicts", 7}, {"ws.merge.unknown", 2}, {"ws.service.lock_override_required", 7}, {"ws.service.lock_change_content", 7}, {"ws.merge.no_ancestor", 5}, {"ws.bridge.token", 2}, {"anything.else", 3}};
    for (const auto& [code, exit] : golden) CHECK_MSG(st::exitCodeFor(code) == exit, code);
    // Total mapping: any string maps into the table.
    for (const char* c : {"", "studio.", "studio.unknown", "x", "ws.", "provider.http", "studio.provider.timeout", "studio.consent.missing"})
        CHECK_MSG(st::inExitTable(st::exitCodeFor(c)), c);
    // A throwing handler is an internal error (1), never a verdict.
    {
        st::Registry r;
        st::addBuiltinCommands(r);
        r.add({"lab boom", "throws", nullptr, false, {0, 1, 2}, [](st::Invocation&) -> mg::Result<Json> { throw std::runtime_error("boom"); }});
        auto x = runStudio({"studio", "lab", "boom", "--input", song, "--json"}, memoryHost(), r);
        CHECK(x.code == 1 && x.env["error"]["code"].asString() == "studio.internal");
        // A verdict-bearing check that ran exits 0 and reports result.outcome.
        r.add({"lab verdict", "diverges", nullptr, false, {0, 1, 2}, [](st::Invocation&) {
                   Json j = Json::object();
                   j["outcome"] = "diverged";
                   return mg::Result<Json>(j);
               }});
        auto v = runStudio({"studio", "lab", "verdict", "--input", song, "--json"}, memoryHost(), r);
        CHECK(v.code == 0 && v.env["result"]["outcome"].asString() == "diverged");
    }
    // Observed exits of the built-in commands lie within their declarations.
    const fs::path existing = scratch / "exists.mid";
    std::ofstream(existing, std::ios::binary) << "x";
    struct Case {
        std::vector<std::string> args;
        std::string command;
        int expect;
    };
    const std::vector<Case> cases = {
        {{"studio", "info", "--input", song}, "info", 0},
        {{"studio", "info", "--input", (scratch / "missing.mgl").string()}, "info", 3},
        {{"studio", "info", "--input", song, "--branch", "nope"}, "info", 2},
        {{"studio", "info", "--input", song, "--base-revision", "rev_0"}, "info", 7},
        {{"studio", "info", "--input", song, "--clock", "yesterday"}, "info", 2},
        {{"studio", "snapshot", "--input", song, "--out", existing.string()}, "snapshot", 7},
        {{"studio", "snapshot", "--input", song, "--out", (scratch / "x.txt").string()}, "snapshot", 2},
        {{"studio", "snapshot", "--input", song, "--out", (scratch / "no" / "dir.mid").string()}, "snapshot", 3},
        {{"studio", "do", "branch.list", "--input", song}, "do", 0},
        {{"studio", "do", "nope.cmd", "--input", song}, "do", 4},
        {{"studio", "do", "branch.create", "--input", song, "--params", R"({"name":"a","kind":"bogus","from":"main"})"}, "do", 4},
    };
    for (const auto& c : cases) {
        auto args = c.args;
        args.push_back("--json");
        auto r = runStudio(args, memoryHost());
        CHECK_MSG(r.code == c.expect, c.args[1] + " expected " + std::to_string(c.expect) + " got " + std::to_string(r.code) + ": " + r.err);
        const auto* row = st::builtinRegistry().find(c.command);
        CHECK(row != nullptr);
        bool declared = false;
        for (int d : row->exitCodes) declared = declared || d == r.code;
        CHECK_MSG(declared, c.command + " exit " + std::to_string(r.code) + " not declared");
    }
    // RP-179 C07-R3 / C07 #6: `studio do` clears a lock only with --allow-lock-override; a lock_change that also edits the
    // material it unlocks is refused even with it.
    {
        auto lockSong = [](bool locked, int pitch) {
            mg::Composition c;
            c.title = "Locks";
            mg::Track t;
            t.id = c.allocateId();
            t.name = "Lead";
            mg::Note n;
            n.id = c.allocateId();
            n.start = 0;
            n.duration = 480;
            n.pitch = pitch;
            n.locked = locked;
            t.notes.push_back(n);
            c.tracks.push_back(t);
            return c;
        };
        const fs::path lockedPath = scratch / "locked.mgproj";
        CHECK(mg::saveProject(lockedPath.string(), lockSong(true, 60)).ok());
        auto head = runStudio({"studio", "do", "snapshot.read", "--input", lockedPath.string(), "--json", "--params", R"({"branch":"main"})"},
                              memoryHost());
        CHECK_MSG(head.code == 0, head.err);
        CHECK(head.env["result"]["locks"]["notes"].size() == 1);
        auto unlockParams = [&](int pitch) {
            Json p = Json::object();
            p["branch"] = "main";
            p["base"] = head.env["result"]["token"].asString();
            p["kind"] = "lock_change";
            p["reason"] = "unlock";
            p["score"] = mg::toJson(lockSong(false, pitch));
            return p.dump();
        };
        auto refused = runStudio({"studio", "do", "change.commit", "--input", lockedPath.string(), "--json", "--params", unlockParams(60)},
                                 memoryHost());
        CHECK_MSG(refused.code == 7 && refused.env["error"]["code"].asString() == "ws.service.lock_override_required", refused.out);
        auto mixed = runStudio({"studio", "do", "change.commit", "--input", lockedPath.string(), "--json", "--allow-lock-override", "--params",
                                unlockParams(64)},
                               memoryHost());
        CHECK_MSG(mixed.code == 7 && mixed.env["error"]["code"].asString() == "ws.service.lock_change_content", mixed.out);
        auto allowed = runStudio({"studio", "do", "change.commit", "--input", lockedPath.string(), "--json", "--allow-lock-override",
                                  "--params", unlockParams(60)},
                                 memoryHost());
        CHECK_MSG(allowed.code == 0 && allowed.env["result"]["sequence"].asInt() == 3, allowed.out + allowed.err);
    }
    std::printf("r6_studio_core_check: OK exit_codes\n");
    return 0;
}

int modeDryRun(const std::string& song, const fs::path& scratch) {
    const std::string before = readFile(song);
    const st::Host host = memoryHost();
    // A write command: the dry run reports the proposed result, persists nothing, same exit code as the real run.
    const std::vector<std::string> create = {"studio", "do", "branch.create", "--input", song, "--json", "--clock", "2026-01-01T00:00:00Z",
                                             "--seed", "3", "--params", R"({"name":"try","kind":"draft","from":"main"})"};
    auto dryArgs = create;
    dryArgs.push_back("--dry-run");
    auto dry = runStudio(dryArgs, host);
    auto real = runStudio(create, host);
    CHECK_MSG(dry.code == 0 && real.code == 0, dry.err + real.err);
    CHECK(dry.env["dry_run"].asBool() && !real.env["dry_run"].asBool());
    CHECK(dry.env["result"]["name"].asString() == "try");
    CHECK(dry.env["result"] == real.env["result"]);
    CHECK(dry.env["content_hash"] == real.env["content_hash"]);
    CHECK(readFile(song) == before);  // the input is only read
    // An output file: the dry run writes nothing and says so; the real run writes it.
    const fs::path out = scratch / "dry.mid";
    std::error_code ec;
    fs::remove(out, ec);
    auto d2 = runStudio({"studio", "snapshot", "--input", song, "--out", out.string(), "--json", "--dry-run"}, host);
    CHECK_MSG(d2.code == 0, d2.err);
    CHECK(!fs::exists(out));
    CHECK(d2.env["result"]["output"]["written"].asBool() == false);
    auto r2 = runStudio({"studio", "snapshot", "--input", song, "--out", out.string(), "--json"}, host);
    CHECK(r2.code == 0 && fs::exists(out));
    CHECK(r2.env["result"]["output"]["written"].asBool());
    CHECK(r2.env["result"]["output"]["sha256"] == d2.env["result"]["output"]["sha256"]);
    // Refusals give the same exit code in a dry run (existing output 7, unknown workspace command 4).
    const std::string outBytes = readFile(out);
    auto d3 = runStudio({"studio", "snapshot", "--input", song, "--out", out.string(), "--json", "--dry-run"}, host);
    auto r3 = runStudio({"studio", "snapshot", "--input", song, "--out", out.string(), "--json"}, host);
    CHECK(d3.code == 7 && r3.code == 7 && d3.env["error"]["code"].asString() == "studio.output.exists");
    CHECK(readFile(out) == outBytes);
    auto d4 = runStudio({"studio", "do", "no.such", "--input", song, "--json", "--dry-run"}, host);
    auto r4 = runStudio({"studio", "do", "no.such", "--input", song, "--json"}, host);
    CHECK(d4.code == 4 && r4.code == 4);
    // The host contract: a project opener is told about dry runs and writes, and its scratch store is what runs.
    {
        struct Seen {
            bool called = false, write = false, dry = false;
        };
        auto seen = std::make_shared<Seen>();
        st::Host h;
        h.program = "test";
        h.openProject = [seen](const std::string&, bool write, bool dryRun) -> mg::Result<st::ProjectAccess> {
            seen->called = true;
            seen->write = write;
            seen->dry = dryRun;
            auto store = std::make_shared<mg::ws::MemoryWorkspaceStore>();
            auto svc = mg::ws::WorkspaceService::create(*store, "scratch copy");
            if (!svc.ok()) return svc.error();
            st::ProjectAccess a;
            a.store = store;
            return a;
        };
        auto r = runStudio({"studio", "do", "branch.create", "--project", (scratch / "proj").string(), "--json", "--dry-run", "--params",
                            R"({"name":"try","kind":"draft","from":"main"})"},
                           h);
        CHECK_MSG(r.code == 0, r.err);
        CHECK(seen->called && seen->write && seen->dry);
        auto ro = runStudio({"studio", "info", "--project", (scratch / "proj").string(), "--json"}, h);
        CHECK(ro.code == 0 && !seen->write && !seen->dry);
    }
    // MG-883 FR-008: when the stored events can't be read for the count of pinned runs, the run fails with the store's own
    // reason and writes nothing. Only the first reading fails, so a run that goes on with a guessed count would succeed.
    {
        struct FirstReadFails final : mg::ws::WorkspaceStore {
            mg::ws::MemoryWorkspaceStore inner;
            int reads = 0, writes = 0;
            bool fail = false;
            mg::Result<std::unique_ptr<mg::ws::StoreReader>> read() override {
                if (++reads == 1 && fail) return mg::Error{"ws.store.io", "planted: the song's records cannot be read"};
                return inner.read();
            }
            mg::Result<std::unique_ptr<mg::ws::StoreTransaction>> write() override {
                ++writes;
                return inner.write();
            }
            bool readOnly() const override { return inner.readOnly(); }
        };
        for (const bool fail : {false, true}) {
            auto store = std::make_shared<FirstReadFails>();
            CHECK(mg::ws::WorkspaceService::create(store->inner, "pinned").ok());
            store->fail = fail;
            st::Host h;
            h.program = "test";
            h.openProject = [store](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
                st::ProjectAccess a;
                a.store = store;
                return a;
            };
            auto r = runStudio({"studio", "do", "branch.create", "--project", (scratch / "proj").string(), "--json", "--seed", "7", "--clock",
                                "2030-01-01T00:00:00Z", "--params", R"({"name":"try","kind":"draft","from":"main"})"},
                               h);
            if (!fail) {
                CHECK_MSG(r.code == 0 && store->writes > 0, r.out + r.err);
            } else {
                CHECK_MSG(r.code != 0 && r.env["error"]["code"].asString() == "ws.store.io" && store->writes == 0, r.out + r.err);
            }
        }
    }
    std::printf("r6_studio_core_check: OK dry_run\n");
    return 0;
}

// MG-4917: which options count as read. `range gate --append FILE --out FILE` adds to FILE and stays allowed.
int keepInputsRule(const fs::path& scratch) {
    const auto at = [&](const char* name) { return (scratch / name).string(); };
    for (const char* name : {"keep_a.json", "keep_b.json", "keep_c.json", "keep_d.json", "keep_e,f.json"}) std::ofstream(scratch / name) << "{}";
    mg::ws::MemoryWorkspaceStore store;
    auto svc = mg::ws::WorkspaceService::create(store, "keep");
    CHECK(svc.ok());
    const auto code = [&](const std::vector<std::pair<std::string, std::string>>& options, const std::string& output) {
        Json params = Json::object();
        for (const auto& [k, v] : options) params[k] = v;
        st::Invocation inv(svc.value(), params);
        const auto kept = inv.keepInputs({output});
        return kept.ok() ? std::string() : kept.error().code;
    };
    const std::string a = at("keep_a.json"), b = at("keep_b.json"), refused = "studio.usage.output_is_input";
    CHECK(code({{"append", a}, {"out", a}}, a).empty());
    CHECK(code({{"profile_file", b}, {"out", a}}, a).empty());
    CHECK(code({{"profile_file", a}, {"out", a}}, a) == refused);
    CHECK(code({{"set", "funk200=" + a + "," + b}, {"out", b}}, b) == refused);
    CHECK(code({{"set", "funk200=" + a + "," + b}, {"out", a}}, a) == refused);
    CHECK(code({{"scored", "funk=" + a}, {"out", a}}, a) == refused);
    const std::string c = at("keep_c.json"), d = at("keep_d.json");
    for (const auto& file : {a, b, c, d}) {  // every file of a longer list, with and without a name
        CHECK(code({{"set", "funk200=" + a + "," + b + "," + c + "," + d}, {"out", file}}, file) == refused);
        CHECK(code({{"files", a + "," + b + "," + c + "," + d}, {"out", file}}, file) == refused);
    }
    CHECK(code({{"set", "funk200=" + a + "," + b}, {"out", c}}, c).empty());
    const std::string odd = at("keep_e,f.json");  // a name that holds a comma
    CHECK(code({{"set", "funk200=" + a + "," + odd}, {"out", odd}}, odd) == refused);
    CHECK(code({{"coverage", a}, {"out", a}}, a) == refused);  // range gate reads --coverage; metrics batch says that it writes it
    for (const std::string kind : {"mock:", "replay:"}) {  // MG-4870: the file after the kind of provider
        CHECK(code({{"provider", kind + a}, {"out", a}}, a) == refused);
        CHECK(code({{"provider", kind + a}, {"out", b}}, b).empty());
    }
    CHECK(code({{"out", at("keep_new.json")}}, at("keep_new.json")).empty());
    return 0;
}

int modeCoreHost(const std::string& song, const fs::path& scratch) {
    if (keepInputsRule(scratch) != 0) return 1;
    const st::Host host = memoryHost();  // no project opener: the Qt-free host
    auto p = runStudio({"studio", "info", "--project", (scratch / "proj").string(), "--json"}, host);
    CHECK(p.code == 7 && p.env["error"]["code"].asString() == "studio.host.no_persistent_store");
    // A row that needs the persistent store is refused with 7 even with --input.
    st::Registry r;
    st::addBuiltinCommands(r);
    r.add({"lab persist", "needs the store", nullptr, true, {0, 1, 2, 7}, [](st::Invocation&) { return mg::Result<Json>(Json::object()); }});
    auto q = runStudio({"studio", "lab", "persist", "--input", song, "--json"}, host, r);
    CHECK(q.code == 7 && q.env["error"]["code"].asString() == "studio.host.no_persistent_store");
    // Realise in memory: a parseable SMF with the reported hash.
    const fs::path out = scratch / "core_host.mid";
    std::error_code ec;
    fs::remove(out, ec);
    auto s = runStudio({"studio", "snapshot", "--input", song, "--out", out.string(), "--json"}, host);
    CHECK_MSG(s.code == 0, s.err);
    const std::string bytes = readFile(out);
    CHECK(mg::sha256Hex(bytes) == s.env["result"]["output"]["sha256"].asString());
    auto smf = mg::midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    CHECK(smf.ok());
    // No song, or both sources: usage.
    CHECK(runStudio({"studio", "info", "--json"}, host).code == 2);
    std::printf("r6_studio_core_check: OK core_host\n");
    return 0;
}

std::vector<std::string> cells(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 1; i < line.size(); ++i) {
        if (line[i] == '|') {
            std::size_t a = cur.find_first_not_of(' '), b = cur.find_last_not_of(' ');
            out.push_back(a == std::string::npos ? std::string() : cur.substr(a, b - a + 1));
            cur.clear();
        } else {
            cur += line[i];
        }
    }
    return out;
}

int modeExitTable(const fs::path& doc) {
    std::istringstream in(readFile(doc));
    std::string line, section;
    // code -> (key, flags per binary)
    struct DocRow {
        std::string key;
        bool legacy, ws, studio;
    };
    std::map<int, DocRow> rows;
    std::map<std::string, int> errorRows;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("## ", 0) == 0) section = line.substr(3);
        if (line.rfind("|", 0) != 0) continue;
        auto c = cells(line);
        if (section == "Exit codes" && c.size() == 6 && !c[0].empty() && std::isdigit(static_cast<unsigned char>(c[0][0]))) {
            rows[std::stoi(c[0])] = DocRow{c[1], c[2] == "yes", c[3] == "yes", c[4] == "yes"};
        }
        if (section == "Error codes" && c.size() == 2 && (c[0].rfind("studio.", 0) == 0 || c[0].rfind("orch.", 0) == 0 || c[0].rfind("send.", 0) == 0 || c[0].rfind("listen.", 0) == 0 || c[0].rfind("capability.", 0) == 0 || c[0].rfind("range.", 0) == 0)) errorRows[c[0]] = std::stoi(c[1]);
    }
    CHECK_MSG(!rows.empty(), "no exit-code table in " + doc.string());
    // Each code table equals the doc's column, key for key.
    auto compare = [&](const std::vector<st::ExitRow>& table, int column, const char* name) -> bool {
        std::set<int> codes;
        for (const auto& r : table) {
            codes.insert(r.code);
            auto it = rows.find(r.code);
            if (it == rows.end() || it->second.key != r.key) {
                std::fprintf(stderr, "%s: code %d key '%s' differs from the documented table\n", name, r.code, std::string(r.key).c_str());
                return false;
            }
            const bool flag = column == 0 ? it->second.legacy : column == 1 ? it->second.ws : it->second.studio;
            if (!flag) {
                std::fprintf(stderr, "%s: code %d is used but not marked yes in the documented table\n", name, r.code);
                return false;
            }
        }
        for (const auto& [code, row] : rows) {
            const bool flag = column == 0 ? row.legacy : column == 1 ? row.ws : row.studio;
            if (flag && !codes.count(code)) {
                std::fprintf(stderr, "%s: documented code %d is not in the code table\n", name, code);
                return false;
            }
        }
        return true;
    };
    CHECK(compare(st::legacyExitTable(), 0, "midigenesis"));
    CHECK(compare(st::workspaceExitTable(), 1, "midigenesis_ws"));
    CHECK(compare(st::exitTable(), 2, "studio"));
    // No number carries two meanings across the binaries.
    std::map<int, std::string> meaning;
    for (const auto* t : {&st::legacyExitTable(), &st::workspaceExitTable(), &st::exitTable()})
        for (const auto& r : *t) {
            auto [it, inserted] = meaning.emplace(r.code, std::string(r.key));
            CHECK_MSG(inserted || it->second == r.key, "exit code " + std::to_string(r.code) + " has two meanings");
        }
    // Negative control: a conflicting table is detected by the same rule.
    {
        std::vector<st::ExitRow> conflicting = st::legacyExitTable();
        conflicting.back().key = "generation";
        bool conflict = false;
        for (const auto& r : conflicting)
            if (meaning.count(r.code) && meaning[r.code] != r.key) conflict = true;
        CHECK(conflict);
    }
    // Every documented studio error code maps to its documented exit; every code-side row is documented.
    CHECK(errorRows.size() == st::studioErrorCodes().size());
    for (const auto& row : st::studioErrorCodes()) {
        auto it = errorRows.find(std::string(row.code));
        CHECK_MSG(it != errorRows.end() && it->second == row.exit, std::string(row.code));
    }
    std::printf("r6_studio_core_check: OK exit_table\n");
    return 0;
}

}  // namespace

// MG-2215: the request read from standard input stops at the size limit and at the time limit without end of input.
int modeRequestRead(const std::string& song, const fs::path& scratch) {
    using namespace std::chrono;
    using st::RequestReadOutcome;
    const std::size_t kMax = st::kMaxRequestBytes;
    const auto shortLimit = milliseconds(300);
    // normal: ends within both limits, exact text
    {
        std::istringstream in(R"({"command":"info"})");
        auto r = st::readBoundedRequest(in, kMax, shortLimit);
        CHECK(r.outcome == RequestReadOutcome::complete && r.text == R"({"command":"info"})");
    }
    // exactly the limit, then end of input: complete (inclusive)
    {
        std::istringstream in(std::string(kMax, 'x'));
        auto r = st::readBoundedRequest(in, kMax, seconds(10));
        CHECK(r.outcome == RequestReadOutcome::complete && r.text.size() == kMax);
    }
    // one byte over the limit, then a stall: oversize at once, without end of input
    {
        auto s = mgtest::makeStalled(std::string(kMax + 1, 'x'));
        const auto t0 = steady_clock::now();
        auto r = st::readBoundedRequest(*s.in, kMax, seconds(20));
        const auto took = duration_cast<milliseconds>(steady_clock::now() - t0).count();
        s.release();
        CHECK_MSG(r.outcome == RequestReadOutcome::oversize && r.text.empty(), std::to_string(took));
        CHECK_MSG(took < 5000, std::to_string(took));
    }
    // a partial request, then a stall: timeout at the limit, partial bytes discarded
    {
        auto s = mgtest::makeStalled(R"({"command":)");
        const auto t0 = steady_clock::now();
        auto r = st::readBoundedRequest(*s.in, kMax, shortLimit);
        const auto took = duration_cast<milliseconds>(steady_clock::now() - t0).count();
        CHECK(r.outcome == RequestReadOutcome::timeout && r.text.empty());
        CHECK_MSG(took >= 300 && took < 5000, std::to_string(took));
        CHECK(st::requestReaderAbandoned());
        s.release();
    }
    // a slow drip that has not ended when the limit passes: timeout (the limit covers the whole read)
    {
        auto s = mgtest::makeStalled(std::string(4000, 'x'), 100, milliseconds(50));
        auto r = st::readBoundedRequest(*s.in, kMax, shortLimit);
        CHECK(r.outcome == RequestReadOutcome::timeout && r.text.empty());
        s.release();
    }
    // the CLI route with the documented 30-second limit: refused ws.command.timeout, exit 4, nothing executed
    {
        auto s = mgtest::makeStalled(R"({"command":)");
        std::ostringstream out, err;
        const auto t0 = steady_clock::now();
        const int code = st::run({"studio", "--request", "-", "--input", song, "--json"}, memoryHost(), out, err, *s.in,
                                 st::builtinRegistry());
        const auto took = duration_cast<seconds>(steady_clock::now() - t0).count();
        s.release();
        auto env = Json::parse(out.str());
        CHECK_MSG(env.ok(), out.str() + err.str());
        CHECK_MSG(code == 4 && env.value()["error"]["code"].asString() == "ws.command.timeout", out.str());
        CHECK(env.value()["error"]["message"].asString().find("30 seconds") != std::string::npos);
        CHECK_MSG(took >= st::kRequestReadSeconds && took < st::kRequestReadSeconds + 10, std::to_string(took));
    }
    // the CLI route with an oversize stalled request: ws.command.size, exit 4, at once
    {
        auto s = mgtest::makeStalled(std::string(kMax + 1, 'x'));
        std::ostringstream out, err;
        const auto t0 = steady_clock::now();
        const int code = st::run({"studio", "--request", "-", "--input", song, "--json"}, memoryHost(), out, err, *s.in,
                                 st::builtinRegistry());
        const auto took = duration_cast<seconds>(steady_clock::now() - t0).count();
        s.release();
        auto env = Json::parse(out.str());
        CHECK_MSG(env.ok() && code == 4 && env.value()["error"]["code"].asString() == "ws.command.size", out.str());
        CHECK(took < 5);
    }
    (void)scratch;
    std::printf("r6_studio_core_check: OK request_read\n");
    return 0;
}

MG_TEST_MAIN_ARGS(r6_studio_core_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_studio_core_check MODE ARGS...\n");
        return 2;
    }
    const std::string mode = argv[1];
    try {
        if (mode == "exit_table") return modeExitTable(argv[2]);
        if (mode == "envelope" && argc == 5) {
            fs::create_directories(argv[4]);
            return modeEnvelope(argv[2], argv[3], argv[4]);
        }
        if (argc == 4) {
            fs::create_directories(argv[3]);
            if (mode == "exit_codes") return modeExitCodes(argv[2], argv[3]);
            if (mode == "dry_run") return modeDryRun(argv[2], argv[3]);
            if (mode == "core_host") return modeCoreHost(argv[2], argv[3]);
            if (mode == "request_read") return modeRequestRead(argv[2], argv[3]);
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode or arguments\n");
    return 2;
}
