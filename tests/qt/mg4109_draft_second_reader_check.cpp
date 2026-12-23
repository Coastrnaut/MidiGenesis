// MG-4109 AC-3: a song kept in a project file (the SQLite workspace store) is opened twice, as two programs would: the second
// opening never sees a new draft branch without its first version. A saved suggestion is seen as a draft whose head is the
// candidate; a refused one leaves no new branch. Planted fault PF-1 ("branch before the commit"): between the two old steps
// the second opening sees a draft whose head is still its start (an empty draft).
// Contract: specs/4109-mg-4109-draft-and-first-version-together/contracts/draft-together.md. No provider, no network.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;

Composition song() {
    Composition c;
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = "Guitar";
        t.channel = k;
        for (int i = 0; i < 4; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 1920;
            n.duration = 480;
            n.pitch = 50 + 5 * k + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

bool put(WorkspaceService& svc, const Composition& c, ChangeKind kind) {
    auto head = svc.snapshot("main").take();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head.token.str();
    r.proposed = envelopeFromScore(c).value();
    r.kind = kind;
    r.reason = "fixture";
    auto done = svc.commit(r, Actor::user());
    if (!done.ok()) std::fprintf(stderr, "fixture refused: %s %s\n", done.error().code.c_str(), done.error().message.c_str());
    return done.ok();
}

// The draft named `name` as the second opening sees it, if any.
std::optional<BranchRecord> seen(WorkspaceStore& other, const std::string& name) {
    auto rd = other.read();
    if (!rd.ok()) return std::nullopt;
    auto all = rd.value()->branches();
    if (!all.ok()) return std::nullopt;
    for (const auto& b : all.value())
        if (b.name == name) return b;
    return std::nullopt;
}
std::size_t branchCount(WorkspaceStore& other) {
    auto rd = other.read();
    if (!rd.ok()) return 0;
    auto all = rd.value()->branches();
    return all.ok() ? all->size() : 0;
}

int run(const std::filesystem::path& dir) {
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    const std::string file = mg::pathToUtf8(dir / "song.db");
    auto first = SqliteWorkspaceStore::open(file);
    CHECK(first.ok());
    std::unique_ptr<SqliteWorkspaceStore> one = std::move(first).take();
    auto svc = WorkspaceService::create(*one, "Song 1").take();
    Composition open = song();
    CHECK(put(svc, open, ChangeKind::ManualEdit));
    Composition locked = open;
    locked.tracks[0].locked = true;
    CHECK(put(svc, locked, ChangeKind::LockChange));
    auto second = SqliteWorkspaceStore::open(file);  // the other program
    CHECK(second.ok());
    std::unique_ptr<SqliteWorkspaceStore> two = std::move(second).take();

    const Snapshot head = svc.snapshot("main").take();
    // Saved: the other program sees the draft with the candidate as its head.
    {
        Composition c = head.envelope.score;
        c.tracks[1].notes[2].pitch += 1;
        auto saved = saveCandidate(svc, head, "assistant/c", envelopeWithScore(head.envelope, c, "raise").take(), "assistant", "raise");
        CHECK(saved.ok());
        const auto b = seen(*two, saved->branch);
        CHECK(b.has_value() && b->head && *b->head == saved->revision);
        std::printf("AC-3 saved: the second opening sees %s with the candidate as its head\n", saved->branch.c_str());
    }
    // Refused (a lock mark the lock list does not name): the other program sees no new branch.
    {
        const std::size_t before = branchCount(*two);
        RevisionEnvelope e = head.envelope;
        e.score.tracks[1].locked = true;
        e.score.tracks[1].notes[3].velocity = 90;
        auto refused = saveCandidate(svc, head, "assistant/c", e, "assistant", "lock mark");
        CHECK(!refused.ok());
        CHECK(branchCount(*two) == before);
        std::printf("AC-3 refused (%s): the second opening sees no new branch\n", refused.error().code.c_str());
    }
    // PF-1: the old order, branch first; between the two steps the other program sees an empty draft.
    {
        auto b = svc.createBranch("assistant/c-old", BranchKind::Draft, head.revision.id.str(), Actor::agent("assistant"));
        CHECK(b.ok());
        const auto s = seen(*two, "assistant/c-old");
        CHECK(s.has_value() && s->head && *s->head == head.revision.id);
        std::printf("PF-1 old order: the second reader saw an empty draft (caught)\n");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4109_draft_second_reader_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: mg4109_draft_second_reader_check <scratch dir>\n"); return 2; }
    QCoreApplication app(argc, argv);
    if (run(std::filesystem::path(reinterpret_cast<const char8_t*>(argv[1])))) return 1;
    std::printf("mg4109_draft_second_reader_check: OK\n");
    return 0;
}
