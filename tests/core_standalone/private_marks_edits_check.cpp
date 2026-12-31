// MG-4340: marked music stays private through the real editors (Qt-free). One case for each argument.
//   edits   each kind of edit, stored by a person: every marked note and every copy of one still lies under a mark
//   other   private notes pasted into another song, and songs made from a marked one, are private there
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/arrange/shorten.h"
#include "midigenesis/arrange/template_alternative.h"
#include "midigenesis/arrange/templates.h"
#include "midigenesis/arrange/track_ops.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/pianoroll/clipboard.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/service.h"
#include "private_canary.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
namespace pc = private_canary;

constexpr int kSecret = 77;  // the velocity of every marked note, and of no other: an edit keeps it, so each copy is found

// Private: the canary track, and bars 9 to 12 of the lead.
Composition marked() {
    Composition c = pc::song();
    for (auto& n : c.tracks[0].notes)
        if (n.start >= pc::bar(c, 9) && n.start < pc::bar(c, 13)) n.velocity = kSecret;
    for (auto& n : c.tracks[2].notes) n.velocity = kSecret;
    (void)setPrivateMarks(c, {pc::barsMark(c, 9, 12, {c.tracks[0].id}, "pm1"), pc::trackMark(c, 2, "pm2")});
    return c;
}

// The number of marked notes and copies, or -1 when one of them lies open.
int hidden(const Composition& c) {
    const auto marks = privateMarksOf(c);
    int found = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            if (n.velocity != kSecret) continue;
            ++found;
            if (isPrivatePlace(marks, t.id, n.start, n.end())) continue;
            std::fprintf(stderr, "open: track '%s' tick %lld pitch %d\n", t.name.c_str(), static_cast<long long>(n.start), n.pitch);
            return -1;
        }
    return found;
}

roll::EditScope allTracks(const Composition& c) {
    roll::EditScope s;
    s.mode = roll::EditMode::MultiTrack;
    for (const auto& t : c.tracks) s.tracks.push_back(t.id);
    std::sort(s.tracks.begin(), s.tracks.end());
    return s;
}

Status section(Composition& c, arrange::SectionOp op, std::size_t index, int value) {
    arrange::SectionEditRequest r;
    r.op = op;
    r.section = index;
    r.value = value;
    auto p = arrange::previewSectionEdit(c, r);
    if (!p.ok()) return p.error();
    return arrange::commitSectionEdit(c, r, p->baseFingerprint);
}

Status paste(Composition& c, roll::PasteMode mode, int bar) {
    std::vector<roll::NoteTarget> chosen;
    for (const auto& n : c.tracks[0].notes)
        if (n.start >= pc::bar(c, 10) && n.start < pc::bar(c, 11)) chosen.push_back({n.id, c.tracks[0].id});
    auto clip = roll::copyNotes(c, chosen);
    if (!clip.ok()) return clip.error();
    roll::TrackMapping into;
    into.mode = roll::MappingMode::ActiveTrack;
    into.activeTrack = c.tracks[1].id;
    const auto scope = allTracks(c);
    auto edit = roll::pasteEdit(c, clip.value(), bar, into, scope, mode);
    if (!edit.ok()) return edit.error();
    return roll::applyEdit(c, edit.value(), scope);
}

int edits() {
    const Composition start = marked();
    const int secrets = hidden(start);
    CHECK(secrets > 0);
    struct Kind {
        const char* name;
        std::function<Status(Composition&)> edit;
        int more;  // copies at least
    };
    constexpr int copied = 3;  // the notes of one bar of the lead
    const std::vector<Kind> kinds{
        {"section moved", [](Composition& c) { return section(c, arrange::SectionOp::Move, 1, 0); }, 0},
        {"section doubled", [](Composition& c) { return section(c, arrange::SectionOp::Duplicate, 1, 0); }, 1},
        {"section longer", [](Composition& c) { return section(c, arrange::SectionOp::Resize, 0, 10); }, 0},
        {"section split", [](Composition& c) { return section(c, arrange::SectionOp::Split, 1, 4); }, 0},
        {"section deleted", [](Composition& c) { return section(c, arrange::SectionOp::Delete, 0, 0); }, -72},
        {"note moved", [](Composition& c) { return edit::moveNote(c, c.tracks[0].id, c.tracks[0].notes[3 * 9].id, c.timeMap.barToTick(8), 0); }, 0},
        {"pasted", [](Composition& c) { return paste(c, roll::PasteMode::Merge, 1); }, copied},
        {"pasted over", [](Composition& c) { return paste(c, roll::PasteMode::Replace, 2); }, copied},
        {"pasted between", [](Composition& c) { return paste(c, roll::PasteMode::Insert, 3); }, copied},
        {"track doubled",
         [](Composition& c) {
             arrange::NewTrack t;
             t.name = "Double";
             auto made = arrange::addTrack(c, t);
             if (!made.ok()) return Status(made.error());
             auto& to = c.tracks.back();
             for (Note n : c.tracks[2].notes) {
                 n.id = c.allocateId();
                 to.notes.push_back(n);
             }
             return okStatus();
         },
         72},
        {"track renamed", [](Composition& c) { return arrange::renameTrack(c, c.tracks[2].id, "Flute"); }, 0},
        {"track moved", [](Composition& c) { return arrange::moveTrack(c, c.tracks[2].id, 0); }, 0},
        {"other track deleted",
         [](Composition& c) {
             auto ask = arrange::prepareRemoval(c, c.tracks[1].id);
             return ask.ok() ? arrange::removeTrack(c, ask.value()) : Status(ask.error());
         },
         0},
        {"song shortened",
         [](Composition& c) {
             arrange::ShortenRequest r;
             r.targetBars = 16;
             auto p = arrange::previewShorten(c, r);
             return p.ok() ? arrange::commitShorten(c, r, p->baseFingerprint) : Status(p.error());
         },
         -100},
    };
    CHECK(kinds.size() >= 10);
    int failed = 0;
    for (const auto& kind : kinds) {
        MemoryWorkspaceStore store;
        auto s = WorkspaceService::create(store, "Yard");
        CHECK(s.ok());
        const auto commit = [&](const Composition& song) {
            ChangeRequest r;
            r.branch = "main";
            auto head = s->snapshot("main");
            r.baseToken = head->token.str();
            r.proposed = envelopeFromScore(song).value();
            r.kind = ChangeKind::ManualEdit;
            r.reason = kind.name;
            return s->commit(r, Actor::user());
        };
        CHECK(commit(start).ok());
        Composition next = start;
        if (const auto st = kind.edit(next); !st.ok()) {
            std::fprintf(stderr, "%s: %s %s\n", kind.name, st.error().code.c_str(), st.error().message.c_str());
            ++failed;
            continue;
        }
        CHECK(commit(next).ok());
        auto head = s->snapshot("main");
        const auto& stored = head->envelope.score;
        const int now = hidden(stored);
        const auto marks = privateMarksOf(stored);
        bool openLeft = false;  // the rest of the song stays open: a mark on everything would be no proof
        for (const auto& t : stored.tracks)
            for (const auto& n : t.notes) openLeft = openLeft || !isPrivatePlace(marks, t.id, n.start, n.end());
        if (now < 1 || now < secrets + kind.more || !openLeft) {
            std::fprintf(stderr, "%s: %d private notes, %d before, %s\n", kind.name, now, secrets, openLeft ? "rest open" : "everything private");
            ++failed;
        }
    }
    CHECK(failed == 0);
    return 0;
}

int other(const std::string& folder) {
    const Composition from = marked();
    const auto fresh = [] {
        Composition c = pc::song();
        c.title = "Another Yard";
        return c;
    };
    const auto pasted = [&](int firstBar) {
        std::vector<roll::NoteTarget> chosen;
        for (const auto& n : from.tracks[0].notes)
            if (n.start >= pc::bar(from, firstBar) && n.start < pc::bar(from, firstBar + 1)) chosen.push_back({n.id, from.tracks[0].id});
        Composition c = fresh();
        const auto scope = allTracks(c);
        auto clip = roll::copyNotes(from, chosen);
        if (clip.ok())
            if (auto edit = roll::pasteEdit(c, clip.value(), 4, {}, scope); edit.ok()) (void)roll::applyEdit(c, edit.value(), scope);
        return c;
    };
    const Composition hiddenThere = pasted(10);
    CHECK(hidden(hiddenThere) == 3);
    CHECK(privateMarksOf(hiddenThere).state == PrivateState::Some);
    CHECK(!isPrivatePlace(privateMarksOf(hiddenThere), hiddenThere.tracks[0].id, 0, pc::bar(hiddenThere, 2)));
    CHECK(!hasPrivateMarks(pasted(2)));  // music that isn't private brings no mark

    // MG-4303: "this place has its own mark" and "the song is closed" are two things. A closed song without marks marks what is pasted elsewhere;
    // within the song itself the caller takes the second one back, and only a marked place brings a mark.
    const auto lead = [&](const Composition& c, int firstBar) {
        std::vector<roll::NoteTarget> chosen;
        for (const auto& n : c.tracks[0].notes)
            if (n.start >= pc::bar(c, firstBar) && n.start < pc::bar(c, firstBar + 1)) chosen.push_back({n.id, c.tracks[0].id});
        return chosen;
    };
    PrivateMarks closed{PrivateState::Unreadable, {}}, closedWithOwn{PrivateState::Unreadable, privateMarksOf(from).marks};
    closed.uncheckedCopy = closedWithOwn.uncheckedCopy = true;
    const Composition plain = fresh();
    const auto marksAfter = [&](roll::NoteClipboard clip, bool sameSong) {
        if (sameSong) clip.fromClosedSong = false;
        Composition c = fresh();
        const auto scope = allTracks(c);
        if (auto edit = roll::pasteEdit(c, clip, 4, {}, scope); edit.ok()) (void)roll::applyEdit(c, edit.value(), scope);
        return privateMarksOf(c).marks.size();
    };
    auto clip = roll::copyNotes(plain, lead(plain, 2), closed);
    CHECK(clip.ok() && !clip->isPrivate && clip->fromClosedSong);
    CHECK(marksAfter(clip.value(), true) == 0 && marksAfter(clip.value(), false) == 1);
    clip = roll::copyNotes(from, lead(from, 10), closedWithOwn);
    CHECK(clip.ok() && clip->isPrivate && clip->fromClosedSong && marksAfter(clip.value(), true) == 1);
    clip = roll::copyNotes(from, lead(from, 2), closedWithOwn);
    CHECK(clip.ok() && !clip->isPrivate && marksAfter(clip.value(), true) == 0 && marksAfter(clip.value(), false) == 1);
    clip = roll::copyNotes(plain, lead(plain, 2));
    CHECK(clip.ok() && !clip->isPrivate && !clip->fromClosedSong && marksAfter(clip.value(), false) == 0);

    // A new song file made from the marked one is private as a whole.
    const auto templates = gen::arrangementTemplates();
    CHECK(!templates.empty());
    auto made = arrange::adaptToTemplate(from, templates.front());
    CHECK(made.ok());
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(folder), ec);
    const std::string path = folder + "/alternative.mgproj";
    std::filesystem::remove(std::filesystem::path(path), ec);
    CHECK(arrange::writeTemplateAlternativeFile(path, "", from, made.value()).ok());
    auto back = loadProject(path);
    CHECK(back.ok() && privateMarksOf(back.value()).state == PrivateState::Whole);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(private_marks_edits_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    const int rc = which == "edits" ? edits() : which == "other" && argc > 2 ? other(argv[2]) : 2;
    if (rc == 0) std::printf("private_marks_edits_check %s: OK\n", which.c_str());
    return rc;
}
