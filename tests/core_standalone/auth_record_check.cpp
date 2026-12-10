// MG-1078 authorization record checks (Qt-free). One program, three cases chosen by argv[1]:
//   parse          forms of the mg.auth/1 record: size, UTF-8, JSON, duplicate keys, types, timestamps, decimals,
//                  unknown and missing fields
//   check          mismatch, validity window with an injected clock, clock unavailable, cap against the share
//   consent_table  consentRequired for every provider kind, action, remote flag and loopback policy (fails closed)
// All values are fake. No file is read and nothing is sent.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/authorization.h"
#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/core/json.h"

namespace {

using namespace mg;
int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_fail;
        std::printf("FAIL %s\n", what.c_str());
    }
}

const char* kQuote = "FAKE owner quote: yes, run it";

Json validJson() {
    Json j = Json::object();
    j["schema"] = "mg.auth/1";
    j["authorization_id"] = "auth-fake-001";
    j["mode"] = "paid";
    j["provider"] = "claude";
    j["model"] = "claude-fake-model";
    j["share"] = "research";
    j["cap_usd"] = "12.5";
    Json cmds = Json::array();
    cmds.mutArray().push_back(Json("fullsong"));
    cmds.mutArray().push_back(Json("bench"));
    j["commands"] = cmds;
    j["not_before_utc"] = "2026-12-01T00:00:00Z";
    j["not_after_utc"] = "2026-12-12T23:59:00.000Z";
    j["approved_by"] = "owner";
    j["approval_quote"] = kQuote;
    j["approved_utc"] = "2026-12-01T00:00:00Z";
    return j;
}

std::string code(std::string_view bytes) {
    auto r = ai::parseAuthorization(bytes);
    return r ? std::string("ok") : r.error().code;
}

std::string with(const char* key, const Json& value) {
    Json j = validJson();
    j[key] = value;
    return j.dump();
}

std::string without(const char* key) {
    Json j = validJson();
    j.mutObject().erase(key);
    return j.dump();
}

void parseCase() {
    expect(code(validJson().dump()) == "ok", "valid record parses");
    auto r = ai::parseAuthorization(validJson().dump());
    expect(r && r.value().capMicros == 12500000, "cap 12.5 -> 12500000 micro-USD");
    expect(code(std::string(70000, ' ')) == "auth.malformed", "> 64 KiB");
    expect(code(std::string("{\"schema\":\"mg.auth/1\xff\"}")) == "auth.malformed", "invalid UTF-8");
    expect(code("[1]") == "auth.malformed", "not an object");
    expect(code("{\"schema\":\"mg.auth/1\",\"schema\":\"mg.auth/1\"}") == "auth.malformed", "duplicate key");
    expect(code(with("model", Json(std::int64_t(5)))) == "auth.malformed", "integer where string");
    for (const char* ts : {"2026-12-01T00:00:00+00:00", "2026-12-01T00:00:00", "2026-12-01 00:00:00Z", "2026-02-30T00:00:00Z"})
        expect(code(with("not_before_utc", Json(ts))) == "auth.malformed", std::string("bad timestamp ") + ts);
    expect(code(with("cap_usd", Json("1.1234567"))) == "auth.malformed", "7 fraction digits");
    expect(code(with("cap_usd", Json("-1"))) == "auth.malformed", "negative cap");
    expect(code(with("cap_usd", Json("0"))) == "auth.malformed", "zero cap for paid");
    expect(code(with("provider", Json("local"))) == "auth.malformed", "local provider for paid");
    expect(code(with("not_after_utc", Json("2026-11-30T00:00:00Z"))) == "auth.malformed", "window reversed");
    expect(code(with("extra", Json("x"))) == "auth.unknown_field", "unknown field");
    for (const char* f : {"schema", "authorization_id", "mode", "provider", "model", "share", "cap_usd", "commands", "not_before_utc",
                          "not_after_utc", "approved_by", "approval_quote", "approved_utc"})
        expect(code(without(f)) == "auth.missing_field", std::string("missing ") + f);
    Json local = validJson();
    local["mode"] = "local_model";
    local["provider"] = "local";
    local["share"] = "none";
    local["cap_usd"] = "0";
    expect(code(local.dump()) == "ok", "local_model record parses");
    for (auto r2 : {ai::parseAuthorization(with("extra", Json("x"))), ai::parseAuthorization(without("model"))})
        expect(!r2 && r2.error().message.find(kQuote) == std::string::npos, "message never holds the quote");
}

void checkCase() {
    const auto rec = ai::parseAuthorization(validJson().dump()).value();
    const ai::AuthorizationRequest ok{"paid", "claude", "claude-fake-model", "research", "fullsong"};
    const std::int64_t now = *ai::parseUtcTimestamp("2026-12-05T12:00:00Z");
    const std::int64_t share = 500000000;
    auto c = [&](ai::AuthorizationRequest q, std::optional<std::int64_t> t, std::int64_t cap) { return ai::checkAuthorization(rec, q, t, cap); };
    expect(c(ok, now, share).ok, "valid request accepted");
    auto q = ok;
    q.mode = "local_model";
    expect(c(q, now, share).code == "auth.mismatch" && c(q, now, share).field == "mode", "mode mismatch");
    q = ok;
    q.provider = "local";
    expect(c(q, now, share).field == "provider", "provider mismatch");
    q = ok;
    q.model = "other";
    expect(c(q, now, share).field == "model", "model mismatch");
    q = ok;
    q.share = "engineering";
    expect(c(q, now, share).field == "share", "share mismatch");
    q = ok;
    q.command = "aisong";
    expect(c(q, now, share).field == "command", "command mismatch");
    expect(c(ok, *ai::parseUtcTimestamp("2026-11-30T23:59:59Z"), share).code == "auth.not_yet_valid", "not yet valid");
    expect(c(ok, *ai::parseUtcTimestamp("2026-12-12T23:59:00Z"), share).code == "auth.expired", "expired at not_after");
    expect(c(ok, std::nullopt, share).code == "auth.clock_unavailable", "clock unavailable");
    expect(c(ok, now, 12500000).ok, "cap equal to share accepted");
    expect(c(ok, now, 12499999).code == "auth.over_share", "cap one micro-USD above the share refused");
    for (const auto& v : {c(q, now, share), c(ok, std::nullopt, share), c(ok, now, 1)})
        expect(v.message.find(kQuote) == std::string::npos, "verdict message never holds the quote");
}

void consentCase() {
    using ai::ProviderKind;
    for (auto action : {ai::ProviderAction::Generate, ai::ProviderAction::StatusCheck, ai::ProviderAction::ModelList})
        for (bool remote : {false, true})
            for (auto lb : {ai::LoopbackConsent::Exempt, ai::LoopbackConsent::Require}) {
                const ai::ConsentPolicy p{lb};
                expect(ai::consentRequired(ProviderKind::Claude, remote, p, action), "claude always needs consent");
                expect(ai::consentRequired(ProviderKind::LocalCompatible, remote, p, action) == (remote || lb == ai::LoopbackConsent::Require),
                       "local: remote or Require");
                expect(!ai::consentRequired(ProviderKind::Offline, remote, p, action), "offline never");
                expect(!ai::consentRequired(ProviderKind::Mock, remote, p, action), "mock never");
                expect(ai::consentRequired(static_cast<ProviderKind>(99), remote, p, action), "unknown kind fails closed");
            }
}

}  // namespace

MG_TEST_MAIN_ARGS(auth_record_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "parse") parseCase();
    else if (which == "check") checkCase();
    else if (which == "consent_table") consentCase();
    else {
        std::printf("usage: auth_record_check parse|check|consent_table\n");
        return 2;
    }
    if (g_fail) return 1;
    std::printf("auth_record_check: OK (%s)\n", which.c_str());
    return 0;
}
