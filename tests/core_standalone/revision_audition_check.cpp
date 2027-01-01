// MG-2479 (backlog.r8_206.*): looking back through the versions and listening to one leaves the song, its history and the
// playback position alone. Modes: browse (ac01), planted_browse (ac01: a browse that restores, one that resets the
// position), audition (ac02), planted_audition (ac02: an audition that loads the old version into the song). Links only
// mg_core; the store is in memory.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/revision_audition.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/utc_time.h"

using namespace mg;
using namespace mg::ws;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const PlaybackPosition kHere{1920, true};

std::string music(const Composition& c) { return toJson(c).dump(); }

// Main with 4 versions: the empty song that every new song folder starts with, then 8 notes, whose first k are one step
// higher in version k + 1.
struct World {
    MemoryWorkspaceStore store;
    WorkspaceService svc;
    DocumentBridge person;
    std::vector<Snapshot> v;
    World() : svc(WorkspaceService::create(store, "audition").take()), person(DocumentBridge::attach(svc).take()) {
        Composition c;
        Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        for (int i = 0; i < 8; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 240;
            n.pitch = 60 + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
        v.push_back(person.head());
        for (std::size_t k = 0; k < 3; ++k) {
            c.tracks[0].notes[k].pitch += 1;
            check(person.edit(c, "edit").ok(), "version stored");
            v.push_back(person.head());
        }
    }
    std::string id(std::size_t version) const { return v[version - 1].revision.id.str(); }
    BrowseState state(PlaybackPosition now = kHere) {
        auto s = browseState(svc, "main", now);
        check(s.ok(), "the state is read");
        return s.ok() ? std::move(s).take() : BrowseState{};
    }
    // Events, decisions and drafts of the song: a browse stores none of them.
    std::string stored() {
        auto rd = store.read().take();
        return std::to_string(rd->events(100000).take().size()) + " events, " + std::to_string(rd->decisions(100000).take().size()) + " decisions, " +
               std::to_string(svc.draftCheckpoints("main", 1000).take().size()) + " drafts";
    }
};

// The history list and the preview of versions 1 to 3.
void look(World& w) {
    const auto list = w.svc.history("main", 100);
    check(list.ok() && list->size() == 4, "the history lists 4 versions");
    for (std::size_t k = 1; k <= 3; ++k) {
        const auto p = previewRestore(w.svc, "main", w.id(k));
        check(p.ok() && !p->nothingToRestore && !p->summary.empty(), "version " + std::to_string(k) + " is previewed");
    }
}

void browse() {
    World w;
    const BrowseState before = w.state();
    const std::string stored = w.stored(), song = music(w.person.score());
    check(before.versionCount == 4 && before.undoDepth > 0 && before.position == kHere && before.branchHeads.size() == 1, "the state before");
    look(w);
    check(sameBrowseState(before, w.state()) && w.stored() == stored, "browsing changes and stores nothing");
    check(music(w.person.score()) == song, "the open song is the same");
    w.store.setReadOnly(true);
    look(w);
    check(sameBrowseState(before, w.state()) && w.stored() == stored, "a read-only song can be browsed");
}

void plantedBrowse() {
    World w;
    const BrowseState before = w.state();
    check(!sameBrowseState(before, w.state(PlaybackPosition{0, false})), "a browse that resets the position is rejected");
    check(!sameBrowseState(before, w.state(PlaybackPosition{1920, false})), "a browse that stops playback is rejected");
    check(w.svc.createBranch("alt", BranchKind::Alternative, w.id(2), Actor::user()).ok(), "a branch is made");
    check(!sameBrowseState(before, w.state()), "a browse that makes a branch is rejected");
    World r;
    const BrowseState untouched = r.state();
    check(restoreVersion(r.person, r.id(2), "planted").ok(), "the planted browse restores version 2");
    check(!sameBrowseState(untouched, r.state()), "a browse that restores is rejected");
}

void audition() {
    World w;
    const BrowseState before = w.state();
    const std::string stored = w.stored(), song = music(w.person.score());
    const auto a = beginAudition(w.svc, "main", w.id(2), kHere);
    check(a.ok(), "version 2 can be heard" + (a.ok() ? std::string() : ": " + a.error().code));
    if (!a.ok()) return;
    check(music(a->score) == music(w.v[1].envelope.score) && music(a->score) != song, "exactly the music of version 2");
    check(a->label == "Listening to version " + std::to_string(w.v[1].revision.sequence) + " of main, saved " + formatUtc(w.v[1].revision.createdAt) && !a->isHead,
          "the label names the version: " + a->label);
    check(a->resumeAt == kHere, "the place in the song is kept");
    check(sameBrowseState(before, w.state()) && w.stored() == stored && music(w.person.score()) == song, "the song and its history are the same during the audition");
    const auto end = endAudition(w.svc, "main", a.value());
    check(end.ok() && music(end->score) == song && end->resumeAt == kHere, "after it the song goes on where it was");
    check(sameBrowseState(before, w.state()) && w.stored() == stored, "ending it stores nothing");

    // The current version, a named one, an unknown one, an unknown branch.
    const auto current = beginAudition(w.svc, "main", w.id(4), kHere);
    const std::string mark = " (the current version)";
    check(current.ok() && current->isHead && current->label.size() > mark.size() && current->label.substr(current->label.size() - mark.size()) == mark,
          "the current version is named as such");
    const auto unknown = beginAudition(w.svc, "main", "no-such-version", kHere);
    check(!unknown.ok() && unknown.error().code == "ws.restore.unknown", "an unknown version is refused");
    const auto nowhere = beginAudition(w.svc, "no-such-branch", w.id(2), kHere);
    check(!nowhere.ok() && nowhere.error().code == "ws.service.branch", "an unknown branch is refused");

    // A change stored while an old version is heard: the song that comes back has it.
    Composition c = w.person.score();
    c.tracks[0].notes[7].pitch = 90;
    check(w.person.edit(c, "while listening").ok(), "a change during the audition is stored");
    const auto later = endAudition(w.svc, "main", a.value());
    check(later.ok() && music(later->score) == music(c) && later->head.revision.id == w.person.head().revision.id && later->resumeAt == kHere,
          "the new version is played after the audition");

    // Another branch's version is named by its own branch.
    check(w.svc.createBranch("alt", BranchKind::Alternative, w.id(3), Actor::user()).ok(), "a branch is made");
    auto alt = DocumentBridge::attach(w.svc, "alt").take();
    Composition other = alt.score();
    other.tracks[0].notes[6].pitch = 40;
    check(alt.edit(other, "alt").ok(), "a version of the other branch");
    const auto far = beginAudition(w.svc, "main", alt.head().revision.id.str(), kHere);
    check(far.ok() && !far->isHead && far->label.find(" of alt, saved ") != std::string::npos, "another branch's version: " + (far.ok() ? far->label : far.error().code));

    // Read-only: heard as well, nothing stored.
    const BrowseState full = w.state();
    const std::string fullStored = w.stored();
    w.store.setReadOnly(true);
    const auto ro = beginAudition(w.svc, "main", w.id(1), kHere);
    check(ro.ok() && endAudition(w.svc, "main", ro.value()).ok() && sameBrowseState(full, w.state()) && w.stored() == fullStored, "a read-only song can be heard");

    // A damaged version: refused with the store's error. A damaged current version: the old one can still be heard.
    World d;
    check(d.store.corruptBlobForTest(d.v[1].revision.scoreHash, "damaged"), "version 2 is damaged");
    const auto broken = beginAudition(d.svc, "main", d.id(2), kHere);
    check(!broken.ok() && broken.error().code.rfind("ws.blob.", 0) == 0, "a damaged version is refused: " + (broken.ok() ? std::string("heard") : broken.error().code));
    check(d.store.corruptBlobForTest(d.v[3].revision.scoreHash, "damaged"), "the current version is damaged");
    const auto old = beginAudition(d.svc, "main", d.id(3), kHere);
    check(old.ok() && music(old->score) == music(d.v[2].envelope.score), "an old version is heard although the current one is damaged");
}

void plantedAudition() {
    World w;
    const BrowseState before = w.state();
    const std::string song = music(w.person.score());
    const auto a = beginAudition(w.svc, "main", w.id(2), kHere);
    check(a.ok(), "version 2 can be heard");
    if (!a.ok()) return;
    check(w.person.edit(a->score, "planted").ok(), "the planted audition loads version 2 into the song");
    check(!sameBrowseState(before, w.state()) && music(w.person.score()) != song, "an audition that changes the song is rejected");
}
}  // namespace

MG_TEST_MAIN_ARGS(revision_audition_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[argc - 1] : "";
    if (mode == "browse") browse();
    else if (mode == "planted_browse") plantedBrowse();
    else if (mode == "audition") audition();
    else if (mode == "planted_audition") plantedAudition();
    else {
        std::printf("usage: revision_audition_check browse|planted_browse|audition|planted_audition\n");
        return 2;
    }
    if (failures) {
        std::printf("revision_audition_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("revision_audition_check: OK %s\n", mode.c_str());
    return 0;
}
