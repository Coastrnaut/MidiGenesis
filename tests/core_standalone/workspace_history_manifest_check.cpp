// Qt-free portable history check (MG-390): links only mg_core and runs in every preset including core-only.
// The history description of a planted workspace (main, an alternative, an assistant candidate with an MG-363-style
// record, a promotion, a merge, a version name and a recorded cleanup) lists every branch with head and fork point, every
// version with ordered parents and part hashes, the active names, the removed sequences and every referenced object; it
// is deterministic, survives a JSON roundtrip, a tampered JSON is refused by its digest, every kind of history change
// changes the digest, every listed object verifies (a corrupted one is reported), the backup snapshot summary carries it
// and an older manifest without it still parses; no transcript or key text appears in it.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition song() {
    mg::Composition c;
    c.title = "Portable";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> edit(WorkspaceService& s, const std::string& branch, const std::function<void(mg::Composition&)>& f) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

mg::Result<SavedCandidate> candidate(WorkspaceService& s, int note) {
    auto head = s.snapshot("main");
    if (!head.ok()) return head.error();
    mg::Composition c = head->envelope.score;
    c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += 5;
    return saveCandidate(s, head.value(), "candidate/lead", envelopeFromScore(c).value(), "melody", "idea", "", std::nullopt);
}

HistoryManifest manifestOf(MemoryWorkspaceStore& store) {
    auto rd = store.read();
    return buildHistoryManifest(*rd.value()).value();
}

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Portable");
    CHECK(svc.ok());
    auto& s = svc.value();
    CHECK(edit(s, "main", [](mg::Composition& c) { c = song(); }).ok());
    auto v2 = edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[0].pitch += 1; });
    CHECK(v2.ok());
    CHECK(s.createBranch("Alt idea", BranchKind::Alternative, v2->revision.str(), Actor::user()).ok());
    CHECK(edit(s, "Alt idea", [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 3; }).ok());
    auto keep = candidate(s, 2);
    auto merged = candidate(s, 3);
    auto removed = candidate(s, 4);
    CHECK(keep.ok() && merged.ok() && removed.ok());
    // An MG-363-style record for `keep`, named by a candidate.stored event.
    std::string recordHash;
    {
        auto tx = store.write();
        CHECK(tx.ok());
        mg::Json rec = mg::Json::object();
        rec["candidateRevision"] = mg::Json(keep->revision.str());
        rec["candidateHash"] = mg::Json(keep->hash);
        auto put = tx.value()->writeBlobs().put(BlobKind::Candidate, rec.dump());
        CHECK(put.ok());
        recordHash = put->ref.hash;
        mg::Json ev = mg::Json::object();
        ev["record"] = mg::Json(recordHash);
        CHECK(tx.value()->appendEvent(EventRecord{processIdGenerator().next<IdKind::Event>().value(), "candidate.stored",
                                                  "tsk_" + std::string(36, '0'), ev.dump(), utcNow()}).ok());
        CHECK(tx.value()->commit().ok());
    }
    CHECK(s.promoteCandidate(PromotionRequest{keep->revision.str(), keep->hash, "Kept melody", "Melody take", "", recordHash}, Actor::user()).ok());
    {
        auto staged = stagePromotion(s, "main", merged->revision.str(), merged->hash);
        CHECK(staged.ok());
        auto person = DocumentBridge::attach(s, "main");
        CHECK(person.ok() && commitPromotion(person.value(), staged.value(), "take").ok());
    }
    CHECK(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[7].pitch += 1; }).ok());  // `removed` is not newest
    {
        auto rd = store.read();
        auto plan = previewCleanup(*rd.value(), {removed->revision});
        CHECK(plan.ok());
        CHECK(s.cleanupCandidates({removed->revision}, plan->code, Actor::user()).ok());
    }

    const HistoryManifest m = manifestOf(store);
    auto graph = s.graph();
    CHECK(graph.ok());
    CHECK(m.revisions.size() == graph.value().size());
    CHECK(m.branches.size() == s.branches().value().size());
    for (const auto& r : graph.value().records()) {
        auto it = std::find_if(m.revisions.begin(), m.revisions.end(), [&](const HistoryRevisionEntry& e) { return e.id == r.id.str(); });
        CHECK(it != m.revisions.end() && it->envelope == r.envelopeHash && it->sequence == r.sequence && it->parents.size() == r.parents.size());
        CHECK(std::binary_search(m.objects.begin(), m.objects.end(), r.envelopeHash));
        CHECK(std::binary_search(m.objects.begin(), m.objects.end(), r.scoreHash));
    }
    CHECK(std::binary_search(m.objects.begin(), m.objects.end(), recordHash));  // candidate record travels too
    CHECK(m.removedSequences.size() == 1);
    CHECK(m.names.size() == 1 && m.names.front().name == "Melody take" && m.names.front().revision == keep->revision.str());
    bool sawAlt = false;
    for (const auto& b : m.branches)
        if (b.name == "Kept melody") {
            sawAlt = b.kind == "alternative" && b.head == keep->revision.str();
        }
    CHECK(sawAlt);
    // Deterministic, JSON roundtrip, digest guards the content.
    CHECK(manifestOf(store) == m);
    const mg::Json j = historyManifestToJson(m);
    CHECK(j.dump() == historyManifestToJson(manifestOf(store)).dump());
    auto back = historyManifestFromJson(j);
    CHECK(back.ok() && back.value() == m);
    mg::Json tampered = j;
    tampered["names"] = mg::Json::array();
    auto bad = historyManifestFromJson(tampered);
    CHECK(!bad.ok() && bad.error().code == "ws.backup.manifest");
    CHECK(!historyManifestFromJson(mg::Json::object()).ok());
    // Research mismatch item 8: every version carries the engine version that produced it and it survives the roundtrip.
    for (const auto& e : m.revisions) CHECK(e.engine == std::string(kEngineVersion));
    CHECK(j["revisions"].asArray().front()["engine"].asString() == std::string(kEngineVersion));
    {  // A description written before the field existed (no "engine" key) still parses with an unknown engine and the
       // same digest; an unknown engine is left out of the JSON again, so its digest is unchanged.
        HistoryManifest older = m;
        for (auto& e : older.revisions) e.engine.clear();
        mg::Json oj = historyManifestToJson(older);  // digest field still the one of `m`
        mg::Json body = mg::Json::object();
        for (const auto& [k, v] : oj.asObject())
            if (k != "digest") body[k] = v;
        CHECK(oj["revisions"].asArray().front()["engine"].isNull());
        oj["digest"] = mg::Json(mg::sha256Hex(body.dump()));
        auto parsedOld = historyManifestFromJson(oj);
        CHECK(parsedOld.ok() && parsedOld->revisions.front().engine.empty());
        CHECK(historyManifestToJson(parsedOld.value()).dump() == oj.dump());
        mg::Json wrongType = j;
        mg::Json revs = j["revisions"];
        mg::Json first = revs.asArray().front();
        first["engine"] = mg::Json(std::int64_t(7));
        mg::JsonArray arr = revs.asArray();
        arr.front() = first;
        wrongType["revisions"] = mg::Json(std::move(arr));
        auto wrong = historyManifestFromJson(wrongType);
        CHECK(!wrong.ok() && wrong.error().message.find("malformed: revision") != std::string::npos);
    }
    // No transcript or key text.
    const std::string text = j.dump();
    CHECK(text.find("transcript") == std::string::npos && text.find("sk-") == std::string::npos && text.find("@") == std::string::npos);
    // Every kind of change changes the digest.
    std::string digest = m.digest;
    CHECK(s.nameVersion(v2->revision.str(), "Second", Actor::user()).ok());
    CHECK(manifestOf(store).digest != digest);
    digest = manifestOf(store).digest;
    CHECK(edit(s, "Alt idea", [](mg::Composition& c) { c.tracks[0].notes[5].pitch += 1; }).ok());
    CHECK(manifestOf(store).digest != digest);
    digest = manifestOf(store).digest;
    CHECK(s.createBranch("Draft two", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(manifestOf(store).digest != digest);
    // Objects verify; corruption is reported.
    {
        const HistoryManifest now = manifestOf(store);
        auto rd = store.read();
        CHECK(verifyHistoryObjects(*rd.value(), now).ok());
        CHECK(store.corruptBlobForTest(now.objects.front(), "damaged"));
        auto rd2 = store.read();
        auto v = verifyHistoryObjects(*rd2.value(), now);
        CHECK(!v.ok() && v.error().code == "ws.backup.mismatch");
    }
    // The backup summary carries the history; an older manifest without it still parses.
    {
        MemoryWorkspaceStore fresh;
        auto f = WorkspaceService::create(fresh, "Summary");
        CHECK(f.ok());
        CHECK(edit(f.value(), "main", [](mg::Composition& c) { c = song(); }).ok());
        auto rd = fresh.read();
        auto summary = summarizeSnapshot(*rd.value());
        CHECK(summary.ok() && summary->history.has_value() && summary->history->revisions.size() == 2);
        BackupManifest bm;
        bm.backupId = "20261201T000000000Z-0000abcd";
        bm.fileSha256 = std::string(64, 'a');
        bm.snapshot = summary.value();
        const std::string withHistory = manifestToJson(bm);
        auto parsed = manifestFromJson(withHistory);
        CHECK(parsed.ok() && parsed->snapshot == bm.snapshot);
        auto old = mg::Json::parse(withHistory).value();
        mg::Json snap = old["snapshot"];
        mg::Json stripped = mg::Json::object();
        for (const auto& [k, v] : snap.asObject())
            if (k != "history") stripped[k] = v;
        old["snapshot"] = stripped;
        auto older = manifestFromJson(old.dump());
        CHECK(older.ok() && !older->snapshot.history.has_value());
    }
    std::printf("history manifest: %zu versions, %zu branches, %zu objects, 1 removed sequence; deterministic, digest-guarded, "
                "objects verified, carried in the backup summary, older manifests parse\n",
                m.revisions.size(), m.branches.size(), m.objects.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_history_manifest_core_check) {
    if (run() != 0) return 1;
    std::printf("workspace_history_manifest_check: OK\n");
    return 0;
}
