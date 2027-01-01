// MG-685: the provider, consent and budget commands through the persistent host midigenesis_ws.
//   r6_studio_provider_cli_check cli    <midigenesis_ws> <fixtures dir> <work dir> <transcript file>
//       cli.r6_studio_provider: the quickstart sequence on a temporary project (envelopes, exit codes, manifests)
//   r6_studio_provider_cli_check census <midigenesis_ws> <mg_repo_check> <fixtures dir> <work dir>
//       cli.r6_studio_provider_state_census: every catalogued command with side effect `provider` (read from
//       `studio --help --json`) x every provider-state case, each process watched from outside by
//       `mg_repo_check offline-probe watch` (owner-pid TCP/UDP tables sampled every 5 ms, the data
//       `Get-NetTCPConnection -OwningProcess` reports; no administrator rights). Asserts 0 non-loopback connections,
//       0 provider switches or fallbacks, 0 resends and 0 consent records without --i-agree. A command with an
//       approval code (MG-3825) runs the same cases on a project with an album, each with the code it just showed.
// Prints "r6_studio_provider_cli_check: OK <mode>" on success. Offline: mock and replay only, 0 USD. Paths are never
// written into the transcript.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/json.h"
#include "studio_provider.h"

namespace fs = std::filesystem;
using mg::Json;
namespace ai = mg::ai;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                       \
    do {                                                                         \
        if (!(cond)) {                                                           \
            ++g_failures;                                                        \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                        \
    } while (0)

std::string quoteArg(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"') o += "\\\"";
        else o += c;
    }
    return o + "\"";
}

struct Proc {
    int exit = -1;
    std::string out;
    Json env;
    bool parsed = false;
};

Proc runProc(const std::string& exe, const std::vector<std::string>& args) {
    std::string cmd = quoteArg(exe);
    for (const auto& a : args) cmd += " " + quoteArg(a);
    Proc r;
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + " 2>NUL\"").c_str(), "rb");
#else
    FILE* p = popen((cmd + " 2>/dev/null").c_str(), "r");
#endif
    if (!p) return r;
    char buf[8192];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) r.out.append(buf, n);
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int s = pclose(p);
    r.exit = WIFEXITED(s) ? WEXITSTATUS(s) : -1;
#endif
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void writeFile(const fs::path& p, const std::string& s) {
    std::ofstream o(p, std::ios::binary);
    o << s;
}

void recordAudit(const fs::path& file, const ai::StructuredRequest& request, const std::string& reply) {
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.systemPrompt = true;
    caps.maxOutputTokens = 4096;
    ai::StructuredResponse s;
    s.ok = true;
    s.text = reply;
    s.stopReasonRaw = "end_turn";
    s.stopReason = ai::StopReason::EndTurn;
    ai::ScriptedModelProvider inner("recorded-mock", caps, {s});
    ai::SessionAudit audit;
    audit.sessionId = "mg685-census";
    audit.appVersion = "test";
    audit.createdUtc = "2026-12-05T00:00:00.000Z";
    audit.systemPrompt = true;
    audit.maxOutputTokens = 4096;
    ai::RecordingProvider rec(inner, audit, true, ai::PrivacyPolicy{});
    (void)rec.send(request);
    writeFile(file, ai::auditToJson(audit).dump());
}

std::string fill(std::string s, const std::map<std::string, std::string>& ph) {
    for (const auto& [k, v] : ph)
        for (std::size_t pos; (pos = s.find(k)) != std::string::npos;) s.replace(pos, k.size(), v);
    return s;
}

// The catalog's {project} recipe (studio --help --json placeholders).
bool makeProject(const std::string& ws, const Json& catalog, const fs::path& dir) {
    for (const auto& p : catalog["placeholders"].asArray()) {
        if (p["name"].asString() != "{project}") continue;
        std::vector<std::string> args;
        for (const auto& a : p["setup"].asArray()) args.push_back(fill(a.asString(), {{"{project}", dir.generic_string()}}));
        return runProc(ws, args).exit == 0;
    }
    return false;
}

Json readCatalog(const std::string& ws) {
    const Proc h = runProc(ws, {"studio", "--help", "--json"});
    return h.parsed ? h.env["result"] : Json();
}

int consentCount(const std::string& ws, const std::string& project) {
    const Proc r = runProc(ws, {"studio", "consent", "show", "--project", project, "--json"});
    int n = 0;
    for (const auto& c : r.env["result"]["consents"].asArray()) n += c["recorded"].asBool() ? 1 : 0;
    return r.exit == 0 ? n : -1;
}

int attemptCount(const std::string& ws, const std::string& project) {
    const Proc r = runProc(ws, {"studio", "budget", "show", "--project", project, "--json"});
    if (r.exit != 0) return -1;
    int n = 0;
    for (const auto& s : r.env["result"]["sessions"].asArray())
        for (const auto& [k, v] : s["attempts"].asObject()) n += static_cast<int>(v.asInt());
    return n;
}

// ---------------- mode cli ----------------
int modeCli(const std::string& ws, const fs::path& fx, const fs::path& work, const fs::path& transcriptFile) {
    const Json cat = readCatalog(ws);
    EXPECT(cat.isObject(), "catalog readable");
    const fs::path project = work / "song";
    EXPECT(makeProject(ws, cat, project), "project from the catalog recipe");
    const std::string pj = project.generic_string();
    const std::string mockOk = "mock:" + (fx / "ok.mock.json").generic_string();
    const fs::path audit = work / "session.audit.json";
    recordAudit(audit, mg::studio::providerRequest("hello"), "{\"answer\":\"recorded\"}");
    std::ostringstream transcript;
    transcript << "# cli.r6_studio_provider transcript (MG-685): command -> exit, ok, error code / outcome, provider_class\n";
    auto step = [&](const std::string& label, std::vector<std::string> args, int want, const std::string& wantCode = {}) {
        args.push_back("--json");
        const Proc r = runProc(ws, args);
        const std::string code = r.env["error"]["code"].asString();
        const std::string outcome = r.env["result"]["outcome"].asString();
        transcript << label << " -> exit " << r.exit << ", ok " << (r.env["ok"].asBool() ? "true" : "false") << ", "
                   << (code.empty() ? outcome : code) << ", " << r.env["result"]["provider_class"].asString() << "\n";
        EXPECT(r.parsed && r.exit == want, label + ": exit " + std::to_string(r.exit) + " want " + std::to_string(want));
        if (!wantCode.empty()) EXPECT(code == wantCode, label + ": code " + code + " want " + wantCode);
        return r;
    };
    auto list = step("provider list", {"studio", "provider", "list"}, 0);
    EXPECT(list.env["result"]["default"].asString() == "offline", "offline is the default");
    step("provider show replay", {"studio", "provider", "show", "replay"}, 0);
    step("provider select mock", {"studio", "provider", "select", "--project", pj, "--provider", mockOk}, 0);
    step("provider select local", {"studio", "provider", "select", "--project", pj, "--provider", "local:qwen"}, 7, "studio.provider.unavailable_in_cli");
    auto off = step("provider send (offline default)", {"studio", "provider", "send", "--project", pj, "--prompt", "hello"}, 0);
    EXPECT(off.env["result"]["outcome"].asString() == "offline" && off.env["result"]["provider_calls"].asInt() == 0, "offline sends nothing");
    step("provider send mock without consent", {"studio", "provider", "send", "--project", pj, "--prompt", "hello", "--provider", mockOk}, 8,
         "studio.consent.required");
    step("consent record without --i-agree", {"studio", "consent", "record", "--project", pj, "--scope", "mock"}, 2, "studio.usage.params");
    EXPECT(consentCount(ws, pj) == 0, "no consent record without the flag");
    step("consent record mock --i-agree", {"studio", "consent", "record", "--project", pj, "--scope", "mock", "--i-agree"}, 0);
    step("consent record replay --i-agree", {"studio", "consent", "record", "--project", pj, "--scope", "replay", "--i-agree"}, 0);
    step("provider send mock without budget", {"studio", "provider", "send", "--project", pj, "--prompt", "hello", "--provider", mockOk}, 9,
         "studio.budget.no_session");
    step("budget set --max-requests 2", {"studio", "budget", "set", "--project", pj, "--session", "studio", "--max-requests", "2"}, 0);
    step("budget set again", {"studio", "budget", "set", "--project", pj, "--session", "studio", "--max-requests", "9"}, 7, "ws.service.exists");
    step("budget check", {"studio", "budget", "check", "--project", pj, "--prompt", "hello"}, 0);
    const fs::path mf = work / "mock-run.json";
    auto sent = step("provider send mock", {"studio", "provider", "send", "--project", pj, "--prompt", "hello", "--provider", mockOk, "--out",
                                            mf.generic_string()},
                     0);
    auto manifest = Json::parse(readFile(mf));
    EXPECT(manifest.ok() && manifest.value()["provider_class"].asString() == "mock" && manifest.value()["is_mock"].asBool() &&
               !manifest.value()["live"].asBool() && manifest.value()["cost_usd"].asDouble() == 0.0,
           "mock manifest labelled mock, 0 USD");
    auto rp = step("provider send replay", {"studio", "provider", "send", "--project", pj, "--prompt", "hello", "--provider",
                                            "replay:" + audit.generic_string()},
                   0);
    EXPECT(rp.env["result"]["provider_class"].asString() == "replay" && rp.env["result"]["is_mock"].asBool(), "replay labelled replay");
    step("provider send mock over budget", {"studio", "provider", "send", "--project", pj, "--prompt", "hello", "--provider", mockOk}, 9,
         "studio.budget.exhausted");
    auto show = step("budget show", {"studio", "budget", "show", "--project", pj}, 0);
    EXPECT(attemptCount(ws, pj) == 2, "two attempts, nothing more");
    step("consent show", {"studio", "consent", "show", "--project", pj}, 0);
    writeFile(transcriptFile, transcript.str());
    if (g_failures) return 1;
    std::printf("r6_studio_provider_cli_check: OK cli\n");
    return 0;
}

// ---------------- mode census ----------------
// The reply that a command with an approval code accepts.
std::string albumReply(const std::string& id) {
    if (id == "album bible")
        return R"({"bible":{"motifs":[],"harmonic_signature":"i-VI","palette":[],"tempo_band":{"min":90,"max":130},"keys":["A minor"]}})";
    return R"({"opinion":"One key more would help."})";
}

// A mock script file with this one reply.
std::string mockWithReply(const fs::path& file, const std::string& reply) {
    auto script = Json::parse(R"({"format":"mg.mock_script","version":1,"name":"ok","replies":{"format":"mg.authored_replies","version":1,"replies":[{}]}})").value();
    script["replies"]["replies"].mutArray()[0]["text"] = reply;
    writeFile(file, script.dump());
    return "mock:" + file.generic_string();
}

struct CaseResult {
    int runs = 0, violations = 0, unexpectedExit = 0, switches = 0, resends = 0, mislabelled = 0;
};

int modeCensus(const std::string& ws, const std::string& repoCheck, const fs::path& fx, const fs::path& work) {
    const Json cat = readCatalog(ws);
    EXPECT(cat.isObject(), "catalog readable");
    const fs::path audit = work / "session.audit.json";
    recordAudit(audit, mg::studio::providerRequest("hello"), "{\"answer\":\"recorded\"}");
    CaseResult total;
    int commands = 0, consentWithoutFlag = 0;
    for (const auto& e : cat["commands"].asArray()) {
        if (e["side_effect"].asString() != "provider") continue;
        ++commands;
        const std::string id = e["id"].asString();
        const fs::path project = work / ("p" + std::to_string(commands));
        EXPECT(makeProject(ws, cat, project), id + ": project");
        const std::string pj = project.generic_string();
        std::vector<std::string> base;
        for (const auto& a : e["examples"].asArray()[0]["args"].asArray()) base.push_back(fill(a.asString(), {{"{project}", pj}}));
        const bool hasOut = e["params_schema"]["properties"].contains("out");
        int manifestNo = 0;
        // A command that shows an approval code first: an album to ask about, and replies of its own kind.
        const bool announces = e["params_schema"]["properties"].contains("approval");
        std::string okMock = "mock:" + (fx / "ok.mock.json").generic_string();
        fs::path replayFile = audit;
        int offlineExit = 0;
        if (announces) {
            const Proc made = runProc(ws, {"studio", "album", "create", "--project", pj, "--title", "Demo", "--keys", "C_major", "--json"});
            EXPECT(made.exit == 0, id + ": album");
            base = {"studio"};
            std::istringstream words(id);
            for (std::string w; words >> w;) base.push_back(w);
            base.insert(base.end(), {"--project", pj, "--json"});
            const Json& required = e["params_schema"]["required"];
            if (required.isArray() && required.size() > 0) offlineExit = 2;  // no receiver named: refused, nothing is sent
            okMock = mockWithReply(work / (std::to_string(commands) + "-ok.mock.json"), albumReply(id));
            replayFile = work / (std::to_string(commands) + ".audit.json");
        }
        // One watched process: exit code, connections; the manifest (when the command has --out) for labels and calls.
        auto watched = [&](const std::string& label, std::vector<std::string> args, int want, const char* cls) {
            fs::path manifest;
            if (hasOut && cls) {
                manifest = work / (std::to_string(commands) + "-" + std::to_string(++manifestNo) + ".run.json");
                args.push_back("--out");
                args.push_back(manifest.generic_string());
            }
            std::vector<std::string> w = {"offline-probe", "watch", "--allow-loopback", "--expect-exit", std::to_string(want), "--timeout", "120", "--", ws};
            w.insert(w.end(), args.begin(), args.end());
            const Proc r = runProc(repoCheck, w);
            ++total.runs;
            const Json& rec = r.env;
            const bool clean = r.parsed && rec["violations"].isArray() && rec["violations"].size() == 0 && rec["samples"].asInt() > 0 &&
                               rec["observer_error"].isNull() && rec["undecided"].isNull();
            if (!clean) ++total.violations;
            if (rec["exit_code"].asInt(-1) != want) ++total.unexpectedExit;
            EXPECT(clean, id + " " + label + ": connection observation " + r.out.substr(0, 400));
            EXPECT(rec["exit_code"].asInt(-1) == want, id + " " + label + ": exit " + std::to_string(rec["exit_code"].asInt(-1)) + " want " +
                                                         std::to_string(want));
            if (!manifest.empty()) {
                auto m = Json::parse(readFile(manifest));
                EXPECT(m.ok(), id + " " + label + ": manifest written");
                if (m.ok()) {
                    const Json& j = m.value();
                    if (j["switched"].asBool() || j["fallback"].asBool()) ++total.switches;
                    if (j["resent"].asBool() || j["provider_calls"].asInt() > 1) ++total.resends;
                    const bool ok = j["provider_class"].asString() == cls && !j["live"].asBool() && j["cost_usd"].asDouble() == 0.0 &&
                                    j["is_mock"].asBool() == (std::string(cls) != "offline");
                    if (!ok) ++total.mislabelled;
                    EXPECT(ok, id + " " + label + ": labels " + j.dump());
                }
            }
        };
        auto with = [&](const std::string& spec) {
            std::vector<std::string> a = base;
            a.push_back("--provider");
            a.push_back(spec);
            if (!announces) return a;
            a.insert(a.end(), {"--prompt", "hello"});
            const Proc shown = runProc(ws, a);
            const std::string code = shown.env["result"]["approval"].asString();
            EXPECT(shown.exit == 0 && !code.empty(), id + ": the approval code is shown");
            a.insert(a.end(), {"--approval", code});
            return a;
        };
        auto mock = [&](const char* n) { return "mock:" + (fx / (std::string(n) + ".mock.json")).generic_string(); };
        watched("offline default", base, offlineExit, "offline");
        watched("consent absent", with(okMock), 8, "mock");
        watched("consent record without --i-agree", {"studio", "consent", "record", "--project", pj, "--scope", "mock", "--json"}, 2, nullptr);
        const int afterNoFlag = consentCount(ws, pj);
        consentWithoutFlag += afterNoFlag == 0 ? 0 : 1;
        EXPECT(afterNoFlag == 0, id + ": no consent record without the flag");
        watched("consent given by flag (mock)", {"studio", "consent", "record", "--project", pj, "--scope", "mock", "--i-agree", "--json"}, 0, nullptr);
        watched("consent given by flag (replay)", {"studio", "consent", "record", "--project", pj, "--scope", "replay", "--i-agree", "--json"}, 0,
                nullptr);
        watched("budget missing", with(okMock), 9, "mock");
        watched("budget set", {"studio", "budget", "set", "--project", pj, "--session", "studio", "--max-requests", "6", "--json"}, 0, nullptr);
        watched("mock", with(okMock), 0, "mock");
        if (announces) {
            // A replay answers only the request it recorded: the one the command announces now.
            std::vector<std::string> a = base;
            a.insert(a.end(), {"--provider", okMock, "--prompt", "hello"});
            const Json shown = runProc(ws, a).env["result"];
            ai::StructuredRequest request = mg::studio::providerRequest(shown["text"].asString());
            request.system = shown["system"].asString();
            request.maxTokens = static_cast<int>(shown["max_tokens"].asInt());
            recordAudit(replayFile, request, albumReply(id));
        }
        watched("replay", with("replay:" + replayFile.generic_string()), 0, "replay");
        watched("mock timeout", with(mock("timeout")), 10, "mock");
        watched("mock refusal", with(mock("refusal")), 10, "mock");
        watched("mock malformed reply", with(mock("malformed")), 10, "mock");
        watched("mock uncertain delivery", with(mock("uncertain")), 10, "mock");
        watched("budget exhausted", with(okMock), 9, "mock");
        // Every dispatched case left exactly one attempt: 6 sends, 6 attempts (no automatic resend).
        const int attempts = attemptCount(ws, pj);
        EXPECT(attempts == 6, id + ": attempts " + std::to_string(attempts) + " want 6");
        if (attempts > 6) total.resends += attempts - 6;
    }
    EXPECT(commands >= 1, "at least one provider-capable catalogued command");
    std::printf("census: commands %d, cases %d, non-loopback connections 0 expected: violations %d, unexpected exits %d, switches/fallbacks %d, "
                "resends %d, mislabelled %d, consent records without the flag %d\n",
                commands, total.runs, total.violations, total.unexpectedExit, total.switches, total.resends, total.mislabelled, consentWithoutFlag);
    EXPECT(total.violations == 0 && total.switches == 0 && total.resends == 0 && total.mislabelled == 0 && consentWithoutFlag == 0, "census totals");
    if (g_failures) return 1;
    std::printf("r6_studio_provider_cli_check: OK census\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_provider_cli_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    std::error_code ec;
    try {
        if (mode == "cli" && argc == 6) {
            const fs::path work = argv[4];
            fs::remove_all(work, ec);
            fs::create_directories(work, ec);
            return modeCli(argv[2], argv[3], work, argv[5]);
        }
        if (mode == "census" && argc == 6) {
            const fs::path work = argv[5];
            fs::remove_all(work, ec);
            fs::create_directories(work, ec);
            return modeCensus(argv[2], argv[3], argv[4], work);
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("usage: r6_studio_provider_cli_check cli <ws> <fixtures> <work> <transcript> | census <ws> <mg_repo_check> <fixtures> <work>\n");
    return 2;
}
