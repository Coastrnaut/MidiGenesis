// MG-3048, where a phrase came from, through the studio commands and against planted false records:
// lineage, lineage_export DIR, history, lineage_false.
// MG-1628 backlog.cap_0227.ac03_phrase_links_source_roles (mode roles DIR): the record names every assistant role whose versions
// changed the phrase once each, in first-touch order, and whether a person, an import or the system changed it, read only
// from the listed steps; a record with its roles reversed is refused (lineage.roles).
#include "mg_test_main.h"

#include <algorithm>

#include "midigenesis/core/reference_licence.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/merge_action.h"
#include "midigenesis/workspace/midi_reimport.h"
#include "midigenesis/workspace/phrase_lineage.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

Composition twoParts() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Lead", TrackRole::Lead);
    play(c, 0, 1, 8, 4, 36);
    play(c, 1, 1, 8, 4, 72);
    return c;
}
bool inBar(const Composition& c, const Note& n, int bar) { return n.start >= c.timeMap.barToTick(bar - 1) && n.start < c.timeMap.barToTick(bar); }
void raise(Composition& c, std::size_t track, int bar) {  // by an octave: no raised note equals one that was there
    for (Note& n : c.tracks[track].notes)
        if (inBar(c, n, bar)) n.pitch += 12;
}
using Ids = std::vector<std::string>;
Ids steps(const Json& record) {
    Ids out;
    for (const Json& s : record["steps"].asArray()) out.push_back(s["revision"].asString());
    return out;
}
Composition withReference(const Composition& c) {
    return withLicenceDeclaration(c, {"Field recording", "CC BY 4.0", "Test Person", "https://example.org/rec", "2026-12-01"}).value();
}
void mergeDraft(Song& song, bool acceptSemantic) {
    auto svc = song.service();
    ws::MergeActionRequest merge;
    merge.into = "main";
    merge.from = "draft";
    merge.apply = true;
    merge.acceptSemantic = acceptSemantic;
    merge.baseToken = svc.snapshot("main").value().token.str();
    merge.label = "take the draft";
    const auto merged = ws::runMergeAction(svc, merge);
    EXPECT(!merged.error && merged.committed, "the draft is merged" + (merged.error ? ": " + merged.error->code + " " + merged.error->message : std::string()));
}

void lineage() {
    Song song(twoParts());
    const std::string bass = std::to_string(song.notes().tracks[0].id);
    const std::string first = song.head().revision.id.str();
    song.edit("other bars", [](Composition& c) { raise(c, 0, 1); });
    const std::string byHand = song.edit("bar 5 by hand", [](Composition& c) { raise(c, 0, 5); });
    // An assistant removes the first note of bar 6, raises the other three, and changes the lead outside the phrase.
    std::string byModel;
    {
        Composition c = song.notes();
        raise(c, 0, 6);
        raise(c, 1, 2);
        std::erase_if(c.tracks[0].notes, [&](const Note& n) { return n.start == c.timeMap.barToTick(5); });
        auto svc = song.service();
        (void)svc.createBranch("draft", ws::BranchKind::Draft, "main", ws::Actor::user());
        ws::ChangeRequest req{"draft", svc.snapshot("draft").value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::AgentPatch, "bass idea", "song", {}};
        req.provider = ws::ProviderRef{"test-profile", "test-model"};
        const auto done = svc.commit(req, ws::Actor::agent("bass_specialist"));
        EXPECT(done.ok(), "the assistant's version is stored");
        if (done.ok()) byModel = done->revision.str();
    }
    song.edit("the lead", [](Composition& c) { raise(c, 1, 5); });
    mergeDraft(song, true);

    const std::size_t versions = song.versions(), events = song.events();
    Answer r = song.studio({"song", "lineage", "--track", bass, "--bars", "5-7"});
    const Json e = r.result();
    EXPECT(r.code == 0 && steps(e) == Ids({first, byHand, byModel}), "exactly the versions that changed the phrase, oldest first: " + r.out);
    if (steps(e).size() == 3) {
        const Json& model = e["steps"].asArray()[2];
        EXPECT(model["role"].asString() == "bass_specialist" && model["model"].asString() == "test-model" && model["author_type"].asString() == "agent",
               "who made it: " + model.dump());
        EXPECT(model["notes_added"].asInt() == 3 && model["notes_removed"].asInt() == 4, "notes added and removed: " + model.dump());
        EXPECT(model["reason"].asString() == "bass idea" && model["operation"].asString() == "agent_patch" && model["parents"].size() == 1, "how it was made");
        EXPECT(e["steps"].asArray()[1]["notes_added"].asInt() == 4 && e["steps"].asArray()[1]["author_type"].asString() == "user", "the edit by hand");
    }
    EXPECT(e["phrase"]["track_name"].asString() == "Bass" && e["phrase"]["notes"].asInt() == 11, "the phrase: " + e["phrase"].dump());
    EXPECT(e["references"]["status"].asString() == "none_declared" && !e["references"]["note"].asString().empty(), "no reference is declared, and that is said");
    EXPECT(e["history"]["status"].asString() == "closed", "the history is complete");
    EXPECT(song.versions() == versions && song.events() == events, "asking stores nothing");
    r = song.studio({"song", "lineage", "--track", bass, "--bars", "5-7", "--revision", byHand});
    EXPECT(steps(r.result()) == Ids({first, byHand}), "an older version ends at itself: " + r.text());

    song.save(withReference(song.notes()), "declared");
    r = song.studio({"song", "lineage", "--track", bass, "--bars", "5-7"});
    EXPECT(r.result()["references"]["status"].asString() == "declared" && r.result()["references"]["declared"].size() == 1 &&
               r.result()["references"]["declared"].asArray()[0]["licence"].asString() == "CC BY 4.0",
           "the declared reference is listed: " + r.text());
    // Emptied now, but the steps are still there.
    const std::string emptied = song.edit("no bass in bar 5", [](Composition& c) { std::erase_if(c.tracks[0].notes, [&](const Note& n) { return inBar(c, n, 5); }); });
    r = song.studio({"song", "lineage", "--track", bass, "--bars", "5-5"});
    EXPECT(r.result()["phrase"]["notes"].asInt() == 0 && steps(r.result()) == Ids({first, byHand, emptied}), "an empty phrase keeps its history: " + r.text());

    const auto refused = [&](const std::string& track, const std::string& bars, const std::string& code) {
        const Answer a = song.studio({"song", "lineage", "--track", track, "--bars", bars});
        EXPECT(a.code == 2 && a.error() == code, code + " expected: " + a.text());
    };
    refused("999", "1-2", "studio.usage.track");
    refused("bass", "1-2", "studio.usage.track");
    refused(bass, "7-90", "studio.usage.bars");
    refused(bass, "five", "studio.usage.bars");
}

void lineageExport(const fs::path& dir) {
    Song song(twoParts());
    const std::string bass = std::to_string(song.notes().tracks[0].id);
    song.edit("bar 5", [](Composition& c) { raise(c, 0, 5); });
    const std::string name = "song.phrase_lineage.json";
    const std::string record = song.studio({"song", "lineage", "--track", bass, "--bars", "5-6"}).result().dump(1) + "\n";
    for (const std::string format : {"mid", "musicxml", "package"}) {
        const fs::path with = freshFolder(dir / format / "with"), without = freshFolder(dir / format / "without"), again = freshFolder(dir / format / "again");
        const auto run = [&](const fs::path& to, bool phrase, bool dry = false) {
            std::vector<std::string> args{"export", "--format", format, "--out", to.generic_string()};
            if (phrase) args.insert(args.end(), {"--phrase", bass + ":5-6"});
            if (dry) args.push_back("--dry-run");
            return song.studio(args);
        };
        const auto manifest = [](const fs::path& folder) {
            for (const auto& f : fs::directory_iterator(folder))
                if (f.path().filename().string().find("manifest") != std::string::npos) return readFile(f.path());
            return std::string();
        };
        Answer r = run(with, true, true);
        EXPECT(r.code == 0 && fs::is_empty(with) && r.out.find(name) != std::string::npos, "a dry run lists the file: " + r.text());
        r = run(with, true);
        EXPECT(r.code == 0 && readFile(with / name) == record, format + ": the record is the one the command prints: " + r.text());
        EXPECT(manifest(with).find(name) != std::string::npos, format + ": the manifest lists it");
        EXPECT(run(again, true).code == 0 && readFile(again / name) == record && manifest(again) == manifest(with), "the same export twice gives the same bytes");
        EXPECT(run(without, false).code == 0 && !fs::exists(without / name), "without the option there is no such file");
        EXPECT(!manifest(without).empty() && manifest(without).find("phrase") == std::string::npos, "and the manifest does not speak of it");
        for (const auto& f : fs::directory_iterator(without))
            if (f.path().filename().string().find("manifest") == std::string::npos)
                EXPECT(readFile(f.path()) == readFile(with / f.path().filename()), f.path().filename().string() + " is the same with and without the option");
        r = run(with, true);
        EXPECT(r.code != 0 && readFile(with / name) == record, "an existing file is not replaced: " + r.text());
    }
    const fs::path none = freshFolder(dir / "refused");
    const auto refused = [&](const std::string& format, const std::string& phrase, const std::string& code) {
        const Answer r = song.studio({"export", "--format", format, "--out", none.generic_string(), "--phrase", phrase});
        EXPECT(r.code == 2 && r.error() == code && fs::is_empty(none), format + " " + phrase + " is refused and nothing is written: " + r.text());
    };
    refused("mgproj", bass + ":5-6", "studio.usage.phrase");
    refused("mid", "5-6", "studio.usage.phrase");
    refused("mid", bass + ":x", "studio.usage.phrase");
    refused("mid", ":5-6", "studio.usage.phrase");
    refused("mid", "999:5-6", "studio.usage.track");
}

void history() {
    Song song(twoParts());
    const std::string first = song.head().revision.id.str();
    const std::string changed = song.edit("bar 5", [](Composition& c) { raise(c, 0, 5); });
    const auto step = [&](ws::ChangeKind kind, const std::string& target) {
        auto svc = song.service();
        const auto done = svc.restore("main", svc.snapshot("main").value().token.str(), target, kind, "step", ws::Actor::user());
        EXPECT(done.ok(), "the step is stored" + (done.ok() ? std::string() : ": " + done.error().message));
        return song.head().revision.id.str();
    };
    const std::string undone = step(ws::ChangeKind::Undo, first);
    const std::string redone = step(ws::ChangeKind::Redo, changed);
    const std::string restored = step(ws::ChangeKind::Restore, first);
    // Both sides add a track with the same number: the merge gives the draft's track a new one.
    {
        auto svc = song.service();
        (void)svc.createBranch("draft", ws::BranchKind::Draft, "main", ws::Actor::user());
    }
    const std::string drafted = song.edit("draft pad", [](Composition& c) { addTrack(c, "Pad", TrackRole::Pad); play(c, 2, 5, 6, 2, 60); }, "draft");
    song.edit("strings", [](Composition& c) { addTrack(c, "Strings", TrackRole::Strings); play(c, 2, 1, 2, 2, 65); });
    mergeDraft(song, true);

    const std::size_t versions = song.versions(), events = song.events();
    auto svc = song.service();
    const auto bass = ws::phraseLineage(svc, song.head(), song.notes().tracks[0].id, 5, 6).value();
    Ids ids;
    for (const auto& s : bass.steps) ids.push_back(s.revision);
    EXPECT(ids == Ids({first, changed, undone, redone, restored}), "undone, redone and restored versions stay in the history: " + ws::phraseLineageJson(bass).dump());
    EXPECT(bass.closed && bass.walked == static_cast<int>(versions), "every version that leads here was read: " + std::to_string(bass.walked) + " of " + std::to_string(versions));
    const Composition now = song.notes();
    const auto pad = std::find_if(now.tracks.begin(), now.tracks.end(), [](const Track& t) { return t.name == "Pad"; });
    EXPECT(pad != now.tracks.end() && pad->id != song.notes("draft").tracks[2].id, "the merge gave the pad another number");
    if (pad != now.tracks.end()) {
        const Answer r = song.studio({"song", "lineage", "--track", std::to_string(pad->id), "--bars", "5-6"});
        EXPECT(steps(r.result()) == Ids({drafted}), "a renumbered track leads back to the draft: " + r.text());
    }
    EXPECT(song.versions() == versions && song.events() == events, "asking changes no version");

    // A version whose notes cannot be read any more: the record is open there and does not claim more than it saw.
    Song broken(twoParts());
    const std::string lost = broken.edit("bar 5", [](Composition& c) { raise(c, 0, 5); });
    const std::string lostNotes = broken.head().revision.scoreHash;
    broken.edit("the lead", [](Composition& c) { raise(c, 1, 5); });
    EXPECT(broken.store->corruptBlobForTest(lostNotes, "damaged"), "the version is damaged");
    const Answer r = broken.studio({"song", "lineage", "--track", std::to_string(broken.notes().tracks[0].id), "--bars", "5-6"});
    EXPECT(r.code == 0 && r.result()["history"]["status"].asString() == "open" && r.result()["history"]["open_at"].asString() == lost &&
               !r.result()["history"]["problem"].asString().empty() && r.result()["history"]["walked"].asInt() == 1 && r.result()["steps"].size() == 0,
           "an unreadable version is an open end: " + r.text());
}

void lineageFalse() {
    Song song(twoParts());
    song.save(withReference(song.notes()), "declared");
    song.edit("bar 5", [](Composition& c) { raise(c, 0, 5); });
    song.edit("the lead", [](Composition& c) { raise(c, 1, 5); });
    auto svc = song.service();
    const auto good = ws::phraseLineage(svc, svc.snapshot("main").value(), song.notes().tracks[0].id, 5, 6).value();
    EXPECT(ws::verifyPhraseLineage(svc, good).ok() && good.steps.size() == 2, "the true record is accepted");
    if (failures) return;
    const auto rejected = [&](const char* what, const char* code, const std::string& names, const std::function<void(ws::PhraseLineage&)>& plant) {
        auto bad = good;
        plant(bad);
        const Status s = ws::verifyPhraseLineage(svc, bad);
        EXPECT(!s.ok() && s.error().code == code && s.error().message.find(names) != std::string::npos,
               std::string(what) + (s.ok() ? " was accepted" : ": " + s.error().code + " " + s.error().message));
    };
    const std::string step = good.steps[1].revision, shown = good.revision;
    rejected("a missing step", "lineage.step", step, [](auto& r) { r.steps.pop_back(); });
    rejected("an added step", "lineage.step", shown, [&](auto& r) {
        r.steps.push_back(r.steps[1]);
        r.steps[2].revision = shown;
    });
    rejected("an altered step", "lineage.step", step, [](auto& r) { r.steps[1].author = "someone else"; });
    rejected("a wrong count", "lineage.count", step, [](auto& r) { ++r.steps[1].notesAdded; });
    rejected("a missing reference", "lineage.references", shown, [](auto& r) { r.references.clear(); });
    rejected("a false closed: versions left out", "lineage.closed", "versions", [](auto& r) { --r.walked; });
    rejected("a false open", "lineage.closed", "", [](auto& r) { r.closed = false; });
    rejected("another phrase", "lineage.phrase", shown, [](auto& r) { ++r.notes; });
}

Ids rolesOf(const Json& record) {
    Ids out;
    for (const Json& r : record["authors"]["roles"].asArray()) out.push_back(r.asString());
    return out;
}

void roles(const fs::path& dir) {
    Song song(twoParts());
    const std::string bass = std::to_string(song.notes().tracks[0].id);
    {
        auto svc = song.service();
        (void)svc.createBranch("draft", ws::BranchKind::Draft, "main", ws::Actor::user());
    }
    // Three assistant versions on bars 3-4 of the bass: melody, arranger, melody again; then the person's own edit.
    for (const char* role : {"melody", "arranger", "melody"}) {
        Composition c = song.notes("draft");
        raise(c, 0, std::string(role) == "arranger" ? 4 : 3);
        auto svc = song.service();
        ws::ChangeRequest req{"draft", svc.snapshot("draft").value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::AgentPatch,
                              std::string(role) + " idea", "song", {}};
        const auto done = svc.commit(req, ws::Actor::agent(role));
        EXPECT(done.ok(), std::string("the ") + role + " version is stored" + (done.ok() ? std::string() : ": " + done.error().message));
    }
    song.edit("by hand", [](Composition& c) { raise(c, 0, 4); }, "draft");
    Answer r = song.studio({"song", "lineage", "--branch", "draft", "--track", bass, "--bars", "3-4"});
    const Json a = r.result()["authors"];
    EXPECT(r.code == 0 && rolesOf(r.result()) == Ids({"melody", "arranger"}), "every role once, in first-touch order: " + r.out);
    EXPECT(a["person"].asBool() && !a["import"].asBool() && !a["system"].asBool(), "a person changed it, no import: " + a.dump());
    // A phrase only the person changed: no roles.
    song.edit("bar 9 by hand", [](Composition& c) { raise(c, 0, 8); }, "draft");
    r = song.studio({"song", "lineage", "--branch", "draft", "--track", bass, "--bars", "8-8"});
    EXPECT(r.code == 0 && rolesOf(r.result()).empty() && r.result()["authors"]["person"].asBool(), "a person-only phrase names no role: " + r.out);
    // The record is checked: reversed roles are refused.
    auto svc = song.service();
    auto good = ws::phraseLineage(svc, svc.snapshot("draft").value(), song.notes("draft").tracks[0].id, 3, 4).value();
    EXPECT(ws::verifyPhraseLineage(svc, good).ok(), "the true record is accepted");
    auto bad = good;
    std::reverse(bad.authors.roles.begin(), bad.authors.roles.end());
    const Status s = ws::verifyPhraseLineage(svc, bad);
    EXPECT(!s.ok() && s.error().code == "lineage.roles", "reversed roles are refused: " + (s.ok() ? std::string("accepted") : s.error().code));
    auto noPerson = good;
    noPerson.authors.person = false;
    const Status hidden = ws::verifyPhraseLineage(svc, noPerson);
    EXPECT(!hidden.ok() && hidden.error().code == "lineage.roles", "a record that hides the person is refused");

    // Bar 10 was empty until a MIDI file brought its notes: the import is named, and no person and no role.
    Song brought(twoParts());
    Composition file = brought.notes();
    play(file, 0, 10, 10, 4, 40);
    const fs::path midi = freshFolder(dir) / "with bar 10.mid";
    {
        const auto bytes = midi::writeSmf(midi::compositionToSmf(file));
        std::ofstream os(midi, std::ios::binary);
        os.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    auto importing = brought.service();
    const auto imported = ws::reimportMidi(importing, midi.string(), "main", ws::Actor::user());
    EXPECT(imported.ok(), "the MIDI file is stored as the next version" + (imported.ok() ? std::string() : ": " + imported.error().message));
    const Composition after = brought.notes();
    const auto part = std::find_if(after.tracks.begin(), after.tracks.end(), [](const Track& t) { return t.name == "Bass"; });
    EXPECT(part != after.tracks.end(), "the bass is still there after the import");
    if (part == after.tracks.end()) return;
    r = brought.studio({"song", "lineage", "--track", std::to_string(part->id), "--bars", "10-10"});
    const Json i = r.result()["authors"];
    EXPECT(r.code == 0 && r.result()["steps"].size() == 1 && rolesOf(r.result()).empty() && i["import"].asBool() && !i["person"].asBool() && !i["system"].asBool(),
           "an imported phrase names the import only: " + r.out);

    // A version on the way back cannot be read: only what was read is named, and the record stays open.
    Song broken(twoParts());
    broken.edit("bar 5 by hand", [](Composition& c) { raise(c, 0, 5); });
    const std::string lostNotes = broken.head().revision.scoreHash;
    broken.edit("the lead", [](Composition& c) { raise(c, 1, 5); });
    {
        Composition c = broken.notes();
        raise(c, 0, 5);
        auto s2 = broken.service();
        (void)s2.createBranch("draft", ws::BranchKind::Draft, "main", ws::Actor::user());  // an assistant never writes to main
        ws::ChangeRequest req{"draft", s2.snapshot("draft").value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::AgentPatch, "melody idea", "song", {}};
        EXPECT(s2.commit(req, ws::Actor::agent("melody")).ok(), "the melody role's version is stored");
    }
    EXPECT(broken.store->corruptBlobForTest(lostNotes, "damaged"), "the version is damaged");
    r = broken.studio({"song", "lineage", "--branch", "draft", "--track", std::to_string(broken.notes("draft").tracks[0].id), "--bars", "5-5"});
    EXPECT(r.code == 0 && r.result()["history"]["status"].asString() == "open" && rolesOf(r.result()) == Ids({"melody"}) && !r.result()["authors"]["person"].asBool(),
           "an open record names only what was read: " + r.out);
}

}  // namespace

MG_TEST_MAIN_ARGS(song_lineage_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "lineage") lineage();
        else if (mode == "lineage_export" && argc == 3) lineageExport(argv[2]);
        else if (mode == "history") history();
        else if (mode == "lineage_false") lineageFalse();
        else if (mode == "roles" && argc == 3) roles(argv[2]);  // MG-1628
        else {
            std::printf("usage: song_lineage_check lineage|lineage_export DIR|history|lineage_false|roles DIR\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("song_lineage_check", mode);
}
