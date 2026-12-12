// MG-685 (R6-063): Qt-free in-process checks of the studio provider, consent and budget commands (mg_studio_cli), run in
// every preset. A test host serves one in-memory workspace per --project name, so consent and budget state persist
// across commands of one mode. Offline: only the in-process mock and replay providers; 0 USD.
//   r6_studio_provider_check select       <fixtures dir> <scratch dir>   core.r6_studio_provider_select
//   r6_studio_provider_check consent_flag <fixtures dir> <scratch dir>   core.r6_studio_consent_flag
//   r6_studio_provider_check no_fallback  <fixtures dir> <scratch dir>   core.r6_studio_no_fallback
//   r6_studio_provider_check categories   <fixtures dir> <scratch dir>   core.r6_studio_mock_categories (MG-1281)
// Prints "r6_studio_provider_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"
#include "studio_provider.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ai = mg::ai;

namespace {

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    bool parsed = false;
    std::string errCode() const { return env["error"]["code"].asString(); }
    const Json& result() const { return env["result"]; }
};

// One in-memory workspace per project name (created on first open).
struct Projects {
    std::map<std::string, std::shared_ptr<mg::ws::MemoryWorkspaceStore>> stores;
};

st::Host testHost(const std::shared_ptr<Projects>& projects) {
    st::Host h;
    h.program = "r6_studio_provider_check";
    h.openProject = [projects](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        auto& s = projects->stores[dir];
        if (!s) {
            s = std::make_shared<mg::ws::MemoryWorkspaceStore>();
            auto created = mg::ws::WorkspaceService::create(*s, "provider check");
            if (!created.ok()) return created.error();
        }
        st::ProjectAccess a;
        a.store = s;
        return a;
    };
    return h;
}

RunOut runStudio(std::vector<std::string> args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    args.push_back("--json");
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

std::string describe(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 600) + " " + r.err.substr(0, 300); }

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

// A session audit with transcript recorded in process from providerRequest(prompt): the replay fixture.
void recordAudit(const fs::path& file, const std::string& prompt, const std::string& reply) {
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
    audit.sessionId = "mg685-fixture";
    audit.appVersion = "test";
    audit.createdUtc = "2026-12-05T00:00:00.000Z";
    audit.systemPrompt = true;
    audit.maxOutputTokens = 4096;
    ai::RecordingProvider rec(inner, audit, true, ai::PrivacyPolicy{});
    (void)rec.send(st::providerRequest(prompt));
    writeFile(file, mg::ai::auditToJson(audit).dump());
}

// Labels every provider result must carry (FR-003).
bool labelled(const Json& m, const std::string& cls) {
    return m["provider_class"].asString() == cls && m["is_mock"].asBool() == (cls != "offline") && m["live"].isBool() &&
           !m["live"].asBool() && m["cost_usd"].isNumber() && m["cost_usd"].asDouble() == 0.0;
}

int consentCount(const st::Host& host, const std::string& project) {
    auto r = runStudio({"studio", "consent", "show", "--project", project}, host);
    int n = 0;
    for (const auto& c : r.result()["consents"].asArray()) n += c["recorded"].asBool() ? 1 : 0;
    return n;
}

int attemptCount(const st::Host& host, const std::string& project, const std::string& session = "studio") {
    auto r = runStudio({"studio", "budget", "show", "--project", project, "--session", session}, host);
    if (r.code != 0) return -1;
    int n = 0;
    for (const auto& [k, v] : r.result()["sessions"].asArray()[0]["attempts"].asObject()) n += static_cast<int>(v.asInt());
    return n;
}

// Consent for both scopes and an open budget session.
int prepare(const st::Host& host, const std::string& project, const std::string& maxRequests = "0") {
    for (const char* s : {"mock", "replay"}) {
        auto c = runStudio({"studio", "consent", "record", "--project", project, "--scope", s, "--i-agree"}, host);
        CHECK_MSG(c.code == 0, describe(c));
    }
    auto b = runStudio({"studio", "budget", "set", "--project", project, "--session", "studio", "--max-requests", maxRequests}, host);
    CHECK_MSG(b.code == 0, describe(b));
    return 0;
}

// ---------------- select ----------------
int modeSelect(const fs::path& fx, const fs::path& work) {
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);
    const std::string mock = "mock:" + (fx / "ok.mock.json").generic_string();

    // provider list: offline default, mock and replay available, local and cloud not.
    auto l = runStudio({"studio", "provider", "list"}, host);
    CHECK_MSG(l.code == 0, describe(l));
    std::map<std::string, Json> byClass;
    for (const auto& p : l.result()["providers"].asArray()) byClass[p["class"].asString()] = p;
    CHECK(byClass.size() == 5);
    CHECK(byClass["offline"]["default"].asBool() && byClass["offline"]["available"].asBool());
    CHECK(byClass["mock"]["available"].asBool() && byClass["mock"]["is_mock"].asBool() && !byClass["mock"]["live"].asBool());
    CHECK(byClass["replay"]["available"].asBool() && byClass["replay"]["is_mock"].asBool());
    CHECK(!byClass["local"]["available"].asBool() && !byClass["cloud"]["available"].asBool());
    for (auto& [k, v] : byClass) CHECK(!v["live"].asBool());

    // provider show
    auto sh = runStudio({"studio", "provider", "show", "mock"}, host);
    CHECK_MSG(sh.code == 0 && sh.result()["class"].asString() == "mock" && sh.result()["rules"].size() > 0, describe(sh));
    auto shBad = runStudio({"studio", "provider", "show", "nosuch"}, host);
    CHECK_MSG(shBad.code == 2 && shBad.errCode() == "studio.usage.provider_class", describe(shBad));

    // provider select: described, never stored
    auto se = runStudio({"studio", "provider", "select", "--project", "p1", "--provider", mock}, host);
    CHECK_MSG(se.code == 0, describe(se));
    CHECK(se.result()["outcome"].asString() == "selected" && !se.result()["stored"].asBool());
    CHECK(labelled(se.result(), "mock"));
    CHECK(se.result()["file_sha256"].asString().size() == 64 && se.result()["consent_recorded"].isBool() &&
          !se.result()["consent_recorded"].asBool());
    auto seOff = runStudio({"studio", "provider", "select", "--project", "p1", "--provider", "offline"}, host);
    CHECK_MSG(seOff.code == 0 && labelled(seOff.result(), "offline"), describe(seOff));
    for (const char* bad : {"claude:opus", "local:qwen", "cloud", "local"}) {
        auto u = runStudio({"studio", "provider", "select", "--project", "p1", "--provider", bad}, host);
        CHECK_MSG(u.code == 7 && u.errCode() == "studio.provider.unavailable_in_cli", describe(u));
    }
    auto missing = runStudio({"studio", "provider", "select", "--project", "p1", "--provider", "mock:" + (work / "none.json").generic_string()}, host);
    CHECK_MSG(missing.code == 3 && missing.errCode() == "studio.io.provider_file", describe(missing));
    writeFile(work / "bad.mock.json", R"({"format":"mg.authored_replies","version":1,"replies":[]})");
    auto bad = runStudio({"studio", "provider", "select", "--project", "p1", "--provider", "mock:" + (work / "bad.mock.json").generic_string()}, host);
    CHECK_MSG(bad.code == 4 && bad.errCode() == "studio.parse.provider_file", describe(bad));
    auto garbled = runStudio({"studio", "provider", "select", "--project", "p1", "--provider", "nonsense"}, host);
    CHECK_MSG(garbled.code == 2 && garbled.errCode() == "studio.usage.provider", describe(garbled));

    // Offline default send: nothing built, contacted, consented or reserved.
    auto off = runStudio({"studio", "provider", "send", "--project", "p1", "--prompt", "hello"}, host);
    CHECK_MSG(off.code == 0, describe(off));
    CHECK(off.result()["outcome"].asString() == "offline" && !off.result()["sent"].asBool());
    CHECK(off.result()["provider_calls"].asInt() == 0 && labelled(off.result(), "offline"));
    CHECK(off.result()["attempt"].isNull());

    // Mock run: labelled mock, one call, manifest with the same labels.
    CHECK(prepare(host, "p1") == 0);
    const fs::path manifest = work / "mock-run.json";
    fs::remove(manifest);
    auto m = runStudio({"studio", "provider", "send", "--project", "p1", "--prompt", "hello", "--provider", mock, "--out", manifest.generic_string()},
                       host);
    CHECK_MSG(m.code == 0, describe(m));
    CHECK(labelled(m.result(), "mock") && m.result()["provider_calls"].asInt() == 1 && m.result()["sent"].asBool());
    CHECK(m.result()["outcome"].asString() == "sent" && m.result()["reply"].asString() == "{\"answer\":\"ok\"}");
    CHECK(m.result()["attempt"]["state"].asString() == "completed" && m.result()["delivery"].asString() == "delivered");
    auto mf = Json::parse(readFile(manifest));
    CHECK(mf.ok() && labelled(mf.value(), "mock") && mf.value()["format"].asString() == "mg.studio.provider_run");
    CHECK(!mf.value().contains("reply"));  // content-free

    // Replay: labelled replay; the recorded answer is served; redaction flag carried.
    const fs::path audit = work / "session.audit.json";
    recordAudit(audit, "hello", "{\"answer\":\"recorded\"}");
    auto rp = runStudio({"studio", "provider", "send", "--project", "p1", "--prompt", "hello", "--provider", "replay:" + audit.generic_string()}, host);
    CHECK_MSG(rp.code == 0, describe(rp));
    CHECK(labelled(rp.result(), "replay") && rp.result()["reply"].asString() == "{\"answer\":\"recorded\"}");
    CHECK(rp.result()["redaction_altered"].isBool() && rp.result()["provider"].asString().rfind("replay:", 0) == 0);
    // A mock is never labelled replay and the reverse.
    CHECK(m.result()["provider_class"].asString() != "replay" && rp.result()["provider_class"].asString() != "mock");

    // Replay divergence: exit 10, never a fallback.
    auto dv = runStudio({"studio", "provider", "send", "--project", "p1", "--prompt", "something else", "--provider", "replay:" + audit.generic_string()},
                        host);
    CHECK_MSG(dv.code == 10 && dv.errCode() == "studio.provider.replay_diverged", describe(dv));
    CHECK(dv.env["error"]["message"].asString().find("replay.diverged") != std::string::npos);

    // An encrypted audit is refused.
    writeFile(work / "enc.audit", "MGAUDIT1 dpapi\nxxxx");
    auto enc = runStudio({"studio", "provider", "select", "--project", "p1", "--provider", "replay:" + (work / "enc.audit").generic_string()}, host);
    CHECK_MSG(enc.code == 3 && enc.errCode() == "studio.io.audit_encrypted", describe(enc));

    // provider send needs a persistent project (Qt-free host without one).
    st::Host none;
    none.program = "no-store";
    auto np = runStudio({"studio", "provider", "send", "--input", (fx / "ok.mock.json").generic_string(), "--prompt", "x"}, none);
    CHECK_MSG(np.code == 7 || np.code == 2, describe(np));
    std::printf("r6_studio_provider_check: OK select\n");
    return 0;
}

// ---------------- consent_flag ----------------
int modeConsentFlag(const fs::path& fx, const fs::path&) {
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);
    const std::string mock = "mock:" + (fx / "ok.mock.json").generic_string();
    CHECK(consentCount(host, "c1") == 0);

    // Without --i-agree: exit 2 and nothing recorded (also through --params with i_agree false or missing).
    auto no = runStudio({"studio", "consent", "record", "--project", "c1", "--scope", "mock"}, host);
    CHECK_MSG(no.code == 2 && no.errCode() == "studio.usage.params", describe(no));
    auto noFalse = runStudio({"studio", "consent", "record", "--project", "c1", "--params", R"({"scope":"mock","i_agree":false})"}, host);
    CHECK_MSG(noFalse.code == 2, describe(noFalse));
    CHECK(consentCount(host, "c1") == 0);
    // Unknown, local and cloud scopes record nothing.
    auto unk = runStudio({"studio", "consent", "record", "--project", "c1", "--scope", "everything", "--i-agree"}, host);
    CHECK_MSG(unk.code == 2 && unk.errCode() == "studio.usage.scope", describe(unk));
    for (const char* s : {"local", "cloud"}) {
        auto u = runStudio({"studio", "consent", "record", "--project", "c1", "--scope", s, "--i-agree"}, host);
        CHECK_MSG(u.code == 7 && u.errCode() == "studio.provider.unavailable_in_cli", describe(u));
    }
    CHECK(consentCount(host, "c1") == 0);
    // Dry run records nothing.
    auto dry = runStudio({"studio", "consent", "record", "--project", "c1", "--scope", "mock", "--i-agree", "--dry-run"}, host);
    CHECK_MSG(dry.code == 0, describe(dry));
    CHECK(consentCount(host, "c1") == 0);

    // A provider call without consent: exit 8 before any reservation or call.
    auto b = runStudio({"studio", "budget", "set", "--project", "c1", "--session", "studio"}, host);
    CHECK_MSG(b.code == 0, describe(b));
    auto refused = runStudio({"studio", "provider", "send", "--project", "c1", "--prompt", "hi", "--provider", mock}, host);
    CHECK_MSG(refused.code == 8 && refused.errCode() == "studio.consent.required", describe(refused));
    CHECK(attemptCount(host, "c1") == 0);

    // With the flag: one record with the flag, actor and time.
    auto yes = runStudio({"studio", "consent", "record", "--project", "c1", "--scope", "replay", "--i-agree", "--clock", "2026-12-05T10:00:00Z"}, host);
    CHECK_MSG(yes.code == 0 && yes.result()["outcome"].asString() == "recorded", describe(yes));
    auto show = runStudio({"studio", "consent", "show", "--project", "c1"}, host);
    CHECK(show.code == 0);
    for (const auto& c : show.result()["consents"].asArray()) {
        if (c["scope"].asString() == "replay") {
            CHECK(c["recorded"].asBool() && c["flag"].asString() == "--i-agree" && c["actor"].asString() == "cli");
            CHECK(c["recorded_at"].asString().rfind("2026-12-05T10:00:00", 0) == 0);
        } else {
            CHECK(!c["recorded"].asBool());
        }
    }
    // Consent is per scope: replay consent does not admit a mock run.
    auto still = runStudio({"studio", "provider", "send", "--project", "c1", "--prompt", "hi", "--provider", mock}, host);
    CHECK_MSG(still.code == 8, describe(still));
    CHECK(attemptCount(host, "c1") == 0);
    auto mockYes = runStudio({"studio", "consent", "record", "--project", "c1", "--scope", "mock", "--i-agree"}, host);
    CHECK(mockYes.code == 0);
    auto sent = runStudio({"studio", "provider", "send", "--project", "c1", "--prompt", "hi", "--provider", mock}, host);
    CHECK_MSG(sent.code == 0 && sent.result()["provider_calls"].asInt() == 1, describe(sent));
    CHECK(consentCount(host, "c1") == 2);
    std::printf("r6_studio_provider_check: OK consent_flag\n");
    return 0;
}

// ---------------- no_fallback ----------------
int modeNoFallback(const fs::path& fx, const fs::path& work) {
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);
    auto mockOf = [&](const char* n) { return "mock:" + (fx / (std::string(n) + ".mock.json")).generic_string(); };

    // Budget: no session -> 9, nothing sent.
    for (const char* s : {"mock", "replay"}) CHECK(runStudio({"studio", "consent", "record", "--project", "b1", "--scope", s, "--i-agree"}, host).code == 0);
    auto noSess = runStudio({"studio", "provider", "send", "--project", "b1", "--prompt", "hi", "--provider", mockOf("ok")}, host);
    CHECK_MSG(noSess.code == 9 && noSess.errCode() == "studio.budget.no_session", describe(noSess));
    auto chk0 = runStudio({"studio", "budget", "check", "--project", "b1", "--prompt", "hi"}, host);
    CHECK_MSG(chk0.code == 0 && chk0.result()["outcome"].asString() == "no_session", describe(chk0));
    // One request allowed.
    auto set = runStudio({"studio", "budget", "set", "--project", "b1", "--session", "studio", "--max-requests", "1"}, host);
    CHECK_MSG(set.code == 0 && set.result()["limits"]["max_requests"].asInt() == 1, describe(set));
    auto again = runStudio({"studio", "budget", "set", "--project", "b1", "--session", "studio", "--max-requests", "5"}, host);
    CHECK_MSG(again.code == 7 && again.errCode() == "ws.service.exists", describe(again));
    auto chk1 = runStudio({"studio", "budget", "check", "--project", "b1", "--prompt", "hi"}, host);
    CHECK_MSG(chk1.code == 0 && chk1.result()["outcome"].asString() == "admitted", describe(chk1));
    CHECK(attemptCount(host, "b1") == 0);  // check reserves nothing
    auto dry = runStudio({"studio", "provider", "send", "--project", "b1", "--prompt", "hi", "--provider", mockOf("ok"), "--dry-run"}, host);
    CHECK_MSG(dry.code == 0 && dry.result()["outcome"].asString() == "would_send" && dry.result()["provider_calls"].asInt() == 0, describe(dry));
    CHECK(attemptCount(host, "b1") == 0);
    auto first = runStudio({"studio", "provider", "send", "--project", "b1", "--prompt", "hi", "--provider", mockOf("ok")}, host);
    CHECK_MSG(first.code == 0, describe(first));
    auto chk2 = runStudio({"studio", "budget", "check", "--project", "b1", "--prompt", "hi"}, host);
    CHECK_MSG(chk2.code == 0 && chk2.result()["outcome"].asString() == "refused" && chk2.result()["dimension"].asString() == "requests", describe(chk2));
    auto second = runStudio({"studio", "provider", "send", "--project", "b1", "--prompt", "hi", "--provider", mockOf("ok")}, host);
    CHECK_MSG(second.code == 9 && second.errCode() == "studio.budget.exhausted", describe(second));
    CHECK(attemptCount(host, "b1") == 1);
    auto show = runStudio({"studio", "budget", "show", "--project", "b1"}, host);
    CHECK_MSG(show.code == 0, describe(show));
    const Json& sess = show.result()["sessions"].asArray()[0];
    CHECK(sess["usage"]["known_cost_usd"].asDouble() == 0.0 && sess["open_attempts"].asInt() == 0);
    CHECK(sess["attempts"]["completed"].asInt() == 1);

    // Failures: exit 10, one call, no resend, switch or fallback; terminal state reported.
    struct Case {
        const char* script;
        const char* code;
        const char* delivery;
        const char* state;
    };
    const std::vector<Case> cases = {
        {"timeout", "studio.provider.timeout", "failed", "failed_sent"},
        {"refusal", "studio.provider.refusal", "failed", "failed_sent"},
        {"malformed", "studio.provider.malformed_reply", "delivered", "completed"},
        {"uncertain", "studio.provider.uncertain_delivery", "uncertain", "failed_sent"},
        {"ratelimited", "studio.provider.rate_limited", "failed", "failed_sent"},
    };
    CHECK(prepare(host, "f1") == 0);
    int expectedAttempts = 0;
    for (const auto& c : cases) {
        const fs::path manifest = work / (std::string(c.script) + ".run.json");
        fs::remove(manifest);
        auto r = runStudio({"studio", "provider", "send", "--project", "f1", "--prompt", "hi", "--provider", mockOf(c.script), "--out",
                            manifest.generic_string()},
                           host);
        CHECK_MSG(r.code == 10 && r.errCode() == c.code, std::string(c.script) + ": " + describe(r));
        CHECK_MSG(r.env["error"]["message"].asString().find("nothing was resent") != std::string::npos, describe(r));
        auto m = Json::parse(readFile(manifest));
        CHECK_MSG(m.ok(), c.script);
        const Json& j = m.value();
        CHECK_MSG(labelled(j, "mock") && j["provider_calls"].asInt() == 1 && !j["resent"].asBool() && !j["switched"].asBool() &&
                      !j["fallback"].asBool(),
                  c.script);
        CHECK_MSG(j["delivery"].asString() == c.delivery && j["attempt"]["state"].asString() == c.state, std::string(c.script) + " " + j.dump());
        CHECK_MSG(j["outcome"].asString() == "provider_failure" && j["error_code"].asString() == c.code && j["exit"].asInt() == 10, c.script);
        ++expectedAttempts;
        CHECK(attemptCount(host, "f1") == expectedAttempts);  // exactly one attempt per command: nothing resent
    }
    // A consent or budget refusal also writes the manifest with 0 calls.
    const fs::path refusedManifest = work / "refused.run.json";
    fs::remove(refusedManifest);
    auto noConsent = runStudio({"studio", "provider", "send", "--project", "z1", "--prompt", "hi", "--provider", mockOf("ok"), "--out",
                                refusedManifest.generic_string()},
                               host);
    CHECK_MSG(noConsent.code == 8, describe(noConsent));
    auto rm = Json::parse(readFile(refusedManifest));
    CHECK(rm.ok() && rm.value()["provider_calls"].asInt() == 0 && rm.value()["outcome"].asString() == "consent_required");
    // An existing manifest without --overwrite is refused before anything is sent.
    auto exists = runStudio({"studio", "provider", "send", "--project", "f1", "--prompt", "hi", "--provider", mockOf("ok"), "--out",
                             refusedManifest.generic_string()},
                            host);
    CHECK_MSG(exists.code == 7 && exists.errCode() == "studio.output.exists", describe(exists));
    CHECK(attemptCount(host, "f1") == expectedAttempts);
    std::printf("r6_studio_provider_check: OK no_fallback\n");
    return 0;
}

// ---------------- categories (MG-1281) ----------------
// The four E15 keys on every mock result: present, and a copy with them removed is rejected (planted failure).
bool hasDispatchKeys(const Json& m) {
    for (const char* k : {"payload_categories", "declared_categories", "transport_attempts", "network_objects"})
        if (!m.contains(k)) return false;
    return m["payload_categories"].isArray() && m["declared_categories"].isArray() && m["transport_attempts"].isInt() &&
           m["network_objects"].isInt();
}

std::string categoriesOf(const Json& payload) {
    std::string s;
    for (const auto& e : payload.asArray()) s += (s.empty() ? "" : ",") + e["category"].asString();
    return s;
}

std::string joined(const Json& a) {
    std::string s;
    for (const auto& x : a.asArray()) s += (s.empty() ? "" : ",") + x.asString();
    return s;
}

int modeCategories(const fs::path& fx, const fs::path& work) {
    auto projects = std::make_shared<Projects>();
    const st::Host host = testHost(projects);
    const std::string mock = "mock:" + (fx / "ok.mock.json").generic_string();
    const std::string prompt = "MG1281 marker prompt";

    // US1 s2: refused before dispatch (no consent): the written manifest has the keys; nothing was received.
    const fs::path refusedOut = work / "refused.json";
    auto refused = runStudio({"studio", "provider", "send", "--project", "c1", "--prompt", prompt, "--provider", mock, "--out",
                              refusedOut.generic_string()},
                             host);
    CHECK_MSG(refused.code == 8, describe(refused));
    auto rm = Json::parse(readFile(refusedOut));
    CHECK_MSG(rm.ok() && hasDispatchKeys(rm.value()) && rm.value()["payload_categories"].asArray().empty(), readFile(refusedOut));

    CHECK(prepare(host, "c1", "5") == 0);
    // US1 s2: a dry run sends nothing: keys present, payload [].
    auto dry = runStudio({"studio", "provider", "send", "--project", "c1", "--prompt", prompt, "--provider", mock, "--dry-run"}, host);
    CHECK_MSG(dry.code == 0 && hasDispatchKeys(dry.result()) && dry.result()["payload_categories"].asArray().empty() &&
                  dry.result()["absent_categories"].asArray().empty(),
              describe(dry));

    // US1 s1: a real mock send: categories from what the mock received.
    auto sent = runStudio({"studio", "provider", "send", "--project", "c1", "--prompt", prompt, "--provider", mock}, host);
    CHECK_MSG(sent.code == 0 && sent.result()["outcome"].asString() == "sent", describe(sent));
    const Json& m = sent.result();
    CHECK_MSG(hasDispatchKeys(m), describe(sent));
    CHECK_MSG(categoriesOf(m["payload_categories"]) == "system,user_text", describe(sent));
    CHECK(m["payload_categories"].asArray()[1]["text"].asString() == prompt);
    CHECK(m["payload_categories"].asArray()[0]["text"].asString() == st::providerRequest(prompt).system);
    CHECK(joined(m["declared_categories"]) == "system,user_text");
    CHECK(m["undeclared_categories"].asArray().empty() && m["absent_categories"].asArray().empty());
    CHECK(m["transport_attempts"].asInt() == 0 && m["network_objects"].asInt() == 0 &&
          m["transport_source"].asString() == st::kTransportSource);
    // Planted failure: the same result without its keys is rejected by the presence check.
    for (const char* k : {"payload_categories", "declared_categories", "transport_attempts", "network_objects"}) {
        Json stripped = m;
        stripped.mutObject().erase(k);
        CHECK_MSG(!hasDispatchKeys(stripped), std::string("presence check accepted a result without ") + k);
    }

    // US2: planted requests: an undeclared assistant turn and a declared tool_results that is not sent.
    ai::StructuredRequest planted = st::providerRequest(prompt);
    ai::ChatTurn reply;
    reply.role = "assistant";
    reply.text = "planted assistant text";
    planted.turns.push_back(reply);
    Json pm = Json::object();
    pm["payload_categories"] = st::payloadCategories(planted);
    pm["declared_categories"] = Json(mg::JsonArray{Json("system"), Json("user_text"), Json("tool_results")});
    st::categoryReport(pm);
    CHECK_MSG(categoriesOf(pm["payload_categories"]) == "system,user_text,assistant_text", pm.dump());
    CHECK_MSG(joined(pm["undeclared_categories"]) == "assistant_text", pm.dump());
    CHECK_MSG(joined(pm["absent_categories"]) == "tool_results", pm.dump());
    // Never a copy of the declaration: the payload list differs from it whenever the payload differs.
    CHECK(categoriesOf(pm["payload_categories"]) != joined(pm["declared_categories"]));
    // Empty texts add no entry; nothing sent: no absent categories.
    ai::StructuredRequest empty;
    Json em = Json::object();
    em["payload_categories"] = st::payloadCategories(empty);
    em["declared_categories"] = Json(mg::JsonArray{Json("system")});
    st::categoryReport(em);
    CHECK(em["payload_categories"].asArray().empty() && em["absent_categories"].asArray().empty());

    // US3: offline after the mock send in the same project: no consent, no attempt, counters 0.
    const int consentsBefore = consentCount(host, "c1");
    const int attemptsBefore = attemptCount(host, "c1");
    CHECK(attemptsBefore == 1);
    auto off = runStudio({"studio", "provider", "send", "--project", "c1", "--prompt", prompt, "--provider", "offline"}, host);
    CHECK_MSG(off.code == 0 && off.result()["outcome"].asString() == "offline", describe(off));
    const Json& om = off.result();
    CHECK_MSG(om["consent_scope"].isNull() && om["attempt"].isNull() && om["provider_calls"].asInt() == 0 &&
                  om["transport_attempts"].asInt() == 0 && om["network_objects"].asInt() == 0 && !om.contains("payload_categories"),
              describe(off));
    CHECK(consentCount(host, "c1") == consentsBefore && attemptCount(host, "c1") == attemptsBefore);

    std::printf("r6_studio_provider_check: OK categories\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_provider_check, int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: r6_studio_provider_check select|consent_flag|no_fallback|categories <fixtures dir> <scratch dir>\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path fx = argv[2], work = argv[3];
    std::error_code ec;
    fs::remove_all(work / mode, ec);
    fs::create_directories(work / mode, ec);
    try {
        if (mode == "select") return modeSelect(fx, work / mode);
        if (mode == "consent_flag") return modeConsentFlag(fx, work / mode);
        if (mode == "no_fallback") return modeNoFallback(fx, work / mode);
        if (mode == "categories") return modeCategories(fx, work / mode);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
