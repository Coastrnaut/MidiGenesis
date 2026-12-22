// MG-3308 (US3): a song whose drafts hold a provider choice is exported to a portable archive and imported as a new
// workspace on a fresh store; the provider choice comes back byte-identical, reads back to the same id, resolves to the
// missing-profile message on a computer without that profile (no substitution), and the archive holds no key-like text.
// Made-up provider only; no network.
#include <QCoreApplication>

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ws;

namespace {
int g_fail = 0;
#define PA_CHECK(c)                                                         \
    do {                                                                    \
        if (!(c)) {                                                         \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++g_fail;                                                       \
        }                                                                   \
    } while (0)

ai::ProfileReference madeUp() {
    ai::ProfileReference r;
    r.kind = ai::ProviderKind::LocalCompatible;
    r.origin = "https://models.example.invalid";
    r.model = "fake-model-archive";
    r.id = ai::deriveProfileId(r.kind, r.origin, r.model);
    return r;
}
}  // namespace

MG_TEST_MAIN_ARGS(provider_reference_archive_check, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: provider_reference_archive_check <work folder>\n");
        return 2;
    }
    const fs::path work = mg::pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work / "song", ec);
    const fs::path archive = work / "song.mgarchive";
    std::string stored;
    {
        auto store = SqliteWorkspaceStore::open(mg::pathToUtf8(work / "song" / "song.db"));
        PA_CHECK(store.ok());
        if (!store.ok()) return 1;
        auto svc = WorkspaceService::create(*store.value(), "Made-up archive song");
        PA_CHECK(svc.ok());
        if (!svc.ok()) return 1;
        composer::QuickStartDraft d;
        d.title = "Made-up archive song";
        d.brief.prompt = "A made-up test song";
        d.brief.tempo = 96;
        d.parent = "songs";
        d.provider = madeUp();
        PA_CHECK(composer::storeNewSongDrafts(svc.value(), "main", d).ok());
        auto b = latestDrafts(svc.value(), "main");
        PA_CHECK(b.ok());
        if (b.ok()) stored = b.value().get(composer::kProviderDraftKey).value_or(std::string());
        ArchiveRequest request;
        request.target = mg::pathToUtf8(archive);
        request.replace = true;
        auto done = exportArchive(*store.value(), request, sqliteStoreOpener());
        if (!done.ok()) std::fprintf(stderr, "export: %s %s\n", done.error().code.c_str(), done.error().message.c_str());
        PA_CHECK(done.ok());
    }
    PA_CHECK(stored == composer::providerChoiceText(madeUp()));
    // the archive holds no key-like text (the made-up profile has none to begin with)
    {
        std::ifstream f(archive, std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        PA_CHECK(!bytes.empty());
        for (const char* k : {"api_key", "sk-ant-", "Authorization"}) PA_CHECK(bytes.find(k) == std::string::npos);
    }
    // a fresh store on "another computer": import as a new workspace
    auto imported = importArchiveAsNewWorkspace(mg::pathToUtf8(archive), mg::pathToUtf8(work / "imported"), "song.db", sqliteStoreOpener());
    if (!imported.ok()) std::fprintf(stderr, "import: %s %s\n", imported.error().code.c_str(), imported.error().message.c_str());
    PA_CHECK(imported.ok());
    if (!imported.ok()) return 1;
    auto store2 = SqliteWorkspaceStore::open(mg::pathToUtf8(work / "imported" / "song.db"));
    PA_CHECK(store2.ok());
    if (!store2.ok()) return 1;
    auto svc2 = WorkspaceService::open(*store2.value());
    PA_CHECK(svc2.ok());
    if (!svc2.ok()) return 1;
    auto b2 = latestDrafts(svc2.value(), "main");
    PA_CHECK(b2.ok());
    const std::string back = b2.ok() ? b2.value().get(composer::kProviderDraftKey).value_or(std::string()) : std::string();
    PA_CHECK(back == stored);  // byte-identical
    auto ref = composer::parseProviderChoice(back);
    PA_CHECK(ref.ok() && ref.value().id == madeUp().id);
    if (ref.ok()) {
        ai::ProviderProfileRegistry empty;  // this computer has only the built-in offline profile
        auto r = composer::resolveProvider(ref.value(), empty);
        PA_CHECK(!r.ok() && r.error().code == "composer.provider.missing" && r.error().message == ai::describeMissingProfile(ref.value()));
    }
    std::printf("archived provider choice: %zu bytes, %s\n", back.size(), back == stored ? "byte-identical" : "CHANGED");
    if (g_fail == 0) std::printf("provider_reference_archive_check: OK\n");
    return g_fail == 0 ? 0 : 1;
}
