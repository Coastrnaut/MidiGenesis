// MG-1452 (CAP-0133 part 2) core.candidate.reimport_against_origin: an edited MIDI file comes back as a candidate on a
// draft branch that starts at the version it was exported from (named, or read from the MG-510 export manifest), with
// counts per category, and no branch head moves. Every refusal stores nothing. Planted synthetic song; links only mg_core.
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
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/candidate_export.h"
#include "midigenesis/orchestration/reimport_candidate.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/legacy_import.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "expected %s, got ok\n", c); else if (res_.error().code != (c)) std::fprintf(stderr, "expected %s, got %s\n", c, res_.error().code.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
namespace fs = std::filesystem;
using namespace mg::ws;
using mg::orch::reimportAsCandidate;

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

mg::Composition song() {
    mg::Composition c;
    c.title = "Planted";
    c.timeMap.setTempo(0, 100);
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

// Every branch with its head, in store order: the record of "nothing moved".
std::vector<std::string> heads(WorkspaceService& svc) {
    std::vector<std::string> out;
    for (const auto& b : svc.branches().value()) out.push_back(b.name + "=" + (b.head ? b.head->str() : "-"));
    return out;
}
}  // namespace

MG_TEST_MAIN(reimport_candidate_check) {
    const mgtest::ScopedTempDir temp("mg-reimport-cand-");
    CHECK(temp.ok());
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Planted");
    CHECK(svc.ok());
    CHECK(storeEdit(svc.value(), [](RevisionEnvelope& e) { e.score = song(); }, ChangeKind::ManualEdit));
    const auto a = svc->snapshot("main");
    CHECK(a.ok());

    // Version A is exported with the MG-510 export (MIDI plus manifest).
    mg::orch::CandidateExportRequest ex;
    ex.version = a->revision.id.str();
    ex.expectedHash = a->revision.envelopeHash;
    ex.directory = mg::pathToUtf8(temp.path());
    ex.baseName = "take";
    ex.formats = {mg::orch::ExportFormat::Midi};
    const auto exported = mg::orch::exportCandidate(svc.value(), ex, UtcTime{});
    if (!exported.ok()) std::fprintf(stderr, "%s: %s\n", exported.error().code.c_str(), exported.error().message.c_str());
    CHECK(exported.ok());
    const fs::path file = temp.path() / "take.mid";
    CHECK(fs::exists(file) && fs::exists(temp.path() / "take.manifest.json"));

    // Main moves on to B after the export.
    CHECK(storeEdit(svc.value(), [](RevisionEnvelope& e) { e.score.tracks[0].notes[7].velocity = 99; }, ChangeKind::ManualEdit));
    const auto b = svc->snapshot("main");
    CHECK(b.ok() && b->revision.id != a->revision.id);

    // The unedited export holds A's music: refused, nothing stored.
    const auto start = heads(svc.value());
    CHECK(CODE(reimportAsCandidate(svc.value(), mg::pathToUtf8(file), std::nullopt, Actor::user()), "cand.reimport.unchanged"));
    CHECK(heads(svc.value()) == start);

    // The edit in another program: 2 notes added, 1 removed, 1 changed, 1 controller event, 1 tempo change.
    auto opened = readLegacy(mg::pathToUtf8(file), LegacyFormat::Midi);
    CHECK(opened.ok());
    mg::Composition edited = opened->envelope.score;
    mg::Note extra = edited.tracks[0].notes[0];
    extra.pitch = 90;
    edited.tracks[0].notes.push_back(extra);
    extra.start = 3840;
    edited.tracks[1].notes.push_back(extra);
    edited.tracks[1].notes.erase(edited.tracks[1].notes.begin() + 3);
    edited.tracks[0].notes[2].duration = 200;
    edited.tracks[1].controls.push_back(mg::ControlEvent{960, mg::ControlType::ControlChange, 64, 127});
    edited.timeMap.setTempo(1920, 120);
    CHECK(writeSong(file, edited));
    const std::string sha = mg::sha256Hex(readAll(file));

    // Against A named by the caller.
    auto named = reimportAsCandidate(svc.value(), mg::pathToUtf8(file), a->revision.id.str(), Actor::user());
    if (!named.ok()) std::fprintf(stderr, "%s: %s\n", named.error().code.c_str(), named.error().message.c_str());
    CHECK(named.ok());
    CHECK(named->origin == a->revision.id && !named->originFromManifest);
    CHECK(named->branch.name == "reimport/take" && named->branch.kind == BranchKind::Draft);
    const mg::orch::ReimportCounts want{2, 1, 1, 1, 0, 1};
    if (!(named->counts == want)) std::fprintf(stderr, "counts: %s\n", named->counts.text().c_str());
    CHECK(named->counts == want);
    CHECK(named->counts.text() == "notes +2 -1 ~1, controller events +1 -0, tempo changes 1");
    // The current version is not overwritten: main still ends at B; only the new draft was added.
    CHECK(svc->snapshot("main")->revision.id == b->revision.id);
    auto now = heads(svc.value());
    CHECK(now.size() == start.size() + 1);
    CHECK(std::vector<std::string>(now.begin(), now.begin() + static_cast<std::ptrdiff_t>(start.size())) == start);
    const auto cand = svc->snapshot("reimport/take");
    CHECK(cand.ok() && cand->revision.id == named->commit.revision);
    CHECK(cand->revision.parents.size() == 1 && cand->revision.parents.front() == a->revision.id);
    CHECK(cand->revision.author == "import");
    CHECK(cand->revision.scope.find("take.mid") != std::string::npos && cand->revision.scope.find("sha256=" + sha) != std::string::npos);
    CHECK(cand->revision.scope.find('/') == std::string::npos && cand->revision.scope.find('\\') == std::string::npos);
    CHECK(cand->envelope.score.title == "Planted");
    CHECK(cand->envelope.score.tracks[0].notes.size() == 9 && cand->envelope.score.tracks[1].notes.size() == 8);
    CHECK(named->source.fileName == "take.mid" && named->source.sourceSha256 == sha);

    // Against the version the manifest names: a second, separate candidate with a numbered branch.
    auto byManifest = reimportAsCandidate(svc.value(), mg::pathToUtf8(file), std::nullopt, Actor::user());
    CHECK(byManifest.ok());
    CHECK(byManifest->originFromManifest && byManifest->origin == a->revision.id);
    CHECK(byManifest->branch.name == "reimport/take-2");
    CHECK(byManifest->counts == want);
    CHECK(svc->snapshot("main")->revision.id == b->revision.id);
    CHECK(mg::orch::countReimportDiff(edited, edited) == mg::orch::ReimportCounts{});

    // Refusals store nothing.
    const auto settled = heads(svc.value());
    const fs::path loose = temp.path() / "loose.mid";  // no manifest beside it
    CHECK(writeSong(loose, edited));
    CHECK(CODE(reimportAsCandidate(svc.value(), mg::pathToUtf8(loose), std::nullopt, Actor::user()), "cand.reimport.origin"));
    CHECK(CODE(reimportAsCandidate(svc.value(), mg::pathToUtf8(loose), std::string("rev_unknown"), Actor::user()), "cand.reimport.origin"));
    {   // a manifest of another song gives no origin
        const fs::path other = temp.path() / "other.mid";
        CHECK(writeSong(other, edited));
        std::ofstream(temp.path() / "other.manifest.json", std::ios::binary)
            << "{\"workspace\":\"wsp_another\",\"revision\":\"" << a->revision.id.str() << "\"}";
        CHECK(!mg::orch::originFromManifest(mg::pathToUtf8(other), svc->info().id.str()));
        CHECK(CODE(reimportAsCandidate(svc.value(), mg::pathToUtf8(other), std::nullopt, Actor::user()), "cand.reimport.origin"));
    }
    const fs::path text = temp.path() / "notes.mid";
    std::ofstream(text, std::ios::binary) << "this is no MIDI file";
    CHECK(CODE(reimportAsCandidate(svc.value(), mg::pathToUtf8(text), a->revision.id.str(), Actor::user()), "ws.import.read"));
    CHECK(heads(svc.value()) == settled);
    // An origin with a lock: a MIDI file holds no locks.
    CHECK(storeEdit(svc.value(), [](RevisionEnvelope& e) { e.score.tracks[0].locked = true; }, ChangeKind::LockChange));
    const auto lockedHeads = heads(svc.value());
    CHECK(CODE(reimportAsCandidate(svc.value(), mg::pathToUtf8(file), std::string("main"), Actor::user()), "cand.reimport.locked"));
    CHECK(heads(svc.value()) == lockedHeads);

    // MG-4053 SC-003: a candidate read back into a song made from a plan leaves the plan detached, with the reason, and the
    // song holds no plan text that doesn't match its music.
    const fs::path plan = temp.path() / "plan.mgl";
    std::ofstream(plan, std::ios::binary) << mg::mgl::modelExamples().front().text;
    const auto planned = readLegacy(mg::pathToUtf8(plan), LegacyFormat::Mgl);
    CHECK(planned.ok());
    MemoryWorkspaceStore planStore;
    auto planSvc = WorkspaceService::create(planStore, "From a plan");
    CHECK(planSvc.ok());
    CHECK(importLegacy(planSvc.value(), planned.value(), std::nullopt, Actor::user()).ok());
    const auto made = planSvc->snapshot("main");
    CHECK(made.ok() && made->envelope.planState == PlanState::Attached);
    const auto fromPlan = reimportAsCandidate(planSvc.value(), mg::pathToUtf8(file), made->revision.id.str(), Actor::user());
    CHECK(fromPlan.ok());
    const auto read = planSvc->snapshot(fromPlan->branch.name);
    CHECK(read.ok() && read->envelope.planState == PlanState::Detached && read->envelope.plan.has_value());
    CHECK(read->envelope.detachReason.find("reimport midi take.mid") == 0);
    CHECK(read->envelope.score.metadata.count(mg::orch::wb::kPlanMetadataKey) == 0);
    CHECK(planSvc->snapshot("main")->envelope.planState == PlanState::Attached);  // the song itself keeps its plan

    std::printf("reimport_candidate_check: OK\n");
    return 0;
}
