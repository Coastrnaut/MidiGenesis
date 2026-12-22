// Qt-free MG-2216 check (mg_core only): mg.role.result/2 carries optional claims (text, evidence, bar?, track?),
// validated and cleaned like findings and returned with the ingested result; mg.role.result/1 keeps its schema bytes
// and still refuses a claims field.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/structured.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/result_ingestion.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;
// sha256 of roleResultSchema().dump() before MG-2216 (computed from the parent revision's binary).
constexpr const char* kV1SchemaSha256 = "a3d1fa803210ca37d05920bb7ee809d4f14690ad977c5b931d1fde42bc466571";

Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    for (const char* name : {"Bass", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        Note n;
        n.id = c.allocateId();
        n.start = 0;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
        c.tracks.push_back(t);
    }
    return c;
}

Json claim(const std::string& text, const std::string& evidence, int bar = 0, const std::string& track = "") {
    Json c = Json::object();
    c["text"] = Json(text);
    c["evidence"] = Json(evidence);
    if (bar) c["bar"] = Json(bar);
    if (!track.empty()) c["track"] = Json(track);
    return c;
}

Json result(const char* schema, bool withPatch, const Json* claims = nullptr) {
    Json add = Json::array();
    if (withPatch) {
        Json a = Json::object();
        a["track"] = Json("Bass");
        a["pitch"] = Json(43);
        a["start"] = Json(static_cast<std::int64_t>(2 * kBar + 960));
        a["duration"] = Json(std::int64_t(240));
        a["velocity"] = Json(90);
        add.push(a);
    }
    Json p = Json::object();
    p["add"] = add;
    p["remove"] = Json::array();
    p["modify"] = Json::array();
    Json r = Json::object();
    r["schema"] = Json(schema);
    r["summary"] = Json("s");
    r["findings"] = Json::array();
    r["patch"] = p;
    if (claims) r["claims"] = *claims;
    return r;
}

bool has(const IngestResult& r, const char* code, const char* path) {
    for (const auto& i : r.issues)
        if (i.code == code && i.path == path) return true;
    for (const auto& i : r.issues) std::fprintf(stderr, "  issue %s %s\n", i.code.c_str(), i.path.c_str());
    return false;
}
}  // namespace

MG_TEST_MAIN(mg2216_claims_check) {
    const Composition base = song();
    const IngestScope scope = IngestScope::bars("bass_specialist", 3, 6, {"Bass"});

    // US2: the /1 schema keeps its bytes; /1 with claims is refused as before.
    const std::string v1Hash = sha256Hex(roleResultSchema().dump());
    std::printf("v1 schema sha256 %s\n", v1Hash.c_str());
    CHECK(v1Hash == kV1SchemaSha256);
    Json one = Json::array();
    one.push(claim("the bass lands on the kick", "kick positions from the drum track"));
    const auto v1claims = ingestRoleResultJson(base, scope, result(kRoleResultSchemaId, true, &one));
    CHECK(v1claims.outcome == IngestOutcome::Quarantined && v1claims.issues.size() == 1 && v1claims.issues[0].code == "ingest.schema");

    // The /2 schema passes the provider schema subset check.
    const auto report = ai::checkProviderSchema(roleResultSchemaV2());
    for (const auto& p : report.problems) std::fprintf(stderr, "  provider schema: %s\n", p.c_str());
    CHECK(report.ok);

    // US1: two claims, cleaned, in order.
    Json two = Json::array();
    two.push(claim("bass on\x01 the kick", "kick positions\x7f read", 4, "Bass"));
    two.push(claim("no new clashes", "checked against the chord track"));
    const auto ok = ingestRoleResultJson(base, scope, result(kRoleResultSchemaIdV2, true, &two));
    CHECK(ok.outcome == IngestOutcome::Accepted && ok.candidate.has_value());
    CHECK(ok.claims.size() == 2);
    CHECK(ok.claims[0].text == "bass on  the kick" && ok.claims[0].evidence == "kick positions  read");
    CHECK(ok.claims[0].bar == 4 && ok.claims[0].track == "Bass");
    CHECK(ok.claims[1].text == "no new clashes" && !ok.claims[1].bar && ok.claims[1].track.empty());

    // /2 without claims (absent or empty) equals /1; claims never enter the result hash.
    const auto ref = ingestRoleResultJson(base, scope, result(kRoleResultSchemaId, true));
    const auto noClaims = ingestRoleResultJson(base, scope, result(kRoleResultSchemaIdV2, true));
    Json empty = Json::array();
    const auto emptyClaims = ingestRoleResultJson(base, scope, result(kRoleResultSchemaIdV2, true, &empty));
    for (const IngestResult* r : {&noClaims, &emptyClaims}) {
        CHECK(r->outcome == ref.outcome && r->resultHash == ref.resultHash && r->findings == ref.findings && r->patch == ref.patch);
        CHECK(r->claims.empty());
    }
    CHECK(ok.resultHash == ref.resultHash);
    const auto summarized = ingestRoleResultJson(base, scope, result(kRoleResultSchemaIdV2, false, &two));
    CHECK(summarized.outcome == IngestOutcome::Summarized && summarized.claims.size() == 2);

    // Invalid claims are quarantined with the named code and path, and return no claims.
    struct Bad { Json claims; const char* code; const char* path; };
    Json barOut = Json::array();
    barOut.push(claim("t", "e", 1));
    Json trackOut = Json::array();
    trackOut.push(claim("t", "e", 0, "Drums"));
    Json emptyText = Json::array();
    emptyText.push(claim("", "e"));
    Json longEvidence = Json::array();
    longEvidence.push(claim("t", std::string(501, 'x')));
    Json many = Json::array();
    for (int i = 0; i < 65; ++i) many.push(claim("t", "e"));
    const Bad bad[] = {{barOut, "ingest.claim", "/claims/0/bar"},
                       {trackOut, "ingest.claim", "/claims/0/track"},
                       {emptyText, "ingest.claim", "/claims/0/text"},
                       {longEvidence, "ingest.claim", "/claims/0/evidence"},
                       {many, "ingest.oversized", "/claims"}};
    for (const auto& b : bad) {
        const auto r = ingestRoleResultJson(base, scope, result(kRoleResultSchemaIdV2, true, &b.claims));
        CHECK(r.outcome == IngestOutcome::Quarantined && !r.candidate && r.claims.empty());
        CHECK(has(r, b.code, b.path));
    }
    // A /2 claim with an unknown field is refused by the closed claim object.
    Json extra = Json::array();
    Json x = claim("t", "e");
    x["confidence"] = Json(1);
    extra.push(x);
    const auto unknown = ingestRoleResultJson(base, scope, result(kRoleResultSchemaIdV2, true, &extra));
    CHECK(unknown.outcome == IngestOutcome::Quarantined && unknown.issues.size() == 1 && unknown.issues[0].code == "ingest.schema");

    std::printf("mg2216_claims_check: OK\n");
    return 0;
}
