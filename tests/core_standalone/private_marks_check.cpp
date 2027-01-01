// MG-4303: private marks stay with their music (Qt-free). One case for each argument; see specs/4303-mg-4303-private-marks.
//   life     save, copy, move, insert, delete, undo, merge (also by the merge command), promote a candidate: no step loses a mark
//   damage   marks that can't be read count as "the whole song is private"
//   old      songs without marks keep every byte; a song with marks can't be opened by an older program
//   history  a mark holds on every branch, also where a version from before it is the newest one
//   actors   a role, an assistant or an AI's answer can't drop a mark or change marked music
//   rebuild  a song that is made anew keeps its marks, or is private as a whole
//   follow   old music that comes to the front again (new branch, restore, promoted or accepted draft, merge, undo) is still private; only the person
//            ends a mark, also when the marked part was deleted
//   copy     a restored copy is closed to an AI until it was compared with its original or the person opens it
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "private_canary.h"
#include "private_closed_copy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
namespace pc = private_canary;

std::string code(const auto& r) { return r.ok() ? std::string() : r.error().code; }

ChangeRequest request(WorkspaceService& s, const std::string& branch, const Composition& song, ChangeKind kind = ChangeKind::ManualEdit) {
    ChangeRequest r;
    r.branch = branch;
    auto head = s.snapshot(branch);
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(song).value();
    r.kind = kind;
    r.reason = "test";
    return r;
}
PrivateMarks marksAt(WorkspaceService& s, const std::string& branch) {
    auto head = s.snapshot(branch);
    return privateMarksOf(head->envelope.score);
}
Composition songAt(WorkspaceService& s, const std::string& branch) {
    auto head = s.snapshot(branch);
    return head->envelope.score;
}
const PrivateMark* find(const PrivateMarks& m, const std::string& id) {
    for (const auto& x : m.marks)
        if (x.id == id) return &x;
    return nullptr;
}
PrivateMarksChange adding(PrivateMark m, std::string branch = "main") {
    PrivateMarksChange c;
    c.branch = std::move(branch);
    c.add = std::move(m);
    return c;
}
PrivateMarksChange removing(std::string id) {
    PrivateMarksChange c;
    c.remove = {std::move(id)};
    return c;
}

int life() {
    const Composition plain = pc::song();
    const StableId lead = plain.tracks[0].id;
    // 1. Written and read again.
    {
        const auto marked = pc::withParts();
        auto back = compositionFromJson(Json::parse(toJson(marked).dump()).value());
        CHECK(back.ok() && privateMarksOf(back.value()) .marks == privateMarksOf(marked).marks);
        CHECK(privateMarksOf(marked).marks.size() == 3 && privateMarksOf(marked).state == PrivateState::Some);
        CHECK(back->schemaVersion == 1 && toJson(back.value()).dump() == toJson(marked).dump());
    }
    // 2. Bars put in before the marked ones move the mark; bars put in inside are marked too.
    {
        auto before = plain;
        CHECK(setPrivateMarks(before, {pc::barsMark(plain, 9, 12, {lead}, "pm1")}).ok());
        auto after = plain;  // without the mark, as an editor that knows nothing of it
        const Tick two = pc::bar(plain, 3);
        for (auto& t : after.tracks)
            for (auto& n : t.notes)
                if (n.start >= pc::bar(plain, 5)) n.start += two;
        auto moved = after;
        keepPrivateMarks(before, moved);
        CHECK(privateMarksOf(moved).marks.size() == 1);
        CHECK(privateMarksOf(moved).marks[0].start == pc::bar(plain, 11) && privateMarksOf(moved).marks[0].end == pc::bar(plain, 15));
        auto inside = plain;
        for (auto& t : inside.tracks)
            for (auto& n : t.notes)
                if (n.start >= pc::bar(plain, 11)) n.start += two;
        keepPrivateMarks(before, inside);
        CHECK(privateMarksOf(inside).marks.size() == 1);
        CHECK(privateMarksOf(inside).marks[0].start == pc::bar(plain, 9) && privateMarksOf(inside).marks[0].end == pc::bar(plain, 15));
        // Twice the same step changes nothing more.
        auto again = inside;
        keepPrivateMarks(before, again);
        CHECK(again.metadata == inside.metadata);
    }
    // 3. A copy in the song, also at another pitch, and a doubled track.
    {
        auto before = plain;
        CHECK(setPrivateMarks(before, {pc::barsMark(plain, 9, 12, {lead}, "pm1"), pc::trackMark(plain, 2, "pm2")}).ok());
        auto after = before;
        const Tick to = pc::bar(plain, 41);
        std::vector<Note> copies;
        for (const auto& n : after.tracks[0].notes)
            if (n.start >= pc::bar(plain, 9) && n.start < pc::bar(plain, 13)) copies.push_back(n);
        for (auto n : copies) {
            n.id = after.allocateId();
            n.start += to - pc::bar(plain, 9);
            n.pitch += 5;
            after.tracks[0].notes.push_back(n);
        }
        Track doubled = after.tracks[2];
        doubled.id = after.allocateId();
        doubled.name = "Copy";
        for (auto& n : doubled.notes) n.id = after.allocateId();
        after.tracks.push_back(doubled);
        keepPrivateMarks(before, after);
        const auto m = privateMarksOf(after);
        CHECK(m.marks.size() == 4);
        bool range = false, track = false;
        for (const auto& x : m.marks) {
            range = range || (x.by == "program" && x.kind == PrivateMarkKind::Bars && x.start == to && x.tracks == std::vector<StableId>{lead});
            track = track || (x.by == "program" && x.kind == PrivateMarkKind::Track && x.tracks == std::vector<StableId>{doubled.id});
        }
        CHECK(range && track);
        // A line of its own is no copy.
        auto own = before;
        for (int i = 0; i < 4; ++i) own.tracks[1].notes.push_back(pc::note(own, to + i * 100, 77, 40 + i * i));
        keepPrivateMarks(before, own);
        CHECK(privateMarksOf(own).marks.size() == 2);
    }
    // 4. The marked track is deleted, and comes back.
    {
        auto before = plain;
        CHECK(setPrivateMarks(before, {pc::trackMark(plain, 2)}).ok());
        auto after = before;
        after.tracks.pop_back();
        keepPrivateMarks(before, after);
        CHECK(find(privateMarksOf(after), "pm1"));  // only the person ends it: earlier versions still have the music
        CHECK(describePrivateMark(*find(privateMarksOf(after), "pm1"), after).find("(not in this version)") != std::string::npos);
        auto later = after;  // and it stays through the steps after that
        later.tracks[0].notes[0].pitch += 1;
        later.metadata.erase(kPrivateMarksKey);
        keepPrivateMarks(after, later);
        CHECK(privateMarksOf(later).marks == privateMarksOf(before).marks);
        auto back = before;
        keepPrivateMarks(after, back);
        CHECK(find(privateMarksOf(back), "pm1") && privateMarksOf(back).state == PrivateState::Some);
    }
    // 5. In a song folder: set, edit, undo, redo, restore.
    MemoryWorkspaceStore store;
    auto made = WorkspaceService::create(store, "Morning Yard");
    CHECK(made.ok());
    WorkspaceService& s = made.value();
    CHECK(s.commit(request(s, "main", plain), Actor::user()).ok());
    const std::string unmarked = s.snapshot("main")->revision.id.str();
    auto set = s.changePrivateMarks(adding(pc::trackMark(plain, 2, "")), Actor::user());
    if (!set.ok()) std::fprintf(stderr, "%s: %s\n", set.error().code.c_str(), set.error().message.c_str());
    CHECK(set.ok() && set->mark == "pm1" && set->version.has_value());
    CHECK(marksAt(s, "main").marks.size() == 1);
    auto edited = plain;  // an edit that was made without looking at the mark
    edited.tracks[0].notes[0].pitch += 1;
    CHECK(s.commit(request(s, "main", edited), Actor::user()).ok());
    CHECK(find(marksAt(s, "main"), "pm1"));
    for (int i = 0; i < 2; ++i) {  // back over the setting of the mark: the notes go back, the mark stays
        auto u = s.undoState("main");
        CHECK(u.ok() && u->undoTarget);
        const auto target = u->undoTarget->str();
        auto r = s.restore("main", s.snapshot("main")->token.str(), target, ChangeKind::Undo, "undo", Actor::user());
        CHECK(r.ok());
        CHECK(find(marksAt(s, "main"), "pm1"));
    }
    CHECK(s.restore("main", s.snapshot("main")->token.str(), s.undoState("main")->redoTarget->str(), ChangeKind::Redo, "redo", Actor::user()).ok());
    CHECK(find(marksAt(s, "main"), "pm1"));
    CHECK(s.restore("main", s.snapshot("main")->token.str(), unmarked, ChangeKind::Restore, "restore", Actor::user()).ok());
    CHECK(find(marksAt(s, "main"), "pm1"));
    // 6. Merge: the marks of both sides.
    CHECK(s.createBranch("Other", BranchKind::Alternative, "main", Actor::user()).ok());
    auto other = songAt(s, "Other");
    auto two = privateMarksOf(other).marks;
    two.push_back(pc::barsMark(plain, 3, 4, {lead}, "pm7"));  // as a version that another computer wrote
    CHECK(setPrivateMarks(other, two).ok());
    other.tracks[0].notes.back().pitch += 2;
    CHECK(s.commit(request(s, "Other", other), Actor::user()).ok());
    auto merge = request(s, "main", songAt(s, "main"), ChangeKind::Merge);
    merge.mergeParents = {s.snapshot("Other")->revision.id};
    CHECK(s.commit(merge, Actor::user()).ok());
    CHECK(find(marksAt(s, "main"), "pm1") && find(marksAt(s, "main"), "pm7"));
    // 7. Removing takes the mark from every branch and its number isn't used again.
    CHECK(s.changePrivateMarks(removing("pm1"), Actor::user()).ok());
    CHECK(!find(marksAt(s, "main"), "pm1") && !find(marksAt(s, "Other"), "pm1") && find(marksAt(s, "Other"), "pm7"));
    auto next = s.changePrivateMarks(adding(pc::barsMark(plain, 20, 21, {}, "")), Actor::user());
    CHECK(next.ok() && next->mark == "pm8");
    CHECK(find(marksAt(s, "main"), "pm8") && find(marksAt(s, "Other"), "pm8"));
    // 8. The person's merge command (`midigenesis_ws merge`, ws_cli.cpp cmdMergeOrPromote -> runMergeAction -> stageMerge ->
    // the selective merge): a branch whose only change is a mark that another computer wrote is merged, the report names the
    // mark as taken and the merged version keeps it. The service's commit alone (step 6) would join the marks anyway.
    {
        CHECK(s.createBranch("Third", BranchKind::Alternative, "main", Actor::user()).ok());
        auto third = songAt(s, "Third");
        auto marks = privateMarksOf(third).marks;
        marks.push_back(pc::barsMark(plain, 5, 6, {lead}, "pm9"));
        CHECK(setPrivateMarks(third, marks).ok());
        CHECK(s.commit(request(s, "Third", third), Actor::user()).ok());
        CHECK(!find(marksAt(s, "main"), "pm9"));
        MergeActionRequest m;
        m.into = "main";
        m.from = "Third";
        auto staged = runMergeAction(s, m);  // without --apply: the report only
        CHECK(staged.ok() && staged.report);
        bool named = false;
        for (const Json& t : (*staged.report)["taken"].asArray()) named = named || t.asString() == "private_mark:pm9";
        CHECK(named);
        CHECK(!(*staged.report)["nothing_taken"].asBool());
        m.apply = true;
        m.baseToken = s.snapshot("main")->token.str();
        m.label = "Merge from Third";
        auto applied = runMergeAction(s, m);
        if (!applied.ok()) std::fprintf(stderr, "merge refused: %s %s\n", applied.error->code.c_str(), applied.error->message.c_str());
        CHECK(applied.ok() && applied.committed);
        CHECK(find(marksAt(s, "main"), "pm9") && find(marksAt(s, "main"), "pm8"));
    }
    // 9. A role's candidate that the person promotes to an alternative of its own: every mark of its base is there.
    {
        CHECK(s.createBranch("Idea", BranchKind::Draft, "main", Actor::user()).ok());
        auto idea = songAt(s, "Idea");
        idea.tracks[1].notes[0].pitch += 1;
        CHECK(s.commit(request(s, "Idea", idea, ChangeKind::AgentPatch), Actor::agent("bassist")).ok());
        const auto candidate = s.snapshot("Idea")->revision;
        const PromotionRequest promote{candidate.id.str(), candidate.envelopeHash, "Kept idea", "", "", std::nullopt};
        auto kept = s.promoteCandidate(promote, Actor::user());
        if (!kept.ok()) std::fprintf(stderr, "promotion refused: %s %s\n", kept.error().code.c_str(), kept.error().message.c_str());
        CHECK(kept.ok());
        CHECK(marksAt(s, "main").marks.size() == 3 && marksAt(s, "Kept idea").marks == marksAt(s, "main").marks);
    }
    std::puts("private_marks_check life: OK");
    return 0;
}

int damage() {
    const Composition plain = pc::song();
    const std::string good = privateMarksJson({pc::barsMark(plain, 9, 12, {plain.tracks[0].id})});
    std::vector<std::string> forms{"", "null", "[]", "{}", "7", "\"pm1\"", "[null]", "[[]]", "[{}]", good + "]", good.substr(0, good.size() - 4), "unreadable"};
    const auto changed = [&](const std::string& from, const std::string& to) {
        std::string t = good;
        const auto at = t.find(from);
        if (at != std::string::npos) t.replace(at, from.size(), to);
        if (t != good) forms.push_back(t);
        return t != good;
    };
    CHECK(changed("\"kind\":\"bars\"", "\"kind\":\"voice\""));
    CHECK(changed("\"kind\":\"bars\"", "\"kind\":\"track\""));
    CHECK(changed("\"kind\":\"bars\"", "\"kind\":3"));
    CHECK(changed("\"id\":\"pm1\"", "\"id\":\"pm01\""));
    CHECK(changed("\"id\":\"pm1\"", "\"id\":\"mark\""));
    CHECK(changed("\"by\":\"person\"", "\"by\":\"somebody\""));
    CHECK(changed("\"at\":", "\"note\":\"x\",\"at\":"));
    CHECK(changed("\"start\":", "\"start\":-"));
    CHECK(changed("\"end\":", "\"end\":1,\"ende\":"));
    CHECK(changed("\"tracks\":[", "\"tracks\":[0,"));
    CHECK(changed("\"tracks\":[", "\"tracks\":[\"a\","));
    forms.push_back("[" + good.substr(1, good.size() - 2) + "," + good.substr(1));  // a number twice
    {
        std::string many = "[";
        for (int i = 1; i <= 257; ++i) many += (i > 1 ? "," : "") + std::string("{\"at\":\"\",\"by\":\"person\",\"id\":\"pm") + std::to_string(i) + "\",\"kind\":\"song\"}";
        forms.push_back(many + "]");
    }
    CHECK(forms.size() >= 24);
    for (const auto& f : forms) {
        auto c = plain;
        c.metadata[kPrivateMarksKey] = f;
        const auto m = privateMarksOf(c);
        if (m.state != PrivateState::Unreadable) {
            std::fprintf(stderr, "read as marks: %s\n", f.c_str());
            return 1;
        }
        CHECK(privateMarksFingerprint(m) == "unreadable");
        auto after = plain;  // a step on such a song keeps it private
        keepPrivateMarks(c, after);
        CHECK(privateMarksOf(after).state == PrivateState::Unreadable);
        CHECK(trackHasPrivatePart(m, plain.tracks[1].id));
    }
    // Version and list belong together.
    Json two = toJson(plain);
    two["schemaVersion"] = Json(2);
    auto noList = compositionFromJson(two);
    CHECK(noList.ok() && privateMarksOf(noList.value()).state == PrivateState::Unreadable);
    Json one = toJson(pc::withParts());
    one["schemaVersion"] = Json(1);
    auto oldNumber = compositionFromJson(one);
    CHECK(oldNumber.ok() && privateMarksOf(oldNumber.value()).state == PrivateState::Unreadable);
    // Too many marks become one on the whole song.
    auto c = plain;
    std::vector<PrivateMark> many;
    for (int i = 1; i <= 257; ++i) many.push_back(pc::barsMark(plain, 1 + i % 20, 1 + i % 20, {}, "pm" + std::to_string(i)));
    CHECK(setPrivateMarks(c, many).ok() && privateMarksOf(c).state == PrivateState::Whole && privateMarksOf(c).marks.size() == 1);
    // A wrong mark isn't stored.
    auto wrong = pc::barsMark(plain, 5, 6);
    wrong.end = wrong.start;
    CHECK(code(setPrivateMarks(c, {wrong})) == "private.bad_mark");
    // A song folder with unreadable marks: nothing is set until they are settled, then the whole song is private.
    MemoryWorkspaceStore store;
    auto s = WorkspaceService::create(store, "Yard");
    CHECK(s.ok());
    CHECK(s->commit(request(s.value(), "main", pc::unreadable()), Actor::user()).ok());
    CHECK(s->presentPrivateMarks().marks.state == PrivateState::Unreadable);
    CHECK(code(s->changePrivateMarks(adding(pc::trackMark(plain, 0)), Actor::user())) == "private.unreadable");
    PrivateMarksChange settle;
    settle.settle = true;
    CHECK(s->changePrivateMarks(settle, Actor::user()).ok());
    CHECK(s->presentPrivateMarks().marks.state == PrivateState::Whole);
    // A store that can't be read is private.
    CHECK(presentPrivateMarksFrom({}).state == PrivateState::Unreadable);
    CHECK(presentPrivateMarksFrom([]() -> Result<std::unique_ptr<WorkspaceStore>> { return Error{"ws.store.io", "gone"}; }).state == PrivateState::Unreadable);
    std::printf("private_marks_check damage: OK (%zu damaged forms)\n", forms.size());
    return 0;
}

int old() {
    const Composition plain = pc::song();
    const std::string text = toJson(plain).dump();
    CHECK(text.find("\"schemaVersion\":1") != std::string::npos && text.find("privacy") == std::string::npos);
    auto c = plain;  // set and removed again: the same bytes
    CHECK(setPrivateMarks(c, {pc::trackMark(plain, 2)}).ok());
    CHECK(toJson(c).dump() != text);
    CHECK(setPrivateMarks(c, {}).ok());
    CHECK(toJson(c).dump() == text);
    auto same = plain;
    keepPrivateMarks(plain, same);
    CHECK(toJson(same).dump() == text);
    CHECK(privateMarksFingerprint(privateMarksOf(plain)) == "none");
    // The rule of a reader from before the marks: any version above 1 is refused.
    const Json marked = Json::parse(toJson(pc::withParts()).dump()).value();
    CHECK(marked["schemaVersion"].asInt() == 2);
    CHECK(marked["schemaVersion"].asInt() > kSchemaVersion);
    Json three = toJson(plain);
    three["schemaVersion"] = Json(3);
    CHECK(!compositionFromJson(three).ok());
    // A song folder stores a song without marks under the same hash as before.
    MemoryWorkspaceStore store;
    auto s = WorkspaceService::create(store, "Yard");
    CHECK(s.ok() && s->commit(request(s.value(), "main", plain), Actor::user()).ok());
    CHECK(s->snapshot("main")->revision.envelopeHash == encodeEnvelope(envelopeFromScore(plain).value())->envelope.hash);
    CHECK(!s->presentPrivateMarks().marks.any());
    std::puts("private_marks_check old: OK");
    return 0;
}

int history() {
    const Composition plain = pc::song();
    MemoryWorkspaceStore store;
    auto made = WorkspaceService::create(store, "Yard");
    CHECK(made.ok());
    WorkspaceService& s = made.value();
    CHECK(s.commit(request(s, "main", plain), Actor::user()).ok());
    const std::string early = s.snapshot("main")->revision.id.str();
    CHECK(s.createBranch("Kept", BranchKind::Alternative, "main", Actor::user()).ok());
    CHECK(s.changePrivateMarks(adding(pc::trackMark(plain, 2)), Actor::user()).ok());
    CHECK(find(marksAt(s, "Kept"), "pm1"));
    // A branch from the version before the mark: the version itself has none, the song has.
    CHECK(s.createBranch("Early", BranchKind::Alternative, early, Actor::user()).ok());
    CHECK(find(marksAt(s, "Early"), "pm1"));
    CHECK(find(s.presentPrivateMarks().marks, "pm1"));
    // The main branch loses the marked track. The mark holds.
    auto without = songAt(s, "main");
    without.tracks.pop_back();
    CHECK(s.commit(request(s, "main", without), Actor::user()).ok());
    CHECK(find(s.presentPrivateMarks().marks, "pm1"));
    // Removing reaches every branch.
    CHECK(s.changePrivateMarks(removing("pm1"), Actor::user()).ok());
    CHECK(!s.presentPrivateMarks().marks.any());
    CHECK(code(s.changePrivateMarks(removing("pm1"), Actor::user())) == "private.no_mark");
    // A mark set while an assistant's draft waits: the draft keeps its version, and the mark holds.
    CHECK(s.createBranch("Draft", BranchKind::Draft, "Kept", Actor::user()).ok());
    auto idea = songAt(s, "Draft");
    idea.tracks[1].notes[0].pitch += 1;
    CHECK(s.commit(request(s, "Draft", idea, ChangeKind::AgentPatch), Actor::agent("bassist")).ok());
    const std::string draft = s.snapshot("Draft")->token.str();
    CHECK(s.changePrivateMarks(adding(pc::trackMark(plain, 0)), Actor::user()).ok());
    CHECK(s.snapshot("Draft")->token.str() == draft);
    CHECK(find(s.presentPrivateMarks().marks, "pm2"));
    // An old draft that still holds a removed mark doesn't bring it back.
    CHECK(s.createBranch("Draft 2", BranchKind::Draft, "Kept", Actor::user()).ok());
    auto second = songAt(s, "Draft 2");
    CHECK(find(privateMarksOf(second), "pm2"));
    second.tracks[1].notes[2].pitch += 1;
    CHECK(s.commit(request(s, "Draft 2", second, ChangeKind::AgentPatch), Actor::agent("bassist")).ok());
    CHECK(s.changePrivateMarks(removing("pm2"), Actor::user()).ok());
    CHECK(find(marksAt(s, "Draft 2"), "pm2") && !s.presentPrivateMarks().marks.any());
    auto take = request(s, "Kept", songAt(s, "Draft 2"), ChangeKind::Approval);
    CHECK(s.commit(take, Actor::user()).ok());
    CHECK(!marksAt(s, "Kept").any() && !s.presentPrivateMarks().marks.any());
    std::puts("private_marks_check history: OK");
    return 0;
}

int actors() {
    const Composition plain = pc::song();
    MemoryWorkspaceStore store;
    auto made = WorkspaceService::create(store, "Yard");
    CHECK(made.ok());
    WorkspaceService& s = made.value();
    CHECK(s.commit(request(s, "main", plain), Actor::user()).ok());
    CHECK(s.createBranch("Before", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(s.changePrivateMarks(adding(pc::trackMark(plain, 2)), Actor::user()).ok());
    CHECK(s.createBranch("Draft", BranchKind::Draft, "main", Actor::user()).ok());
    const auto marked = songAt(s, "main");
    const Actor role = Actor::agent("arranger");
    // A role drops the mark.
    auto dropped = withoutPrivateMarks(marked);
    dropped.tracks[0].notes[0].pitch += 1;
    CHECK(code(s.commit(request(s, "Draft", dropped, ChangeKind::AgentPatch), role)) == "private.marks_changed");
    // A role changes marked music.
    auto touched = marked;
    touched.tracks[2].notes[0].pitch += 1;
    CHECK(code(s.commit(request(s, "Draft", touched, ChangeKind::AgentPatch), role)) == "private.part");
    // The same as an answer that the person accepts, also when the answer is older than the mark.
    auto answer = plain;
    answer.tracks[2].notes[0].pitch += 1;
    CHECK(code(s.commit(request(s, "main", answer, ChangeKind::Approval), Actor::user())) == "private.part");
    // Unmarked music may change, and the mark stays.
    auto fine = plain;
    fine.tracks[0].notes[0].pitch += 1;
    CHECK(s.commit(request(s, "main", fine, ChangeKind::Approval), Actor::user()).ok());
    CHECK(find(marksAt(s, "main"), "pm1"));
    // Only a person changes marks; an assistant's session on the command line may add, not remove.
    CHECK(code(s.changePrivateMarks(adding(pc::trackMark(plain, 1)), role)) == "private.not_a_person");
    const Actor session = Actor::cli(false, CliDriver::AgentSession);
    CHECK(code(s.changePrivateMarks(removing("pm1"), session)) == "private.not_a_person");
    PrivateMarksChange settle;
    settle.settle = true;
    CHECK(code(s.changePrivateMarks(settle, session)) == "private.not_a_person");
    CHECK(s.changePrivateMarks(adding(pc::trackMark(plain, 1)), session).ok());
    CHECK(s.changePrivateMarks(removing("pm2"), Actor::cli(false, CliDriver::Person)).ok());
    CHECK(find(s.presentPrivateMarks().marks, "pm1"));
    std::puts("private_marks_check actors: OK");
    return 0;
}

int rebuild() {
    const Composition plain = pc::song();
    KeepPrivateMarks rebuilt;
    rebuilt.rebuilt = true;
    auto before = plain;
    CHECK(setPrivateMarks(before, {pc::trackMark(plain, 2, "pm1"), pc::barsMark(plain, 9, 12, {plain.tracks[0].id}, "pm2")}).ok());
    // Made anew with other numbers: found by name and by music.
    auto same = plain;
    for (auto& t : same.tracks) {
        t.id += 1000;
        for (auto& n : t.notes) n.id += 1000;
    }
    same.nextId += 2000;
    keepPrivateMarks(before, same, rebuilt);
    const auto m = privateMarksOf(same);
    CHECK(m.state == PrivateState::Some && m.marks.size() == 2);
    CHECK(find(m, "pm1")->tracks == std::vector<StableId>{plain.tracks[2].id + 1000} && find(m, "pm2")->tracks == std::vector<StableId>{plain.tracks[0].id + 1000});
    // The marked track isn't there any more: the whole song is private, and it says which mark is lost.
    auto gone = plain;
    gone.tracks[2].name = "Flute";
    gone.tracks[2].id += 1000;
    keepPrivateMarks(before, gone, rebuilt);
    CHECK(privateMarksOf(gone).state == PrivateState::Unsettled);
    CHECK(privateMarksOf(gone).marks.back().lost == std::vector<std::string>{"pm1"});
    auto twice = gone;
    keepPrivateMarks(before, twice, rebuilt);
    CHECK(twice.metadata == gone.metadata);
    // Other music in the marked bars: nobody knows where the marked music went.
    auto other = plain;
    for (auto& n : other.tracks[0].notes) n.pitch += 1;
    for (auto& n : other.tracks[1].notes) n.pitch += 1;
    keepPrivateMarks(before, other, rebuilt);
    CHECK(privateMarksOf(other).state == PrivateState::Unsettled);
    // In a song folder, through the compile of a plan; then settled by the person.
    MemoryWorkspaceStore store;
    auto s = WorkspaceService::create(store, "Yard");
    CHECK(s.ok() && s->commit(request(s.value(), "main", before), Actor::user()).ok());
    auto compiled = plain;
    compiled.tracks[2].name = "Flute";
    compiled.tracks[2].id += 1000;
    compiled.nextId += 2000;
    CHECK(s->commit(request(s.value(), "main", compiled, ChangeKind::MglCompile), Actor::user()).ok());
    CHECK(marksAt(s.value(), "main").state == PrivateState::Unsettled);
    CHECK(code(s->changePrivateMarks(removing(marksAt(s.value(), "main").marks.back().id), Actor::user())) == "private.unsettled");
    PrivateMarksChange settle;
    settle.settle = true;
    CHECK(s->changePrivateMarks(settle, Actor::user()).ok());
    CHECK(marksAt(s.value(), "main").state == PrivateState::Whole && marksAt(s.value(), "main").marks.size() == 1);
    std::puts("private_marks_check rebuild: OK");
    return 0;
}

// What both MCP servers and every AI route ask before they give anything of the song.
bool closedToAi(WorkspaceService& s) { return ai::privateRefusal(s.presentPrivateMarks().marks).has_value(); }

struct Yard {  // main: a version from before the mark, then the mark on the third track
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> service;
    Composition plain = pc::song();
    std::string early;
    WorkspaceService& s() { return *service; }
    bool make(PrivateMark mark) {
        auto made = WorkspaceService::create(store, "Yard");
        if (!made.ok()) return false;
        service.emplace(std::move(made).take());
        if (!s().commit(request(s(), "main", plain), Actor::user()).ok()) return false;
        early = s().snapshot("main")->revision.id.str();
        return s().changePrivateMarks(adding(std::move(mark)), Actor::user()).ok();
    }
    bool deleteTrack() {
        auto without = songAt(s(), "main");
        without.tracks.pop_back();
        return s().commit(request(s(), "main", without), Actor::user()).ok();
    }
};

int follow() {
    const Composition plain = pc::song();
    const StableId lead = plain.tracks[0].id, yard = plain.tracks[2].id;
    {  // 1. A new branch from before the mark; then main loses the marked track. The old music is still private.
        Yard y;
        CHECK(y.make(pc::trackMark(plain, 2, "")));
        CHECK(y.s().createBranch("Early", BranchKind::Alternative, y.early, Actor::user()).ok());
        CHECK(privateMarkCovers(marksAt(y.s(), "Early").marks.at(0), yard) && songAt(y.s(), "Early").tracks.size() == 3);
        CHECK(withoutPrivateMarks(songAt(y.s(), "Early")).tracks == plain.tracks);
        CHECK(y.deleteTrack());
        CHECK(closedToAi(y.s()));
        // The person ends it, on every branch at once; a branch made after that has none.
        CHECK(y.s().changePrivateMarks(removing("pm1"), Actor::user()).ok());
        CHECK(!closedToAi(y.s()) && !marksAt(y.s(), "main").any() && !marksAt(y.s(), "Early").any());
        CHECK(y.s().createBranch("Later", BranchKind::Alternative, y.early, Actor::user()).ok());
        CHECK(!closedToAi(y.s()));
    }
    {  // 2. Main alone: the marked track is deleted, then the version from before the mark is restored.
        Yard y;
        CHECK(y.make(pc::trackMark(plain, 2, "")));
        CHECK(y.deleteTrack());
        CHECK(closedToAi(y.s()));  // an assistant could still ask for an earlier version
        CHECK(y.s().createBranch("Early", BranchKind::Alternative, y.early, Actor::user()).ok());
        CHECK(privateMarkCovers(marksAt(y.s(), "Early").marks.at(0), yard));
        CHECK(y.s().restore("main", y.s().snapshot("main")->token.str(), y.early, ChangeKind::Restore, "restore", Actor::user()).ok());
        CHECK(songAt(y.s(), "main").tracks.size() == 3 && privateMarkCovers(marksAt(y.s(), "main").marks.at(0), yard));
    }
    {  // 3. The same with undo, back over the deletion and over the mark. A guard, not a proof: it passes without the mend, because the
       // version that the first undo restores has the mark itself. Case 2 is the proof.
        Yard y;
        CHECK(y.make(pc::trackMark(plain, 2, "")));
        CHECK(y.deleteTrack());
        for (int i = 0; i < 2; ++i) {
            const auto u = y.s().undoState("main");
            CHECK(u.ok() && u->undoTarget);
            CHECK(y.s().restore("main", y.s().snapshot("main")->token.str(), u->undoTarget->str(), ChangeKind::Undo, "undo", Actor::user()).ok());
            CHECK(privateMarkCovers(marksAt(y.s(), "main").marks.at(0), yard));
        }
        // Redo, up to the version without the track: the mark stays.
        for (int i = 0; i < 2; ++i) {
            const auto u = y.s().undoState("main");
            CHECK(u.ok() && u->redoTarget);
            CHECK(y.s().restore("main", y.s().snapshot("main")->token.str(), u->redoTarget->str(), ChangeKind::Redo, "redo", Actor::user()).ok());
            CHECK(marksAt(y.s(), "main").any() && closedToAi(y.s()));
        }
        CHECK(songAt(y.s(), "main").tracks.size() == 2);
    }
    {  // 4. Marked bars that were deleted: the mark stays, and lies on the music when it comes back.
        Yard y;
        CHECK(y.make(pc::barsMark(plain, 9, 12, {lead}, "")));
        auto cut = songAt(y.s(), "main");
        const Tick from = pc::bar(plain, 9), to = pc::bar(plain, 13);
        for (auto& t : cut.tracks) {
            std::erase_if(t.notes, [&](const Note& n) { return n.start >= from && n.start < to; });
            for (auto& n : t.notes)
                if (n.start >= to) n.start -= to - from;
        }
        CHECK(y.s().commit(request(y.s(), "main", cut), Actor::user()).ok());
        CHECK(closedToAi(y.s()));
        CHECK(y.s().createBranch("Early", BranchKind::Alternative, y.early, Actor::user()).ok());
        const auto m = marksAt(y.s(), "Early").marks.at(0);
        CHECK(privateMarkCovers(m, lead) && m.start <= from && m.end >= to);
        CHECK(y.s().restore("main", y.s().snapshot("main")->token.str(), y.early, ChangeKind::Restore, "restore", Actor::user()).ok());
        const auto back = marksAt(y.s(), "main").marks.at(0);
        CHECK(privateMarkCovers(back, lead) && back.start <= from && back.end >= to);
    }
    {  // 5. The music moved after it was marked: on the new branch the mark lies where that version has it.
        Yard y;
        CHECK(y.make(pc::barsMark(plain, 9, 12, {lead}, "")));
        auto moved = songAt(y.s(), "main");
        const Tick two = pc::bar(plain, 3);
        for (auto& t : moved.tracks)
            for (auto& n : t.notes)
                if (n.start >= pc::bar(plain, 5)) n.start += two;
        CHECK(y.s().commit(request(y.s(), "main", moved), Actor::user()).ok());
        CHECK(marksAt(y.s(), "main").marks.at(0).start == pc::bar(plain, 11));
        CHECK(y.s().createBranch("Early", BranchKind::Alternative, y.early, Actor::user()).ok());
        CHECK(find(marksAt(y.s(), "Early"), "pm1")->start == pc::bar(plain, 9) && find(marksAt(y.s(), "Early"), "pm1")->end == pc::bar(plain, 13));
    }
    {  // 6. A role's draft from before the mark: promoted to a branch of its own, accepted, or merged.
        Yard y;
        auto made = WorkspaceService::create(y.store, "Yard");
        CHECK(made.ok());
        y.service.emplace(std::move(made).take());
        auto& s = y.s();
        CHECK(s.commit(request(s, "main", plain), Actor::user()).ok());
        CHECK(s.createBranch("Draft", BranchKind::Draft, "main", Actor::user()).ok());
        auto idea = plain;
        idea.tracks[1].notes[0].pitch += 1;
        CHECK(s.commit(request(s, "Draft", idea, ChangeKind::AgentPatch), Actor::agent("bassist")).ok());
        CHECK(s.changePrivateMarks(adding(pc::trackMark(plain, 2, "")), Actor::user()).ok());
        const auto candidate = s.snapshot("Draft")->revision;
        CHECK(!marksAt(s, "Draft").any());
        auto kept = s.promoteCandidate(PromotionRequest{candidate.id.str(), candidate.envelopeHash, "Kept idea", "", "", std::nullopt}, Actor::user());
        CHECK(kept.ok() && kept->candidate == candidate.id);
        CHECK(privateMarkCovers(marksAt(s, "Kept idea").marks.at(0), yard));
        CHECK(withoutPrivateMarks(songAt(s, "Kept idea")).tracks == idea.tracks);
        CHECK(kept->branch.head == s.snapshot("Kept idea")->revision.id);
        CHECK(s.commit(request(s, "main", idea, ChangeKind::Approval), Actor::user()).ok());
        CHECK(find(marksAt(s, "main"), "pm1"));
        CHECK(y.deleteTrack());
        auto merge = request(s, "main", idea, ChangeKind::Merge);
        merge.mergeParents = {candidate.id};
        CHECK(s.commit(merge, Actor::user()).ok());
        CHECK(privateMarkCovers(marksAt(s, "main").marks.at(0), yard) && closedToAi(s));
    }
    {  // 7. A branch that starts with a change of its own has one version, and the mark is in it; also from a role or an assistant.
        Yard y;
        CHECK(y.make(pc::trackMark(plain, 2, "")));
        auto idea = plain;
        idea.tracks[1].notes[0].pitch += 1;
        const auto before = y.s().snapshotAt(y.early);
        CHECK(before.ok());
        ChangeRequest r;
        r.baseToken = before->token.str();
        r.proposed = envelopeFromScore(idea).value();
        r.kind = ChangeKind::AgentPatch;
        const auto stored = y.s().commitOnNewBranch("Idea", BranchKind::Draft, y.early, r, Actor::agent("bassist"));
        CHECK(stored.ok() && y.s().snapshot("Idea")->revision.id == stored->revision && find(marksAt(y.s(), "Idea"), "pm1"));
        CHECK(y.s().createBranch("By an assistant", BranchKind::Draft, y.early, Actor::agent("bassist")).ok());
        CHECK(find(marksAt(y.s(), "By an assistant"), "pm1"));
    }
    {  // 8. Marks of another branch, and marks that can't be read, go along too. Without marks a new branch has no version of its own.
        MemoryWorkspaceStore store;
        auto made = WorkspaceService::create(store, "Yard");
        CHECK(made.ok());
        auto& s = made.value();
        CHECK(s.commit(request(s, "main", plain), Actor::user()).ok());
        const auto start = s.snapshot("main")->revision.id;
        auto open = s.createBranch("Open", BranchKind::Alternative, "main", Actor::user());
        CHECK(open.ok() && open->head == start && s.snapshot("Open")->revision.id == start);
        CHECK(s.commit(request(s, "Open", pc::withParts()), Actor::user()).ok());
        auto third = s.createBranch("Third", BranchKind::Alternative, "main", Actor::user());
        CHECK(third.ok() && third->head == s.snapshot("Third")->revision.id);
        CHECK(marksAt(s, "Third").marks == privateMarksOf(pc::withParts()).marks);
        CHECK(s.commit(request(s, "Open", pc::unreadable()), Actor::user()).ok());
        CHECK(s.createBranch("Fourth", BranchKind::Alternative, start.str(), Actor::user()).ok());
        CHECK(marksAt(s, "Fourth").state == PrivateState::Unreadable);
    }
    {  // 9. The person took the mark off, then an old version that still has it is restored: the mark comes back with it (wanted, amendment 001).
        Yard y;
        CHECK(y.make(pc::trackMark(plain, 2, "")));
        const std::string marked = y.s().snapshot("main")->revision.id.str();
        CHECK(y.s().changePrivateMarks(removing("pm1"), Actor::user()).ok() && !closedToAi(y.s()));
        CHECK(y.s().restore("main", y.s().snapshot("main")->token.str(), marked, ChangeKind::Restore, "restore", Actor::user()).ok());
        CHECK(find(marksAt(y.s(), "main"), "pm1") && closedToAi(y.s()));
        CHECK(y.s().changePrivateMarks(removing("pm1"), Actor::user()).ok() && !closedToAi(y.s()));
    }
    // Not covered here: two different copies that get the same number on two branches (MG-5426). That is a fault of its own.
    std::puts("private_marks_check follow: OK");
    return 0;
}

int copy() {
    const Composition plain = pc::song();
    struct Song {
        MemoryWorkspaceStore store;
        std::optional<WorkspaceService> service;
        WorkspaceService& s() { return *service; }
        bool make(const Composition& c) {
            auto made = WorkspaceService::create(store, "Yard");
            if (!made.ok()) return false;
            service.emplace(std::move(made).take());
            return s().commit(request(s(), "main", c), Actor::user()).ok();
        }
        std::string said() {
            const auto no = ai::privateRefusal(s().presentPrivateMarks().marks);
            return no ? no->code + ": " + no->message : std::string();
        }
        bool open() {  // the way the sentence names, one step
            PrivateMarksChange step;
            step.openCopy = true;
            return s().changePrivateMarks(step, Actor::user()).ok();
        }
        bool settleAndRemove() {  // the way that keeps it private first
            PrivateMarksChange settle;
            settle.settle = true;
            if (!s().changePrivateMarks(settle, Actor::user()).ok()) return false;
            const auto whole = s().presentPrivateMarks().marks;
            return whole.state == PrivateState::Whole && whole.marks.size() == 1 && s().changePrivateMarks(removing(whole.marks[0].id), Actor::user()).ok();
        }
    };
    {  // 1. Closed, with the reason and the way out; nothing the person does beside that opens it, and an AI's answer isn't taken over.
        Song y;
        CHECK(y.make(plain) && y.said().empty());
        CHECK(pc::closeAsRestoredCopy(y.store));
        CHECK(y.said().find(pc::kClosedCopyWords) != std::string::npos && y.said().rfind("private.unreadable", 0) == 0);
        CHECK(y.said().find("Open to AI") != std::string::npos && y.said().find("--open-to-ai") == std::string::npos);
        CHECK(ai::privateRefusal(y.s().privateMarksSource()()).has_value());
        auto idea = plain;
        idea.tracks[1].notes[0].pitch += 1;
        // An agent proposes on a draft line (it may never change main: ws.service.not_permitted); there the closed copy refuses it.
        CHECK(y.s().createBranch("Bassist draft", BranchKind::Draft, "main", Actor::user()).ok());
        CHECK(code(y.s().commit(request(y.s(), "Bassist draft", idea, ChangeKind::AgentPatch), Actor::agent("bassist"))) == "private.unreadable");
        CHECK(code(y.s().changePrivateMarks(adding(pc::trackMark(plain, 2, "")), Actor::user())) == "private.unreadable");
        CHECK(y.s().commit(request(y.s(), "main", idea), Actor::user()).ok());
        CHECK(y.s().createBranch("Early", BranchKind::Alternative, "main", Actor::user()).ok());
        CHECK(!y.said().empty());
        CHECK(hasPrivateMarks(withPresentPrivateMarks(plain, y.s().presentPrivateMarks().marks)));  // a file made from it
        PrivateMarksChange step;
        step.openCopy = true;
        CHECK(code(y.s().changePrivateMarks(step, Actor::agent("bassist"))) == "private.not_a_person" && !y.said().empty());
        step.settle = true;
        CHECK(code(y.s().changePrivateMarks(step, Actor::user())) == "private.bad_mark" && !y.said().empty());
        step.settle = false;
        for (const auto driver : {CliDriver::Script, CliDriver::AgentSession})
            CHECK(code(y.s().changePrivateMarks(step, Actor::cli(false, driver))) == "private.not_a_person" && !y.said().empty());
        const std::string head = y.s().snapshot("main")->revision.id.str();
        CHECK(y.open() && y.said().empty() && y.s().snapshot("main")->revision.id.str() == head);
        CHECK(!y.open());  // nothing left to open
    }
    {  // A song that is no copy has nothing to open, and the closed copy can be made private instead.
        Song y;
        CHECK(y.make(plain) && !y.open() && y.said().empty());
        CHECK(pc::closeAsRestoredCopy(y.store) && y.settleAndRemove() && y.said().empty());
    }
    // 2. A field or a record that can't be read counts as closed; the person can open that copy too.
    for (const char* damaged : {R"({"privateMarksOpen":"no"})", R"({"privateMarksOpen":0})", R"({"privateMarksOpen":null})", R"({"privateMarksOpen":fal)", "[]", ""}) {
        Song y;
        CHECK(y.make(plain) && pc::closeAsRestoredCopy(y.store, damaged));
        if (y.said().find(pc::kClosedCopyWords) == std::string::npos) std::fprintf(stderr, "open with: %s\n", damaged);
        CHECK(y.said().find(pc::kClosedCopyWords) != std::string::npos);
        CHECK(y.open() && y.said().empty());
    }
    // 3. The limit: a copy restored by a program from before the field stays as it was. And a copy that says it isn't closed.
    for (const char* open : {R"({"actor":"system"})", R"({"privateMarksOpen":false})"}) {
        Song y;
        CHECK(y.make(plain) && pc::closeAsRestoredCopy(y.store, open));
        CHECK(y.said().empty());
    }
    {  // 4. Compared with the original: open. A copy of a copy that was never compared stays closed until the person opens it.
        Song y;
        CHECK(y.make(plain) && pc::closeAsRestoredCopy(y.store));
        CHECK(y.s().openRestoredCopy().ok() && y.said().empty());
        CHECK(pc::closeAsRestoredCopy(y.store) && !y.said().empty() && y.s().openRestoredCopy().ok() && y.said().empty());
        CHECK(pc::closeAsRestoredCopy(y.store) && pc::closeAsRestoredCopy(y.store));
        CHECK(code(y.s().openRestoredCopy()) == "private.unreadable" && !y.said().empty());
        CHECK(y.open() && y.said().empty());
    }
    {  // 5. A copy with marks of its own: they are kept, and opening it leaves the song private for them.
        Song y;
        CHECK(y.make(pc::withParts()) && pc::closeAsRestoredCopy(y.store));
        CHECK(y.said().find(pc::kClosedCopyWords) != std::string::npos);
        CHECK(y.s().openRestoredCopy().ok() && y.said().rfind("private.part", 0) == 0);
        CHECK(pc::closeAsRestoredCopy(y.store) && y.open() && y.said().rfind("private.part", 0) == 0);
    }
    {  // 6. While it is closed the person sees its own marks. Settling keeps them, and they still hold when the new mark goes.
        Song y;
        CHECK(y.make(pc::withParts()));
        const auto own = y.s().presentPrivateMarks().marks.marks;
        CHECK(!own.empty() && pc::closeAsRestoredCopy(y.store));
        const auto shut = y.s().presentPrivateMarks().marks;
        CHECK(shut.state == PrivateState::Unreadable && shut.uncheckedCopy && shut.marks == own);
        PrivateMarksChange settle;
        settle.settle = true;
        const auto done = y.s().changePrivateMarks(settle, Actor::user());
        CHECK(done.ok() && done->present.state == PrivateState::Whole && done->present.marks.size() == own.size() + 1);
        CHECK(y.s().changePrivateMarks(removing(done->mark), Actor::user()).ok());
        CHECK(y.s().presentPrivateMarks().marks.marks == own && y.said().rfind("private.part", 0) == 0);
    }
    std::puts("private_marks_check copy: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(private_marks_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "life") return life();
    if (which == "damage") return damage();
    if (which == "old") return old();
    if (which == "history") return history();
    if (which == "actors") return actors();
    if (which == "rebuild") return rebuild();
    if (which == "follow") return follow();
    if (which == "copy") return copy();
    std::fprintf(stderr, "unknown case\n");
    return 2;
}
