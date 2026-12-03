// MG-391 history integration gate on real SQLite files: a deterministic scenario touches every operation of the versions
// phase - edits, alternatives from older versions, comparison, merge with a conflict resolved keeping current, undo and
// redo, restore, an assistant candidate (an attempt on the locked note is refused), promotion to an alternative, a staged
// promotion, a version name and an explicit cleanup - and closes and reopens the database between every step (restart):
// heads, undo states, names and the whole history description are identical after each reopen. A stale approval
// prepared before a restart and committed after a later change is refused with nothing written; a manual edit of the
// locked note is refused after a restart too. Finally the workspace is archived and imported: the imported history
// description equals the source's and every version decodes with its content hash.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <map>
#include <memory>
#include <string>

#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/version_diff.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

mg::Composition song() {
    mg::Composition c;
    c.title = "Gate";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        n.locked = i == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> commit(WorkspaceService& s, const std::string& branch, const std::string& token,
                                const std::function<void(mg::Composition&)>& f, ChangeKind kind = ChangeKind::ManualEdit) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = token;
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.kind = kind;
    r.reason = "gate";
    return s.commit(r, Actor::user());
}
std::string head(WorkspaceService& s, const std::string& branch = "main") { return s.snapshot(branch)->token.str(); }

struct World {
    std::map<std::string, std::string> heads, undo;
    std::vector<std::string> names;
    std::string digest;
    bool operator==(const World&) const = default;
};
}  // namespace

class TestHistoryIntegration : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    std::unique_ptr<SqliteWorkspaceStore> store_;
    std::optional<WorkspaceService> svc_;

    QString db() const { return dir_.filePath("song/song.db"); }
    World world() {
        World w;
        for (const auto& b : svc_->branches().value()) {
            w.heads[b.name] = head(*svc_, b.name);
            auto st = svc_->undoState(b.name).value();
            w.undo[b.name] = (st.undoTarget ? st.undoTarget->str() : "") + "|" + (st.redoTarget ? st.redoTarget->str() : "");
        }
        for (const auto& n : svc_->namedVersions().value()) w.names.push_back(n.name + "=" + n.revision.str());
        auto rd = store_->read();
        w.digest = buildHistoryManifest(*rd.value()).value().digest;
        return w;
    }
    // Close and reopen the database; everything must be as before.
    bool restart() {
        const World before = world();
        svc_.reset();
        store_.reset();
        auto st = SqliteWorkspaceStore::open(u8(db()));
        if (!st.ok()) return false;
        store_ = std::move(st).take();
        auto s = WorkspaceService::open(*store_);
        if (!s.ok()) return false;
        svc_.emplace(std::move(s).take());
        return world() == before && svc_->verifyGraph(true).value().ok();
    }

private slots:
    void scenario() {
        QVERIFY(dir_.isValid());
        QVERIFY(QDir(dir_.path()).mkpath("song"));
        QVERIFY(QDir(dir_.path()).mkpath("in"));
        auto st = SqliteWorkspaceStore::open(u8(db()));
        QVERIFY(st.ok());
        store_ = std::move(st).take();
        auto created = WorkspaceService::create(*store_, "Gate song");
        QVERIFY(created.ok());
        svc_.emplace(std::move(created).take());
        QVERIFY(commit(*svc_, "main", head(*svc_), [](mg::Composition& c) { c = song(); }, ChangeKind::LockChange).ok());
        auto v2 = commit(*svc_, "main", head(*svc_), [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 1; });
        QVERIFY(v2.ok());
        QVERIFY(restart());
        // Alternative from an older version, edited on the same note main changes next: a conflict.
        QVERIFY(svc_->createBranch("Alt", BranchKind::Alternative, v2->revision.str(), Actor::user()).ok());
        QVERIFY(commit(*svc_, "Alt", head(*svc_, "Alt"), [](mg::Composition& c) { c.tracks[0].notes[2].pitch += 4; }).ok());
        QVERIFY(commit(*svc_, "main", head(*svc_), [](mg::Composition& c) { c.tracks[0].notes[2].pitch += 1; }).ok());
        QVERIFY(restart());
        {
            auto d = diffVersions(*svc_, v2->revision.str(), "main");
            QVERIFY(d.ok() && !d->empty());
            auto self = diffVersions(*svc_, "main", "main");
            QVERIFY(self.ok() && self->empty());
            auto staged = stageMerge(*svc_, "main", "Alt", MergeScope{});
            QVERIFY(staged.ok() && !staged->clean());
            std::vector<ConflictResolution> keep;
            for (const auto& row : conflictRows(staged.value())) keep.push_back({row.key, ConflictChoice::KeepCurrent, std::nullopt});
            auto resolved = resolveConflicts(staged.value(), keep);
            QVERIFY(resolved.ok() && resolved->clean());
            auto person = DocumentBridge::attach(*svc_, "main");
            QVERIFY(person.ok());
            QVERIFY(commitMerge(person.value(), resolved.value(), "merge alt").ok());
        }
        QVERIFY(restart());
        {
            auto person = DocumentBridge::attach(*svc_, "main");
            QVERIFY(person.ok());
            QVERIFY(person->undo().ok());
            QVERIFY(person->redo().ok());
            QVERIFY(restoreVersion(person.value(), v2->revision.str(), "back to v2").ok());
            QVERIFY(person->undo().ok());  // back to the merge result
        }
        QVERIFY(restart());
        // Assistant candidates: one on the locked note (refused), two valid.
        SavedCandidate keep, stage, drop;
        {
            auto base = svc_->snapshot("main").value();
            mg::Composition attack = base.envelope.score;
            attack.tracks[0].notes[0].pitch += 3;
            auto refused = saveCandidate(*svc_, base, "candidate/gate", envelopeFromScore(attack).value(), "melody", "attack", "", std::nullopt);
            QVERIFY(!refused.ok());
            QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("ws.service.locked"));
            auto make = [&](int note) {
                auto b = svc_->snapshot("main").value();
                mg::Composition c = b.envelope.score;
                c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += 5;
                return saveCandidate(*svc_, b, "candidate/gate", envelopeFromScore(c).value(), "melody", "idea", "", std::nullopt).value();
            };
            keep = make(4);
            stage = make(5);
            drop = make(6);
        }
        QVERIFY(restart());
        QVERIFY(svc_->promoteCandidate(PromotionRequest{keep.revision.str(), keep.hash, "Kept", "Kept take", "", std::nullopt}, Actor::user()).ok());
        {
            auto staged = stagePromotion(*svc_, "main", stage.revision.str(), stage.hash);
            QVERIFY(staged.ok() && staged->merge.clean());
            auto person = DocumentBridge::attach(*svc_, "main");
            QVERIFY(person.ok());
            QVERIFY(commitPromotion(person.value(), staged.value(), "take").ok());
        }
        QVERIFY(svc_->nameVersion(v2->revision.str(), "Second", Actor::user()).ok());
        QVERIFY(commit(*svc_, "main", head(*svc_), [](mg::Composition& c) { c.tracks[0].notes[7].pitch += 1; }).ok());
        QVERIFY(restart());
        {
            std::string code;
            {
                auto rd = store_->read();
                auto plan = previewCleanup(*rd.value(), {drop.revision});
                QVERIFY(plan.ok());
                code = plan->code;
            }
            QVERIFY(svc_->cleanupCandidates({drop.revision}, code, Actor::user()).ok());
        }
        QVERIFY(restart());
        // A stale approval prepared before a restart, committed after a later change: refused, nothing written.
        const std::string preparedToken = head(*svc_);
        QVERIFY(restart());
        QVERIFY(commit(*svc_, "main", head(*svc_), [](mg::Composition& c) { c.tracks[0].notes[3].pitch += 1; }).ok());
        {
            const World before = world();
            auto late = commit(*svc_, "main", preparedToken, [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 9; });
            QVERIFY(!late.ok());
            QCOMPARE(QString::fromStdString(late.error().code), QStringLiteral("ws.service.stale"));
            QVERIFY(world() == before);
            auto bypass = commit(*svc_, "main", head(*svc_), [](mg::Composition& c) { c.tracks[0].notes[0].pitch += 1; });
            QVERIFY(!bypass.ok());
            QCOMPARE(QString::fromStdString(bypass.error().code), QStringLiteral("ws.service.locked"));
            QVERIFY(world() == before);
            QCOMPARE(svc_->snapshot("main")->envelope.score.tracks[0].notes[0].pitch, 60);
        }
        QVERIFY(restart());
        // A restart between staging and committing: valid while the head is unchanged, stale after a later change.
        {
            auto make = [&](int note) {
                auto b = svc_->snapshot("main").value();
                mg::Composition c = b.envelope.score;
                c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += 2;
                return saveCandidate(*svc_, b, "candidate/gate", envelopeFromScore(c).value(), "melody", "late", "", std::nullopt).value();
            };
            const auto first = make(5);
            auto staged = stagePromotion(*svc_, "main", first.revision.str(), first.hash);
            QVERIFY(staged.ok() && staged->merge.clean());
            QVERIFY(restart());
            {
                auto person = DocumentBridge::attach(*svc_, "main");
                QVERIFY(person.ok());
                QVERIFY(commitPromotion(person.value(), staged.value(), "after restart").ok());
            }
            const auto second = make(6);
            auto staged2 = stagePromotion(*svc_, "main", second.revision.str(), second.hash);
            QVERIFY(staged2.ok() && staged2->merge.clean());
            QVERIFY(restart());
            QVERIFY(commit(*svc_, "main", head(*svc_), [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 1; }).ok());
            const World before = world();
            auto person = DocumentBridge::attach(*svc_, "main");
            QVERIFY(person.ok());
            auto late = commitPromotion(person.value(), staged2.value(), "late");
            QVERIFY(!late.ok());
            QCOMPARE(QString::fromStdString(late.error().code), QStringLiteral("ws.service.stale"));
            QVERIFY(world() == before);
        }
        QVERIFY(restart());
        // Archive roundtrip.
        HistoryManifest source;
        {
            auto rd = store_->read();
            source = buildHistoryManifest(*rd.value()).value();
        }
        QVERIFY(source.removedSequences.size() == 1);
        ArchiveRequest req;
        req.target = u8(dir_.filePath("gate.mgarchive"));
        auto exported = exportArchive(*store_, req, sqliteStoreOpener());
        QVERIFY2(exported.ok(), exported.ok() ? "" : exported.error().message.c_str());
        auto imported = importArchiveAsNewWorkspace(req.target, u8(dir_.filePath("in/gate")), "song.db", sqliteStoreOpener());
        QVERIFY2(imported.ok(), imported.ok() ? "" : imported.error().message.c_str());
        auto copy = SqliteWorkspaceStore::open(u8(dir_.filePath("in/gate/song.db")));
        QVERIFY(copy.ok());
        {
            auto rd = copy.value()->read();
            QVERIFY(buildHistoryManifest(*rd.value()).value() == source);
        }
        auto opened = WorkspaceService::open(*copy.value());
        QVERIFY(opened.ok());
        for (const auto& r : source.revisions) {
            auto snap = opened->snapshotAt(r.id);
            QVERIFY2(snap.ok(), r.id.c_str());
            QCOMPARE(QString::fromStdString(snap->token.contentHash), QString::fromStdString(r.envelope));
        }
        QVERIFY(opened->verifyGraph(true).value().ok());
    }
};

MG_QTEST_MAIN(test_history_integration, TestHistoryIntegration)
#include "test_history_integration.moc"
