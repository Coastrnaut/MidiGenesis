// MG-1629 (CAP-0227 AC-4): the archive size estimate on a real SQLite song: within a quarter of the archive written right
// after (empty song, song with versions and a 2 MiB attached file, compact form), parts add up to it, the attached file is
// named first among the dominant parts (each at least a fifth, at most three), the drafts of checkpoints are counted and the
// local-only ones (refused AI texts) are not, as in the archive, listening copies are counted only when the archive holds
// them, an unreadable attached file is refused as the export refuses it, and the studio's archive export reports the
// estimate in a dry run (0 files written, 0 versions added) and in the real export (not in the manifest). An estimate that
// can't be made never stops an export: a damaged local-only draft leaves both as they were.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_estimate.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg;
using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

Composition song(int pitch, int notes) {
    Composition c;
    c.title = "Estimate";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < notes; ++i) t.notes.push_back({c.allocateId(), i * 240, 240, 48 + (pitch + i) % 36, 90});
    c.tracks.push_back(t);
    return c;
}

bool within(std::uint64_t estimate, std::uint64_t real, double factor = 0.25) {
    const double e = static_cast<double>(estimate), r = static_cast<double>(real);
    std::printf("estimate %llu, archive %llu (%.2f)\n", static_cast<unsigned long long>(estimate), static_cast<unsigned long long>(real), e / r);
    return e >= r * (1.0 - factor) && e <= r * (1.0 + factor);
}

int estimateThenExport(WorkspaceStore& store, ArchiveRequest request, const QString& target, ArchiveEstimate* out = nullptr) {
    auto rd = store.read();
    CHECK(rd.ok());
    auto est = estimateArchive(*rd.value(), request);
    CHECK(est.ok());
    std::uint64_t sum = 0;
    for (const auto& p : est->parts) sum += p.bytes;
    CHECK(sum == est->bytes);
    rd.value().reset();
    request.target = u8(target);
    auto a = exportArchive(store, request, sqliteStoreOpener());
    if (!a.ok()) std::fprintf(stderr, "export: %s %s\n", a.error().code.c_str(), a.error().message.c_str());
    CHECK(a.ok());
    if (request.compact)  // the compact form: the estimate of the stored form is an upper bound ("may be smaller")
        CHECK(static_cast<double>(a->bytes) <= 1.25 * static_cast<double>(est->bytes));
    else
        CHECK(within(est->bytes, a->bytes));
    if (out) *out = est.value();
    return 0;
}

bool hasPart(const ArchiveEstimate& e, const std::string& kind) {
    for (const auto& p : e.parts)
        if (p.kind == kind) return true;
    return false;
}

// Overwrites one stored blob on disk. False when not exactly one row was changed.
bool damageBlob(const QString& songDir, const std::string& hash, const QString& connection) {
    int rows = 0;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connection);
        db.setDatabaseName(songDir + "/workspace.sqlite");
        if (!db.open()) return false;
        QSqlQuery q(db);
        if (!q.prepare(QStringLiteral("UPDATE blobs SET data = ?, size = 8 WHERE hash = ?"))) return false;
        q.addBindValue(QByteArray("{damaged"));
        q.addBindValue(QString::fromStdString(hash));
        if (!q.exec()) std::fprintf(stderr, "update: %s\n", q.lastError().text().toUtf8().constData());
        rows = q.numRowsAffected();
        q = QSqlQuery();
        db.close();
    }
    QSqlDatabase::removeDatabase(connection);
    return rows == 1;
}

// A refused AI text as the studio keeps it: a draft blob that one event names in localOnlyDraft. Returns its hash.
std::string localOnlyDraft(WorkspaceStore& store, const std::string& text) {
    auto tx = store.write();
    if (!tx.ok()) return {};
    auto blob = tx.value()->writeBlobs().put(BlobKind::Draft, text);
    if (!blob.ok()) return {};
    Json payload = Json::object();
    payload["localOnlyDraft"] = blob->ref.hash;
    auto id = processIdGenerator().next<IdKind::Event>();
    if (!id.ok() || !tx.value()->appendEvent(EventRecord{id.value(), "test.refused", std::nullopt, payload.dump(), utcNow()}).ok()) return {};
    return tx.value()->commit().ok() ? blob->ref.hash : std::string();
}

std::uint64_t partBytes(const ArchiveEstimate& e, const std::string& kind) {
    for (const auto& p : e.parts)
        if (p.kind == kind) return p.bytes;
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(archive_estimate_check, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QDir d(tmp.path());
    // (a) an empty song.
    {
        CHECK(QDir().mkpath(d.filePath("empty")));
        auto st = SqliteWorkspaceStore::open(u8(d.filePath("empty/workspace.sqlite")));
        CHECK(st.ok());
        CHECK(WorkspaceService::create(*st.value(), "Empty").ok());
        if (estimateThenExport(*st.value(), ArchiveRequest{}, d.filePath("empty.mgarchive"))) return 1;
    }
    // (b) 6 versions plus a 2 MiB attached file; (c) the draft of a checkpoint is counted, a local-only one is not; (d) renders off; (e) a
    // missing attached file; (g) the compact form.
    const QString songDir = d.filePath("song");
    CHECK(QDir().mkpath(songDir));
    {
        auto st = SqliteWorkspaceStore::open(u8(songDir + "/workspace.sqlite"));
        CHECK(st.ok());
        auto svc = WorkspaceService::create(*st.value(), "Song").take();
        {
            auto bridge = DocumentBridge::attach(svc).take();
            for (int v = 0; v < 5; ++v) CHECK(bridge.edit(song(v, 400), "take " + std::to_string(v)).ok());
        }
        CHECK(saveDraft(svc, "main", "mgl.source", std::string(50000, 'x')).ok());
        QFile art(d.filePath("cover-art.png"));
        CHECK(art.open(QIODevice::WriteOnly));
        QByteArray bytes(2 * 1024 * 1024, '\0');
        for (int i = 0; i < bytes.size(); ++i) bytes[i] = static_cast<char>((i * 2654435761u) >> 24);
        CHECK(art.write(bytes) == bytes.size());
        art.close();
        ArchiveRequest withArt;
        withArt.assets = {{"cover-art.png", "my own picture", u8(d.filePath("cover-art.png"))}};
        ArchiveEstimate e;
        if (estimateThenExport(*st.value(), withArt, d.filePath("art.mgarchive"), &e)) return 1;
        CHECK(!e.dominant.empty() && e.dominant.size() <= 3 && e.dominant.front().kind == "asset:cover-art.png");
        for (const auto& p : e.dominant) CHECK(p.bytes * 5 >= e.bytes);
        std::size_t fifth = 0;  // every part with at least a fifth is named (at most three)
        for (const auto& p : e.parts) fifth += p.bytes * 5 >= e.bytes ? 1 : 0;
        CHECK(e.dominant.size() == std::min<std::size_t>(fifth, 3));
        CHECK(fifth >= 2);  // the 2 MiB file and the archive records
        CHECK(hasPart(e, "draft") && hasPart(e, "renders") && hasPart(e, "records"));
        CHECK(archiveEstimateText(e).rfind("About ", 0) == 0 && archiveEstimateText(e).find("cover-art.png") != std::string::npos);
        ArchiveRequest drafts;
        drafts.localDrafts = ArchiveLocalDrafts::Included;
        const std::uint64_t kept = partBytes(e, "draft");
        CHECK(!localOnlyDraft(*st.value(), std::string(70000, 'r')).empty());
        auto rd = st.value()->read();
        CHECK(rd.ok());
        auto withoutLocal = estimateArchive(*rd.value(), ArchiveRequest{});
        CHECK(withoutLocal.ok() && partBytes(withoutLocal.value(), "draft") == kept);
        auto withDrafts = estimateArchive(*rd.value(), drafts);
        CHECK(withDrafts.ok() && partBytes(withDrafts.value(), "draft") == kept + 70000);
        ArchiveRequest noRenders;
        noRenders.renders = false;
        auto nr = estimateArchive(*rd.value(), noRenders);
        CHECK(nr.ok() && !hasPart(nr.value(), "renders"));
        ArchiveRequest missing;
        missing.assets = {{"gone.png", "mine", u8(d.filePath("gone.png"))}};
        auto refused = estimateArchive(*rd.value(), missing);
        CHECK(!refused.ok() && refused.error().code == "ws.archive.asset");
        ArchiveRequest noLicence;  // the file is there, but the export asks for its licence
        noLicence.assets = {{"cover-art.png", "", u8(d.filePath("cover-art.png"))}};
        auto unnamed = estimateArchive(*rd.value(), noLicence);
        rd.value().reset();
        // The estimate gives the reason that the export gives.
        missing.target = noLicence.target = u8(d.filePath("refused.mgarchive"));
        const auto exportMissing = exportArchive(*st.value(), missing, sqliteStoreOpener());
        CHECK(!exportMissing.ok() && exportMissing.error().code == refused.error().code && exportMissing.error().message == refused.error().message);
        const auto exportUnnamed = exportArchive(*st.value(), noLicence, sqliteStoreOpener());
        CHECK(!exportUnnamed.ok() && !unnamed.ok() && exportUnnamed.error().message == unnamed.error().message);
        CHECK(!QFile::exists(d.filePath("refused.mgarchive")));
        if (estimateThenExport(*st.value(), ArchiveRequest{}, d.filePath("song.mgarchive"))) return 1;  // no attached file
        ArchiveRequest compact;
        compact.compact = true;
        ArchiveEstimate ce;
        if (estimateThenExport(*st.value(), compact, d.filePath("compact.mgarchive"), &ce)) return 1;
        CHECK(ce.compact && archiveEstimateJson(ce)["compact_may_be_smaller"].asBool());
    }
    // (c) many saved drafts, the largest part of the song: the archive keeps every one, so the estimate counts them.
    {
        CHECK(QDir().mkpath(d.filePath("drafts")));
        auto st = SqliteWorkspaceStore::open(u8(d.filePath("drafts/workspace.sqlite")));
        CHECK(st.ok());
        auto svc = WorkspaceService::create(*st.value(), "Drafts").take();
        for (int i = 0; i < 40; ++i) CHECK(saveDraft(svc, "main", "mgl.source", "// " + std::to_string(i) + std::string(60000, 'd')).ok());
        ArchiveEstimate e;
        if (estimateThenExport(*st.value(), ArchiveRequest{}, d.filePath("drafts.mgarchive"), &e)) return 1;
        CHECK(e.dominant.front().kind == "draft" && partBytes(e, "draft") > 40u * 60000u);
    }
    // (f) the studio's archive export: the dry run writes nothing and reports the estimate; the real export reports it
    // beside the real size, and the written manifest has no estimate.
    const QString out = d.filePath("out");
    CHECK(QDir().mkpath(out));
    auto runCli = [](std::vector<std::string> args, std::string& text) {
        std::ostringstream o, e;
        std::istringstream in;
        const int code = mg::wscli::run(args, o, e, in);
        text = o.str();
        if (code != 0) std::fprintf(stderr, "%s\n", e.str().c_str());
        return code;
    };
    auto versionCount = [&songDir]() -> std::size_t {
        auto st = SqliteWorkspaceStore::open(u8(songDir + "/workspace.sqlite"));
        if (!st.ok()) return 0;
        auto svc = WorkspaceService::open(*st.value());
        if (!svc.ok()) return 0;
        auto h = svc->history("main", kMaxHistoryLimit);
        return h.ok() ? h->size() : 0;
    };
    const std::size_t versions0 = versionCount();
    CHECK(versions0 > 0);
    std::string text;
    CHECK(runCli({"studio", "export", "--project", u8(songDir), "--format", "archive", "--out", u8(out), "--dry-run", "--json"}, text) == 0);
    CHECK(versionCount() == versions0);  // SC-003: 0 versions added
    auto dry = Json::parse(text);
    CHECK(dry.ok() && dry.value()["result"]["archive_estimate"]["bytes"].asInt() > 0 && dry.value()["result"]["archive_estimate"]["parts"].size() > 0);
    CHECK(QDir(out).entryList(QDir::Files).isEmpty());
    CHECK(runCli({"studio", "export", "--project", u8(songDir), "--format", "archive", "--out", u8(out), "--json"}, text) == 0);
    auto real = Json::parse(text);
    CHECK(real.ok());
    const std::uint64_t est = static_cast<std::uint64_t>(real.value()["result"]["archive_estimate"]["bytes"].asInt());
    CHECK(within(est, static_cast<std::uint64_t>(real.value()["result"]["files"].asArray()[0]["bytes"].asInt())));
    for (const QString& f : QDir(out).entryList(QDir::Files))
        if (f.endsWith(QStringLiteral(".json"))) {
            QFile m(QDir(out).filePath(f));
            CHECK(m.open(QIODevice::ReadOnly) && !m.readAll().contains("archive_estimate"));
        }
    // (i) a damaged local-only draft: the archive leaves it out, so the export and its estimate work as before.
    {
        const QString dir = d.filePath("refused");
        CHECK(QDir().mkpath(dir));
        std::string hash;
        {
            auto st = SqliteWorkspaceStore::open(u8(dir + "/workspace.sqlite"));
            CHECK(st.ok());
            auto svc = WorkspaceService::create(*st.value(), "Refused").take();
            CHECK(DocumentBridge::attach(svc).take().edit(song(3, 40), "take").ok());
            hash = localOnlyDraft(*st.value(), "the refused text");
        }
        CHECK(!hash.empty() && damageBlob(dir, hash, QStringLiteral("mg1629_refused")));
        const QString to = d.filePath("refused-out");
        CHECK(QDir().mkpath(to));
        CHECK(runCli({"studio", "export", "--project", u8(dir), "--format", "archive", "--out", u8(to), "--json"}, text) == 0);
        auto done = Json::parse(text);
        CHECK(done.ok() && done.value()["result"]["archive_estimate"]["bytes"].asInt() > 0);
        CHECK(!QDir(to).entryList({"*.mgarchive"}, QDir::Files).isEmpty());
    }
    // (h) an estimate that can't be worked out (here a draft branch's head score is damaged on disk, so the listening
    // copies can't be made): the dry run says so in place of the size; the export itself refuses the damaged song, as it did
    // before there was an estimate, and nothing is written: no file in the folder, no version added.
    {
        const QString brokenDir = d.filePath("broken");
        CHECK(QDir().mkpath(brokenDir));
        std::string ideaHash;
        {
            auto st = SqliteWorkspaceStore::open(u8(brokenDir + "/workspace.sqlite"));
            CHECK(st.ok());
            auto svc = WorkspaceService::create(*st.value(), "Broken").take();
            {
                auto main = DocumentBridge::attach(svc).take();
                CHECK(main.edit(song(1, 20), "main take").ok());
            }
            CHECK(svc.createBranch("idea", BranchKind::Draft, "main", Actor::user()).ok());
            auto ideaBridge = DocumentBridge::attach(svc, "idea");
            CHECK(ideaBridge.ok());
            auto idea = std::move(ideaBridge).take();
            CHECK(idea.edit(song(17, 30), "idea take").ok());
            ideaHash = svc.snapshot("idea")->revision.scoreHash;
        }
        CHECK(damageBlob(brokenDir, ideaHash, QStringLiteral("mg1629_break")));
        const QString brokenOut = d.filePath("broken-out");
        CHECK(QDir().mkpath(brokenOut));
        auto brokenVersions = [&brokenDir]() -> std::size_t {
            auto st = SqliteWorkspaceStore::open(u8(brokenDir + "/workspace.sqlite"));
            if (!st.ok()) return 0;
            auto svc = WorkspaceService::open(*st.value());
            if (!svc.ok()) return 0;
            auto h = svc->history("main", kMaxHistoryLimit);
            return h.ok() ? h->size() : 0;
        };
        const std::size_t before = brokenVersions();
        CHECK(before > 0);
        for (bool dryRun : {true, false}) {
            std::vector<std::string> args = {"studio", "export", "--project", u8(brokenDir), "--format", "archive", "--out", u8(brokenOut), "--json"};
            if (dryRun) args.push_back("--dry-run");
            CHECK((runCli(args, text) == 0) == dryRun);
            std::printf("damaged song (dry run %d): %s\n", dryRun ? 1 : 0, text.c_str());
            if (dryRun) {
                const auto estimate = Json::parse(text).take()["result"]["archive_estimate"];
                CHECK(estimate["error"].isString() && !estimate.contains("bytes"));
                CHECK(estimate["text"].asString().rfind("The size could not be worked out: ", 0) == 0);
            }
            CHECK(QDir(brokenOut).entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty());
            CHECK(brokenVersions() == before);
        }
    }
    std::printf("archive_estimate_check: OK\n");
    return 0;
}
