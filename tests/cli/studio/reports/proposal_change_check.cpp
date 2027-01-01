// MG-3014 through the studio commands: every proposal shows its decision (`state`, as before) and its change kind (`change`)
// as separate fields. pairs: planted proposals with every decision and change kind (notes, sound, both, other, nothing,
// unknown), a generator, group, route or note number that changed is named and is no sound; apart: one program swap that waits, was accepted and was rejected has one and the same
// change, also after a later version of main; surfaces: `proposals list` and `proposals show` give byte-identical decision and change
// fields, and both give for every proposal the change that is worked out by hand here; reading stores nothing.
#include "mg_test_main.h"

#include <array>
#include <iterator>
#include <map>

#include "midigenesis/workspace/proposal_change.h"
#include "reports_common.h"
#include "studio_proposal_records.h"

using namespace reports;
using namespace mg;

namespace {

Composition bandSong() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Lead", TrackRole::Lead);
    play(c, 0, 1, 8, 4, 36);
    for (int i = 0; i < 4; ++i) c.tracks[0].notes[static_cast<std::size_t>(i)].pitch = std::array{36, 40, 43, 48}[static_cast<std::size_t>(i)];  // C2 E2 G2 C3
    c.tracks[0].engine = "walking";
    play(c, 1, 1, 8, 4, 72);
    for (int bar = 1; bar <= 8; ++bar) addChord(c, bar, 0);
    return c;
}

// A proposal on its own draft branch, recorded as `studio role run` records it, then decided as `event` says.
std::string propose(Song& song, const std::string& name, const std::function<void(Composition&)>& change, const char* event = st::kProposalStagedEvent,
                    const std::string& base = "main-head") {
    auto svc = song.service();
    const std::string head = svc.snapshot("main").value().revision.id.str(), branch = "proposal-" + name;
    EXPECT(svc.createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user()).ok(), "a draft for " + name);
    Composition c = song.notes(branch);
    change(c);
    std::string id = head;  // a candidate equal to its base: the head itself
    if (name != "nothing") {
        const ws::ChangeRequest req{branch, svc.snapshot(branch).value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::AgentPatch, name, "song", {}};
        const auto done = svc.commit(req, ws::Actor::agent("bass_specialist"));
        EXPECT(done.ok(), "the proposal " + name + " is stored" + (done.ok() ? std::string() : ": " + done.error().message));
        if (!done.ok()) return {};
        id = done->revision.str();
    }
    st::ProposalRecord r;
    r.id = id;
    r.role = "bass_specialist";
    r.task = name;
    r.baseRevision = base == "main-head" ? head : base;
    r.candidateBranch = branch;
    r.candidateHash = song.head(branch).revision.envelopeHash;
    r.tool = "song_propose";
    const Json none = Json::object();
    auto fresh = song.service();
    st::Invocation inv(fresh, none);
    EXPECT(st::appendProposalEvent(inv, st::kProposalStagedEvent, r).ok(), "the proposal " + name + " waits");
    if (std::string(event) != st::kProposalStagedEvent) {
        if (std::string(event) == st::kProposalAcceptedEvent) r.acceptedRevision = head;
        else r.reason = "not this one";
        EXPECT(st::appendProposalEvent(inv, event, r).ok(), "the proposal " + name + " is decided");
    }
    return r.id;
}

struct Planted {
    std::string id, state, kind;
    std::string other = "[]", reason = {}, songFields = "[]";  // reason: how it starts, unknown only
};

std::vector<Planted> plant(Song& song) {
    std::vector<Planted> out;
    out.push_back({propose(song, "notes", [](Composition& c) { c.tracks[0].notes[0].pitch += 2; }), "staged", "notes"});
    out.push_back({propose(song, "sound", [](Composition& c) { c.tracks[0].program = 33; }), "staged", "sound"});
    out.push_back({propose(song, "both", [](Composition& c) {
                       c.tracks[1].notes[0].pitch += 1;
                       c.tracks[1].program = 81;
                   }, st::kProposalAcceptedEvent),
                   "accepted", "both"});
    out.push_back({propose(song, "nothing", [](Composition&) {}, st::kProposalRejectedEvent), "rejected", "nothing"});
    out.push_back({propose(song, "chords", [](Composition& c) {
                       c.chords[0].root = 9;
                       c.chords[0].pitchClasses = {9, 0, 4};
                   }),
                   "staged", "other", "[\"chords\"]"});
    out.push_back({propose(song, "rename", [](Composition& c) { c.tracks[1].name = "Hook"; }), "staged", "other", "[\"track_names\"]"});
    out.push_back({propose(song, "gone-base", [](Composition& c) { c.tracks[0].notes[1].pitch += 3; }, st::kProposalStagedEvent,
                           "rev_00000000-0000-0000-0000-000000000000"),
                   "staged", "unknown", "[]", "base unreadable: "});
    // C2 E2 G2 C3 becomes C2 E2 A2 C3 and another generator wrote it: the notes changed, nothing else that sounds.
    out.push_back({propose(song, "other generator", [](Composition& c) {
                       c.tracks[0].notes[2].pitch = 45;
                       c.tracks[0].engine = "riff";
                   }),
                   "staged", "notes", "[\"written_by\"]"});
    out.push_back({propose(song, "generator name", [](Composition& c) { c.tracks[0].engine = "riff"; }), "staged", "other", "[\"written_by\"]"});
    out.push_back({propose(song, "group", [](Composition& c) { c.tracks[0].group = "Band"; }), "staged", "other", "[\"track_groups\"]"});
    out.push_back({propose(song, "route", [](Composition& c) { c.tracks[0].sourcePort = 0; c.tracks[0].sourceChannel = 5; }), "staged", "other", "[\"source_route\"]"});
    out.push_back({propose(song, "number", [](Composition& c) { c.tracks[0].notes[0].id = c.allocateId(); }), "staged", "other", "[\"renumbered_notes\"]"});
    out.push_back({propose(song, "tempo", [](Composition& c) { c.timeMap.setTempo(0, 60); }), "staged", "other", "[\"song\"]", {}, "[\"tempos\"]"});
    // Stored, but no part of the comparison: the two versions are not identical.
    out.push_back({propose(song, "detail", [](Composition& c) { c.metadata["preview.sound." + std::to_string(c.tracks[0].id)] = "33"; }),
                   "staged", "other", "[\"unnamed\"]"});
    // A candidate whose stored music is damaged, and one that is the first version of a song.
    out.push_back({propose(song, "damaged", [](Composition& c) { c.tracks[1].notes[3].pitch += 5; }), "staged", "unknown", "[]", "candidate unreadable: "});
    EXPECT(song.store->corruptBlobForTest(ws::encodeEnvelope(song.head("proposal-damaged").envelope)->score.hash, "{\"damaged\":true}"), "a damaged candidate");
    {
        auto svc = song.service();
        const Json none = Json::object();
        st::Invocation inv(svc, none);
        st::ProposalRecord r;
        r.id = svc.history("main", 100)->back().record.id.str();
        r.role = "bass_specialist";
        r.task = "first version";
        r.candidateBranch = "main";
        r.tool = "song_propose";
        EXPECT(st::appendProposalEvent(inv, st::kProposalStagedEvent, r).ok(), "a record without a base");
        out.push_back({r.id, "staged", "unknown", "[]", "no base version"});
    }
    return out;
}

const Json* find(const Json& list, const std::string& id) {
    for (const Json& p : list.asArray())
        if (p["id"].asString() == id) return &p;
    return nullptr;
}

// Empty when a report gives the planted decision in `state` and the planted change kind in `change.kind`, apart.
std::string defect(const Json& report, const Planted& truth) {
    if (!report.isObject()) return "no report for " + truth.id;
    if (report["state"].asString() != truth.state) return "state '" + report["state"].asString() + "' is not the decision " + truth.state;
    if (!report["change"].isObject()) return "no change field apart from the decision";
    if (report["change"]["kind"].asString() != truth.kind) return "change '" + report["change"]["kind"].asString() + "' is not " + truth.kind;
    return "";
}

void pairs() {
    Song song(bandSong());
    const auto planted = plant(song);
    const Answer r = song.studio({"proposals", "list"});
    EXPECT(r.code == 0 && r.result()["count"].asInt() == static_cast<std::int64_t>(planted.size()), "every proposal is listed: " + r.text());
    for (const Planted& p : planted) {
        const Json* row = find(r.result()["proposals"], p.id);
        const std::string d = row ? defect(*row, p) : "missing";
        EXPECT(d.empty(), p.id + ": " + d);
        if (!row) continue;
        const Json& ch = (*row)["change"];
        std::printf("%s %s %s\n", p.state.c_str(), p.kind.c_str(), ch.dump().c_str());
        if (p.kind == "sound") {
            EXPECT(ch["notes"].asInt() == 0 && ch["sound_tracks"].size() == 1 && ch["sound_tracks"].asArray()[0]["fields"].dump() == "[\"program\"]",
                   "the program swap names the track and the field: " + ch.dump());
        }
        EXPECT(ch["other"].dump() == p.other && ch["song_fields"].dump() == p.songFields, "every other change has its name: " + ch.dump());
        if (p.kind != "sound" && p.kind != "both") EXPECT(ch["sound_tracks"].size() == 0, "no track sounds different: " + ch.dump());
        if (p.kind == "notes") EXPECT(ch["notes"].asInt() == 1, "one note changed: " + ch.dump());
        if (p.kind == "unknown") EXPECT(ch["reason"].asString().rfind(p.reason, 0) == 0, "unknown says why: " + ch.dump());
        else EXPECT(!ch.contains("reason"), "only unknown carries a reason: " + ch.dump());
        if (p.state == "accepted") EXPECT(!(*row)["accepted_revision"].asString().empty(), "the accepted version is named");
    }
}

// One change under each decision, and a later version of main: the change kind follows neither.
void apart() {
    Song song(bandSong());
    const auto swap = [](Composition& c) { c.tracks[0].program = 33; };
    const std::vector<Planted> same = {{propose(song, "waits", swap), "staged", "sound"},
                                       {propose(song, "taken", swap, st::kProposalAcceptedEvent), "accepted", "sound"},
                                       {propose(song, "turned down", swap, st::kProposalRejectedEvent), "rejected", "sound"}};
    const auto changes = [&] {
        const Answer r = song.studio({"proposals", "list"});
        std::vector<std::string> out;
        for (const Planted& p : same) {
            const Json* row = find(r.result()["proposals"], p.id);
            const std::string d = row ? defect(*row, p) : "missing";
            EXPECT(d.empty(), p.id + ": " + d);
            out.push_back(row ? (*row)["change"].dump() : std::string());
        }
        return out;
    };
    const auto first = changes();
    EXPECT(first[0] == first[1] && first[1] == first[2], "one change reads the same under every decision: " + first[0] + " " + first[1] + " " + first[2]);
    song.edit("the lead is changed later", [](Composition& c) { c.tracks[1].notes[0].pitch += 1; });
    EXPECT(changes() == first, "a later version of main changes no proposal's change");
}

// The whole change of every planted proposal, worked out by hand from what plant() edits. The bass is the first track, the lead the second.
struct Worked {
    const char* task;
    const char* kind;
    int notes;
    const char* sound;  // "bass", "lead" or "": the one track with another program
    const char* other;
    const char* songFields;
    const char* reason;  // the whole text, unknown only
};
const Worked kWorked[] = {
    {"notes", "notes", 1, "", "[]", "[]", ""},
    {"sound", "sound", 0, "bass", "[]", "[]", ""},
    {"both", "both", 1, "lead", "[]", "[]", ""},
    {"nothing", "nothing", 0, "", "[]", "[]", ""},
    {"chords", "other", 0, "", "[\"chords\"]", "[]", ""},
    {"rename", "other", 0, "", "[\"track_names\"]", "[]", ""},
    {"gone-base", "unknown", 0, "", "[]", "[]", "base unreadable: ws.id.nil"},
    {"other generator", "notes", 1, "", "[\"written_by\"]", "[]", ""},
    {"generator name", "other", 0, "", "[\"written_by\"]", "[]", ""},
    {"group", "other", 0, "", "[\"track_groups\"]", "[]", ""},
    {"route", "other", 0, "", "[\"source_route\"]", "[]", ""},
    {"number", "other", 0, "", "[\"renumbered_notes\"]", "[]", ""},
    {"tempo", "other", 0, "", "[\"song\"]", "[\"tempos\"]", ""},
    {"detail", "other", 0, "", "[\"unnamed\"]", "[]", ""},
    {"damaged", "unknown", 0, "", "[]", "[]", "candidate unreadable: ws.blob.corrupt"},
    {"first version", "unknown", 0, "", "[]", "[]", "no base version"},
};

void surfaces() {
    Song song(bandSong());
    const auto planted = plant(song);
    const std::size_t versions = song.versions(), events = song.events();
    const Answer list = song.studio({"proposals", "list"});
    EXPECT(planted.size() == std::size(kWorked), "every planted proposal is worked out");
    if (planted.size() != std::size(kWorked)) return;
    const Composition band = bandSong();
    const std::string mainHead = song.head().revision.id.str();  // nothing was accepted into main: the base of every proposal
    for (std::size_t i = 0; i < planted.size(); ++i) {
        const Planted& p = planted[i];
        const Worked& w = kWorked[i];
        const Answer show = song.studio({"proposals", "show", p.id});
        const Json* row = find(list.result()["proposals"], p.id);
        EXPECT(show.code == 0 && row, "show " + p.id + ": " + show.text());
        if (!row) continue;
        EXPECT(show.result()["state"].dump() == (*row)["state"].dump() && show.result()["change"].dump() == (*row)["change"].dump(),
               "list and show agree for " + p.id);
        const Json& ch = (*row)["change"];
        const std::string task = w.task;
        const std::string base = task == "gone-base" ? "rev_00000000-0000-0000-0000-000000000000" : task == "first version" ? "" : mainHead;
        EXPECT((*row)["state"].asString() == p.state && ch["kind"].asString() == w.kind, task + " has its decision and kind: " + row->dump());
        EXPECT(ch["base"].asString() == base, task + " names its base: " + ch.dump());
        EXPECT(ch["notes"].asInt(-1) == w.notes, task + " counts its notes: " + ch.dump());
        const std::string sound = w.sound;
        EXPECT(ch["sound_tracks"].size() == (sound.empty() ? 0u : 1u), task + " names the tracks that sound different: " + ch.dump());
        if (!sound.empty() && ch["sound_tracks"].size() == 1) {
            const Json& s = ch["sound_tracks"].asArray()[0];
            EXPECT(s["track"].asInt() == static_cast<std::int64_t>(band.tracks[sound == "bass" ? 0 : 1].id) && s["fields"].dump() == "[\"program\"]",
                   task + " names the track and its program: " + ch.dump());
        }
        EXPECT(ch["other"].dump() == w.other && ch["song_fields"].dump() == w.songFields, task + " names every other change: " + ch.dump());
        EXPECT(ch["reason"].asString() == w.reason && ch.contains("reason") == (std::string(w.reason) != ""), task + " says why it is unknown: " + ch.dump());
    }
    EXPECT(song.versions() == versions && song.events() == events, "reading stores nothing");
}

}  // namespace

MG_TEST_MAIN_ARGS(proposal_change_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "pairs") pairs();
        else if (mode == "apart") apart();
        else if (mode == "surfaces") surfaces();
        else {
            std::printf("usage: proposal_change_check pairs|apart|surfaces\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("proposal_change_check", mode);
}
