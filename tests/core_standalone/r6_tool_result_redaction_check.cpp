// MG-660 (R6-047) Qt-free check core.r6_tool_result_redaction: tool answers (and the tool-call inputs of earlier
// assistant turns) follow the same privacy path as the person's own text. Planted secrets of every category go through
// PrivacyFilteredProvider to a recording provider; the recorded payload must contain none of them, JSON credential
// fields become "[secret]" with the JSON still valid (a plain "token" field, a product revision token, is kept),
// over-long answers (error answers included) go out whole under the limit (MG-4314), and musical text is unchanged. Every planted
// value is invented for this test; nothing here is a real credential. No network, no Qt.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

// Records the request exactly as the provider receives it (after the privacy layer).
class RecordingProvider : public ModelProvider {
public:
    std::string name() const override { return "recording-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
    StructuredResponse send(const StructuredRequest& req) override {
        last = req;
        StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.isMock = true;
        r.providerName = name();
        return r;
    }
    StructuredRequest last;
};

std::string payloadOf(const StructuredRequest& r) {
    std::string s = r.system + "\n";
    for (const auto& t : r.turns) {
        s += t.text + "\n";
        for (const auto& c : t.toolCalls) s += c.name + " " + c.input.dump() + "\n";
        for (const auto& x : t.toolResults) s += x.toolUseId + " " + x.content + "\n";
    }
    for (const auto& t : r.tools) s += t.description + "\n";
    return s;
}

const std::string kMusical = "chords: C/G V/V Am7 F#m7b5 Bb/D; meter 4/4 and 6/8; tempo 120; notes C4 E4 G4 Bb3; bars 1-8; ratio 3/2";

}  // namespace

MG_TEST_MAIN(r6_tool_result_redaction_check) {
    clearSessionSecrets();
    registerSessionSecret("mgfake-session-secret-0042");

    PrivacyPolicy policy;
    policy.secrets = {"listed-fake-secret-77"};
    policy.personalTerms = {"Zebulon"};
    policy.maxTurnChars = 8000;

    // US1-1: every redaction category in one tool answer (plain text plus a JSON-escaped Windows path).
    const std::string answer1 =
        "key sk-ant-api03-FAKEfakeFAKE1234567890abcd and Authorization: Bearer FAKEbearerTOKEN12345678; session "
        "mgfake-session-secret-0042; listed listed-fake-secret-77; mail fake.person@example.org; file "
        "{\"path\":\"C:\\\\" "Us" "ers\\\\winuser\\\\Music\\\\song.mid\"} and /ho" "me/nixuser/songs/a.mid; made for Zebulon.";
    // (the path literals are split so the repository hygiene check finds no personal path in this source file)
    // US1-2: JSON credential fields (and a revision token that must stay).
    const std::string answer2 =
        R"({"api_key":"plainkey-value-111","access_token":"acc-value-222","password":"pw-value-333",)"
        R"("secret":"sec-value-444","authorization":"auth-value-555","token":"rev-token-keep-1","bars":8})";
    // US1-3: third-party key formats.
    const std::string answer3 =
        "keys: sk-proj-FAKEabcdefghijklmnopqrstuvwx ghp_FAKEabcdefghijklmnopqrstuvwxyz0123 AKIAFAKEFAKEFAKE1234 "
        "xoxb-FAKE-1234567890-abcdef";
    // US1-5: over-long answers, one marked as an error.
    std::string longAnswer;
    while (longAnswer.size() < 6000) longAnswer += "C/G ";
    // US1-6: musical text only.

    StructuredRequest req;
    req.model = "mock";
    req.system = "You are a composer.";
    ChatTurn u0;
    u0.role = "user";
    u0.text = "Make a chorus.";
    ChatTurn a1;
    a1.role = "assistant";
    a1.text = "";
    // US1-4: an earlier tool call whose input carries planted secrets.
    Json input = Json::object();
    input["note"] = Json("see sk-ant-api03-INPUTfake99887766 here");
    input["api_key"] = Json("input-key-666");
    input["count"] = Json(3);
    input["flag"] = Json(true);
    a1.toolCalls.push_back({"c1", "score_summary", input});
    a1.toolCalls.push_back({"c2", "score_notes", Json::object()});
    a1.toolCalls.push_back({"c3", "score_harmony", Json::object()});
    a1.toolCalls.push_back({"c4", "score_sections", Json::object()});
    a1.toolCalls.push_back({"c5", "score_motifs", Json::object()});
    a1.toolCalls.push_back({"c6", "evaluate_metrics", Json::object()});
    ChatTurn u1;
    u1.role = "user";
    u1.toolResults.push_back({"c1", answer1, false});
    u1.toolResults.push_back({"c2", answer2, false});
    u1.toolResults.push_back({"c3", answer3, false});
    u1.toolResults.push_back({"c4", longAnswer, false});
    u1.toolResults.push_back({"c5", longAnswer, true});
    u1.toolResults.push_back({"c6", kMusical, false});
    req.turns = {u0, a1, u1};

    RecordingProvider inner;
    PrivacyFilteredProvider filtered(inner, policy);
    const StructuredResponse resp = filtered.send(req);
    check(resp.ok, "request reached the recording provider");
    const StructuredRequest& sent = inner.last;
    const std::string payload = payloadOf(sent);
    check(sent.turns.size() == 3 && sent.turns[2].toolResults.size() == 6, "turn structure kept");

    // SC-001: no planted value anywhere in the payload.
    const std::vector<std::string> planted = {
        "sk-ant-api03-FAKEfakeFAKE1234567890abcd", "FAKEbearerTOKEN12345678", "mgfake-session-secret-0042",
        "listed-fake-secret-77", "fake.person@example.org", "winuser", "nixuser", "Zebulon",
        "plainkey-value-111", "acc-value-222", "pw-value-333", "sec-value-444", "auth-value-555",
        "sk-proj-FAKEabcdefghijklmnopqrstuvwx", "ghp_FAKEabcdefghijklmnopqrstuvwxyz0123", "AKIAFAKEFAKEFAKE1234",
        "xoxb-FAKE-1234567890-abcdef", "INPUTfake99887766", "input-key-666"};
    int leaked = 0;
    for (const auto& v : planted)
        if (payload.find(v) != std::string::npos) {
            std::printf("leaked planted value: %s\n", v.c_str());
            ++leaked;
        }
    std::printf("planted values: %zu, leaked: %d\n", planted.size(), leaked);
    check(planted.size() >= 15, "at least 15 planted values");
    check(leaked == 0, "a planted secret reached the payload");

    // US1-1: the report counts each category.
    const RedactionReport& rep = filtered.lastReport();
    std::printf("report: secrets %d emails %d paths %d personal %d truncated %d\n", rep.secrets, rep.emails, rep.paths,
                rep.personal, rep.truncated ? 1 : 0);
    check(rep.secrets >= 4 && rep.emails >= 1 && rep.paths >= 2 && rep.personal >= 1, "report counts every category");

    // US1-2: JSON stays valid, credential values replaced, field names and the revision token kept.
    {
        auto parsed = Json::parse(sent.turns[2].toolResults[1].content);
        check(parsed.ok(), "redacted JSON answer still parses");
        if (parsed.ok()) {
            const Json& j = parsed.value();
            for (const char* k : {"api_key", "access_token", "password", "secret", "authorization"})
                check(j[k].isString() && j[k].asString() == "[secret]", std::string("credential field replaced: ") + k);
            check(j["token"].isString() && j["token"].asString() == "rev-token-keep-1", "plain revision token kept");
            check(j["bars"].isNumber(), "numbers kept");
        }
    }
    // US1-3: third-party keys replaced.
    {
        const std::string& c = sent.turns[2].toolResults[2].content;
        std::size_t n = 0, pos = 0;
        while ((pos = c.find("[secret]", pos)) != std::string::npos) ++n, pos += 8;
        check(n == 4, "four third-party keys replaced (got " + std::to_string(n) + ")");
    }
    // US1-4: tool-call input redacted, structure kept.
    {
        const Json& in = sent.turns[1].toolCalls[0].input;
        check(in.isObject(), "tool-call input still an object");
        check(in["api_key"].isString() && in["api_key"].asString() == "[secret]", "input credential value replaced");
        check(in["note"].isString() && in["note"].asString().find("[secret]") != std::string::npos, "input string redacted");
        check(in["count"].isNumber() && in["flag"].isBool(), "input numbers and booleans kept");
        check(sent.turns[1].toolCalls[0].name == "score_summary" && sent.turns[1].toolCalls[0].id == "c1", "call name and id kept");
    }
    // US1-5, changed by MG-4314: a long answer under the limit goes out whole, error answers too; over it, nothing is sent.
    for (int i : {3, 4}) check(sent.turns[2].toolResults[static_cast<std::size_t>(i)].content == longAnswer, "long answer whole");
    check(sent.turns[2].toolResults[4].isError, "error flag kept");
    check(!rep.truncated && !rep.tooLong(), "report says neither cut nor too long");
    {
        PrivacyPolicy strict = policy;
        strict.maxTurnChars = 2000;
        RecordingProvider untouched;
        PrivacyFilteredProvider refusing(untouched, strict);
        const StructuredResponse refused = refusing.send(req);
        check(!refused.ok && refused.failure.code == "privacy.text_too_long", "an answer over the limit refuses the request");
        check(untouched.last.turns.empty(), "nothing reached the provider");
    }
    // US1-6: musical text unchanged.
    check(sent.turns[2].toolResults[5].content == kMusical, "musical answer unchanged");
    {
        RedactionReport r;
        check(redactText(kMusical, PrivacyPolicy{}, &r) == kMusical && r.total() == 0, "musical text not redacted");
    }
    // Idempotence: redacting the redacted payload changes nothing.
    {
        const std::string again = redactText(sent.turns[2].toolResults[0].content, policy);
        check(again == sent.turns[2].toolResults[0].content, "redaction idempotent");
    }

    clearSessionSecrets();
    if (failures) {
        std::printf("r6_tool_result_redaction_check: %d failures\n", failures);
        return 1;
    }
    std::printf("r6_tool_result_redaction_check: OK\n");
    return 0;
}
