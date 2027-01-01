// MG-5376: which notes an undo, a redo or a rejected proposal changed, as the studio commands say it.
//   undo      `revision show` of the versions that undo and redo wrote against a comparison of the stored versions by other code;
//             every other version has no such field
//   reject    `proposals reject` after main moved on: from the version the proposal was made on to its candidate; three empty
//             lists for a proposal without a changed note; a dry run gives the same and stores nothing
//   unread    a version that can't be read: the reason in place of the lists, and the rejection is stored
#include "mg_test_main.h"

#include <algorithm>
#include <map>
#include <tuple>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "reports_common.h"
#include "studio_proposal_records.h"

using namespace reports;
using namespace mg;

namespace {

Composition song() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Lead", TrackRole::Lead);
    play(c, 0, 1, 4, 4, 36);
    play(c, 1, 1, 4, 4, 72);
    return c;
}
// Adds one note, removes one and changes four: pitch, start, length and velocity, each alone.
void work(Composition& c) {
    auto& bass = c.tracks[0].notes;
    auto& lead = c.tracks[1].notes;
    bass[0].pitch += 2;
    bass[1].start += 60;
    lead[2].duration /= 2;
    lead[3].velocity -= 20;
    lead.erase(lead.begin() + 5);
    Note n = lead[0];
    n.id = c.allocateId();
    n.pitch += 7;
    lead.push_back(n);
    for (Track& t : c.tracks) t.sortEvents();
}

// The comparison by other code: plain values by id, no difference code of the product.
Json listsOf(const Composition& before, const Composition& after) {
    using Values = std::tuple<StableId, Tick, int, Tick, int>;
    const auto notes = [](const Composition& c) {
        std::map<StableId, Values> out;
        for (const Track& t : c.tracks)
            for (const Note& n : t.notes) out[n.id] = {t.id, n.start, n.pitch, n.duration, n.velocity};
        return out;
    };
    const auto a = notes(before), b = notes(after);
    Json j(JsonObject{{"added", Json::array()}, {"removed", Json::array()}, {"changed", Json::array()}});
    for (const auto& [id, v] : b)
        if (!a.count(id)) j["added"].push(Json(static_cast<std::int64_t>(id)));
        else if (a.at(id) != v) j["changed"].push(Json(static_cast<std::int64_t>(id)));
    for (const auto& [id, v] : a)
        if (!b.count(id)) j["removed"].push(Json(static_cast<std::int64_t>(id)));
    return j;
}
// "" when the field says exactly this, else what it says.
std::string fault(const Json& d, const char* action, bool applied, const std::string& before, const std::string& after, const Json& lists) {
    const bool same = d["action"].asString() == action && d["applied"].isBool() && d["applied"].asBool() == applied && d["before"].asString() == before &&
                      d["after"].asString() == after && d["added"] == lists["added"] && d["removed"] == lists["removed"] && d["changed"] == lists["changed"] &&
                      d["added"].isArray() && d["removed"].isArray() && d["changed"].isArray() && !d.contains("error");
    return same ? std::string() : d.dump() + ", want " + std::string(action) + " " + lists.dump();
}

struct Staged {
    std::string id, base;
};
Staged propose(Song& s, const std::string& name, const std::function<void(Composition&)>& change) {
    auto svc = s.service();
    const auto base = s.head();
    EXPECT(svc.createBranch("proposal-" + name, ws::BranchKind::Draft, "main", ws::Actor::user()).ok(), "a draft branch");
    st::ProposalRecord r;
    r.id = s.edit(name, change, "proposal-" + name, ws::ChangeKind::AgentPatch);
    r.role = "lead_specialist";
    r.task = name;
    r.baseRevision = base.revision.id.str();
    r.candidateBranch = "proposal-" + name;
    r.candidateHash = s.head("proposal-" + name).revision.envelopeHash;
    r.tool = "song_propose";
    const Json none = Json::object();
    auto now = s.service();
    st::Invocation inv(now, none);
    EXPECT(st::appendProposalEvent(inv, st::kProposalStagedEvent, r).ok(), "the proposal is stored");
    return {r.id, r.baseRevision};
}
Json shown(Song& s, const std::string& revision) {
    const Answer a = s.studio({"revision", "show", "--revision", revision});
    EXPECT(a.code == 0, "the version is shown: " + a.text());
    return a.result();
}

void undoMode() {
    Song s(song());
    const Composition first = s.notes();
    const std::string edited = s.edit("another step", [](Composition& c) { c.tracks[0].notes[7].pitch += 1; });
    const Composition second = s.notes();
    auto svc = s.service();
    auto person = ws::DocumentBridge::attach(svc).take();
    Composition c = person.score();
    work(c);
    EXPECT(person.edit(c, "work").ok(), "the step is stored");
    const std::string worked = person.head().revision.id.str();
    const Composition third = person.score();
    EXPECT(person.undo().ok(), "undo");
    const std::string undone = person.head().revision.id.str();
    EXPECT(person.redo().ok(), "redo");
    const std::string redone = person.head().revision.id.str();
    if (failures) return;

    const Json back = listsOf(third, second), forth = listsOf(second, third);
    EXPECT(back["added"].size() == 1 && back["removed"].size() == 1 && back["changed"].size() == 4, "the step does what this test needs: " + back.dump());
    const std::size_t versions = s.versions(), events = s.events();
    const Json u = shown(s, undone)["note_difference"], r = shown(s, redone)["note_difference"];
    EXPECT(fault(u, "undo", true, worked, undone, back).empty(), fault(u, "undo", true, worked, undone, back));
    EXPECT(fault(r, "redo", true, undone, redone, forth).empty(), fault(r, "redo", true, undone, redone, forth));
    EXPECT(u["added"] == r["removed"] && u["removed"] == r["added"] && u["changed"] == r["changed"], "undo and redo are each other's reverse");
    // Planted: the answer when the version before last is the base.
    EXPECT(!fault(u, "undo", true, worked, undone, listsOf(first, second)).empty(), "another base gives another list");
    for (const std::string& other : {edited, worked}) EXPECT(!shown(s, other).contains("note_difference"), "a version made by an edit has no such field");
    EXPECT(s.versions() == versions && s.events() == events, "nothing is written");
}

void rejectMode() {
    Song s(song());
    const Composition base = s.notes();
    const Staged changed = propose(s, "work", work);
    const Staged same = propose(s, "same", [](Composition& c) { c.tracks[1].name = "Lead 2"; });
    const Json lists = listsOf(base, s.notes("proposal-work"));
    s.edit("main moves on", [](Composition& c) { c.tracks[0].notes[9].pitch += 5; });
    const Json fromHead = listsOf(s.notes(), s.notes("proposal-work"));
    EXPECT(!(fromHead == lists), "main's head as the base would give other lists");
    if (failures) return;

    const std::size_t versions = s.versions(), events = s.events();
    const Answer dry = s.studio({"proposals", "reject", changed.id, "--dry-run"});
    const std::string dryFault = fault(dry.result()["note_difference"], "reject", false, changed.base, changed.id, lists);
    EXPECT(dry.code == 0 && dryFault.empty() && s.events() == events, "a dry run shows it and stores nothing: " + dryFault + dry.text());
    const Answer real = s.studio({"proposals", "reject", changed.id, "--reason", "too busy"});
    const std::string realFault = fault(real.result()["note_difference"], "reject", false, changed.base, changed.id, lists);
    EXPECT(real.code == 0 && realFault.empty() && real.result()["state"].asString() == "rejected", realFault + real.text());
    const Answer none = s.studio({"proposals", "reject", same.id});
    const std::string noneFault = fault(none.result()["note_difference"], "reject", false, same.base, same.id, listsOf(base, base));
    EXPECT(none.code == 0 && noneFault.empty(), "a proposal without a changed note has three empty lists: " + noneFault);
    // MG-4888: each rejection also writes the window's record of the rejected candidate, so two decisions are four records.
    EXPECT(s.versions() == versions && s.events() == events + 4, "the song has no new version, only the two decisions");
    EXPECT(s.studio({"proposals", "reject", changed.id}).text().find("studio.proposals.not_staged") != std::string::npos, "a second rejection is refused as before");
}

bool saysWhy(const Json& d, const char* action) {
    return d["action"].asString() == action && !d["error"]["code"].asString().empty() && !d["error"]["message"].asString().empty() && !d.contains("added") &&
           !d.contains("removed") && !d.contains("changed");
}
void unreadMode() {
    for (const bool candidate : {true, false}) {  // which side is damaged
        Song s(song());
        const Staged p = propose(s, "work", work);
        s.edit("main moves on", [](Composition& c) { c.tracks[0].notes[9].pitch += 5; });
        const auto side = s.service().snapshotAt(candidate ? p.id : p.base).value();
        EXPECT(s.store->corruptBlobForTest(side.revision.scoreHash, "damaged"), "the version is damaged");
        const Answer a = s.studio({"proposals", "reject", p.id});
        EXPECT(a.code == 0 && a.result()["state"].asString() == "rejected" && saysWhy(a.result()["note_difference"], "reject"), "the rejection is stored and says why there is no list: " + a.text());
        EXPECT(s.studio({"proposals", "show", p.id}).result()["state"].asString() == "rejected", "it is rejected afterwards");
    }
    Song s(song());
    auto svc = s.service();
    auto person = ws::DocumentBridge::attach(svc).take();
    Composition c = person.score();
    work(c);
    EXPECT(person.edit(c, "work").ok(), "the step is stored");
    const std::string notes = person.head().revision.scoreHash;
    EXPECT(person.undo().ok(), "undo");
    const std::string undone = person.head().revision.id.str();
    EXPECT(s.store->corruptBlobForTest(notes, "damaged"), "the version before the undo is damaged");
    const Json facts = shown(s, undone);
    EXPECT(facts["revision"].asString() == undone && saysWhy(facts["note_difference"], "undo"), "the facts are shown and say why there is no list: " + facts.dump());
}

}  // namespace

MG_TEST_MAIN_ARGS(note_difference_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "undo") undoMode();
        else if (mode == "reject") rejectMode();
        else if (mode == "unread") unreadMode();
        else {
            std::printf("usage: note_difference_check undo|reject|unread\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("note_difference_check", mode);
}
