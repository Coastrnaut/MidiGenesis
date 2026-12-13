// MG-1392: a MIDI file that was edited in another program comes back as a new version of its song (CTest
// ws.import.daw_reimport_provenance). Checked: the file name and SHA-256 in the version's record, the author "import",
// the version before it unchanged and reachable, undo, and every refusal (locked song, unchanged file, no MIDI file),
// each with nothing stored. Links only mg_core. The edits are made here; no DAW took part.
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/provenance_badges.h"
#include "midigenesis/workspace/midi_reimport.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
namespace fs = std::filesystem;
using namespace mg::ws;

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

mg::Composition song() {
    mg::Composition c;
    c.title = "Round trip";
    c.timeMap.setTempo(0, 100);
    c.sections.push_back({"a", "verse", 0, 2, 0.5, 0.5, false});
    mg::ChordEvent chord;
    chord.duration = 1920;
    chord.symbol = "C";
    chord.roman = "I";
    chord.pitchClasses = {0, 4, 7};
    c.chords.push_back(chord);
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Keys" : "Bass";
        t.role = k == 0 ? mg::TrackRole::Piano : mg::TrackRole::Bass;
        t.channel = k;
        t.program = k == 0 ? 4 : 33;
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 400;
            n.pitch = (k == 0 ? 60 : 36) + i;
            n.velocity = 80;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

bool writeSong(const fs::path& p, const mg::Composition& c) {
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

// Stores `change` applied to the head of main as the person.
bool storeEdit(WorkspaceService& svc, const std::function<void(RevisionEnvelope&)>& change, ChangeKind kind) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return false;
    ChangeRequest q;
    q.branch = "main";
    q.baseToken = head->token.str();
    q.proposed = head->envelope;
    change(q.proposed);
    q.proposed.locks = mg::orch::lockSummaryOf(q.proposed.score);
    q.kind = kind;
    q.reason = "test edit";
    const auto r = svc.commit(q, Actor::user());
    if (!r.ok()) std::fprintf(stderr, "edit: %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    return r.ok();
}

std::size_t versions(WorkspaceService& svc) {
    const auto h = svc.history("main", kMaxHistoryLimit);
    return h.ok() ? h->size() : 0;
}
}  // namespace

MG_TEST_MAIN(workspace_midi_reimport_check) {
    const mgtest::ScopedTempDir temp("mg-reimport-");
    CHECK(temp.ok());
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Round trip");
    CHECK(svc.ok());
    CHECK(storeEdit(svc.value(), [](RevisionEnvelope& e) { e.score = song(); }, ChangeKind::ManualEdit));
    CHECK(storeEdit(svc.value(),
                    [](RevisionEnvelope& e) {
                        mg::orch::IntentConstraint calm;
                        calm.id = "calm";
                        calm.value = "keep the dynamics calm";
                        e.constraints = {calm};
                    },
                    ChangeKind::Constraints));
    const auto before = svc->snapshot("main");
    CHECK(before.ok());
    const std::string beforeText = mg::projectText(before->envelope.score);
    CHECK(versions(svc.value()) == 3);

    // The song's own export holds nothing new: no version is stored.
    const fs::path same = temp.path() / "same.mid";
    CHECK(writeSong(same, before->envelope.score));
    CHECK(CODE(reimportMidi(svc.value(), mg::pathToUtf8(same), "main", Actor::user()), "ws.reimport.unchanged"));
    CHECK(versions(svc.value()) == 3);

    // The edit: one note moved up, one note added, the tempo changed.
    mg::Composition edited = before->envelope.score;
    edited.title = "Name given by the other program";
    edited.tracks[0].notes[2].pitch += 5;
    mg::Note extra = edited.tracks[1].notes.back();
    extra.id = edited.allocateId();
    extra.pitch += 12;
    edited.tracks[1].notes.push_back(extra);
    edited.timeMap.setTempo(0, 110);
    const fs::path file = temp.path() / "from-the-daw.mid";
    CHECK(writeSong(file, edited));
    const std::string bytes = readAll(file);
    const std::string sha = mg::sha256Hex(bytes);

    auto r = reimportMidi(svc.value(), mg::pathToUtf8(file), "main", Actor::user());
    if (!r.ok()) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    CHECK(r->source.fileName == "from-the-daw.mid");
    CHECK(r->source.sourceSha256 == sha);
    CHECK(r->previous == before->revision.id);
    CHECK(r->previousSequence == before->revision.sequence);
    CHECK(readAll(file) == bytes);  // the file is only read
    CHECK(r->leftOutTracks.empty());

    const auto after = svc->snapshot("main");
    CHECK(after.ok());
    CHECK(after->revision.id == r->commit.revision);
    CHECK(after->revision.sequence == before->revision.sequence + 1);
    CHECK(after->revision.author == "import");
    CHECK(after->revision.reason == "import midi from-the-daw.mid");
    CHECK(after->revision.scope.find("from-the-daw.mid") != std::string::npos);
    CHECK(after->revision.scope.find("sha256=" + sha) != std::string::npos);
    CHECK(after->revision.scope.find('/') == std::string::npos && after->revision.scope.find('\\') == std::string::npos);
    CHECK(after->revision.parents.size() == 1 && after->revision.parents.front() == before->revision.id);
    CHECK(after->envelope.score.title == "Round trip");  // the song keeps its own title
    CHECK(after->envelope.constraints == before->envelope.constraints && after->envelope.constraints.size() == 1);
    CHECK(after->envelope.score.tracks.size() == 2);
    // The marker came back as a section: label and place. Chord names did not come back.
    CHECK(after->envelope.score.sections.size() == 1 && after->envelope.score.sections[0].label == "a");
    CHECK(after->envelope.score.sections[0].startBar == 0 && after->envelope.score.chords.empty());
    CHECK(after->envelope.score.tracks[1].notes.size() == 9);
    CHECK(sameMidiMusic(after->envelope.score, mg::ws::readLegacy(mg::pathToUtf8(file), LegacyFormat::Midi)->envelope.score));

    // The record reads back as a person's import, in the version details and in the author badge.
    const auto meta = svc->revisionMetadata(after->revision.id.str());
    CHECK(meta.ok());
    CHECK(meta->author == "import" && meta->authorType == ActorKind::User && meta->operation == "manual_edit");
    CHECK(mg::orch::badgeForRevisionAuthor("import").kind == mg::orch::AuthorKind::Person);

    // The version before is reachable and unchanged, by its id and by undo.
    const auto old = svc->snapshotAt(before->revision.id.str());
    CHECK(old.ok());
    CHECK(mg::projectText(old->envelope.score) == beforeText);
    CHECK(old->revision.author == "user");
    auto undone = svc->restore("main", after->token.str(), before->revision.id.str(), ChangeKind::Undo, "undo the import", Actor::user());
    CHECK(undone.ok());
    CHECK(mg::projectText(svc->snapshot("main")->envelope.score) == beforeText);
    CHECK(svc->snapshotAt(after->revision.id.str()).ok());  // and the imported version stays too
    const auto report = svc->verifyGraph(true);
    CHECK(report.ok());

    // A file without one of the tracks, as --exclude-muted writes it: the missing track is named, and the version before
    // keeps it. A track that only has a new name is not missing.
    mg::Composition fewer = before->envelope.score;
    fewer.tracks.erase(fewer.tracks.begin());
    const fs::path part = temp.path() / "without-keys.mid";
    CHECK(writeSong(part, fewer));
    const auto partial = reimportMidi(svc.value(), mg::pathToUtf8(part), "main", Actor::user());
    CHECK(partial.ok() && partial->leftOutTracks == std::vector<std::string>{"Keys"});
    CHECK(svc->snapshot("main")->envelope.score.tracks.size() == 1);
    CHECK(svc->snapshotAt(partial->previous.str())->envelope.score.tracks.size() == 2);
    mg::Composition renamed = before->envelope.score;
    renamed.tracks[0].name = "Piano from the other program";
    const fs::path named = temp.path() / "renamed.mid";
    CHECK(writeSong(named, renamed));
    const auto back = reimportMidi(svc.value(), mg::pathToUtf8(named), "main", Actor::user());
    CHECK(back.ok() && back->leftOutTracks.empty());
    const auto head = svc->snapshot("main");
    CHECK(head.ok() && svc->restore("main", head->token.str(), before->revision.id.str(), ChangeKind::Restore, "back to the first song", Actor::user()).ok());

    // Refusals store nothing: no MIDI file, a missing file, an unknown branch.
    const std::size_t count = versions(svc.value());
    const fs::path text = temp.path() / "notes.mid";
    std::ofstream(text, std::ios::binary) << "this is no MIDI file";
    CHECK(CODE(reimportMidi(svc.value(), mg::pathToUtf8(text), "main", Actor::user()), "ws.import.read"));
    CHECK(CODE(reimportMidi(svc.value(), mg::pathToUtf8(temp.path() / "missing.mid"), "main", Actor::user()), "ws.import.read"));
    CHECK(CODE(reimportMidi(svc.value(), mg::pathToUtf8(file), "no-such-branch", Actor::user()), "ws.service.branch"));
    CHECK(versions(svc.value()) == count);

    // Any lock refuses the import: a track, one note, a chord, a section, a region.
    const std::function<void(mg::Composition&, bool)> locks[] = {
        [](mg::Composition& c, bool on) { c.tracks[0].locked = on; },
        [](mg::Composition& c, bool on) { c.tracks[1].notes[0].locked = on; },
        [](mg::Composition& c, bool on) { c.chords[0].locked = on; },
        [](mg::Composition& c, bool on) { c.sections[0].locked = on; },
        [](mg::Composition& c, bool on) {
            mg::RegionLock l;
            l.id = "rl1";
            l.end = 960;
            l.reason = "keep the opening";
            (void)mg::setRegionLocks(c, on ? std::vector<mg::RegionLock>{l} : std::vector<mg::RegionLock>{});
        },
    };
    for (const auto& lock : locks) {
        CHECK(storeEdit(svc.value(), [&](RevisionEnvelope& e) { lock(e.score, true); }, ChangeKind::LockChange));
        const std::size_t n = versions(svc.value());
        CHECK(CODE(reimportMidi(svc.value(), mg::pathToUtf8(file), "main", Actor::user()), "ws.reimport.locked"));
        CHECK(versions(svc.value()) == n);
        CHECK(storeEdit(svc.value(), [&](RevisionEnvelope& e) { lock(e.score, false); }, ChangeKind::LockChange));
    }

    // A song made from a plan: the import detaches the plan, with the reason, and keeps it for reference.
    const fs::path plan = temp.path() / "plan.mgl";
    std::ofstream(plan, std::ios::binary) << mg::mgl::modelExamples().front().text;
    const auto planned = readLegacy(mg::pathToUtf8(plan), LegacyFormat::Mgl);
    CHECK(planned.ok());
    MemoryWorkspaceStore planStore;
    auto planSvc = WorkspaceService::create(planStore, "From a plan");
    CHECK(planSvc.ok());
    CHECK(importLegacy(planSvc.value(), planned.value(), std::nullopt, Actor::user()).ok());
    CHECK(planSvc->snapshot("main")->envelope.planState == PlanState::Attached);
    CHECK(reimportMidi(planSvc.value(), mg::pathToUtf8(file), "main", Actor::user()).ok());
    const auto detached = planSvc->snapshot("main");
    CHECK(detached.ok() && detached->envelope.planState == PlanState::Detached && detached->envelope.plan.has_value());
    CHECK(detached->envelope.detachReason == "import midi from-the-daw.mid");
    std::printf("workspace_midi_reimport_check: OK\n");
    return 0;
}
