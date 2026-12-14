// MG-677 (R6-043) check cli.r6_audit_export: `studio audit export <audit> --out F` through the shipped Qt-free host
// midigenesis_studio_core. The audit is recorded in process from mock calls (scripted mock, offline local and cloud
// doubles; no I/O, 0 USD) with planted prompt, answer, tool argument and key-like strings in its opt-in transcript, its
// latencies fixed, and written as raw JSON, as an `MGAUDIT1 plain <sha256>` file and as a DPAPI-header stub. Checks:
// exit 0 with outcome `exported` and output equal to the committed golden; a second run byte-identical with an identical
// envelope; no planted string in the file or the envelope; exit 3 for a missing output folder (nothing written), a
// missing audit and an encrypted audit; exit 2 without the audit argument or --out; exit 4 for a non-audit and for a
// plain file with a wrong hash; a priced run; exit 7 for an existing output (bytes unchanged); a dry run writes nothing.
// Usage: r6_audit_export_check <midigenesis_studio_core> <golden.jsonl> <work dir> [--write-golden]
#include "mg_test_main.h"

#include <cstdio>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace {
using namespace mg;
using namespace mg::ai;
namespace fs = std::filesystem;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

std::string plantedKey() { return std::string("sk-") + "ant-" + "api03-" + "plantedExportKey0123456789"; }
const std::string kPrompt = "PLANTED_PROMPT_TEXT_r6_export";
const std::string kAnswer = "PLANTED_ANSWER_TEXT_r6_export";
const std::string kToolArg = "PLANTED_TOOL_ARGUMENT_r6_export";
const std::string kToolName = "planted_tool_name_r6x";

bool hasPlanted(const std::string& s) {
    return s.find(kPrompt) != std::string::npos || s.find(kAnswer) != std::string::npos || s.find(kToolArg) != std::string::npos ||
           s.find(kToolName) != std::string::npos || s.find("plantedExportKey") != std::string::npos || s.find("sk-ant") != std::string::npos;
}

StructuredResponse okResponse(const std::string& model) {
    StructuredResponse r;
    r.ok = true;
    r.text = kAnswer + " " + plantedKey();
    r.toolCalls.push_back({"call_1", kToolName, Json(JsonObject{{"arg", Json(kToolArg)}})});
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {120, 48, 9, 33, true, 0};
    r.model = model;
    r.requestId = "req_" + plantedKey();
    return r;
}

StructuredRequest request(const std::string& model) {
    StructuredRequest q;
    q.model = model;
    q.maxTokens = 256;
    q.system = "system " + kPrompt;
    q.turns.push_back({"user", kPrompt + " " + plantedKey()});
    ToolDefinition t;
    t.name = kToolName;
    t.description = "planted";
    t.inputSchema = Json(JsonObject{{"type", Json("object")}, {"properties", Json::object()}, {"additionalProperties", Json(false)}});
    q.tools.push_back(t);
    return q;
}

class KindDouble : public ModelProvider {
public:
    KindDouble(std::string name, ProviderKind kind, bool remote) : name_(std::move(name)), kind_(kind), remote_(remote) {}
    std::string name() const override { return name_; }
    bool isMock() const override { return false; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.kind = kind_;
        c.remote = remote_;
        c.toolUse = c.structuredOutput = c.systemPrompt = true;
        c.maxOutputTokens = 1024;
        return c;
    }
    StructuredResponse send(const StructuredRequest& req) override {
        auto r = okResponse(req.model);
        r.providerName = name_;
        r.providerKind = kind_;
        return r;
    }

private:
    std::string name_;
    ProviderKind kind_;
    bool remote_;
};

SessionAudit buildAudit() {
    SessionAudit a;
    a.sessionId = "r6-audit-export";
    a.appVersion = "fixture";
    a.createdUtc = "2026-01-01T00:00:00.000Z";
    ProviderCapabilities mc;
    mc.kind = ProviderKind::Mock;
    mc.toolUse = mc.structuredOutput = mc.systemPrompt = true;
    mc.maxOutputTokens = 1024;
    StructuredResponse fail;
    fail.failure = makeFailure(FailureKind::Timeout, "net.timeout", "planted " + kAnswer);
    fail.model = "mock-model";
    ScriptedModelProvider mock("scripted-mock", mc, {okResponse("mock-model"), okResponse("mock-model"), fail});
    {
        RecordingProvider rec(mock, a, true, PrivacyPolicy{});  // opt-in transcript with planted content
        for (int i = 0; i < 3; ++i) rec.send(request("mock-model"));
    }
    KindDouble cloud("claude", ProviderKind::Claude, true);
    {
        RecordingProvider rec(cloud, a, true, PrivacyPolicy{});
        rec.send(request("claude-model-fixture"));
    }
    a.localModel = {"llama.cpp", "gguf", "Q4_K_M"};
    KindDouble local("lmstudio-local", ProviderKind::LocalCompatible, false);
    {
        RecordingProvider rec(local, a, true, PrivacyPolicy{});
        rec.send(request("qwen/qwen3.8-27b"));
        rec.send(request("qwen/qwen3.8-27b"));
    }
    // One wrapper per provider numbers its own calls; the merged session audit numbers them once.
    for (std::size_t i = 0; i < a.records.size(); ++i) a.records[i].seq = static_cast<int>(i) + 1;
    std::int64_t ms = 100;
    for (auto& r : a.records) r.latencyMs = (ms += 37);
    a.records[2].latencyMs.reset();
    return a;
}

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
void writeFile(const fs::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
}

struct Run {
    int exit = -1;
    std::string out, err;
};

std::string q(const fs::path& p) { return "\"" + p.string() + "\""; }

Run run(const std::string& exe, const std::string& args, const fs::path& errFile) {
    Run r;
    const std::string cmd = "\"" + exe + "\" " + args + " 2>" + q(errFile);
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + "\"").c_str(), "r");
#else
    FILE* p = popen(cmd.c_str(), "r");
#endif
    if (!p) return r;
    char buf[4096];
    while (std::fgets(buf, sizeof buf, p)) r.out += buf;
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int waitStatus = pclose(p);  // POSIX wait status: decode the exit code
    r.exit = WIFEXITED(waitStatus) ? WEXITSTATUS(waitStatus) : -1;
#endif
    r.err = readFile(errFile);
    return r;
}

Json env(const Run& r) {
    auto j = Json::parse(r.out);
    return j.ok() ? j.value() : Json();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_audit_export_check, int argc, char** argv) {
    if (argc < 4) {
        std::printf("r6_audit_export_check: FAIL usage: <midigenesis_studio_core> <golden.jsonl> <work dir> [--write-golden]\n");
        return 2;
    }
    const std::string exe = argv[1];
    const fs::path golden = argv[2];
    const fs::path work = argv[3];
    const bool writeGolden = argc > 4 && std::string(argv[4]) == "--write-golden";
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work / "out", ec);
    const fs::path errFile = work / "stderr.txt";

    const SessionAudit audit = buildAudit();
    const std::string json = auditToJson(audit).dump(2);
    check(hasPlanted(json), "fixture audit holds the planted transcript content (precondition)");
    const fs::path raw = work / "audit.json";
    writeFile(raw, json);
    const fs::path plain = work / "audit.mgaudit";
    writeFile(plain, "MGAUDIT1 plain " + sha256Hex(json) + "\n" + json);
    const fs::path badPlain = work / "bad.mgaudit";
    writeFile(badPlain, "MGAUDIT1 plain " + std::string(64, '0') + "\n" + json);
    const fs::path dpapi = work / "enc.mgaudit";
    writeFile(dpapi, "MGAUDIT1 dpapi\nAAAA\n");
    const fs::path notAudit = work / "not-audit.json";
    writeFile(notAudit, R"({"format":"something-else","records":[]})");

    // US2-1
    const fs::path out1 = work / "out" / "a.jsonl";
    Run r1 = run(exe, "studio audit export " + q(raw) + " --out " + q(out1) + " --json", errFile);
    Json e1 = env(r1);
    check(r1.exit == 0, "export exits 0 (got " + std::to_string(r1.exit) + "): " + r1.err);
    check(e1["ok"].asBool() && e1["command"].asString() == "audit export", "envelope ok, command audit export");
    const Json& res = e1["result"];
    check(res["outcome"].asString() == "exported", "result.outcome exported");
    check(res["records"].asInt() == 6 && res["overflow"].asInt() == 0, "result records 6, overflow 0");
    check(res["calls"].size() == 6, "result calls 6");
    for (const auto& c : res["calls"].asArray())
        for (const char* k : {"provider", "class", "stop_reason", "tokens", "usd", "millis"}) check(c.contains(k), std::string("call has ") + k);
    check(res["summary"].size() == 3, "result summary 3 configurations");
    check(res["output"]["format"].asString() == "jsonl" && res["output"]["written"].asBool(), "output written as jsonl");
    check(e1["revision"].isNull() && e1["content_hash"].isNull(), "no song: revision and content hash null");
    const std::string bytes1 = readFile(out1);
    check(res["output"]["sha256"].asString() == sha256Hex(bytes1), "output sha256 matches the file");
    if (writeGolden) {
        writeFile(golden, bytes1);
        std::printf("r6_audit_export_check: golden written (%zu bytes, sha256 %s)\n", bytes1.size(), sha256Hex(bytes1).c_str());
    }
    check(bytes1 == readFile(golden), "export equals the committed golden");

    // US2-2
    const fs::path out2 = work / "out" / "b.jsonl";
    Run r2 = run(exe, "studio audit export " + q(raw) + " --out " + q(out2) + " --json", errFile);
    check(r2.exit == 0 && readFile(out2) == bytes1, "second export byte-identical");
    check(r2.out == r1.out, "second envelope identical");
    // plain-header file gives the same bytes
    const fs::path out3 = work / "out" / "c.jsonl";
    Run r3 = run(exe, "studio audit export " + q(plain) + " --out " + q(out3) + " --json", errFile);
    check(r3.exit == 0 && readFile(out3) == bytes1, "MGAUDIT1 plain file exports the same bytes");

    // US2-3
    check(!hasPlanted(bytes1), "no planted content in the export file");
    check(!hasPlanted(r1.out), "no planted content in the envelope");
    for (const auto& rec : audit.records) check(bytes1.find(rec.requestHash) == std::string::npos, "no request hash in the export");

    // US2-4: unwritable path
    const fs::path missing = work / "no-such-folder" / "x.jsonl";
    Run r4 = run(exe, "studio audit export " + q(raw) + " --out " + q(missing) + " --json", errFile);
    check(r4.exit == 3, "missing output folder exits 3 (got " + std::to_string(r4.exit) + ")");
    check(env(r4)["error"]["code"].asString() == "studio.io.output", "error studio.io.output");
    check(!fs::exists(missing, ec), "nothing written for the missing folder");

    // US2-5
    Run noArg = run(exe, "studio audit export --out " + q(work / "out" / "d.jsonl") + " --json", errFile);
    check(noArg.exit == 2 && env(noArg)["error"]["code"].asString() == "studio.usage.audit", "no audit argument exits 2");
    Run r5b = run(exe, "studio audit export " + q(raw) + " --json", errFile);
    check(r5b.exit == 2 && env(r5b)["error"]["code"].asString() == "studio.usage.params", "no --out exits 2 (parameter schema)");

    // US2-6
    Run r6 = run(exe, "studio audit export " + q(work / "absent.json") + " --out " + q(work / "out" / "e.jsonl") + " --json", errFile);
    check(r6.exit == 3 && env(r6)["error"]["code"].asString() == "studio.io.audit", "missing audit exits 3");
    Run r6b = run(exe, "studio audit export " + q(dpapi) + " --out " + q(work / "out" / "f.jsonl") + " --json", errFile);
    check(r6b.exit == 3 && env(r6b)["error"]["code"].asString() == "studio.io.audit_encrypted", "encrypted audit exits 3");
    Run r6c = run(exe, "studio audit export " + q(notAudit) + " --out " + q(work / "out" / "g.jsonl") + " --json", errFile);
    check(r6c.exit == 4 && env(r6c)["error"]["code"].asString() == "studio.parse.audit", "non-audit exits 4");
    Run r6d = run(exe, "studio audit export " + q(badPlain) + " --out " + q(work / "out" / "h.jsonl") + " --json", errFile);
    check(r6d.exit == 4 && env(r6d)["error"]["code"].asString() == "studio.parse.audit", "plain file with a wrong hash exits 4");
    for (const char* f : {"e.jsonl", "f.jsonl", "g.jsonl", "h.jsonl"}) check(!fs::exists(work / "out" / f, ec), std::string("nothing written: ") + f);

    // US2-7: priced and unpriced
    const auto& calls = res["calls"].asArray();
    check(calls[0]["class"].asString() == "mock" && calls[0]["usd"].isNumber() && calls[0]["usd"].asDouble() == 0.0, "mock usd 0");
    check(calls[3]["class"].asString() == "cloud" && calls[3]["usd"].isNull(), "unpriced cloud usd null");
    const fs::path prices = work / "prices-request.json";
    {
        Json req = Json::object();
        req["command"] = "audit export";
        Json params = Json::object();
        params["audit"] = raw.string();
        params["out"] = (work / "out" / "priced.jsonl").string();
        Json p = Json::object();
        p["model"] = "claude-model-fixture";
        p["input_per_mtok"] = Json(1.0);
        p["output_per_mtok"] = Json(2.0);
        p["cache_write_per_mtok"] = Json(1.25);
        p["cache_read_per_mtok"] = Json(0.1);
        params["prices"] = Json(JsonArray{p});
        req["params"] = params;
        writeFile(prices, req.dump());
    }
    Run r7 = run(exe, "studio audit export --request " + q(prices) + " --json", errFile);
    Json e7 = env(r7);
    check(r7.exit == 0, "priced export (request form) exits 0: " + r7.err);
    check(e7["result"]["calls"].size() == 6 && e7["result"]["calls"].asArray()[3]["usd"].isNumber() &&
              e7["result"]["calls"].asArray()[3]["usd"].asDouble() > 0.0,
          "priced cloud usd estimate");
    Run r7b = run(exe, "studio audit export " + q(raw) + " --out " + q(work / "out" / "i.jsonl") + " --params \"{\\\"prices\\\":[{\\\"model\\\":\\\"\\\"}]}\" --json",
                  errFile);
    check(r7b.exit == 2 && env(r7b)["error"]["code"].asString() == "studio.usage.params", "invalid prices exit 2 (parameter schema)");

    // US2-8: existing output and dry run
    const std::string before = readFile(out1);
    Run r8 = run(exe, "studio audit export " + q(raw) + " --out " + q(out1) + " --json", errFile);
    check(r8.exit == 7 && env(r8)["error"]["code"].asString() == "studio.output.exists", "existing output exits 7");
    check(readFile(out1) == before, "existing output keeps its bytes");
    const fs::path dry = work / "out" / "dry.jsonl";
    Run r9 = run(exe, "studio audit export " + q(raw) + " --out " + q(dry) + " --dry-run --json", errFile);
    Json e9 = env(r9);
    check(r9.exit == 0 && e9["dry_run"].asBool() && !e9["result"]["output"]["written"].asBool(), "dry run exits 0, written false");
    check(e9["result"]["output"]["sha256"].asString() == sha256Hex(bytes1), "dry run reports the sha256 it would write");
    check(!fs::exists(dry, ec), "dry run writes nothing");

    // Edge case: an overflowed audit exports its stored records and reports the overflow (result and warning).
    {
        SessionAudit over = audit;
        over.overflow = 3;
        const fs::path overFile = work / "overflow.json";
        writeFile(overFile, auditToJson(over).dump());
        Run r10 = run(exe, "studio audit export " + q(overFile) + " --out " + q(work / "out" / "overflow.jsonl") + " --json", errFile);
        Json e10 = env(r10);
        check(r10.exit == 0 && e10["result"]["overflow"].asInt() == 3, "overflow count in the result");
        check(e10["warnings"].size() == 1 && e10["warnings"].asArray()[0].asString().find("3 later calls") != std::string::npos,
              "overflow warning in the envelope");
        check(readFile(work / "out" / "overflow.jsonl") == bytes1, "overflowed audit exports the stored records");
    }

    if (failures) {
        std::printf("r6_audit_export_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_audit_export_check: OK (golden sha256 %s)\n", sha256Hex(bytes1).c_str());
    return 0;
}
