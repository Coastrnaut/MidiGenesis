// Qt-free check of MG-4370: links only mg_core and runs in every preset including core-only.
// 1. The file of a kept edit: written and read back equal, oldest first, a damaged file named and left, a file of
//    another song passed over, the limits of the names, no path in the reason, removed twice.
// 2. The close: which rows of the table in specs/4370-.../contracts/kept-edits.md are recorded as normal.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/kept_edits.h"
#include "midigenesis/workspace/shutdown.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

mg::Composition song(int offset = 0) {
    mg::Composition c;
    c.title = "Kept";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string text(const mg::Composition& c) { return mg::toJson(c).dump(); }

struct Folder {
    fs::path path;
    Folder() {
        auto unique = processIdGenerator().nextUuid();
        path = fs::temp_directory_path() / ("mg4370-" + (unique.ok() ? unique.value().toString() : std::string("x")));
        fs::create_directories(path);
    }
    ~Folder() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
    std::string str() const { return mg::pathToUtf8(path); }
};

KeptEdit keptEdit(const std::string& workspace, std::int64_t ms, int offset) {
    KeptEdit e;
    e.created = UtcTime{ms};
    e.workspace = workspace;
    e.branch = "brn_1";
    e.baseRevision = "rev_1";
    e.reasonCode = "ws.service.stale";
    e.reasonWords = "the song was changed elsewhere";
    e.steps = {"Move note", "Change chord"};
    e.song = song(offset);
    return e;
}

int checkFile() {
    Folder f;
    CHECK(readKeptEdits(f.str(), "wsp_1").edits.empty());
    CHECK(!fs::exists(f.path / "kept-edits"));  // reading makes no folder

    KeptEdit later = keptEdit("wsp_1", 2000, 2), first = keptEdit("wsp_1", 1000, 1), other = keptEdit("wsp_2", 500, 3);
    first.refused = false;
    CHECK(writeKeptEdit(f.str(), later).ok() && writeKeptEdit(f.str(), first).ok() && writeKeptEdit(f.str(), other).ok());
    CHECK(first.id.size() == 16 && first.id != later.id);
    auto read = readKeptEdits(f.str(), "wsp_1");
    CHECK(read.unreadable.empty() && read.edits.size() == 2);  // the other song's is passed over
    const KeptEdit& a = read.edits.front();
    CHECK(a.id == first.id && !a.refused && read.edits.back().refused);  // oldest first
    CHECK(a.created == first.created && a.workspace == "wsp_1" && a.branch == "brn_1" && a.baseRevision == "rev_1");
    CHECK(a.reasonCode == first.reasonCode && a.reasonWords == first.reasonWords && a.steps == first.steps && a.stepsLeftOut == 0);
    CHECK(text(a.song) == text(song(1)));
    CHECK(keptEditNames(a) == "Move note; Change chord");

    first.song = song(7);  // written again: the same file, no second one and no copy of the earlier one
    CHECK(writeKeptEdit(f.str(), first).ok());
    read = readKeptEdits(f.str(), "wsp_1");
    CHECK(read.edits.size() == 2 && text(read.edits.front().song) == text(song(7)));
    std::size_t files = 0;
    for ([[maybe_unused]] const auto& entry : fs::directory_iterator(f.path / "kept-edits")) ++files;
    CHECK(files == 3);

    // One changed character: named, left where it is, and the others are still read.
    const std::string path = mg::pathToUtf8(f.path / "kept-edits" / (later.id + ".json"));
    std::string body = mg::readText(path).value();
    body.replace(body.find("Move note"), 9, "Move nose");
    CHECK(mg::writeTextAtomic(path, body, false).ok());
    read = readKeptEdits(f.str(), "wsp_1");
    CHECK(read.edits.size() == 1 && read.unreadable == std::vector<std::string>{later.id + ".json"});
    CHECK(fs::exists(mg::pathFromUtf8(path)));

    CHECK(removeKeptEdit(f.str(), first.id).ok() && removeKeptEdit(f.str(), first.id).ok());
    CHECK(readKeptEdits(f.str(), "wsp_1").edits.empty());
    CHECK(!removeKeptEdit(f.str(), "../song").ok());  // only ids name a file
    CHECK(removeKeptEdit(f.str(), later.id).ok() && removeKeptEdit(f.str(), other.id).ok());
    CHECK(!fs::exists(f.path / "kept-edits"));  // the empty folder goes too
    return 0;
}

int checkLimits() {
    Folder f;
    KeptEdit e = keptEdit("wsp_1", 1, 0);
    e.steps.assign(1003, std::string(199, 'a') + "\xC3\xA9");  // 201 bytes, the last character has two
    e.reasonWords = "cannot open C:\\Users\\someone\\song.mgws";
    CHECK(writeKeptEdit(f.str(), e).ok());
    const auto read = readKeptEdits(f.str(), "wsp_1");
    CHECK(read.edits.size() == 1);
    const KeptEdit& back = read.edits.front();
    CHECK(back.steps.size() == 1000 && back.stepsLeftOut == 3 && back.steps.front() == std::string(199, 'a'));
    CHECK(back.reasonWords == "the save failed");
    CHECK(keptEditNames(back).size() < 260 && keptEditNames(back).find("(+1002 more)") != std::string::npos);

    // A file where the folder should be: said, not thrown.
    Folder blocked;
    CHECK(mg::writeTextAtomic(mg::pathToUtf8(blocked.path / "kept-edits"), "x", false).ok());
    KeptEdit b = keptEdit("wsp_1", 1, 0);
    const auto st = writeKeptEdit(blocked.str(), b);
    CHECK(!st.ok() && st.error().code == "ws.kept.write");
    CHECK(readKeptEdits(blocked.str(), "wsp_1").edits.empty());
    return 0;
}

struct Session {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> service;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    std::optional<CheckpointScheduler> checkpoints;
    int asked = 0;
    bool open() {
        auto s = WorkspaceService::create(store, "song");
        if (!s.ok()) return false;
        service.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*service);
        if (!b.ok()) return false;
        mg::Composition first = song();
        first.tracks.front().notes[0].locked = true;
        if (!b->edit(first, "seed").ok()) return false;
        bridge.emplace(std::move(b).take());
        auto a = EditAutosave::create(*bridge, tracker);
        auto c = CheckpointScheduler::create(*service, "main", &tracker, {}, 0);
        if (!a.ok() || !c.ok()) return false;
        autosave.emplace(std::move(a).take());
        checkpoints.emplace(std::move(c).take());
        return checkpoints->stage(0).ok();
    }
    void refusedEdit() {  // it changes a locked note
        mg::Composition bad = bridge->score();
        bad.tracks.front().notes[0].pitch += 1;
        autosave->completed(bad, "edit locked", 0);
    }
    bool closedNormally() {
        auto c = service->latestCheckpoint("main");
        return c.ok() && c.value() && c.value()->record.reason == CheckpointReason::Close;
    }
    ShutdownInputs inputs(std::optional<bool> keeps) {
        ShutdownInputs in;
        in.service = &*service;
        in.autosave = &*autosave;
        in.checkpoints = &*checkpoints;
        if (keeps)
            in.keepUnsaved = [this, works = *keeps] {
                ++asked;
                return works ? mg::okStatus() : mg::Status::fail("ws.kept.write", "no place");
            };
        return in;
    }
};

bool has(const ShutdownReport& r, const std::string& code) {
    for (const auto& f : r.failures)
        if (f.code == code) return true;
    return false;
}

int checkClose() {
    {  // nothing unsaved: as before
        Session s;
        CHECK(s.open());
        mg::Composition edited = s.bridge->score();
        edited.tracks.front().notes[1].pitch += 1;
        s.autosave->completed(edited, "edit", 0);
        const auto r = gracefulShutdown(s.inputs(true), 10);
        CHECK(r.clean && !r.editsKept && s.asked == 0 && s.closedNormally());
        CHECK(describeShutdown(gracefulShutdown(s.inputs(true), 20)).find("all edits and drafts are saved") != std::string::npos);
    }
    {  // refused, still in the window, kept
        Session s;
        CHECK(s.open());
        s.autosave->setKeepOnRefusal(true);
        s.refusedEdit();
        const auto r = gracefulShutdown(s.inputs(true), 10);
        CHECK(r.clean && r.editsKept && s.asked == 1 && s.closedNormally());
        CHECK(s.autosave->hasPending() && s.autosave->pendingLabels() == std::vector<std::string>{"edit locked"});
        CHECK(s.autosave->keptReason() && s.autosave->keptReason()->code == "ws.service.locked");
        const std::string words = describeShutdown(r);
        CHECK(words.find("all edits") == std::string::npos && words.find("are kept and offered") != std::string::npos);
    }
    for (const std::optional<bool> keeps : {std::optional<bool>(false), std::optional<bool>()}) {  // refused, kept nowhere
        Session s;
        CHECK(s.open());
        s.autosave->setKeepOnRefusal(true);
        s.refusedEdit();
        const auto r = gracefulShutdown(s.inputs(keeps), 10);
        CHECK(!r.clean && !r.editsKept && has(r, "ws.shutdown.unsaved") && !s.closedNormally());
        CHECK(s.autosave->hasPending());
    }
    {  // the save failed, kept: the song itself has a fault, so not normal
        Session s;
        CHECK(s.open());
        mg::Composition edited = s.bridge->score();
        edited.tracks.front().notes[1].pitch += 1;
        s.autosave->completed(edited, "edit", 0);
        s.store.failNextCommitForTest();
        const auto r = gracefulShutdown(s.inputs(true), 10);
        CHECK(!r.clean && r.editsKept && s.asked == 1 && !s.closedNormally());
        CHECK(r.failures.front().code == "ws.store.io" && !has(r, "ws.shutdown.unsaved"));
        const auto again = gracefulShutdown(s.inputs(true), 20);  // the store works again: saved, nothing to keep
        CHECK(again.clean && !again.editsKept && s.asked == 1);
    }
    {  // the save failed, kept nowhere: both are said
        Session s;
        CHECK(s.open());
        mg::Composition edited = s.bridge->score();
        edited.tracks.front().notes[1].pitch += 1;
        s.autosave->completed(edited, "edit", 0);
        s.store.failNextCommitForTest();
        const auto r = gracefulShutdown(s.inputs(false), 10);
        CHECK(!r.clean && r.failures.front().code == "ws.store.io" && has(r, "ws.shutdown.unsaved"));
    }
    {  // the person closes the window: the sequence ends before anything is kept or recorded
        Session s;
        CHECK(s.open());
        s.autosave->setKeepOnRefusal(true);
        s.refusedEdit();
        auto in = s.inputs(true);
        in.stopWhenTakenBack = true;
        CHECK(!gracefulShutdown(in, 10).clean && s.asked == 0 && !s.closedNormally());
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4370_kept_edits_core_check) {
    if (checkFile()) return 1;
    if (checkLimits()) return 1;
    if (checkClose()) return 1;
    std::puts("mg4370_kept_edits_check: OK");
    return 0;
}
