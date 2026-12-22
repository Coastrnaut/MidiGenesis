// Qt-free MG-3853 check of the candidate archive view helpers (mg_core only). The six MG-2012 lines plus one not_draft
// record (the shared fixture's copy of A whose branch is main): describeDiverseArchive lists 7 rows in input order, 4
// kept with places 1-4 and their highest similarity to another member (equal to the matrix), 2 similar naming places 1
// and 2, 1 not_draft; texts name the reasons and codes; a single member reads "none (only member)". openArchiveMember
// returns each member's own draft branch and version, refuses a left-out record (archive.member) and a member whose
// branch moved (archive.moved); nothing is written. A planted fault (a left-out record described as kept) is caught.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "candidate_archive_fixture.h"
#include "midigenesis/orchestration/candidate_archive.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

// The oracle of the view: every row agrees with the archive it describes (kept rows are members, left-out rows are not).
bool rowsAgree(const DiverseArchive& a, const std::vector<ArchiveViewRow>& rows) {
    for (const auto& r : rows) {
        bool member = false;
        for (const auto& m : a.members) member = member || m.recordHash == r.recordHash;
        if (member != r.kept) return false;
    }
    return true;
}
}  // namespace

MG_TEST_MAIN(candidate_archive_view_check) {
    ws::MemoryWorkspaceStore store_;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store_, "archive-view", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::archiveSong(), "seed").ok());
    std::vector<std::string> h;
    int at = 0;
    for (const auto& l : mgtest::archiveLines()) {
        auto r = mgtest::storeArchiveLine(song, ids, l, at++);
        CHECK(r.ok());
        h.push_back(r.value());
    }
    auto notDraft = mgtest::storeNotDraftRecord(song, ids, h[0]);
    CHECK(notDraft.ok());
    h.push_back(notDraft.value());
    CHECK(loadCandidate(song, h[6]).ok() && loadCandidate(song, h[6]).value().record.candidateBranch == "main");

    const auto before = events(store_);
    auto arch = chooseDiverseArchive(song, h);
    CHECK(arch.ok());
    const auto& A = arch.value();
    const auto rows = describeDiverseArchive(A, h);
    CHECK(rows.size() == 7 && A.members.size() == 4 && A.leftOut.size() == 3);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        CHECK(rows[i].recordHash == h[i]);
        std::fprintf(stderr, "row %zu: %s\n", i, rows[i].text.c_str());
    }
    const int keptAt[] = {0, 2, 4, 5};
    for (int p = 0; p < 4; ++p) {
        const auto& r = rows[static_cast<std::size_t>(keptAt[p])];
        CHECK(r.kept && r.place == p + 1 && r.branch == A.members[static_cast<std::size_t>(p)].branch && r.branch != "main");
        double best = -1;
        for (std::size_t j = 0; j < A.similarity[static_cast<std::size_t>(p)].size(); ++j)
            if (static_cast<int>(j) != p) best = std::max(best, A.similarity[static_cast<std::size_t>(p)][j]);
        CHECK(r.highest && *r.highest == best && *r.highest < 0.8);
        CHECK(r.text.rfind("place " + std::to_string(p + 1) + ", kept, branch ", 0) == 0);
    }
    CHECK(!rows[1].kept && rows[1].reason == "similar" && rows[1].likePlace == 1 && rows[1].similarity >= 0.8);
    CHECK(!rows[3].kept && rows[3].reason == "similar" && rows[3].likePlace == 2);
    CHECK(rows[1].text.rfind("left out (similar): too like place 1 (similarity ", 0) == 0);
    CHECK(!rows[6].kept && rows[6].reason == "not_draft" && rows[6].text == "left out (not_draft): not a draft branch");
    CHECK(rowsAgree(A, rows));

    // One member: no highest similarity.
    {
        auto one = chooseDiverseArchive(song, {h[0]});
        CHECK(one.ok());
        const auto r = describeDiverseArchive(one.value(), {h[0]});
        CHECK(r.size() == 1 && r[0].kept && !r[0].highest && r[0].text.find("none (only member)") != std::string::npos);
    }

    // Opening: each member's own draft branch and version; a left-out record is refused.
    for (const auto& m : A.members) {
        auto snap = openArchiveMember(song, A, m.recordHash);
        CHECK(snap.ok() && snap.value().branch.name == m.branch && snap.value().branch.kind == ws::BranchKind::Draft &&
              snap.value().revision.id.str() == m.revision);
    }
    for (const int i : {1, 3, 6}) {
        auto r = openArchiveMember(song, A, h[static_cast<std::size_t>(i)]);
        CHECK(!r.ok() && r.error().code == "archive.member");
    }
    CHECK(events(store_) == before);

    // Planted fault: a left-out record described as kept is caught by the oracle.
    {
        auto bad = rows;
        bad[6].kept = true;
        CHECK(!rowsAgree(A, bad));
    }

    // A member whose branch moved after the choice is refused with archive.moved.
    {
        auto moved = ws::DocumentBridge::attach(song, A.members[3].branch);
        CHECK(moved.ok());
        Composition edited = loadCandidate(song, h[5]).value().envelope.score;
        edited.title = "moved";
        CHECK(moved.value().edit(edited, "moved on").ok());
        auto r = openArchiveMember(song, A, A.members[3].recordHash);
        CHECK(!r.ok() && r.error().code == "archive.moved");
        std::fprintf(stderr, "moved: %s (%s)\n", r.error().message.c_str(), r.error().code.c_str());
    }
    std::printf("candidate_archive_view_check: OK\n");
    return 0;
}
