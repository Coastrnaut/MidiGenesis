// MG-1196: studio critique facts and studio critique s5a. Offline: the in-process checks hand the S5a request to a
// stand-in for the host's loopback call (Host::localModel) that records it and returns a scripted reply, so no socket
// is opened, nothing leaves the machine, 0 USD; a stand-in reply is never a model result. Consent comes from a scratch
// consent store (MIDIGENESIS_CONSENT_STORE), never the person's.
//   studio_critique_s5a_check facts <fixtures dir> <reference tsv> <scratch>     core.studio_critique_facts
//   studio_critique_s5a_check s5a <fixtures dir> <scratch>                       core.studio_critique_s5a
//   studio_critique_s5a_check cli <midigenesis_ws|none> <fixtures dir> <reference tsv> <work>   cli.studio_critique_facts
// Prints "studio_critique_s5a_check: OK <mode>"; mode cli prints "skip: ..." first when midigenesis_ws is absent.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/utc_time.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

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

std::vector<fs::path> fixtures(const fs::path& dir) {
    std::vector<fs::path> v;
    for (const auto& e : fs::directory_iterator(dir))
        if (e.path().extension() == ".mgl") v.push_back(e.path());
    std::sort(v.begin(), v.end());
    return v;
}

std::map<std::string, std::string> readTsv(const fs::path& p) {
    std::map<std::string, std::string> m;
    std::istringstream in(readFile(p));
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto tab = line.find('\t');
        if (tab != std::string::npos && line.substr(0, tab) != "item") m[line.substr(0, tab)] = line.substr(tab + 1);
    }
    return m;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    std::string errCode() const { return env["error"]["code"].asString(); }
    const Json& result() const { return env["result"]; }
};

RunOut runStudio(std::vector<std::string> args, const st::Host& host, bool json = true) {
    std::ostringstream out, err;
    std::istringstream in;
    if (json) args.push_back("--json");
    RunOut r;
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    if (json) {
        auto j = Json::parse(r.out);
        if (j.ok()) r.env = j.value();
    }
    return r;
}
std::string describe(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 600) + " " + r.err.substr(0, 300); }

// ---------------- facts ----------------
int modeFacts(const fs::path& dir, const fs::path& tsvFile, const fs::path& scratch) {
    st::Host host;
    host.program = "studio_critique_s5a_check";
    const auto tsv = readTsv(tsvFile);
    const auto files = fixtures(dir);
    EXPECT(files.size() == 5, "five dev fixture songs");
    for (const auto& f : files) {
        const std::string name = f.filename().string();
        const std::string song = mg::pathToUtf8(f);
        // Human mode prints the fact lines only, byte for byte the runner's facts text (the 3190b5597 reference).
        auto a = runStudio({"studio", "critique", "facts", "--song", song}, host, false);
        EXPECT(a.code == 0, name + ": exit 0 " + describe(a));
        EXPECT(!a.out.empty() && a.out.rfind("F1 ", 0) == 0, name + ": starts with fact F1");
        EXPECT(mg::sha256Hex(a.out) == tsv.at("facts:" + name), name + ": stdout sha256 equals the 3190b5597 runner facts");
        EXPECT(a.out == mg::orch::criticFactsText(mg::orch::s5aFactsOfPlan(readFile(f), 1)), name + ": stdout equals the prompt kit facts");
        EXPECT(a.err.empty(), name + ": nothing on stderr");
        auto b = runStudio({"studio", "critique", "facts", "--song", song}, host, false);
        EXPECT(a.out == b.out, name + ": repeat identical");
        // --seed and --target-seconds reach the measurement.
        auto c = runStudio({"studio", "critique", "facts", "--song", song, "--seed", "7", "--target-seconds", "180"}, host, false);
        EXPECT(c.code == 0 && c.out == mg::orch::criticFactsText(mg::orch::s5aFactsOfPlan(readFile(f), 7, 180.0)), name + ": seed 7, 180 s");
        // --json carries the same text in the envelope.
        auto j = runStudio({"studio", "critique", "facts", "--song", song}, host);
        EXPECT(j.code == 0 && j.result()["text"].asString() == a.out && j.result()["song_sha256"].asString() == mg::sha256Hex(readFile(f)),
               name + ": json envelope " + describe(j));
        EXPECT(j.result()["facts"].asInt() == static_cast<std::int64_t>(std::count(a.out.begin(), a.out.end(), '\n')), name + ": fact count");
    }
    // Missing file: input error, nothing on stdout.
    auto m = runStudio({"studio", "critique", "facts", "--song", mg::pathToUtf8(scratch / "missing.mgl")}, host, false);
    EXPECT(m.code == 3 && m.out.empty() && m.err.find("studio.io.song") != std::string::npos, "missing file: exit 3, empty stdout " + describe(m));
    // A plan with nothing measurable (does not compile): nothing printed, exit 0.
    writeFile(scratch / "broken.mgl", "MGL 1\nthis is not a statement\n");
    auto n = runStudio({"studio", "critique", "facts", "--song", mg::pathToUtf8(scratch / "broken.mgl")}, host, false);
    EXPECT(n.code == 0 && n.out.empty(), "no facts: exit 0, prints nothing " + describe(n));
    // Holdout paths are refused before reading.
    auto h = runStudio({"studio", "critique", "facts", "--song", "out/sealed-holdout/x.mgl"}, host);
    EXPECT(h.code == 7 && h.errCode() == "studio.refused.holdout_path", "holdout path refused " + describe(h));
    // No --song: usage.
    auto u = runStudio({"studio", "critique", "facts"}, host);
    EXPECT(u.code == 2, "no --song is a usage error " + describe(u));
    if (g_failures) return 1;
    std::printf("studio_critique_s5a_check: OK facts\n");
    return 0;
}

// ---------------- s5a ----------------
struct StandIn {
    std::vector<st::LocalModelCall> calls;
    std::vector<st::LocalModelOutcome> replies;  // one per call, in order
};

const char* const kRequestSha = "5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f";  // stand-in for the sent body's hash

// A provider failure; `sent` says whether the request had left the program.
st::LocalModelOutcome failed(const char* code, const char* message, bool sent) {
    return {mg::Result<st::LocalModelReply>::fail(code, message), sent, false, sent ? kRequestSha : ""};
}

st::Host standInHost(const std::shared_ptr<StandIn>& s) {
    st::Host h;
    h.program = "studio_critique_s5a_check";
    h.localModel = [s](const st::LocalModelCall& c) -> st::LocalModelOutcome {
        s->calls.push_back(c);
        if (s->replies.empty()) return failed("studio.provider.failed", "stand-in: no scripted reply", false);
        auto r = s->replies.front();
        s->replies.erase(s->replies.begin());
        return r;
    };
    return h;
}

st::LocalModelOutcome reply(std::string text, bool truncated = false, bool redacted = false) {
    return {st::LocalModelReply{std::move(text), truncated}, true, redacted, kRequestSha};
}

// The grant the studio window records for a local server under the current consent text.
bool grantLocal(ws::ConsentStoreFile& store, const std::string& authority, const std::string& origin, const std::string& model) {
    return store.recordProvider("openai-compatible@" + authority, origin, model, "studio", ws::utcNow(), "recorded", {}, ws::kLocalConsentTextVersion).ok();
}

int modeS5a(const fs::path& dir, const fs::path& scratch) {
    const fs::path store = scratch / "consent-store.json";
    EXPECT(mg::platform::setEnv(ws::kConsentStoreEnv, mg::pathToUtf8(store)), "scratch consent store");
    const auto files = fixtures(dir);
    const fs::path songPath = files.at(0);
    const std::string song = mg::pathToUtf8(songPath);
    const std::string model = "qwen/qwen3.8-27b";
    int n = 0;
    auto outDir = [&]() {
        const fs::path d = scratch / ("out" + std::to_string(++n));
        fs::create_directories(d);
        return mg::pathToUtf8(d);
    };
    auto sd = std::make_shared<StandIn>();
    const st::Host host = standInHost(sd);

    // No consent recorded: refused before any call, nothing written.
    {
        const std::string o = outDir();
        auto r = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o}, host);
        EXPECT(r.code == 8 && r.errCode() == "studio.consent.required", "no consent: exit 8 " + describe(r));
        EXPECT(sd->calls.empty() && fs::is_empty(o), "no consent: no call, nothing written");
    }
    // Record the studio window's grant for the loopback server and model (what its consent dialog stores).
    ws::ConsentStoreFile cs(store);
    // A grant given under the earlier text (a short summary of the song) does not cover the whole plan: asked for again.
    EXPECT(cs.recordProvider("openai-compatible@127.0.0.1:1234", "http://127.0.0.1:1234", model, "studio", ws::utcNow(), "recorded", {}, 2).ok(),
           "record old grant");
    {
        const std::string o = outDir();
        auto r = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o}, host);
        EXPECT(r.code == 8 && r.errCode() == "studio.consent.required", "old consent text: exit 8 " + describe(r));
        EXPECT(sd->calls.empty() && fs::is_empty(o), "old consent text: no call, nothing written");
        EXPECT(r.env["error"]["message"].asString().find("Always allow") != std::string::npos, "the refusal names the choice that counts");
    }
    EXPECT(grantLocal(cs, "127.0.0.1:1234", "http://127.0.0.1:1234", model), "record grant");
    // The consent text names this command, the whole plan and its limits.
    {
        const std::string text = mg::ai::localCriticContentText();
        for (const char* part : {"studio critique s5a", "whole MGL plan", "title", "comments", "track names", "48000", "12 measured facts", "4096 output tokens", "limits set in the studio window do not apply"})
            EXPECT(text.find(part) != std::string::npos, std::string("consent text names: ") + part);
    }
    EXPECT(mg::orch::kS5aUserTextBound == mg::orch::s5aUserText(std::string(mg::orch::kS5aPlanBound, 'x'),
                                              std::vector<mg::orch::CriticFact>(mg::orch::kS5aMaxFacts, {"F12", std::string(mg::orch::kS5aFactBound, 'x'), false})).size(),
           "the message limit is exactly the longest plan plus the longest facts");

    // A non-local:qwen provider is refused (exit 7) before anything is read or sent.
    for (const char* p : {"claude", "mock:x.json", "replay:x.jsonl", "local:other"}) {
        auto r = runStudio({"studio", "critique", "s5a", "--song", song, "--out", outDir(), "--provider", p}, host);
        EXPECT(r.code == 7 && r.errCode() == "studio.provider.unavailable_in_cli", std::string("provider refused: ") + p + " " + describe(r));
    }
    // Non-loopback endpoints, with a matching grant so only the loopback rule can refuse: no call (SC-003).
    for (const std::string url : {"http://example.invalid:1234", "http://10.0.0.5:1234", "http://127.0.0.2:1234", "http://localhost.example.com:1234"}) {
        const std::string authority = url.substr(7);
        EXPECT(grantLocal(cs, authority, url, model), "grant " + url);
        const std::string o = outDir();
        auto r = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o, "--endpoint", url}, host);
        EXPECT(r.code == 7 && r.errCode() == "studio.provider.not_loopback", "not loopback: " + url + " " + describe(r));
        EXPECT(fs::is_empty(o), "not loopback writes nothing: " + url);
    }
    EXPECT(sd->calls.empty(), "zero calls for every refusal so far");
    // Consent is checked before loopback: a non-loopback endpoint without a grant reports consent.
    {
        auto r = runStudio({"studio", "critique", "s5a", "--song", song, "--out", outDir(), "--endpoint", "http://192.168.1.9:1234"}, host);
        EXPECT(r.code == 8 && r.errCode() == "studio.consent.required", "consent first " + describe(r));
    }
    // A plan with no facts: refused, no call.
    writeFile(scratch / "broken.mgl", "MGL 1\nthis is not a statement\n");
    {
        auto r = runStudio({"studio", "critique", "s5a", "--song", mg::pathToUtf8(scratch / "broken.mgl"), "--out", outDir()}, host);
        EXPECT(r.code == 7 && r.errCode() == "studio.critique.no_facts", "no facts refused " + describe(r));
    }
    // MG-4314: a plan over 48000 bytes is refused, never cut: no call, nothing written. At the limit it is accepted.
    {
        std::string longPlan = readFile(songPath);
        if (longPlan.empty() || longPlan.back() != '\n') longPlan += '\n';
        while (longPlan.size() + 60 < mg::orch::kS5aPlanBound) longPlan += "// a remark of the person who wrote this song\n";
        const std::size_t left = mg::orch::kS5aPlanBound - longPlan.size();
        longPlan += "//" + std::string(left - 3, 'x') + "\n";
        EXPECT(longPlan.size() == mg::orch::kS5aPlanBound, "the longest plan");
        writeFile(scratch / "longest.mgl", longPlan);
        const std::string o1 = outDir();
        auto fits = runStudio({"studio", "critique", "s5a", "--song", mg::pathToUtf8(scratch / "longest.mgl"), "--out", o1, "--dry-run"}, host);
        EXPECT(fits.code == 0, "exactly 48000 bytes are accepted " + describe(fits));
        writeFile(scratch / "toolong.mgl", longPlan + "\n");
        const std::string o2 = outDir();
        auto r = runStudio({"studio", "critique", "s5a", "--song", mg::pathToUtf8(scratch / "toolong.mgl"), "--out", o2}, host);
        EXPECT(r.code == 7 && r.errCode() == "studio.critique.plan_too_long", "plan too long refused " + describe(r));
        const std::string why = r.env["error"]["message"].asString();
        EXPECT(why.find("48001 bytes") != std::string::npos && why.find("48000") != std::string::npos && why.find("nothing was sent") != std::string::npos,
               "the refusal names both sizes: " + why);
        EXPECT(fs::is_empty(o2), "plan too long writes nothing");
        EXPECT(sd->calls.empty(), "plan too long: no call");
    }
    // A host without network code refuses (the released midigenesis_ws and the core host).
    {
        st::Host plain;
        plain.program = "plain-host";
        const std::string o = outDir();
        auto r = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o}, plain);
        EXPECT(r.code == 7 && r.errCode() == "studio.host.no_local_model" && fs::is_empty(o), "no local model host " + describe(r));
    }
    EXPECT(sd->calls.empty(), "still zero calls");

    // Success: one call; prompt.json, reply.txt, hashes.json; the system text is the S5a text byte for byte.
    const std::string good = R"({"findings":[{"facts":["F2"],"problem":"too short","change":"add a bridge"}]})";
    sd->replies.push_back(reply(good));
    const std::string o1 = outDir();
    auto ok = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o1}, host);
    EXPECT(ok.code == 0, "success " + describe(ok));
    EXPECT(sd->calls.size() == 1, "exactly one call");
    if (sd->calls.size() == 1) {
        const auto& c = sd->calls[0];
        const auto facts = mg::orch::s5aFactsOfPlan(readFile(songPath), 1);
        EXPECT(c.endpoint == "http://127.0.0.1:1234", "endpoint " + c.endpoint);
        EXPECT(c.request.system == mg::orch::kS5aSystem, "system text is the S5a text (SC-002)");
        EXPECT(c.request.turns.size() == 1 && c.request.turns[0].text == mg::orch::s5aUserText(readFile(songPath), facts), "user text: plan and facts");
        EXPECT(c.request.maxTokens == 4096 && c.request.model == model && c.request.reasoning == mg::orch::kDefaultPlanReasoning, "limits and model");
        EXPECT(c.timeoutSeconds == 300, "default timeout 300 s");
    }
    const std::string promptBytes = readFile(fs::path(o1) / "prompt.json");
    const auto prompt = Json::parse(promptBytes);
    EXPECT(prompt.ok() && prompt.value()["system"].asString() == mg::orch::kS5aSystem && prompt.value()["max_output_tokens"].asInt() == 4096 &&
               prompt.value()["song_sha256"].asString() == mg::sha256Hex(readFile(songPath)) && prompt.value()["seed"].asInt() == 1,
           "prompt.json fields");
    EXPECT(readFile(fs::path(o1) / "reply.txt") == good, "reply written as received");
    const auto hashes = Json::parse(readFile(fs::path(o1) / "hashes.json"));
    EXPECT(hashes.ok(), "hashes.json parses");
    if (hashes.ok()) {
        const Json& h = hashes.value();
        EXPECT(h["prompt.json"].asString() == mg::sha256Hex(promptBytes) && h["reply.txt"].asString() == mg::sha256Hex(good), "hashes match the files");
        EXPECT(h["parsed"].asBool() && !h["truncated"].asBool(), "parsed, not truncated");
        EXPECT(h["sent"].asBool() && h["redacted"].isBool() && !h["redacted"].asBool() && h["request_body"].asString() == kRequestSha,
               "hashes.json: sent unchanged, with the request's own hash");
        EXPECT(h["build"]["version"].asString() == MIDIGENESIS_VERSION && !h["build"]["commit"].asString().empty(), "build identity (SC-007)");
        EXPECT(h["cost_usd"].asDouble(-1) == 0.0 && h["provider"].asString() == "local:qwen", "0 USD, local:qwen");
        EXPECT(h["segment"].asString().find("new segment") != std::string::npos, "new-segment note");
    }
    EXPECT(ok.result()["findings"].asInt() == 1 && ok.result()["sent"].asBool(), "summary");
    // MG-3283: the facts sent are printed; a finding in the frozen form (no bar, no uncertainty) is not presented as advice.
    EXPECT(ok.result()["facts_text"].asString() == mg::orch::criticFactsText(mg::orch::s5aFactsOfPlan(readFile(songPath), 1)) &&
               !ok.result()["facts_text"].asString().empty(),
           "facts_text is the facts command's text");
    EXPECT(ok.result()["accepted_findings"].asInt(-1) == 0 && ok.result()["rejected_findings"].size() == 1 &&
               ok.result()["rejected_findings"].asArray()[0]["reasons"].dump() == R"(["no bar or note","no uncertainty"])",
           "frozen-form finding rejected with its reasons " + ok.result().dump());
    {
        // A located, grounded finding is accepted; a planted one citing a fact this run did not send is rejected.
        sd->replies.push_back(reply(R"({"findings":[{"facts":["F1"],"bar":2,"problem":"p","change":"c","uncertainty":"low"},)"
                                    R"({"facts":["F99"],"bar":2,"problem":"p","change":"c","uncertainty":"low"}]})"));
        auto located = runStudio({"studio", "critique", "s5a", "--song", song, "--out", outDir()}, host);
        EXPECT(located.code == 0 && located.result()["accepted_findings"].asInt(-1) == 1 && located.result()["rejected_findings"].size() == 1 &&
                   located.result()["rejected_findings"].asArray()[0]["reasons"].dump() == R"(["unknown fact F99"])",
               "located finding accepted, unknown fact rejected " + describe(located));
        EXPECT(sd->calls.size() == 2, "one more call, no resend");
        EXPECT(located.out.find("finding(s) name no bar or note") != std::string::npos, "a rejected finding is warned " + describe(located));
        sd->calls.pop_back();
    }
    {
        // A reply object without a findings array: nothing to check, 0 accepted, none rejected, no warning.
        sd->replies.push_back(reply("{\"summary\":\"fine\"}"));
        auto bare = runStudio({"studio", "critique", "s5a", "--song", song, "--out", outDir()}, host);
        EXPECT(bare.code == 0 && bare.result()["accepted_findings"].asInt(-1) == 0 && bare.result()["rejected_findings"].isArray() &&
                   bare.result()["rejected_findings"].size() == 0 && bare.out.find("finding(s) name no bar or note") == std::string::npos,
               "no findings array: 0 accepted, none rejected, no warning " + describe(bare));
        sd->calls.pop_back();
    }
    EXPECT(ok.result()["redacted"].isBool() && !ok.result()["redacted"].asBool() && ok.result()["request_sha256"].asString() == kRequestSha,
           "summary: not redacted, request hash");
    // The privacy filter changed the text: recorded in the result, in hashes.json and as a warning.
    {
        sd->replies.push_back(reply(good, false, true));
        const std::string o = outDir();
        auto r = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o}, host);
        const auto h = Json::parse(readFile(fs::path(o) / "hashes.json"));
        EXPECT(r.code == 0 && r.result()["redacted"].asBool() && r.out.find("the privacy filter replaced part of the text") != std::string::npos,
               "redacted: result and warning " + describe(r));
        EXPECT(h.ok() && h.value()["redacted"].asBool() && h.value()["request_body"].asString() == kRequestSha, "redacted: hashes.json");
        sd->calls.pop_back();
    }
    // Existing files are kept without --overwrite (no call).
    {
        auto r = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o1}, host);
        EXPECT(r.code == 7 && r.errCode() == "studio.output.exists" && sd->calls.size() == 1, "exists refused, no call " + describe(r));
    }

    // Server down: prompt and hashes written, no reply, exit 10, never retried.
    sd->calls.clear();
    sd->replies.push_back(failed("studio.provider.unreachable", "stand-in: connection refused", false));
    const std::string o2 = outDir();
    auto down = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o2}, host);
    EXPECT(down.code == 10 && down.errCode() == "studio.provider.unreachable", "server down: exit 10 " + describe(down));
    EXPECT(sd->calls.size() == 1, "server down: one attempt, no retry");
    EXPECT(down.result()["sent"].isBool() && !down.result()["sent"].asBool() && down.result()["request_sha256"].isNull(), "server down: not sent");
    EXPECT(fs::exists(fs::path(o2) / "prompt.json") && !fs::exists(fs::path(o2) / "reply.txt"), "server down: prompt, no reply");
    const auto dh = Json::parse(readFile(fs::path(o2) / "hashes.json"));
    EXPECT(dh.ok() && dh.value()["reply.txt"].isNull() && dh.value()["build"].isObject(), "server down: reply hash empty");
    EXPECT(dh.ok() && dh.value()["sent"].isBool() && !dh.value()["sent"].asBool() && dh.value()["request_body"].isNull(), "server down: hashes say not sent");
    // The host's own loopback refusal (a name resolving elsewhere, a redirect) keeps its code.
    sd->calls.clear();
    EXPECT(grantLocal(cs, "localhost:1234", "http://localhost:1234", model), "grant localhost");
    sd->replies.push_back(failed("studio.provider.not_loopback", "stand-in: localhost resolved to 10.1.2.3", false));
    auto res = runStudio({"studio", "critique", "s5a", "--song", song, "--out", outDir(), "--endpoint", "http://localhost:1234"}, host);
    EXPECT(res.code == 7 && res.errCode() == "studio.provider.not_loopback" && sd->calls.size() == 1, "host loopback refusal kept " + describe(res));

    EXPECT(res.result()["sent"].isBool() && !res.result()["sent"].asBool(), "resolved elsewhere: not sent");
    // The same code after a redirect answer: the request had gone out, and the result says so.
    sd->replies.push_back(failed("studio.provider.not_loopback", "stand-in: redirect refused", true));
    auto red = runStudio({"studio", "critique", "s5a", "--song", song, "--out", outDir(), "--endpoint", "http://localhost:1234"}, host);
    EXPECT(red.code == 7 && red.errCode() == "studio.provider.not_loopback" && red.result()["sent"].asBool() &&
               red.result()["request_sha256"].asString() == kRequestSha,
           "redirect: refused and reported as sent " + describe(red));

    // Not one JSON object: written as received, exit 10 reply_not_json; truncated reply marked.
    sd->calls.clear();
    sd->replies.push_back(reply("Here are my thoughts: the chorus is weak."));
    const std::string o3 = outDir();
    auto prose = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o3}, host);
    EXPECT(prose.code == 10 && prose.errCode() == "studio.critique.reply_not_json", "prose reply " + describe(prose));
    EXPECT(readFile(fs::path(o3) / "reply.txt") == "Here are my thoughts: the chorus is weak.", "prose written as received");
    sd->replies.push_back(reply(R"({"findings":[{"facts":["F1"],"problem":"x)", true));
    const std::string o4 = outDir();
    auto cut = runStudio({"studio", "critique", "s5a", "--song", song, "--out", o4, "--max-output-tokens", "64", "--timeout-s", "30"}, host);
    EXPECT(cut.code == 10 && cut.errCode() == "studio.critique.reply_not_json", "truncated reply " + describe(cut));
    const auto th = Json::parse(readFile(fs::path(o4) / "hashes.json"));
    EXPECT(th.ok() && th.value()["truncated"].asBool() && !th.value()["parsed"].asBool(), "truncated: true");
    EXPECT(sd->calls.size() == 2 && sd->calls[1].request.maxTokens == 64 && sd->calls[1].timeoutSeconds == 30, "limits passed to the host");
    // Limits outside their bounds are usage errors.
    auto big = runStudio({"studio", "critique", "s5a", "--song", song, "--out", outDir(), "--max-output-tokens", "5000"}, host);
    EXPECT(big.code == 2, "max output tokens above 4096 " + describe(big));
    mg::platform::setEnv(ws::kConsentStoreEnv, "");
    if (g_failures) return 1;
    std::printf("studio_critique_s5a_check: OK s5a\n");
    return 0;
}

// ---------------- through the released host ----------------
int modeCli(const std::string& wsExe, const fs::path& dir, const fs::path& tsvFile, const fs::path& work) {
    if (wsExe == "none" || !fs::exists(wsExe)) {
        std::printf("skip: midigenesis_ws is not built in this configuration (Qt-free core build)\n");
        std::printf("studio_critique_s5a_check: OK cli\n");
        return 0;
    }
    const auto tsv = readTsv(tsvFile);
    mg::platform::CommandOptions opt;
    opt.environment = {{ws::kConsentStoreEnv, mg::pathToUtf8(work / "consent-store.json")}};
    for (const auto& f : fixtures(dir)) {
        const std::string name = f.filename().string();
        const auto r = mg::platform::runCommand(wsExe, {"studio", "critique", "facts", "--song", mg::pathToUtf8(f)}, opt);
        EXPECT(r.exitCode == 0 && mg::sha256Hex(r.out) == tsv.at("facts:" + name), name + ": released facts printer equals the runner facts (exit " +
                                                                                       std::to_string(r.exitCode) + ")");
    }
    const auto m = mg::platform::runCommand(wsExe, {"studio", "critique", "facts", "--song", mg::pathToUtf8(work / "missing.mgl")}, opt);
    EXPECT(m.exitCode == 3 && m.out.empty(), "released: missing file exit 3, nothing on stdout");
    // MG-1196 T011: the released host now reaches local:qwen (cli.studio_critique_s5a_loopback covers the stand-in server).
    // Here, with a grant, a non-loopback endpoint is still refused before any connection and nothing is written.
    ws::ConsentStoreFile cs(work / "consent-store.json");
    EXPECT(grantLocal(cs, "192.0.2.1:1234", "http://192.0.2.1:1234", "qwen/qwen3.8-27b"), "grant");
    fs::create_directories(work / "out");
    const auto s = mg::platform::runCommand(wsExe, {"studio", "critique", "s5a", "--song", mg::pathToUtf8(fixtures(dir).at(0)), "--out",
                                                    mg::pathToUtf8(work / "out"), "--endpoint", "http://192.0.2.1:1234", "--json"}, opt);
    const auto env = Json::parse(s.out);
    EXPECT(s.exitCode == 7 && env.ok() && env.value()["error"]["code"].asString() == "studio.provider.not_loopback" && fs::is_empty(work / "out"),
           "released host: non-loopback refused, nothing written (exit " + std::to_string(s.exitCode) + ")");
    if (g_failures) return 1;
    std::printf("studio_critique_s5a_check: OK cli\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_critique_s5a_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    std::error_code ec;
    try {
        if (mode == "facts" && argc == 5) {
            const fs::path s = argv[4];
            fs::remove_all(s, ec);
            fs::create_directories(s, ec);
            return modeFacts(argv[2], argv[3], s);
        }
        if (mode == "s5a" && argc == 4) {
            const fs::path s = argv[3];
            fs::remove_all(s, ec);
            fs::create_directories(s, ec);
            return modeS5a(argv[2], s);
        }
        if (mode == "cli" && argc == 6) {
            const fs::path w = argv[5];
            fs::remove_all(w, ec);
            fs::create_directories(w, ec);
            return modeCli(argv[2], argv[3], argv[4], w);
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("usage: studio_critique_s5a_check facts <fixtures> <tsv> <scratch> | s5a <fixtures> <scratch> | cli <ws|none> <fixtures> <tsv> <work>\n");
    return 2;
}
