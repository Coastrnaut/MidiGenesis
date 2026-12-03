// Qt-free MG-362 result ingestion check (mg_core only; runs in every preset including core-only): a valid role result
// becomes a candidate with the expected footprint and hash, invalid ones (range, lock, scope) are quarantined with
// their codes and no candidate, the outcome is deterministic and the base score is untouched.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/result_ingestion.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        n.locked = b == 5;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

Json resultWith(int pitch, Tick start, std::int64_t modifyId = 0) {
    Json a = Json::object();
    a["track"] = Json("Bass");
    a["pitch"] = Json(pitch);
    a["start"] = Json(start);
    a["duration"] = Json(std::int64_t(240));
    a["velocity"] = Json(90);
    Json add = Json::array();
    add.push(a);
    Json modify = Json::array();
    if (modifyId) {
        Json m = Json::object();
        m["id"] = Json(modifyId);
        m["pitch"] = Json(41);
        modify.push(m);
    }
    Json p = Json::object();
    p["add"] = add;
    p["remove"] = Json::array();
    p["modify"] = modify;
    Json r = Json::object();
    r["schema"] = Json(kRoleResultSchemaId);
    r["summary"] = Json("s");
    r["findings"] = Json::array();
    r["patch"] = p;
    return r;
}

bool has(const IngestResult& r, const char* code) {
    for (const auto& i : r.issues)
        if (i.code == code) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(result_ingestion_check) {
    const Composition base = song();
    const std::string before = toJson(base).dump();
    const IngestScope scope = IngestScope::bars("bass_specialist", 3, 6, {"Bass"});
    const auto ok = ingestRoleResultJson(base, scope, resultWith(43, 2 * kBar + 960));
    for (const auto& i : ok.issues) std::fprintf(stderr, "issue %s %s %s\n", i.code.c_str(), i.path.c_str(), i.message.c_str());
    CHECK(ok.outcome == IngestOutcome::Accepted && ok.candidate.has_value());
    CHECK(ok.footprint.cells.size() == 1 && ok.footprint.cells.count({"Bass", 3}) == 1);
    CHECK(ok.resultHash.size() == 64);
    const auto again = ingestRoleResultJson(base, scope, resultWith(43, 2 * kBar + 960));
    CHECK(again.resultHash == ok.resultHash && toJson(*again.candidate).dump() == toJson(*ok.candidate).dump());

    const auto range = ingestRoleResultJson(base, scope, resultWith(200, 2 * kBar));
    CHECK(range.outcome == IngestOutcome::Quarantined && !range.candidate && has(range, "ingest.range"));
    const auto scoped = ingestRoleResultJson(base, scope, resultWith(43, 0));
    CHECK(scoped.outcome == IngestOutcome::Quarantined && has(scoped, "ingest.scope"));
    const StableId lockedId = base.tracks[0].notes[5].id;
    const auto locked = ingestRoleResultJson(base, scope, resultWith(43, 2 * kBar, static_cast<std::int64_t>(lockedId)));
    CHECK(locked.outcome == IngestOutcome::Quarantined && has(locked, "ingest.lock"));
    CHECK(toJson(base).dump() == before);
    std::printf("result_ingestion_check: OK\n");
    return 0;
}
