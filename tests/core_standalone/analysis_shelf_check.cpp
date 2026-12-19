// MG-1484: re-analysing a saved song under a newer analyser version keeps the old and the new results side by side,
// each with its analyser version, and regenerates nothing (ws::reanalyse, ws::AnalysisShelf). Offline, Qt-free; an
// in-memory workspace and a temporary shelf folder.
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "midigenesis/workspace/analysis_shelf.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/service.h"

using namespace mg;

#define AS_CHECK(x) do { if (!(x)) { std::printf("analysis_shelf_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

Composition song() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 16; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, 60 + (i * 5) % 12, 90});
    c.tracks.push_back(t);
    return c;
}

// A stand-in analyser: the note count, with the version written into the result, so two versions differ.
ws::Analyser counting(const std::string& version, int bias = 0) {
    ws::Analyser a;
    a.version = version;
    a.run = [version, bias](const Composition& c) -> Result<Json> {
        std::size_t n = 0;
        for (const auto& t : c.tracks) n += t.notes.size();
        Json j = Json::object();
        j["notes"] = static_cast<std::int64_t>(n) + bias;
        j["by"] = version;
        return j;
    };
    return a;
}

std::string readAll(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

}  // namespace

MG_TEST_MAIN(analysis_shelf_check) {
    mgtest::ScopedTempDir tmp("mg_analysis_shelf");
    const ws::AnalysisShelf shelf(tmp.path() / "shelf");
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    if (auto e = person.edit(song(), "seed"); !e.ok()) {
        std::printf("analysis_shelf_check: FAIL seed edit: %s: %s\n", e.error().code.c_str(), e.error().message.c_str());
        return 1;
    }
    const auto head = svc.snapshot("main").take();
    const std::string rev = head.revision.id.str();
    const std::size_t revisions = svc.history("main", 1000).value().size();

    // v1, then v2: both kept, v1 byte-identical (SC-001).
    auto r1 = ws::reanalyse(svc, rev, counting("v1"), shelf);
    AS_CHECK(r1.ok() && r1.value().outcome == ws::StoreOutcome::Stored);
    AS_CHECK(r1.value().record.scoreHash == head.revision.scoreHash);
    auto listed1 = shelf.list(rev, head.revision.scoreHash);
    AS_CHECK(listed1.ok() && listed1.value().size() == 1);
    const std::filesystem::path v1File = shelf.root() / rev / listed1.value()[0].file;
    const std::string v1Bytes = readAll(v1File);
    AS_CHECK(!v1Bytes.empty());

    auto r2 = ws::reanalyse(svc, rev, counting("v2"), shelf);
    AS_CHECK(r2.ok() && r2.value().outcome == ws::StoreOutcome::Stored);
    auto listed = shelf.list(rev, head.revision.scoreHash);
    AS_CHECK(listed.ok() && listed.value().size() == 2);
    AS_CHECK(listed.value()[0].record->analyserVersion == "v1" && listed.value()[1].record->analyserVersion == "v2");
    AS_CHECK(listed.value()[0].status == "current" && listed.value()[1].status == "current");
    AS_CHECK(listed.value()[0].record->result["by"].asString() == "v1" && listed.value()[1].record->result["by"].asString() == "v2");
    AS_CHECK(readAll(v1File) == v1Bytes);

    // Nothing regenerated or committed (SC-002).
    const auto after = svc.snapshot("main").take();
    AS_CHECK(after.token.str() == head.token.str());
    AS_CHECK(after.revision.scoreHash == head.revision.scoreHash);
    AS_CHECK(svc.history("main", 1000).value().size() == revisions);

    // Same result again: already present, file untouched; a different result under v1: refused every time (SC-003).
    auto again = ws::reanalyse(svc, rev, counting("v1"), shelf);
    AS_CHECK(again.ok() && again.value().outcome == ws::StoreOutcome::AlreadyPresent);
    for (int k = 0; k < 2; ++k) {
        auto clash = ws::reanalyse(svc, rev, counting("v1", 1), shelf);
        AS_CHECK(!clash.ok() && clash.error().code == "ws.analysis.conflict");
    }
    AS_CHECK(readAll(v1File) == v1Bytes);

    // Bad version text, unknown revision, failing analyser: refused, nothing written.
    {
        auto bad = ws::reanalyse(svc, rev, counting("v1/../x"), shelf);
        AS_CHECK(!bad.ok() && bad.error().code == "ws.analysis.bad_version");
        AS_CHECK(!ws::reanalyse(svc, rev, counting(std::string(65, 'a')), shelf).ok());
        auto unknown = ws::reanalyse(svc, "rev_00000000-0000-0000-0000-000000000000", counting("v3"), shelf);
        AS_CHECK(!unknown.ok());
        ws::Analyser failing;
        failing.version = "v4";
        failing.run = [](const Composition&) -> Result<Json> { return Result<Json>::fail("test.analyser", "fails"); };
        auto f = ws::reanalyse(svc, rev, failing, shelf);
        AS_CHECK(!f.ok() && f.error().code == "test.analyser");
        AS_CHECK(shelf.list(rev, head.revision.scoreHash).value().size() == 2);
        ws::AnalysisRecord odd{"../x", "h", "v1", Json::object()};
        auto o = shelf.store(odd);
        AS_CHECK(!o.ok() && o.error().code == "ws.analysis.bad_revision");
    }

    // The default analyser: the core metrics under this build's engine version.
    {
        auto d = ws::reanalyse(svc, rev, ws::defaultAnalyser(), shelf);
        AS_CHECK(d.ok() && d.value().record.result["metrics"].isObject());
        AS_CHECK(shelf.list(rev, head.revision.scoreHash).value().size() == 3);
    }

    // A newer score hash makes the stored records stale; a damaged file is listed, never removed.
    {
        auto st = shelf.list(rev, "another-hash");
        AS_CHECK(st.ok());
        for (const auto& e : st.value()) AS_CHECK(e.status == "stale" && e.code == "ws.analysis.stale");
        {
            std::ofstream junk(shelf.root() / rev / "0000.json", std::ios::binary);
            junk << "{not json";
        }
        auto dm = shelf.list(rev, head.revision.scoreHash);
        AS_CHECK(dm.ok() && dm.value().size() == 4);
        AS_CHECK(dm.value().back().status == "damaged" && dm.value().back().code == "ws.analysis.damaged" && !dm.value().back().record);
        AS_CHECK(std::filesystem::exists(shelf.root() / rev / "0000.json"));
    }
    std::printf("analysis_shelf_check: OK\n");
    return 0;
}
