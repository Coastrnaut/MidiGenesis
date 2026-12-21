// MG-2802, through the studio command `song lineage --notes` and the partial acceptance (MG-508):
//  origin  every note of a phrase names the candidate it was accepted from, or none; planted false answers are found
//  edge    notes held over the first or last bar line of a selection: taken whole, left out and named, or refused as a clash
#include "mg_test_main.h"

#include <algorithm>
#include <map>
#include <stdexcept>

#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/workspace/note_origin.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

constexpr Tick kBar = 1920;

Note noteAt(Composition& c, int bar, int bars, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = (bar - 1) * kBar;
    n.duration = bars * kBar;
    n.pitch = pitch;
    return n;
}
Note& byId(Composition& c, StableId id) {
    for (Track& t : c.tracks)
        for (Note& n : t.notes)
            if (n.id == id) return n;
    throw std::runtime_error("no note " + std::to_string(id));
}

ws::SavedCandidate saveCandidate(ws::WorkspaceService& svc, const char* branch, const std::function<void(Composition&)>& change) {
    const auto base = svc.snapshot("main").value();
    Composition c = base.envelope.score;
    change(c);
    for (Track& t : c.tracks) t.sortEvents();
    auto saved = ws::saveCandidate(svc, base, branch, ws::envelopeFromScore(c).value(), "arranger", "idea", "all", ws::ProviderRef{"pp_fake0123456789", "test-model"});
    EXPECT(saved.ok(), "the candidate is stored" + (saved.ok() ? std::string() : ": " + saved.error().message));
    return saved.value();
}

struct Want {
    std::string version, candidate, acceptedIn;
    bool changedSince = false;
};

// "" when the answer has exactly the wanted origin for every note, else the first difference.
std::string compare(const Json& origins, const std::map<StableId, Want>& want, const std::map<std::string, std::string>& hashes) {
    if (origins.size() != want.size()) return std::to_string(origins.size()) + " notes, want " + std::to_string(want.size());
    for (const Json& o : origins.asArray()) {
        const auto it = want.find(static_cast<StableId>(o["note"].asInt()));
        const std::string who = "note " + std::to_string(o["note"].asInt()) + ": ";
        if (it == want.end()) return who + "not in the phrase";
        const Want& w = it->second;
        if (o["candidate"].asString() != w.candidate) return who + "candidate '" + o["candidate"].asString() + "', want '" + w.candidate + "'";
        if (o["candidate_hash"].asString() != (w.candidate.empty() ? std::string() : hashes.at(w.candidate))) return who + "wrong content identity";
        if (o["accepted_in"].asString() != w.acceptedIn) return who + "accepted in '" + o["accepted_in"].asString() + "'";
        if (o["changed_since"].asBool() != w.changedSince) return who + "changed since is wrong";
        if (o["version"].asString() != w.version) return who + "version '" + o["version"].asString() + "', want '" + w.version + "'";
        if (o["author"].asString() != "user" || !o["unknown"].asString().empty()) return who + "author or unknown is wrong";
    }
    return "";
}

void origin() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    for (int b = 1; b <= 8; ++b) c.tracks[0].notes.push_back(noteAt(c, b, 1, 40));
    Song song(c);
    const std::string first = song.head().revision.id.str();
    const std::string track = std::to_string(c.tracks[0].id);
    std::vector<StableId> id;
    for (const Note& n : c.tracks[0].notes) id.push_back(n.id);
    auto svc = song.service();
    auto person = ws::DocumentBridge::attach(svc).take();

    // Candidate A changes bars 1, 2 and 5; bars 1-2 are taken.
    const auto a = saveCandidate(svc, "candidate/a", [&](Composition& s) {
        byId(s, id[0]).pitch = 43;
        byId(s, id[1]).pitch = 45;
        byId(s, id[4]).pitch = 47;
    });
    const auto part = orch::previewSelection(svc, "main", a.revision.str(), a.hash, {{c.tracks[0].id}, 1, 2, false, false});
    EXPECT(part.ok() && part->safe(), "bars 1-2 can be taken");
    const auto taken = orch::acceptSelection(person, part.value(), part->previewHash, "bars 1-2");
    EXPECT(taken.ok(), "bars 1-2 are taken");
    // The person changes a taken note and one of the own notes.
    const auto edit = [&](const char* label, const std::function<void(Composition&)>& change) {
        Composition now = person.score();
        change(now);
        const auto done = person.edit(now, label);
        EXPECT(done.ok(), label);
        return person.head().revision.id.str();
    };
    const std::string byHand = edit("by hand", [&](Composition& s) {
        byId(s, id[1]).velocity = 50;
        byId(s, id[2]).pitch = 41;
    });
    // Candidate B is taken as a whole.
    const auto b = saveCandidate(svc, "candidate/b", [&](Composition& s) {
        byId(s, id[6]).pitch = 52;
        s.tracks[0].notes.push_back(noteAt(s, 8, 1, 59));
    });
    const auto whole = ws::stagePromotion(svc, "main", b.revision.str(), b.hash, {});
    EXPECT(whole.ok() && whole->merge.clean(), "candidate B can be taken");
    const auto promoted = ws::commitPromotion(person, whole.value(), "all of B");
    EXPECT(promoted.ok(), "candidate B is taken");
    // A lock is no change of the music; an undone edit leaves no trace.
    edit("lock", [&](Composition& s) { byId(s, id[0]).locked = true; });
    edit("mistake", [&](Composition& s) { byId(s, id[6]).pitch = 30; });
    EXPECT(person.undo().ok(), "undo");
    if (failures) return;

    const std::string inA = taken->revision.str(), inB = promoted->revision.str(), ca = a.revision.str(), cb = b.revision.str();
    std::map<StableId, Want> want;
    for (const StableId n : id) want[n] = {first, "", "", false};
    want[id[0]] = {inA, ca, inA, false};
    want[id[1]] = {byHand, ca, inA, true};
    want[id[2]] = {byHand, "", "", false};
    want[id[6]] = {inB, cb, inB, false};
    for (const Note& n : person.score().tracks[0].notes)
        if (n.pitch == 59) want[n.id] = {inB, cb, inB, false};
    const std::map<std::string, std::string> hashes{{ca, a.hash}, {cb, b.hash}};

    const std::size_t versions = song.versions(), events = song.events();
    const Answer r = song.studio({"song", "lineage", "--track", track, "--bars", "1-8", "--notes"});
    EXPECT(r.code == 0, r.text());
    const Json& origins = r.result()["note_origins"];
    const std::string why = compare(origins, want, hashes);
    EXPECT(why.empty() && want.size() == 9, why + "\n" + origins.dump());
    EXPECT(song.versions() == versions && song.events() == events, "nothing is written");
    const Answer plain = song.studio({"song", "lineage", "--track", track, "--bars", "1-8"});
    EXPECT(plain.code == 0 && !plain.result().contains("note_origins"), "without --notes the answer has no origins");

    // Planted false answers.
    const auto planted = [&](const char* what, StableId note, const char* key, const Json& value) {
        Json list = Json::array();
        for (Json o : origins.asArray()) {
            if (static_cast<StableId>(o["note"].asInt()) == note) o[key] = value;
            list.push(o);
        }
        const std::string found = compare(list, want, hashes);
        std::printf("planted (%s): %s\n", what, found.empty() ? "ACCEPTED" : found.c_str());
        EXPECT(!found.empty(), std::string("a false answer is found: ") + what);
    };
    planted("candidate missing", id[0], "candidate", Json(""));
    planted("candidate on a note of the person", id[2], "candidate", Json(ca));
    planted("changed note not marked", id[1], "changed_since", Json(false));
    planted("the other candidate", id[6], "candidate", Json(ca));

    // The candidate cannot be read any more: its notes are unknown, the others keep their origin.
    EXPECT(song.store->corruptBlobForTest(svc.snapshotAt(ca)->revision.scoreHash, "damaged"), "the candidate is damaged");
    const Answer lost = song.studio({"song", "lineage", "--track", track, "--bars", "1-3", "--notes"});
    EXPECT(lost.code == 0 && lost.result()["note_origins"].size() == 3, lost.text());
    for (const Json& o : lost.result()["note_origins"].asArray()) {
        const bool own = static_cast<StableId>(o["note"].asInt()) == id[2];
        EXPECT(own == o["unknown"].asString().empty(), "unknown, not the person's: " + o.dump());
        if (!own) EXPECT(o["unknown"].asString().rfind(ca + ": ", 0) == 0 && o["version"].asString().empty() && o["candidate"].asString().empty(), o.dump());
    }
}

// One bass line: a note held over bars 2-3, a pad held over bars 6-7, and single notes. The candidate cuts the first after bar 2 and
// plays its pitch again in bar 3, plays bar 5 for two bars, and shortens the pad.
void edge() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Pad", TrackRole::Pad);
    c.tracks[0].notes = {noteAt(c, 1, 1, 40), noteAt(c, 2, 2, 45), noteAt(c, 5, 1, 38)};
    c.tracks[1].notes = {noteAt(c, 2, 1, 45), noteAt(c, 6, 2, 60)};
    c.tracks[1].notes.push_back(noteAt(c, 8, 1, 62));
    const StableId bass = c.tracks[0].id, pad = c.tracks[1].id;
    const StableId held = c.tracks[0].notes[1].id, five = c.tracks[0].notes[2].id, padHeld = c.tracks[1].notes[1].id;
    Song song(c);
    auto svc = song.service();
    auto person = ws::DocumentBridge::attach(svc).take();
    StableId again = 0;
    const auto cand = saveCandidate(svc, "candidate/held", [&](Composition& s) {
        byId(s, held).duration = kBar;
        const Note n = noteAt(s, 3, 1, 45);
        again = n.id;
        s.tracks[0].notes.push_back(n);
        byId(s, five).duration = 2 * kBar;
        byId(s, padHeld).duration = kBar;
        s.tracks[1].notes.push_back(noteAt(s, 3, 1, 45));
    });
    const auto look = [&](StableId track, int from, int to) { return orch::previewSelection(svc, "main", cand.revision.str(), cand.hash, {{track}, from, to, false, false}); };
    using Held = std::vector<orch::HeldNote>;

    // Bar 3 alone: the old note would still sound into the new one.
    const auto clash = look(bass, 3, 3);
    EXPECT(clash.ok() && clash->held == Held({{held, bass, 2, 3, false}}), "the held note is named and not taken");
    EXPECT(clash.ok() && clash->problems.size() == 1 && clash->problems[0].kind == orch::DependencyKind::HeldNote, "one problem");
    if (clash.ok() && !clash->problems.empty()) {
        const auto& p = clash->problems[0];
        EXPECT(p.identity == "note:" + std::to_string(again) && p.reason.find("note " + std::to_string(held) + " ") != std::string::npos &&
                   p.reason.find("bar 2 into bar 3") != std::string::npos && p.reason.find("widen") != std::string::npos, "both notes are named: " + p.reason);
        EXPECT(clash->summary().find("Not taken: note " + std::to_string(held)) != std::string::npos, clash->summary());
        const std::size_t versions = song.versions(), events = song.events();
        const auto refused = orch::acceptSelection(person, clash.value(), clash->previewHash, "bar 3");
        EXPECT(!refused.ok() && refused.error().code == "cand.partial.unsafe", "taking it is refused");
        EXPECT(song.versions() == versions && song.events() == events, "nothing is stored");
    }
    // The wider selection holds both changes.
    const auto wide = look(bass, 2, 3);
    EXPECT(wide.ok() && wide->safe() && wide->held.size() == 1 && wide->held[0].note == held && wide->held[0].taken == true, "bars 2-3 are safe");
    // Bar 2 alone: the shortened note is taken, nothing clashes.
    EXPECT(look(bass, 2, 2).ok() && look(bass, 2, 2)->safe(), "bar 2 alone is safe");
    // The same pitch on another track is no clash, and a note that ends on the bar line does not cross it.
    const auto other = look(pad, 3, 3);
    EXPECT(other.ok() && other->safe() && other->held.empty(), "the pad in bar 3");
    // A note held into the selection whose change is not taken: named, no clash.
    const auto late = look(pad, 7, 8);
    EXPECT(late.ok() && late->held == Held({{padHeld, pad, 6, 7, false}}), "the pad note held into bar 7 is named");
    EXPECT(late.ok() && late->problems.size() == 1 && late->problems[0].kind == orch::DependencyKind::Nothing, "and nothing is taken");
    // The whole song has no edge.
    const auto whole = orch::previewSelection(svc, "main", cand.revision.str(), cand.hash, {{}, 0, 0, false, false});
    EXPECT(whole.ok() && whole->safe() && whole->held.empty(), "the whole song");

    // A note that starts in the selection and is held past its end is taken whole.
    const auto past = look(bass, 5, 5);
    EXPECT(past.ok() && past->safe() && past->held == Held({{five, bass, 5, 6, true}}), "the note of bar 5 is taken");
    if (past.ok() && past->safe()) {
        Composition want = song.notes();
        byId(want, five).duration = 2 * kBar;
        EXPECT(orch::acceptSelection(person, past.value(), past->previewHash, "bar 5").ok(), "bar 5 is accepted");
        EXPECT(song.notes().tracks == want.tracks, "the note is whole and nothing else changed");
    }
    // Two notes that overlap in the song already are not a clash of the selection.
    {
        Composition now = person.score();
        now.tracks[0].notes.push_back(noteAt(now, 5, 1, 38));
        now.tracks[0].sortEvents();
        EXPECT(person.edit(now, "two at once").ok(), "the person writes two at once");
        const auto again5 = saveCandidate(svc, "candidate/louder", [&](Composition& s) { byId(s, five).velocity = 100; });
        const auto same = orch::previewSelection(svc, "main", again5.revision.str(), again5.hash, {{bass}, 5, 5, false, false});
        EXPECT(same.ok() && same->safe(), "an overlap that was there before is not refused");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(note_origin_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "origin") origin();
    else if (mode == "edge") edge();
    else EXPECT(false, "mode origin or edge");
    if (failures == 0) std::printf("note_origin_check: OK %s\n", mode.c_str());
    return failures == 0 ? 0 : 1;
}
