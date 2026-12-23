// MG-2445 (extends MG-333): importing a very large project is refused cleanly by `midigenesis_ws import`.
// ac01: (1) a project file over the 256 MiB project file limit and (2) a project under it whose song is over the 64 MiB
//       stored-song limit are refused with ws.import.too_large, exit 5 and one sentence naming the limit, before the
//       target folder is created (an existing empty target stays empty), with and without --json and with a journal; no
//       output names a path; the source is unchanged. (3) a large project that fits and (4) a small ordinary project
//       still import and the stored song equals the project's song.
// The 257 MiB file is extended (not written) in the temporary folder and removed at once. Offline.
// Contract: specs/2445-mg-2445-extends-mg-333-legacy-import/contracts/import-too-large.md.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/blob_store.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, m) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n%s\n", #x, __FILE__, __LINE__, std::string(m).c_str()); return 1; } } while (0)

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

struct Out {
    int code = -1;
    std::string out, err;
    std::string all() const { return out + err; }
};

Out runCli(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

// `tag` gives each note a motif id of that many characters, so a song passes the stored-song limit with few JSON elements.
mg::Composition notes(std::size_t count, std::size_t tag = 0) {
    mg::Composition c;
    c.title = "Large";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.notes.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = static_cast<int>(i) * 60;
        n.duration = 60;
        n.pitch = 40 + static_cast<int>(i % 48);
        n.velocity = 40 + static_cast<int>(i % 80);
        if (tag) n.motifId = std::string(tag, static_cast<char>('a' + i % 26));
        t.notes.push_back(std::move(n));
    }
    c.tracks.push_back(std::move(t));
    return c;
}

// Size, then the hash of the first and last 4 KiB and the modification time: enough to show a source was not changed.
std::string fingerprint(const QString& path) {
    QFileInfo fi(path);
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return "unreadable";
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData(f.read(4096));
    if (f.size() > 8192) {
        f.seek(f.size() - 4096);
        h.addData(f.read(4096));
    }
    return std::to_string(fi.size()) + ":" + h.result().toHex().toStdString() + ":" +
           std::to_string(fi.lastModified().toMSecsSinceEpoch());
}

bool namesPath(const std::string& text, const QString& root) {
    const std::string a = u8(root), b = u8(QDir::toNativeSeparators(root));
    return text.find(a) != std::string::npos || text.find(b) != std::string::npos || text.find(".mgproj") != std::string::npos;
}

// The import is refused cleanly: code, exit 5, the limit sentence, no path, no target, source unchanged.
int expectRefused(const QString& root, const QString& src, const std::string& limit, const std::vector<std::string>& extra,
                  const QString& target, bool targetExisted) {
    const std::string before = fingerprint(src);
    std::vector<std::string> args = {"import", u8(src), "--into", u8(target)};
    args.insert(args.end(), extra.begin(), extra.end());
    const Out r = runCli(args);
    CHECK_MSG(r.code == mg::wscli::kExitValidation, r.all());
    CHECK_MSG(r.all().find("ws.import.too_large") != std::string::npos, r.all());
    CHECK_MSG(r.all().find("larger than " + limit + " MiB") != std::string::npos, r.all());
    CHECK_MSG(r.all().find("nothing was imported") != std::string::npos, r.all());
    CHECK_MSG(!namesPath(r.all(), root), r.all());
    if (targetExisted)
        CHECK(QDir(target).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());
    else
        CHECK(!QFileInfo::exists(target));
    CHECK(fingerprint(src) == before);
    return 0;
}

std::string headScoreText(const QString& dir) {
    auto opened = openWorkspaceDirectory(u8(dir), "mg2445");
    if (!opened.ok()) return "open:" + opened.error().code;
    auto svc = WorkspaceService::open(*opened->store);
    if (!svc.ok()) return "svc:" + svc.error().code;
    auto head = svc->snapshot("main");
    if (!head.ok()) return "head:" + head.error().code;
    return mg::toJson(head->envelope.score).dump();
}

int caseAc01(const QString& root) {
    // (1) Over the project file limit: a header line, then the file is extended past 256 MiB (never parsed).
    {
        const QString big = root + "/huge.mgproj";
        {
            QFile f(big);
            CHECK(f.open(QIODevice::WriteOnly));
            f.write("{\"format\":\"midigenesis.project\",\"formatVersion\":1}\n");
            CHECK(f.resize(static_cast<qint64>(mg::kMaxProjectFileBytes) + 1024 * 1024));
        }
        CHECK(QFileInfo(big).size() > static_cast<qint64>(mg::kMaxProjectFileBytes));
        const int rc = expectRefused(root, big, "256", {}, root + "/t-file", false) +
                       expectRefused(root, big, "256", {"--json"}, root + "/t-file-json", false);
        QDir(root).mkpath("t-file-empty");
        const int rc2 = expectRefused(root, big, "256", {}, root + "/t-file-empty", true);
        QFile::remove(big);
        CHECK(rc == 0 && rc2 == 0);
    }

    // (2) Within the file limit, but the song is over the stored-song limit.
    std::size_t storedBytes = 0;
    qint64 fileBytes = 0;
    {
        std::size_t count = 200000;
        mg::Composition c = notes(count, 400);
        storedBytes = mg::toJson(c).dump().size();
        while (storedBytes <= kMaxBlobBytes + kMaxBlobBytes / 20) {
            count = count * 3 / 2;
            c = notes(count, 400);
            storedBytes = mg::toJson(c).dump().size();
        }
        const QString src = root + "/wide.mgproj";
        CHECK_OK(mg::saveProject(u8(src), c));
        fileBytes = QFileInfo(src).size();
        CHECK(fileBytes < static_cast<qint64>(mg::kMaxProjectFileBytes));
        CHECK(expectRefused(root, src, "64", {}, root + "/t-song", false) == 0);
        CHECK(expectRefused(root, src, "64", {"--json"}, root + "/t-song-json", false) == 0);
        QDir(root).mkpath("t-song-empty");
        CHECK(expectRefused(root, src, "64", {}, root + "/t-song-empty", true) == 0);
        // With a journal next to it: refused before the journal or the target is touched.
        const QString journal = root + "/song.journal";
        {
            QFile j(journal);
            CHECK(j.open(QIODevice::WriteOnly));
            j.write("journal bytes that are never read");
        }
        const std::string jBefore = fingerprint(journal);
        CHECK(expectRefused(root, src, "64", {"--journal", u8(journal)}, root + "/t-song-journal", false) == 0);
        CHECK(fingerprint(journal) == jBefore);
        QFile::remove(src);
    }

    // (3) A large project that fits both limits imports, and the stored song equals the project's song.
    {
        const mg::Composition c = notes(50000);
        const QString src = root + "/fits.mgproj";
        CHECK_OK(mg::saveProject(u8(src), c));
        const QString target = root + "/w-fits";
        const Out r = runCli({"import", u8(src), "--into", u8(target), "--json"});
        CHECK_MSG(r.code == 0, r.all());
        auto loaded = mg::loadProject(u8(src));
        CHECK_OK(loaded);
        CHECK(headScoreText(target) == mg::toJson(loaded.value()).dump());
    }
    // (4) A small ordinary old project imports exactly as before: the stored song is the reader's song.
    {
        const QString src = root + "/small.mgproj";
        CHECK_OK(mg::saveProject(u8(src), notes(16)));
        auto read = readLegacy(u8(src), LegacyFormat::Project);
        CHECK_OK(read);
        const QString target = root + "/w-small";
        const Out r = runCli({"import", u8(src), "--into", u8(target)});
        CHECK_MSG(r.code == 0, r.all());
        CHECK(headScoreText(target) == mg::toJson(read->envelope.score).dump());
        CHECK(r.out.find("imported mgproj small.mgproj") != std::string::npos);
    }
    std::printf("mg2445_large_import ac01: OK a project file over 256 MiB and a %lld-byte project whose song is %zu bytes "
                "stored (over 64 MiB) were refused with ws.import.too_large, exit 5 and the limit named, before any target "
                "was created, with and without --json and with a journal, no path printed, sources unchanged; a 50000-note "
                "project and a small project imported unchanged\n",
                static_cast<long long>(fileBytes), storedBytes);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2445_large_import, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2445_large_import ac01\n");
        return 2;
    }
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const std::string c = argv[1];
    if (c == "ac01") return caseAc01(dir.path());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
