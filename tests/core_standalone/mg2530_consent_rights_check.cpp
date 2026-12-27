// MG-2530 (R8-257, extends MG-486): a provider consent grant records the person's rights confirmation for imported or
// third-party material (`rights`: send-rights-v1), written only when set so a plain grant's store file is unchanged,
// and only a grant carrying it covers imported material. Planted fault: the MG-486 rule (any grant covers imported
// material) is refused. Registered as backlog.r8_257.ac01 (tests/privacy_provider.cmake). Qt-free, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>

#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/consent_store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg::ws;

namespace {
std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// The checks of the covers-material rule, run against the shipped rule and against the planted MG-486 rule.
using Rule = std::function<bool(const ConsentGrant&, bool)>;
int ruleChecks(const Rule& covers) {
    ConsentGrant plain;
    plain.kind = "provider";
    ConsentGrant confirmed = plain;
    confirmed.rights = kConsentRightsStatement;
    ConsentGrant older = plain;
    older.rights = "send-rights-v0";
    CHECK(covers(plain, false));       // own material: a plain grant covers it (MG-486 unchanged)
    CHECK(covers(confirmed, false));   // a confirmed grant is a superset
    CHECK(covers(confirmed, true));    // imported material: only with the confirmation
    CHECK(!covers(plain, true));       // the planted MG-486 rule fails here
    CHECK(!covers(older, true));       // an unknown or older statement does not cover it (fail closed)
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2530_consent_rights_check, int argc, char** argv) {
    CHECK(argc >= 2);
    const fs::path work = fs::path(argv[1]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);

    // One statement for one question: the MG-3449 per-request statement.
    CHECK(std::string(kConsentRightsStatement) == mg::ai::sendrights::kStatementVersion);

    // The rule, and the planted MG-486 rule refused by the same checks.
    CHECK(ruleChecks(&consentCoversMaterial) == 0);
    const Rule planted = [](const ConsentGrant&, bool) { return true; };
    std::fprintf(stderr, "planted MG-486 rule (the next CHECK line is expected):\n");
    CHECK(ruleChecks(planted) != 0);

    const UtcTime at{1766361600000};  // 2025-12-22T00:00:00.000Z
    // A plain grant: the file holds exactly the predecessor's keys (no `rights`), byte for byte.
    {
        ConsentStoreFile store(work / "plain.json");
        CHECK(store.recordProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1", "studio", at).ok());
        const std::string text = readAll(store.path());
        CHECK(text.find("rights") == std::string::npos);
        ConsentStoreFile again(work / "plain-explicit.json");
        CHECK(again.recordProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1", "studio", at, "recorded", {},
                                   kConsentTextVersion, "").ok());
        CHECK(readAll(again.path()) == text);  // an empty statement writes the same bytes as the call without one
        auto g = store.findProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1");
        CHECK(g.ok() && g.value() && g.value()->rights.empty());
        CHECK(!consentCoversMaterial(*g.value(), true) && consentCoversMaterial(*g.value(), false));
    }
    // MG-4437: a grant without a number was given under text 1. It does not cover text 2, whatever today's number is.
    {
        ConsentStoreFile store(work / "no-number.json");
        std::ofstream(store.path(), std::ios::binary)
            << R"({"schema":"mg.consent.store/1","grants":[{"kind":"provider","provider":"p","destination":"https://h:443","model":"m1",)"
            << R"("actor":"studio","recorded_at":"2025-12-22T00:00:00.000Z","source":"recorded"}],"imports":[]})";
        auto first = store.findProvider("p", "https://h:443", "m1", 1);
        CHECK(first.ok() && first.value() && first.value()->textVersion == 1);
        auto second = store.findProvider("p", "https://h:443", "m1", 2);
        CHECK(second.ok() && !second.value());
        // Written: number 1 is left out as before, number 2 is named.
        CHECK(store.recordProvider("p", "https://h:443", "m1", "studio", at, "recorded", {}, 1).ok());
        CHECK(readAll(store.path()).find("text_version") == std::string::npos);
        CHECK(store.recordProvider("p", "https://h:443", "m1", "studio", at, "recorded", {}, 2).ok());
        CHECK(readAll(store.path()).find("\"text_version\": 2") != std::string::npos);
    }
    // A confirmed grant: round trip, and the stored grant holds only identity, time, source and the statement id.
    {
        ConsentStoreFile store(work / "confirmed.json");
        CHECK(store.recordProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1", "studio", at, "recorded", {},
                                   kConsentTextVersion, kConsentRightsStatement).ok());
        auto g = store.findProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1");
        CHECK(g.ok() && g.value() && g.value()->rights == kConsentRightsStatement);
        CHECK(consentCoversMaterial(*g.value(), true));
        auto j = mg::Json::parse(readAll(store.path()));
        CHECK(j.ok());
        const mg::Json& grants = j.value()["grants"];
        CHECK(grants.isArray() && grants.size() == 1);
        const mg::Json& first = grants.asArray()[0];
        std::string keys;
        for (const auto& [k, v] : first.asObject()) keys += k + ",";
        CHECK(keys == "actor,destination,kind,model,provider,recorded_at,rights,source,text_version,");  // no notes, prompt, path or key
        CHECK(first["rights"].asString() == "send-rights-v1");
        // A later plain grant for the same destination replaces it whole (fail closed).
        CHECK(store.recordProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1", "studio", at).ok());
        auto p = store.findProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1");
        CHECK(p.ok() && p.value() && p.value()->rights.empty());
        // Revoking removes the confirmation with the grant.
        CHECK(store.recordProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1", "studio", at, "recorded", {},
                                   kConsentTextVersion, kConsentRightsStatement).ok());
        CHECK(store.revokeProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1").ok());
        auto r = store.findProvider("claude@api.anthropic.com", "https://api.anthropic.com:443", "m1");
        CHECK(r.ok() && !r.value());
    }
    fs::remove_all(work, ec);
    std::printf("mg2530_consent_rights_check: OK\n");
    return 0;
}
