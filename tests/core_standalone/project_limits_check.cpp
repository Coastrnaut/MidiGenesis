// MG-4922: whatever is written of a very big song can be read again, or it is refused before anything is written.
// The limits are lowered with setProjectFileLimitForTest, so that no file of 256 MiB is needed.
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/plan_project_pair.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/disk_fault.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/kept_edits.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
int g_failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::printf("FAIL: %s\n", what.c_str());
}

std::string bytesOf(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

int filesIn(const fs::path& dir) {
    int n = 0;
    for ([[maybe_unused]] const auto& e : fs::recursive_directory_iterator(dir)) n += e.is_regular_file() ? 1 : 0;
    return n;
}

// A song as the text that a project file holds; two songs are the same when these texts are.
std::string songText(const Composition& c) { return toJson(c).dump(); }

// `points` controller points on one track; the title tells the songs apart and has always one letter.
Composition song(char title, int points) {
    Composition c;
    c.title = std::string(1, title);
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.controls.reserve(static_cast<std::size_t>(points));
    for (int i = 0; i < points; ++i) t.controls.push_back({i, ControlType::ControlChange, 7, i % 128});
    c.tracks.push_back(std::move(t));
    return c;
}

bool names(const Status& st, const std::string& code, const std::string& limit) {
    return !st.ok() && st.error().code == code && st.error().message.find("at most " + limit) != std::string::npos;
}

// The densest texts there are: no text of a size has more values than the limit for that size.
void densestTexts() {
    for (const std::string& one : {std::string("0"), std::string("[]"), std::string("{}"), std::string("\"\"")}) {
        std::string text = "[" + one;
        while (text.size() < 200000) text += "," + one;
        text += "]";
        check(Json::parse(text, Json::ownTextLimits(text.size())).ok(), "a list of " + one + " is read");
        check(!Json::parse(text, Json::ownTextLimits(text.size() - 1)).ok(), "one byte above the size is refused: " + one);
    }
    check(Json::parse("0", Json::ownTextLimits(1)).ok(), "one digit is read");
}

void sizesInWords() {
    constexpr std::uint64_t mib = 1024u * 1024u;
    check(mebibytesText(64 * mib) == "64 MiB", "64 MiB");
    check(mebibytesText(64 * mib + 1) == "64.1 MiB", "one byte above 64 MiB does not read as 64 MiB");
    check(mebibytesText(71 * mib + mib / 4) == "71.3 MiB", "71.25 MiB is rounded up");
}

void projectFile(const fs::path& dir) {
    fs::create_directories(dir);
    const std::string path = pathToUtf8(dir / "song.mgproj");
    const Composition a = song('A', 40000), b = song('B', 40000);
    const std::size_t size = projectText(b).size();
    setProjectFileLimitForTest(size);
    check(saveProject(path, a).ok(), "a project file at the limit is written");
    const std::string before = bytesOf(path);
    setProjectFileLimitForTest(size - 1);
    const std::string limit = mebibytesText(size - 1);
    check(names(saveProject(path, b), "project.too_large", limit), "a project file above the limit is refused with the limit");
    check(names(saveProject(path, b, "PLAN"), "project.too_large", limit), "the same with a plan");
    check(bytesOf(path) == before && filesIn(dir) == 1, "the earlier file is unchanged and nothing lies beside it");
    const auto back = loadProject(path);
    check(back.ok() && songText(back.value()) == songText(a), "the earlier file is read");

    const fs::path copies = dir / "copies";
    fs::create_directories(copies);
    const auto refused = ws::writeRecoveryCopy(pathToUtf8(copies), b, ws::utcNow(), "");
    check(!refused.ok() && refused.error().code == "ws.recovery.write" && refused.error().message.find("at most " + limit) != std::string::npos,
          "a recovery copy above the limit is refused with the limit");
    check(filesIn(copies) == 0, "no recovery copy is left");
    setProjectFileLimitForTest(size);
    const auto copy = ws::writeRecoveryCopy(pathToUtf8(copies), b, ws::utcNow(), "");
    check(copy.ok(), "a recovery copy at the limit is written");
    if (copy.ok()) {
        const auto read = loadProject(copy.value());
        check(read.ok() && songText(read.value()) == songText(b), "the recovery copy is read");
    }
    setProjectFileLimitForTest(0);
}

// A plan saved with its project (MG-5271): a project that couldn't be read back stops both.
void planWithProject(const fs::path& dir) {
    fs::create_directories(dir);
    const std::string text = projectText(song('A', 40000));
    PlanProjectFiles files{dir / "song.mgl", dir / "song.mgproj", "the first plan\n", text};
    setProjectFileLimitForTest(text.size());
    check(savePlanAndProject(files).ok(), "a plan with a project at the limit is saved");
    const std::string before = bytesOf(files.project);
    const int count = filesIn(dir);
    files.planText = "the second plan\n";
    files.projectText = projectText(song('B', 40000)) + "\n";
    check(names(savePlanAndProject(files), "project.too_large", mebibytesText(text.size())), "one byte more is refused with the limit");
    check(bytesOf(files.project) == before && bytesOf(files.plan) == "the first plan\n" && filesIn(dir) == count, "both files are as before");
    setProjectFileLimitForTest(0);
}

void keptEdit(const fs::path& dir) {
    fs::create_directories(dir);
    const std::string folder = pathToUtf8(dir);
    ws::KeptEdit edit;
    edit.workspace = "w";
    edit.branch = "main";
    edit.created = ws::utcNow();
    edit.reasonCode = "ws.store.io";
    edit.reasonWords = "the save failed";
    edit.song = song('A', 40000);
    check(ws::writeKeptEdit(folder, edit).ok(), "a kept edit is written");
    const auto first = ws::readKeptEdits(folder, "w");
    check(first.edits.size() == 1 && songText(first.edits[0].song) == songText(edit.song), "the kept edit is read");
    ws::KeptEdit larger = edit;
    larger.song = song('B', 80000);
    setProjectFileLimitForTest(toJson(larger.song).dump().size());  // the entry around the song does not fit
    const Status st = ws::writeKeptEdit(folder, larger);
    setProjectFileLimitForTest(0);
    check(!st.ok() && st.error().code == "ws.kept.write" && st.error().message.find("project.too_large") != std::string::npos,
          "a kept edit above the limit is refused");
    const auto after = ws::readKeptEdits(folder, "w");
    check(after.edits.size() == 1 && after.unreadable.empty() && songText(after.edits[0].song) == songText(edit.song), "the earlier kept edit is unchanged");
}

void journal(const fs::path& dir) {
    fs::create_directories(dir);
    const fs::path path = dir / "recovery.mgj";
    RecoveryJournal j(pathToUtf8(path));
    const Composition a = song('A', 20000);
    check(j.append(a).ok(), "the first state is added");
    const std::string before = bytesOf(path);
    const std::size_t record = before.size();  // one state with its first line; every song here has the same size
    setProjectFileLimitForTest(record - 1);
    check(names(j.append(song('B', 20000)), "journal.too_large", mebibytesText(record - 1)), "a state above the limit is refused with the limit");
    check(bytesOf(path) == before, "the journal is unchanged");
    setProjectFileLimitForTest(record);
    check(j.append(song('C', 20000)).ok(), "a state at the limit is added");
    setProjectFileLimitForTest(0);
    const auto last = j.recoverLatest();
    check(last.ok() && songText(last.value()) == songText(song('C', 20000)), "and is the one that is recovered");
}

// At the real limits: more values than the general JSON limit in one state, more than 12,000,000 in a project file.
void manyValues(const fs::path& dir) {
#if defined(NDEBUG)
    fs::create_directories(dir);
    const Composition big = song('A', 2600000);
    const std::string bigText = songText(big);
    const std::string file = pathToUtf8(dir / "big.mgproj");
    check(saveProject(file, big).ok(), "a project file with 13 million values is written");
    auto back = loadProject(file);
    check(back.ok() && songText(back.value()) == bigText, "and read");
    RecoveryJournal j(pathToUtf8(dir / "recovery.mgj"));
    check(j.append(big).ok(), "a state with 13 million values is added");
    back = j.recoverLatest();
    check(back.ok() && songText(back.value()) == bigText, "and recovered");
#else
    (void)dir;
    std::printf("project_limits_check: 13 million values skipped (debug build)\n");
#endif
}

// A kept candidate holds the song before and after it, so two songs of half the size are more than 10,000,000 values.
void keptCandidate() {
#ifdef NDEBUG
    Composition c;
    c.title = "Pedals";
    Track t;
    t.id = c.allocateId();
    t.name = "Pedals";
    for (int beat = 0; beat < 16; ++beat) t.notes.push_back({c.allocateId(), beat * 480, 400, 60, 90});
    constexpr int kPoints = 1010000;
    t.controls.reserve(kPoints);
    for (int i = 0; i < kPoints; ++i) t.controls.push_back({i, ControlType::ControlChange, 64, i % 128});
    c.tracks = {t};
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "Pedals");
    check(svc.ok(), "a song folder");
    if (!svc.ok()) return;
    const auto empty = svc->snapshot("main");
    const ws::ChangeRequest request{"main", empty.value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
    check(svc->commit(request, ws::Actor::user()).ok(), "the song is saved");
    const auto head = svc->snapshot("main");
    Composition changed = head.value().envelope.score;
    changed.tracks[0].notes[4].pitch = 67;
    edit::RegenScope scope;
    scope.tracks = {changed.tracks[0].id};
    scope.begin = 1920;
    scope.end = 2400;
    const auto proposal = edit::makeScopedProposal(head.value().envelope.score, head.value().token.str(), changed, scope);
    check(proposal.ok(), "a proposal");
    if (!proposal.ok()) return;
    edit::CandidateDetails details;
    details.tool = "generator.apply";
    details.seed = 1;
    auto flow = orch::CandidateFlow::open(svc.value(), "main");
    const auto id = flow.value().keep(proposal.value(), details, orch::CandidateSource::Tool);
    check(id.ok(), "the candidate is kept");
    if (!id.ok()) return;
    auto again = orch::CandidateFlow::open(svc.value(), "main");
    check(again.ok() && again.value().damaged().empty(), "after opening again it is not set aside as damaged");
    const Composition* result = again.ok() ? again.value().resultOf(id.value()) : nullptr;
    check(result && songText(*result) == songText(changed), "and it holds the same notes");
#else
    std::printf("project_limits_check: the kept candidate is skipped (debug build)\n");
#endif
}

void versionTooLarge() {
    const std::string bytes(ws::kMaxBlobBytes + 1, ' ');
    const std::string text = "this version of the song needs 64.1 MiB, and a song folder holds at most 64 MiB for each version; it was not saved";
    ws::MemoryWorkspaceStore store;
    {
        auto tx = store.write();
        check(tx.ok(), "a write transaction");
        if (!tx.ok()) return;
        const auto put = tx.value()->writeBlobs().put(ws::BlobKind::Score, bytes);
        check(!put.ok() && put.error().code == "ws.blob.too_large" && put.error().message == text, "a version above 64 MiB is refused in words");
        const auto plan = tx.value()->writeBlobs().put(ws::BlobKind::Plan, bytes);
        check(!plan.ok() && plan.error().message.rfind("the plan of this version needs 64.1 MiB", 0) == 0, "a plan names the plan");
    }
    ws::MemoryBlobStore blobs(1024 * 1024);
    const auto put = blobs.put(ws::BlobKind::Constraints, std::string(2 * 1024 * 1024, ' '));
    check(!put.ok() && put.error().code == "ws.blob.too_large" &&
              put.error().message == "the list of wishes of this version needs 2 MiB, and a song folder holds at most 1 MiB for each version; it was not saved",
          "the third store says the same");
    check(blobs.stats().blobs == 0, "nothing is stored");
}
}  // namespace

MG_TEST_MAIN(project_limits_check) {
    const auto unique = std::to_string(std::random_device{}()) + "_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const fs::path dir = fs::temp_directory_path() / ("mg_project_limits_" + unique);
    const mgtest::TempGuard guard(dir);
    densestTexts();
    sizesInWords();
    projectFile(dir / "project");
    planWithProject(dir / "plan");
    keptEdit(dir / "kept");
    journal(dir / "journal");
    manyValues(dir / "many");
    keptCandidate();
    versionTooLarge();
    if (g_failures) return 1;
    std::printf("project_limits_check: OK\n");
    return 0;
}
