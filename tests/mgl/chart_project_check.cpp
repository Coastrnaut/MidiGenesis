// MG-3573: an MG Chart as a workspace song: import, byte-preserving placement edits, reopen, re-export, undo, and the
// AI-written notes protection (owner 2026-12-13 23:30). Written and compiled; run deferred to the one full test run
// (BUILD-1000). Argument: the fixture folder (tests/fixtures/chart). Memory store only; no files written.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
namespace cp = mg::ws::chartproj;

#define PJ_CHECK(x) do { if (!(x)) { std::printf("chart_project_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

using Key = std::tuple<std::string, int, int>;  // motif id, start, pitch
std::map<Key, std::pair<int, int>> notesOf(const Composition& c) {  // -> duration, velocity
    std::map<Key, std::pair<int, int>> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out[{n.motifId, static_cast<int>(n.start), n.pitch}] = {static_cast<int>(n.duration), n.velocity};
    return out;
}

std::string envHash(const ws::Snapshot& s) { return ws::encodeEnvelope(s.envelope).value().contentHash(); }

bool endsWith(const std::string& s, const std::string& tail) { return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0; }

}  // namespace

MG_TEST_MAIN_ARGS(chart_project_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("chart_project_check: FAIL no fixture folder\n");
        return 1;
    }
    const std::string text = slurp(std::string(argv[1]) + "/industrial-035.mgchart");
    const auto dialect = chart::Dialect::Industrial;
    const std::string writer = "claude-opus-5-5";
    ws::Actor person = ws::Actor::user();
    person.fileImport = true;

    // US1: import as a version
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Two-Second Fuse");
    PJ_CHECK(created.ok());
    auto svc = std::move(created).take();
    PJ_CHECK(cp::importChart(svc, "main", text, dialect, "", person).error().code == "chart.project.writer");
    {
        const auto before = svc.snapshot("main").value();
        auto bad = cp::importChart(svc, "main", "SONG \"T\"\nPAT d KIT\nN 1:1:C1,C#9:100\nSECTION A bars=1\n1 d\nEND OF SONG\n", dialect, writer, person);
        PJ_CHECK(!bad.ok() && bad.error().code == "chart.expand.unknown_drum_pitch");
        PJ_CHECK(svc.snapshot("main").value().token.str() == before.token.str());
    }
    PJ_CHECK(cp::importChart(svc, "main", text, dialect, writer, person).ok());
    auto base = svc.snapshot("main").value();
    const std::string baseHash = envHash(base);
    PJ_CHECK(base.envelope.score.tracks.size() == 26);
    PJ_CHECK(cp::chartSourceOf(base.envelope.score).value() == text);
    PJ_CHECK(base.envelope.score.metadata.at(cp::kSourceShaKey) == sha256Hex(text));
    PJ_CHECK(base.envelope.score.metadata.at(cp::kWriterKey) == writer);
    for (const auto& t : base.envelope.score.tracks)
        for (const auto& n : t.notes) PJ_CHECK(n.motifId.rfind("chart:", 0) == 0);
    {
        auto reopened = ws::WorkspaceService::open(store);
        PJ_CHECK(reopened.ok());
        PJ_CHECK(envHash(reopened.value().snapshot("main").value()) == baseHash);
    }

    // US2: a placement whose pattern is used more than once
    const auto doc = chart::readChart(text, dialect);
    std::map<std::string, int> usesOf;
    for (const auto& s : doc.sections)
        for (const auto& u : s.uses) ++usesOf[u.pattern];
    std::string useId;
    for (const auto& s : doc.sections)
        for (const auto& u : s.uses)
            if (useId.empty() && usesOf[u.pattern] >= 2 && !doc.pattern(u.pattern)->events.empty() && u.vel == 0) useId = u.id;
    PJ_CHECK(!useId.empty());
    PJ_CHECK(cp::setPlacementOption(text, dialect, "s99.l1.p1", "vel", 5).error().code == "chart.project.no_occurrence");
    PJ_CHECK(cp::setPlacementOption(text, dialect, useId, "len", 5).error().code == "chart.project.option");
    auto edited = cp::setPlacementOption(text, dialect, useId, "vel", -15);
    PJ_CHECK(edited.ok());
    {  // only the placement's bytes changed: common prefix and suffix cover all but the inserted " vel=-15"
        const std::string& e = edited.value();
        std::size_t pre = 0;
        while (pre < text.size() && pre < e.size() && text[pre] == e[pre]) ++pre;
        std::size_t suf = 0;
        while (suf < text.size() - pre && suf < e.size() - pre && text[text.size() - 1 - suf] == e[e.size() - 1 - suf]) ++suf;
        PJ_CHECK(pre + suf == text.size());
        PJ_CHECK(e.substr(pre, e.size() - text.size()) == " vel=-15");
    }
    PJ_CHECK(cp::commitChartEdit(svc, "main", edited.value(), ws::Actor::user()).ok());
    auto after = svc.snapshot("main").value();
    {
        const auto a = notesOf(base.envelope.score), b = notesOf(after.envelope.score);
        PJ_CHECK(a.size() == b.size());
        bool louder = false;
        for (const auto& [k, v] : a) {
            auto it = b.find(k);
            PJ_CHECK(it != b.end() && it->second.first == v.first);
            const std::string& motif = std::get<0>(k);
            if (endsWith(motif, "@" + useId)) louder = louder || it->second.second != v.second;
            else if (motif != "chart:derived") PJ_CHECK(it->second.second == v.second);
        }
        PJ_CHECK(louder);
    }
    {  // reopen and re-export: the saved text rebuilds to the same file
        auto reopened = ws::WorkspaceService::open(store);
        PJ_CHECK(reopened.ok());
        const auto head = reopened.value().snapshot("main").value();
        PJ_CHECK(cp::chartSourceOf(head.envelope.score).value() == edited.value());
        auto rebuilt = chart::compileChart(edited.value(), dialect);
        PJ_CHECK(rebuilt.ok() && !rebuilt.value().smf.empty());
        PJ_CHECK(envHash(head) == envHash(after));
    }
    // the private copy: music unchanged, one new definition, one renamed placement word
    auto copy = cp::copyPatternForPlacement(text, dialect, useId);
    PJ_CHECK(copy.ok() && copy.value().text.size() > text.size());
    {
        auto x = chart::compileChart(text, dialect), y = chart::compileChart(copy.value().text, dialect);
        PJ_CHECK(x.ok() && y.ok() && x.value().smf == y.value().smf);
        PJ_CHECK(y.value().doc.pattern(copy.value().name) != nullptr && y.value().doc.problems.size() == x.value().doc.problems.size());
    }
    // undo restores the import's hash
    {
        auto st = svc.undoState("main");
        PJ_CHECK(st.ok() && st.value().canUndo());
        auto head = svc.snapshot("main").value();
        PJ_CHECK(svc.restore("main", head.token.str(), st.value().undoTarget->str(), ws::ChangeKind::Undo, "undo", ws::Actor::user()).ok());
        PJ_CHECK(envHash(svc.snapshot("main").value()) == baseHash);
    }

    // US3: AI-written notes protection
    auto head = svc.snapshot("main").value();
    ws::RevisionEnvelope engine = head.envelope;
    for (auto& t : engine.score.tracks)
        if (!t.notes.empty()) {
            t.notes.front().velocity = t.notes.front().velocity > 60 ? 40 : 90;  // an engine rewrite of one AI note
            break;
        }
    ws::ChangeRequest seeded{"main", head.token.str(), engine, ws::ChangeKind::ManualEdit, "seeded engine revision", "song", {}};
    auto refused = svc.commit(seeded, ws::Actor::cli());
    PJ_CHECK(!refused.ok() && refused.error().code == cp::kProtectedCode);
    PJ_CHECK(refused.error().message.find("1 AI-written note") != std::string::npos);
    PJ_CHECK(envHash(svc.snapshot("main").value()) == baseHash);
    {  // an agent on a draft branch is refused the same way
        PJ_CHECK(svc.createBranch("ai-draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        auto d = svc.snapshot("ai-draft").value();
        ws::ChangeRequest patch{"ai-draft", d.token.str(), engine, ws::ChangeKind::AgentPatch, "refine", "song", {}};
        auto r = svc.commit(patch, ws::Actor::agent("arranger"));
        PJ_CHECK(!r.ok() && r.error().code == cp::kProtectedCode);
    }
    {  // the same change accepted by the person as a proposal is stored
        ws::ChangeRequest approval{"main", head.token.str(), engine, ws::ChangeKind::Approval, "accepted engine proposal", "song", {}};
        approval.decision = ws::DecisionInput{ws::DecisionKind::Approve, std::nullopt, "the person accepted it"};
        PJ_CHECK(svc.commit(approval, ws::Actor::user()).ok());
    }
    {  // two-step bypass (M2): stripping the writer provenance with the notes unchanged is itself refused
        auto h = svc.snapshot("main").value();
        ws::RevisionEnvelope stripped = h.envelope;
        stripped.score.metadata.erase(cp::kWriterKey);
        ws::ChangeRequest strip{"main", h.token.str(), stripped, ws::ChangeKind::ManualEdit, "drop the writer", "song", {}};
        auto r = svc.commit(strip, ws::Actor::cli());
        PJ_CHECK(!r.ok() && r.error().code == cp::kProtectedCode);
        PJ_CHECK(r.error().message.find(cp::kWriterKey) != std::string::npos);
        ws::RevisionEnvelope renamed = h.envelope;
        renamed.score.metadata[cp::kWriterKey] = "some engine";
        ws::ChangeRequest rename{"main", h.token.str(), renamed, ws::ChangeKind::ManualEdit, "change the writer", "song", {}};
        PJ_CHECK(svc.commit(rename, ws::Actor::cli()).error().code == cp::kProtectedCode);
        PJ_CHECK(envHash(svc.snapshot("main").value()) == envHash(h));  // so the second step never meets an unprotected song
    }
    {  // a note moved to another track with the same content is altered (L1)
        auto h = svc.snapshot("main").value();
        ws::RevisionEnvelope moved = h.envelope;
        std::size_t from = moved.score.tracks.size(), to = moved.score.tracks.size();
        for (std::size_t i = 0; i < moved.score.tracks.size(); ++i) {
            if (from == moved.score.tracks.size() && !moved.score.tracks[i].notes.empty()) from = i;
            else if (to == moved.score.tracks.size() && from != i) to = i;
        }
        PJ_CHECK(from < moved.score.tracks.size() && to < moved.score.tracks.size());
        Note n = moved.score.tracks[from].notes.front();
        moved.score.tracks[from].notes.erase(moved.score.tracks[from].notes.begin());
        moved.score.tracks[to].notes.push_back(n);
        moved.score.tracks[to].sortEvents();
        ws::ChangeRequest move{"main", h.token.str(), moved, ws::ChangeKind::ManualEdit, "move a note", "song", {}};
        auto r = svc.commit(move, ws::Actor::cli());
        PJ_CHECK(!r.ok() && r.error().code == cp::kProtectedCode);
    }
    {  // a change that leaves every AI note alone is never refused
        auto h = svc.snapshot("main").value();
        ws::RevisionEnvelope more = h.envelope;
        Track extra;
        extra.id = more.score.allocateId();
        extra.name = "99 Engine pad";
        extra.channel = 15;
        more.score.tracks.push_back(extra);
        auto env = ws::envelopeFromScore(more.score);
        PJ_CHECK(env.ok());
        ws::ChangeRequest add{"main", h.token.str(), env.value(), ws::ChangeKind::ManualEdit, "engine adds a track", "song", {}};
        PJ_CHECK(svc.commit(add, ws::Actor::cli()).ok());
    }

    // MG-4447: the person's run marks its own draft line when it makes it; the run's writer may store its first song there
    // over the AI notes copied from the open song, and nowhere else (the owner's rule of 2026-12-13 holds on every other line).
    {
        const auto codeOf = [](const auto& r) { return r.ok() ? std::string("ok") : r.error().code; };
        auto runSong = cp::chartEnvelope(text, dialect, "claude-run");     // the AI's whole new song (another writer)
        auto laterSong = cp::chartEnvelope(text, dialect, "claude-later");  // a later change over the run's song
        PJ_CHECK(runSong.ok() && laterSong.ok());
        const std::string mainBefore = envHash(svc.snapshot("main").value());
        const auto patchOf = [&](ws::WorkspaceService& on, const std::string& line, const ws::RevisionEnvelope& env, std::optional<std::string> run) {
            ws::ChangeRequest r{line, on.snapshot(line).value().token.str(), env, ws::ChangeKind::AgentPatch, "the run's song", "song", {}};
            r.ownRun = std::move(run);
            return r;
        };
        const ws::Actor writerAgent = ws::Actor::agent("writer");
        // (e) only the person in an interactive program makes a marked line; a script, an agent or a file import does not
        PJ_CHECK(codeOf(svc.createRunBranch("brief/run_cli", "main", "run_cli", ws::Actor::cli())) == "ws.service.not_permitted");
        PJ_CHECK(codeOf(svc.createRunBranch("brief/run_agent", "main", "run_agent", writerAgent)) == "ws.service.not_permitted");
        PJ_CHECK(codeOf(svc.createRunBranch("brief/run_import", "main", "run_import", person)) == "ws.service.not_permitted");
        PJ_CHECK(codeOf(svc.createRunBranch("brief/run_empty", "main", "", ws::Actor::user())) == "ws.service.own_run");
        PJ_CHECK(codeOf(svc.createRunBranch("brief/run_long", "main", std::string(65, 'r'), ws::Actor::user())) == "ws.service.own_run");
        for (const char* none : {"brief/run_cli", "brief/run_agent", "brief/run_import", "brief/run_empty", "brief/run_long"})
            PJ_CHECK(!svc.snapshot(none).ok());  // no line was made
        PJ_CHECK(svc.createRunBranch("brief/run_a", "main", "run_a", ws::Actor::user()).ok());
        PJ_CHECK(svc.createRunBranch("brief/run_b", "main", "run_b", ws::Actor::user()).ok());
        PJ_CHECK(svc.createBranch("brief/run_c", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());  // a draft without a mark
        // (c) a line without the mark, (d) another run's line, and no run named: refused as today
        PJ_CHECK(codeOf(svc.commit(patchOf(svc, "brief/run_c", runSong.value(), "run_c"), writerAgent)) == cp::kProtectedCode);
        PJ_CHECK(codeOf(svc.commit(patchOf(svc, "brief/run_b", runSong.value(), "run_a"), writerAgent)) == cp::kProtectedCode);
        PJ_CHECK(codeOf(svc.commit(patchOf(svc, "brief/run_a", runSong.value(), std::nullopt), writerAgent)) == cp::kProtectedCode);
        // (f) the run is named only by the run writer's agent patch
        {
            auto r = patchOf(svc, "brief/run_a", runSong.value(), "run_a");
            r.kind = ws::ChangeKind::ManualEdit;
            PJ_CHECK(codeOf(svc.commit(r, ws::Actor::user())) == "ws.service.own_run");
            PJ_CHECK(codeOf(svc.commit(r, ws::Actor::cli())) == "ws.service.own_run");
        }
        // (a) the run's first song on its own line: staging writes nothing, the store is accepted, the main line is unchanged
        {
            const std::string headBefore = envHash(svc.snapshot("brief/run_a").value());
            PJ_CHECK(svc.stage(patchOf(svc, "brief/run_a", runSong.value(), "run_a"), writerAgent).ok());
            PJ_CHECK(envHash(svc.snapshot("brief/run_a").value()) == headBefore);
            PJ_CHECK(svc.commit(patchOf(svc, "brief/run_a", runSong.value(), "run_a"), writerAgent).ok());
            PJ_CHECK(svc.snapshot("brief/run_a").value().envelope.score.metadata.at(cp::kWriterKey) == "claude-run");
            PJ_CHECK(envHash(svc.snapshot("main").value()) == mainBefore);
        }
        // (b) once the line holds the run's song, a later change over those AI notes is refused, even naming the run
        PJ_CHECK(codeOf(svc.commit(patchOf(svc, "brief/run_a", laterSong.value(), "run_a"), writerAgent)) == cp::kProtectedCode);
        PJ_CHECK(codeOf(svc.commit(patchOf(svc, "brief/run_a", laterSong.value(), "run_a"), ws::Actor::agent("arranger"))) == cp::kProtectedCode);
        // (g) the main line: a script's change over the AI notes is refused, and an agent never changes the main line
        {
            auto h = svc.snapshot("main").value();
            ws::ChangeRequest script{"main", h.token.str(), runSong.value(), ws::ChangeKind::ManualEdit, "script", "song", {}};
            PJ_CHECK(codeOf(svc.commit(script, ws::Actor::cli())) == cp::kProtectedCode);
            PJ_CHECK(codeOf(svc.commit(patchOf(svc, "main", runSong.value(), "run_a"), writerAgent)) == "ws.service.not_permitted");
            PJ_CHECK(envHash(svc.snapshot("main").value()) == mainBefore);
        }
        // (h) the mark is the song's own record: it holds after the song is opened again
        {
            auto reopened = ws::WorkspaceService::open(store);
            PJ_CHECK(reopened.ok());
            auto& again = reopened.value();
            PJ_CHECK(codeOf(again.commit(patchOf(again, "brief/run_c", runSong.value(), "run_c"), writerAgent)) == cp::kProtectedCode);
            PJ_CHECK(again.commit(patchOf(again, "brief/run_b", runSong.value(), "run_b"), writerAgent).ok());
            PJ_CHECK(envHash(again.snapshot("main").value()) == mainBefore);
        }
    }

    std::printf("chart_project_check: OK\n");
    return 0;
}
