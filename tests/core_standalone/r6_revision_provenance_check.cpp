// Qt-free per-revision build provenance check (MG-645, R6-003; core.r6_revision_provenance). Links only mg_core.
// Every revision the workspace service writes (root, edit, restore, merge) records compiler, /fp mode, build type and
// engine version of this build; a two-build fixture (a copy of a revision with rewritten provenance) reads back per
// revision; out-of-bound values are refused; a revision stored before the change reads `unknown` for every value; the
// portable history description carries known values and omits unknown ones (pre-feature digest unchanged); the command
// contract revision JSON carries a `provenance` object.
#include "mg_test_main.h"

#include <cstdio>
#include <exception>
#include <string>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/revision_provenance.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition scoreWith(int pitchOffset) {
    mg::Composition c;
    c.title = "Provenance";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + pitchOffset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& base, mg::Composition score) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(score)).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "edit";
    return r;
}

bool isThisBuild(const RevisionRecord& r) {
    const auto& b = mg::thisBuild();
    const auto p = revisionProvenance(r);
    return p.compiler == b.compiler && p.fpMode == b.fpMode && p.buildType == b.buildType && p.engineVersion == b.engineVersion;
}

void print(const char* label, const RevisionRecord& r) {
    const auto p = revisionProvenance(r);
    std::printf("%s #%llu compiler=%s fp=%s build=%s engine=%s\n", label, static_cast<unsigned long long>(r.sequence), p.compiler.c_str(),
                p.fpMode.c_str(), p.buildType.c_str(), p.engineVersion.c_str());
}

int checkThisBuild() {
    const auto& b = mg::thisBuild();
    for (const auto* v : {&b.compiler, &b.fpMode, &b.buildType, &b.engineVersion, &b.sourceCommit})
        CHECK(!v->empty() && v->size() <= kMaxProvenanceBytes);
    CHECK(b.engineVersion == std::string(kEngineVersion));
    CHECK(b.fpMode == "precise" || b.fpMode == "fast" || b.fpMode == "strict" || b.fpMode == "unknown");
    std::printf("this build: %s\n", b.versionJsonLine().c_str());
    return 0;
}

// US1.1: root, edit, restore and merge revisions carry this build's four values.
int checkEveryWritePath() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "provenance").value();
    auto root = svc.snapshot("main").value();
    CHECK(isThisBuild(root.revision));
    auto c1 = svc.commit(change(root, scoreWith(0)), Actor::user());
    CHECK(c1.ok());
    auto head = svc.snapshot("main").value();
    CHECK(isThisBuild(head.revision));
    auto r = svc.restore("main", head.token.str(), root.revision.id.str(), ChangeKind::Undo, "undo", Actor::user());
    CHECK(r.ok());
    CHECK(svc.createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok());
    auto idea = svc.snapshot("idea").value();
    CHECK(svc.commit(change(idea, scoreWith(7)), Actor::user()).ok());
    auto ideaHead = svc.snapshot("idea").value();
    auto main = svc.snapshot("main").value();
    auto merge = change(main, scoreWith(9));
    merge.kind = ChangeKind::Merge;
    merge.mergeParents = {ideaHead.revision.id};
    auto m = svc.commit(merge, Actor::user());
    CHECK(m.ok());
    auto merged = svc.snapshot("main").value();
    CHECK(merged.revision.parents.size() == 2);
    for (const auto& h : svc.history("main", 100).value()) CHECK(isThisBuild(h.record));
    for (const auto& h : svc.history("idea", 100).value()) CHECK(isThisBuild(h.record));
    // Command contract: the revision JSON carries the four values as strings.
    auto j = revisionToJson(merged.revision, merged.token);
    CHECK(j["provenance"].isObject());
    CHECK(j["provenance"]["compiler"].asString() == mg::thisBuild().compiler);
    CHECK(j["provenance"]["fpMode"].asString() == mg::thisBuild().fpMode);
    CHECK(j["provenance"]["buildType"].asString() == mg::thisBuild().buildType);
    CHECK(j["provenance"]["engineVersion"].asString() == mg::thisBuild().engineVersion);
    return 0;
}

// US1.2, US1.3, US1.4, US2.2, US2.3: two builds in one workspace, bounds, pre-change revision, history description.
int checkTwoBuildsAndPreChange() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "two builds").value();
    auto root = svc.snapshot("main").value();
    // Fixture build B: a copy of the root revision with rewritten provenance, stored as the next revision.
    RevisionRecord other = root.revision;
    other.id = processIdGenerator().next<IdKind::Revision>().value();
    other.sequence = 2;
    other.parents = {root.revision.id};
    other.buildCompiler = "MSVC 19.00.00000.0";
    other.buildFpMode = "fast";
    other.buildType = "Debug";
    other.engineVersion = std::string("midigenesis 0.9.0");
    // Pre-change revision: no build provenance (unknown defaults) and no engine version (before schema 9).
    RevisionRecord legacy = root.revision;
    legacy.id = processIdGenerator().next<IdKind::Revision>().value();
    legacy.sequence = 3;
    legacy.parents = {other.id};
    legacy.buildCompiler = legacy.buildFpMode = legacy.buildType = std::string(kUnknownProvenance);
    legacy.engineVersion.reset();
    {
        auto tx = store.write();
        CHECK(tx.ok());
        for (auto* field : {&RevisionRecord::buildCompiler, &RevisionRecord::buildFpMode, &RevisionRecord::buildType}) {
            RevisionRecord bad = other;
            bad.id = processIdGenerator().next<IdKind::Revision>().value();
            bad.sequence = 9;
            bad.*field = "";
            auto s = tx.value()->insertRevision(bad);
            CHECK(!s.ok() && s.error().code == "ws.store.constraint");
            bad.*field = std::string(kMaxProvenanceBytes + 1, 'x');
            s = tx.value()->insertRevision(bad);
            CHECK(!s.ok() && s.error().code == "ws.store.constraint");
        }
        CHECK(tx.value()->insertRevision(other).ok());
        CHECK(tx.value()->insertRevision(legacy).ok());
        CHECK(tx.value()->setBranchHead(root.branch.id, legacy.id).ok());
        CHECK(tx.value()->commit().ok());
    }
    auto reopened = WorkspaceService::open(store).value();
    auto head = reopened.snapshot("main").value();
    CHECK(head.revision.id == legacy.id);
    const auto lp = revisionProvenance(head.revision);
    CHECK(lp.compiler == "unknown" && lp.fpMode == "unknown" && lp.buildType == "unknown" && lp.engineVersion == "unknown");
    auto hist = reopened.history("main", 10).value();
    CHECK(hist.size() == 3);
    print("pre-change", hist[0].record);
    print("build B", hist[1].record);
    print("build A", hist[2].record);
    const auto bp = revisionProvenance(hist[1].record);
    CHECK(bp.compiler == "MSVC 19.00.00000.0" && bp.fpMode == "fast" && bp.buildType == "Debug" && bp.engineVersion == "midigenesis 0.9.0");
    CHECK(isThisBuild(hist[2].record));
    CHECK(bp.compiler != revisionProvenance(hist[2].record).compiler);
    // A new commit on top of the pre-change revision records this build (US2.3); the old ones stay as they were.
    CHECK(reopened.commit(change(head, scoreWith(3)), Actor::user()).ok());
    auto next = reopened.snapshot("main").value();
    CHECK(isThisBuild(next.revision));
    auto after = reopened.history("main", 10).value();
    CHECK(revisionProvenance(after[1].record).compiler == "unknown");
    // Portable history: known values travel, unknown ones are left out (a description without the keys keeps its digest).
    auto rd = store.read();
    CHECK(rd.ok());
    auto manifest = buildHistoryManifest(*rd.value());
    CHECK(manifest.ok());
    auto j = historyManifestToJson(manifest.value());
    auto back = historyManifestFromJson(j);
    CHECK(back.ok() && back.value() == manifest.value());
    bool sawB = false, sawLegacy = false;
    for (const auto& r : j["revisions"].asArray()) {
        if (r["id"].asString() == other.id.str()) {
            sawB = r["compiler"].asString() == "MSVC 19.00.00000.0" && r["fp_mode"].asString() == "fast" && r["build_type"].asString() == "Debug";
        }
        if (r["id"].asString() == legacy.id.str())
            sawLegacy = !r.contains("compiler") && !r.contains("fp_mode") && !r.contains("build_type") && !r.contains("engine");
    }
    CHECK(sawB && sawLegacy);
    return 0;
}

int runAll() {
    if (checkThisBuild()) return 1;
    if (checkEveryWritePath()) return 1;
    if (checkTwoBuildsAndPreChange()) return 1;
    return 0;
}
}  // namespace

MG_TEST_MAIN(r6_revision_provenance_core_check) {
    try {
        if (runAll()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("r6_revision_provenance_check: OK\n");
    return 0;
}
