// MG-4609 (specs/4609-mg-4609-storage-cleanup-says-what-it-deletes): the guide's words about Storage and cleanup are pinned
// to a real cleanup. A scratch workspace with three assistant candidates on draft branches (different content), one of them a
// named version and one on a checkpointed branch: cleaning one candidate removes its version, its draft branch and the content
// only it used; the named version and the checkpointed branch are refused (named, checkpoint). Then every .md file under
// docs/guides and docs/cli/README.md is scanned for the old phrases (case ignored), and both new sentences must be in
// docs/guides/professional.md. Every check records its failure and the run goes on; the OK line is printed last and only when no
// check failed, and the exit status says the result.
#include "mg_test_main.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

int g_failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_failures;
}

mg::Composition song() {
    mg::Composition c;
    c.title = "Cleanup";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int i = 0; i < 16; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 200;
        n.pitch = 36 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Status edit(WorkspaceService& s, int note, int delta) {
    auto snap = s.snapshot("main");
    if (!snap.ok()) return snap.error();
    mg::Composition c = note < 0 ? song() : snap->envelope.score;
    if (note >= 0) c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += delta;
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.reason = "edit";
    auto done = s.commit(r, Actor::user());
    if (!done.ok()) return done.error();
    return mg::okStatus();
}

mg::Result<SavedCandidate> candidate(WorkspaceService& s, int note, int delta) {
    auto head = s.snapshot("main");
    if (!head.ok()) return head.error();
    mg::Composition c = head->envelope.score;
    c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += delta;
    return saveCandidate(s, head.value(), "candidate/bass", envelopeFromScore(c).value(), "bass", "idea", "", ProviderRef{"local-qwen", "qwen3"});
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string readText(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

// The guide pages and the command-line README must not say either old phrase (FR-002); each hit is named by file and line.
void scanOldPhrases(const fs::path& source) {
    std::vector<fs::path> files;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(source / "docs" / "guides", ec); it != fs::recursive_directory_iterator(); it.increment(ec))
        if (!ec && it->is_regular_file() && it->path().extension() == ".md") files.push_back(it->path());
    files.push_back(source / "docs" / "cli" / "README.md");
    check(files.size() > 1, "the guide pages are found under " + source.string());
    for (const auto& f : files) {
        std::ifstream in(f, std::ios::binary);
        check(static_cast<bool>(in), "readable: " + f.string());
        std::string line;
        int n = 0;
        while (std::getline(in, line)) {
            ++n;
            const std::string l = lower(line);
            for (const char* old : {"nothing is ever deleted", "versions are not removed"})
                check(l.find(old) == std::string::npos, f.string() + ":" + std::to_string(n) + " still says \"" + old + "\"");
        }
    }
}

void cleanup() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Cleanup");
    check(svc.ok(), "workspace");
    if (!svc.ok()) return;
    auto& s = svc.value();
    check(edit(s, -1, 0).ok(), "the song");
    auto cGone = candidate(s, 2, 1);
    auto cNamed = candidate(s, 3, 2);
    auto cCheck = candidate(s, 4, 3);
    check(cGone.ok() && cNamed.ok() && cCheck.ok(), "three candidates");
    if (!cGone.ok() || !cNamed.ok() || !cCheck.ok()) return;
    check(edit(s, 5, 4).ok(), "a version after them (the newest version is kept)");
    check(s.nameVersion(cNamed->revision.str(), "Kept idea", Actor::user()).ok(), "a named version");
    const auto branchOf = [&](const RevisionId& r) {
        std::string name;
        for (const auto& c : cleanupCandidates(*store.read().value()).value())
            if (c.revision == r) name = c.branchName;
        return name;
    };
    const std::string checkBranch = branchOf(cCheck->revision);
    check(!checkBranch.empty() && s.checkpoint(checkBranch, CheckpointReason::Manual, std::nullopt, Actor::user()).ok(), "a checkpointed branch");
    const auto statsBefore = store.read().value()->blobs().stats();
    auto plan = previewCleanup(*store.read().value(), {cGone->revision});
    check(plan.ok() && plan->revisions.size() == 1 && plan->branches.size() == 1 && !plan->blobs.empty(), "the plan names one version, one branch and its content");
    if (!plan.ok()) return;
    const std::string goneBranch = plan->branchNames.empty() ? std::string() : plan->branchNames.front();
    auto done = s.cleanupCandidates({cGone->revision}, plan->code, Actor::user());
    check(done.ok(), "the cleanup runs");
    check(!s.snapshotAt(cGone->revision.str()).ok(), "the chosen candidate's version is gone");
    bool branchLeft = false;
    for (const auto& b : s.branches().value()) branchLeft = branchLeft || b.name == goneBranch;
    check(!goneBranch.empty() && !branchLeft, "its draft branch is gone");
    check(statsBefore.blobs - store.read().value()->blobs().stats().blobs == plan->blobs.size(), "the content only it used is gone");
    const auto refusedFor = [&](const RevisionId& r, const char* reason) {
        auto p = previewCleanup(*store.read().value(), {r});
        return !p.ok() && p.error().code == "ws.cleanup.ineligible" && p.error().message.find(reason) != std::string::npos;
    };
    check(refusedFor(cNamed->revision, "named"), "a named version is never removed (named)");
    check(refusedFor(cCheck->revision, "checkpoint"), "a checkpointed branch is never removed (checkpoint)");
    check(s.snapshotAt(cNamed->revision.str()).ok() && s.snapshotAt(cCheck->revision.str()).ok(), "both are still there");
}

}  // namespace

MG_TEST_MAIN(workspace_cleanup_text_core_check) {
    const fs::path source = MG_SOURCE_DIR;
    cleanup();
    scanOldPhrases(source);
    const std::string guide = readText(source / "docs" / "guides" / "professional.md");
    check(guide.find("Only **Tools > Storage and cleanup...** removes anything from the history, and only the assistant candidates you choose "
                     "there.") != std::string::npos,
          "professional.md says what cleanup removes");
    check(guide.find("Your own versions are never removed. Neither is a candidate that something still uses") != std::string::npos,
          "professional.md says what cleanup never removes");
    if (g_failures == 0) std::printf("workspace_cleanup_text_check: OK\n");
    return g_failures == 0 ? 0 : 1;
}
