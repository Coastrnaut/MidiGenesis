// MG-4146: an AI edit applied in the studio is recorded as the model's work (offscreen, the person's way). Every backend
// is a mock (the scripted ModelProvider behind the AI panel, captured chart repair replies, the MCP chart.patch tool
// called in process); nothing reaches a model or a network. One attached studio document per slot, its piano roll view,
// the AI panel, the candidate list and the studio CLI in process on the same workspace. Slots:
//   ac01 panelApplyNamesModel, listApplyNamesModel: Apply in the AI panel and in the candidate list stores the person's
//        approval naming the model; the roll marks the notes the edit changed as the model's.
//   ac02 createNamesModel, chartRepairAndMcpPatchNameUnknownModel: Create names the backend's model; a chart patch staged
//        over MCP and a `studio chart repair` candidate, applied in the candidate list, name unknown-model.
//   ac03 exportCarriesMark: `studio export --ai-provenance` of the AI-edited song carries the mark naming the model.
//   ac04 variantStaysUnmarked: an applied offline variant names no model, the roll marks nothing as the model's and the
//        export carries no mark.
//   ac06 newSongWindowNamesModel: "New song with AI" (the window's Create and Apply) stores the new song as the person's
//        approval naming the model: the roll marks every note as the model's and the export carries the mark.
//        factoryOpenNamesModel: Open in the "ask for N" view names the route and model the run was made with, through
//        the view, after the chosen model changes and after Claude Code is disconnected (mock route only).
//   ac05 oldApprovalsRead: approvals stored the old way (no provider) read as the model's, the person's and unknown from
//        the kept candidate their reason names; the stored records are the same before and after.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QPlainTextEdit>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "candidate_flow_panel.h"
#include "document.h"
#include "factory_ask_view.h"
#include "mainwindow.h"
#include "simple_compose_page.h"
#include "studio_shell.h"
#include "ai_verb_transport.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_core.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/workspace/approval_author.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace cp = mg::ws::chartproj;
namespace st = mg::studio;

namespace {
std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size()) s.replace(i, from.size(), to);
    return s;
}
std::string filled(const std::string& name, const v::VerbRequest& r, const std::string& removed) {
    std::string ctx = "BEGIN CONTEXT BEFORE\n";
    for (const auto& l : r.contextBefore) ctx += l + "\n";
    ctx += "END CONTEXT\nBEGIN CONTEXT AFTER\n";
    for (const auto& l : r.contextAfter) ctx += l + "\n";
    ctx += "END CONTEXT";
    std::string t = replaceAll(fixture("replies/" + name), "{{CONTEXT}}", ctx);
    t = replaceAll(t, "{{PLACEMENT}}", r.placements.front().substr(0, r.placements.front().find(' ')));
    return replaceAll(t, "{{REMOVED}}", removed);
}
std::shared_ptr<ModelProviderVerbTransport> mock(const std::string& reply) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = reply;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "call-mock-1";
    auto p = std::make_shared<ai::ScriptedModelProvider>("verbs-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
    return std::make_shared<ModelProviderVerbTransport>(p, QStringLiteral("Mock Claude Code"), 1024);
}

// The MG Chart song of the funk patch cases (tests/mgl/chart_patch_check.cpp).
std::string funkSong(const std::string& lead) {
    return "SONG \"Authorship\"\nTEMPO 100\nMETRE 4/4\nSWING 55\nSEED 7\n\nPAT keys CLAV\nN 1:0.4:E3:56 5:1:A3:80\n\nPAT lead TPT\n" + lead +
           "\n\nPAT kit KIT\nkick X... x... x... ....\n\nSECTION \"A\" bars=2\n1-2 keys, lead, kit\n\nEND OF SONG\n";
}
const std::string kLead = "M A4 4 B4 4 r 8";
const std::string kBadLead = "M A4 4 Z4 4 r 8";

bool sameNote(const Note& a, const Note& b) {
    return a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity;
}
std::map<StableId, Note> notesOf(const Composition& c) {
    std::map<StableId, Note> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out[n.id] = n;
    return out;
}

// One attached studio document (the song workspace in a temporary folder) with its piano roll view and editor.
// The studio CLI in process on the workspace attached to `doc` (a store opened on this thread).
int studioCli(StudioDocument& doc, std::vector<std::string> args, Json* env, std::string* text = nullptr) {
    auto opened = doc.workerStoreFactory()();
    if (!opened.ok()) return -1;
    std::shared_ptr<ws::WorkspaceStore> store(std::move(opened).take());
    st::Host h;
    h.program = "test_mg4146_ai_authorship";
    h.openProject = [store](const std::string&, bool, bool) -> Result<st::ProjectAccess> {
        st::ProjectAccess a;
        a.store = store;
        return a;
    };
    args.insert(args.begin(), "studio");
    for (const char* a : {"--project", "song", "--json"}) args.push_back(a);
    std::ostringstream out, err;
    std::istringstream in;
    const int rc = st::run(args, h, out, err, in);
    if (text) *text = out.str() + err.str();
    if (env) {
        auto j = Json::parse(out.str());
        *env = j.ok() ? j.value() : Json();
    }
    return rc;
}
Json exportMark(StudioDocument& doc, const QString& out) {
    QDir().mkpath(out);
    Json env;
    std::string text;
    const int rc = studioCli(doc, {"export", "--format", "mid", "--out", out.toStdString(), "--ai-provenance"}, &env, &text);
    if (rc != 0) qWarning() << "export" << rc << text.substr(0, 600).c_str();
    return rc == 0 ? env["result"]["ai_provenance"] : Json();
}

struct DocSong {
    QTemporaryDir dir;
    StudioDocument doc;
    LayeredRollWidget view;
    std::unique_ptr<LayeredRollEditor> editor;
    bool ok = false;
    // chart: "" = an empty song; otherwise the chart text imported by the person (a file import).
    explicit DocSong(const std::string& chart, chart::Dialect dialect = chart::Dialect::Industrial) {
        if (!dir.isValid() || !doc.attachWorkspace(dir.filePath(QStringLiteral("song")), QStringLiteral("MG-4146")).ok()) return;
        if (!chart.empty()) {
            ws::Actor person = ws::Actor::user();
            person.fileImport = true;
            auto imp = cp::importChart(svc(), "main", chart, dialect, "claude-test", person);
            if (!imp.ok()) {
                qWarning() << "import" << imp.error().code.c_str() << imp.error().message.c_str();
                return;
            }
            if (!doc.followCommittedHead()) return;
        }
        editor = std::make_unique<LayeredRollEditor>(&doc, &view);
        ok = true;
    }
    ws::WorkspaceService& svc() { return *doc.workspaceService(); }
    ws::Snapshot head() { return svc().snapshot("main").value(); }
    Composition score() { return head().envelope.score; }
    ws::RevisionMetadata headMeta() { return svc().revisionMetadata(head().revision.id.str()).value(); }
    // What the studio does after another panel stored a version (StudioShell::followStoredSong), then the roll's marks.
    roll::NoteAuthorship marks() {
        (void)doc.followCommittedHead();
        return view.noteAuthorship();
    }
    // The studio CLI in process on this workspace (a store of the attached workspace opened on this thread).
    int cli(std::vector<std::string> args, Json* env, std::string* text = nullptr) {
        auto opened = doc.workerStoreFactory()();
        if (!opened.ok()) return -1;
        std::shared_ptr<ws::WorkspaceStore> store(std::move(opened).take());
        st::Host h;
        h.program = "test_mg4146_ai_authorship";
        h.openProject = [store](const std::string&, bool, bool) -> Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = store;
            return a;
        };
        args.insert(args.begin(), "studio");
        for (const char* a : {"--project", "song", "--json"}) args.push_back(a);
        std::ostringstream out, err;
        std::istringstream in;
        const int rc = st::run(args, h, out, err, in);
        if (text) *text = out.str() + err.str();
        if (env) {
            auto j = Json::parse(out.str());
            *env = j.ok() ? j.value() : Json();
        }
        return rc;
    }
    Json revisionShow(const std::string& revision) {
        Json env;
        const int rc = cli({"revision", "show", "--revision", revision}, &env);
        return rc == 0 ? env["result"] : Json();
    }
    Json exportMid(const QString& out) {
        QDir().mkpath(out);
        Json env;
        std::string text;
        const int rc = cli({"export", "--format", "mid", "--out", out.toStdString(), "--ai-provenance"}, &env, &text);
        if (rc != 0) qWarning() << "export" << rc << text.substr(0, 600).c_str();
        return rc == 0 ? env["result"]["ai_provenance"] : Json();
    }
};

// The drums of the first chorus (bars 5-8) of the industrial fixture, as the host's selection.
v::VerbScope drums(DocSong& s) {
    const Composition c = s.score();
    v::VerbScope sc;
    sc.occurrenceId = "s2";
    sc.lanes = {"KICK", "SNARE", "HATS"};
    sc.begin = c.timeMap.barToTick(4);
    sc.end = c.timeMap.barToTick(8);
    return sc;
}
// The request the panel will build and the reply with the echoed blocks filled (as tests/gui/test_ai_verbs_gui.cpp).
std::string sectionReply(DocSong& s) {
    const Composition base = s.score();
    auto head = s.head();
    v::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = v::Verb::SectionEdit;
    in.sentence = "make the drums half-time here";
    in.baseRevision = head.revision.id.str();
    in.baseToken = head.token.str();
    in.song = &base;
    in.scope = drums(s);
    const auto req = *v::buildVerbRequest(in).value().request;
    auto probe = v::checkVerbReply(req, &base, filled("section_valid.txt", req, "none"));
    std::string removed = "none";
    if (probe.ok() && !probe.value().removedEvents.empty()) {
        removed.clear();
        for (const auto& e : probe.value().removedEvents) removed += (removed.empty() ? "" : " ") + e;
    }
    return filled("section_valid.txt", req, removed);
}
// A section edit through the AI panel: the sentence, Prepare, Send, then Apply (the person's action).
bool applySectionEdit(DocSong& s) {
    AiVerbPanel panel(s.svc(), "main");
    panel.setTransport(mock(sectionReply(s)));
    panel.show();
    panel.setVerb(v::Verb::SectionEdit);
    panel.setSelection(drums(s));
    panel.setSentence("make the drums half-time here");
    if (!panel.prepare() || !panel.confirmSend()) return false;
    if (!QTest::qWaitFor([&] { return !panel.busy() && panel.preview()->applyEnabled(); }, 10000)) return false;
    if (!panel.keptCandidate()) return false;
    const bool applied = panel.applyResult();
    if (!applied) qWarning() << panel.statusText();
    return applied;
}

// A change of every note of one track (pitch + `semitones`) as a scoped proposal on the head.
edit::ScopedProposal trackProposal(DocSong& s, std::size_t track, int semitones, Composition* result = nullptr) {
    auto head = s.head();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[track].notes) n.pitch += semitones;
    edit::RegenScope sc;
    sc.tracks = {base.tracks[track].id};
    sc.begin = 0;
    sc.end = base.timeMap.barToTick(1000);
    if (result) *result = r;
    return edit::makeScopedProposal(base, head.token.str(), r, sc).value();
}
// Applies the candidate `id` through the candidate list panel: Apply shows the changes, the person confirms.
bool listApply(DocSong& s, const std::string& id) {
    CandidateFlowPanel panel(s.svc(), "main");
    for (int row = 0; row < panel.rowCount(); ++row)
        if (panel.idAt(row) == QString::fromStdString(id)) {
            panel.selectRow(row);
            if (!panel.requestApply()) return false;
            const bool ok = panel.confirmApply();
            if (!ok) qWarning() << panel.statusText();
            return ok;
        }
    qWarning() << "candidate not listed" << id.c_str();
    return false;
}

// Every note of `after` changed since `before` is marked `changed`, every other note `kept`.
bool marksFollow(const roll::NoteAuthorship& who, const Composition& before, const Composition& after, roll::NoteAuthor changed,
                 roll::NoteAuthor kept, int* changedCount = nullptr) {
    if (!who.known) return false;
    const auto b = notesOf(before);
    int n = 0;
    for (const auto& [id, note] : notesOf(after)) {
        const auto it = b.find(id);
        const bool same = it != b.end() && sameNote(it->second, note);
        if (!same) ++n;
        if (who.of(id) != (same ? kept : changed)) {
            qWarning() << "note" << id << "marked" << static_cast<int>(who.of(id)) << "expected" << static_cast<int>(same ? kept : changed);
            return false;
        }
    }
    if (changedCount) *changedCount = n;
    return true;
}

// An approval stored the way the studio stored applied candidates before MG-4146: the person, no provider, the reason
// naming the candidate.
std::string oldApproval(DocSong& s, const Composition& result, const std::string& candidateId) {
    auto head = s.head();
    auto env = ws::applyManualEdit(head.envelope, result, "candidate applied");
    if (!env.ok()) return {};
    ws::ChangeRequest req;
    req.branch = "main";
    req.baseToken = head.token.str();
    req.proposed = std::move(env).take();
    req.kind = ws::ChangeKind::Approval;
    req.reason = orch::candidateChangeLabel("apply candidate", candidateId);
    req.scope = "song";
    req.decision = ws::DecisionInput{ws::DecisionKind::Approve, std::nullopt, "the person applied candidate " + candidateId};
    auto done = s.svc().commit(req, ws::Actor::user());
    if (!done.ok()) qWarning() << "old approval" << done.error().code.c_str() << done.error().message.c_str();
    return done.ok() ? done.value().revision.str() : std::string();
}
}  // namespace

class TestMg4146AiAuthorship : public QObject {
    Q_OBJECT
private slots:
    // AC-1: Apply in the AI panel.
    void panelApplyNamesModel() {
        DocSong s(fixture("industrial-small.mgchart"));
        QVERIFY(s.ok);
        const Composition before = s.score();
        QVERIFY(applySectionEdit(s));
        const auto m = s.headMeta();
        QCOMPARE(m.operation, std::string("approval"));
        QVERIFY(m.authorType == ws::ActorKind::User);  // the person approved
        QVERIFY2(m.provider.has_value(), "the applied AI edit names no model");
        QCOMPARE(m.provider->profile, std::string("candidate.ai_verb"));
        QCOMPARE(m.provider->model, std::string("Mock-Claude-Code"));
        int changed = 0;
        QVERIFY(marksFollow(s.marks(), before, s.score(), roll::NoteAuthor::Model, roll::NoteAuthor::Person, &changed));
        QVERIFY(changed > 0);
        const Json shown = s.revisionShow(s.head().revision.id.str());
        QCOMPARE(shown["author_type"].asString(), std::string("user"));
        QCOMPARE(shown["provider"]["model"].asString(), std::string("Mock-Claude-Code"));
    }

    // AC-1: Apply in the candidate list; a label with spaces, '@' and more than 128 bytes is stored by the label rules.
    void listApplyNamesModel() {
        DocSong s(fixture("industrial-small.mgchart"));
        QVERIFY(s.ok);
        auto flow = orch::CandidateFlow::open(s.svc(), "main");
        QVERIFY(flow.ok());
        edit::CandidateDetails d;
        d.tool = "ai.verb.section_edit";
        d.parameters["provider"] = "Mock Claude Code";
        auto a = flow.value().keep(trackProposal(s, 0, 1), d, orch::CandidateSource::AiVerb);
        QVERIFY(a.ok());
        const Composition before = s.score();
        QVERIFY(listApply(s, a.value()));
        auto m = s.headMeta();
        QVERIFY(m.authorType == ws::ActorKind::User && m.operation == "approval");
        QVERIFY2(m.provider.has_value(), "the applied AI candidate names no model");
        QCOMPARE(m.provider->profile, std::string("candidate.ai_verb"));
        QCOMPARE(m.provider->model, std::string("Mock-Claude-Code"));
        int changed = 0;
        QVERIFY(marksFollow(s.marks(), before, s.score(), roll::NoteAuthor::Model, roll::NoteAuthor::Person, &changed));
        QVERIFY(changed > 0);
        // label rules
        auto flow2 = orch::CandidateFlow::open(s.svc(), "main");
        QVERIFY(flow2.ok());
        edit::CandidateDetails odd;
        odd.tool = "ai.verb.section_edit";
        odd.parameters["provider"] = "Mock Model@host\\x " + std::string(200, 'y');
        auto b = flow2.value().keep(trackProposal(s, 1, 1), odd, orch::CandidateSource::AiVerb);
        QVERIFY(b.ok());
        QVERIFY(listApply(s, b.value()));
        m = s.headMeta();
        QVERIFY(m.provider.has_value());
        QCOMPARE(m.provider->model, ("Mock-Model-host-x-" + std::string(200, 'y')).substr(0, 128));
        QCOMPARE(ws::modelLabel("sk-ant-test"), std::string(ws::kUnknownModel));  // a key-like label is never stored
        QCOMPARE(ws::modelLabel(""), std::string(ws::kUnknownModel));
    }

    // AC-2: Create in the AI panel names the backend's model.
    void createNamesModel() {
        DocSong s("");
        QVERIFY(s.ok);
        AiVerbPanel panel(s.svc(), "main");
        panel.setTransport(mock(fixture("replies/create_valid.txt")));
        panel.setVerb(v::Verb::Create);
        panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        QSignalSpy created(&panel, &AiVerbPanel::createApplied);
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QCOMPARE(created.count(), 1);
        const Composition c = s.score();
        QCOMPARE(c.sections.size(), std::size_t{2});
        QCOMPARE(c.metadata.at(cp::kWriterKey), std::string("claude-code"));
        QVERIFY(cp::chartSourceOf(c).ok());
        const auto m = s.headMeta();
        QVERIFY(m.authorType == ws::ActorKind::User);
        QCOMPARE(m.operation, std::string("approval"));
        QVERIFY2(m.provider.has_value(), "Create names no model");
        QCOMPARE(m.provider->profile, std::string("ai_verb.create"));
        QCOMPARE(m.provider->model, std::string("Mock-Claude-Code"));
        QVERIFY(marksFollow(s.marks(), Composition{}, c, roll::NoteAuthor::Model, roll::NoteAuthor::Person));
    }

    // AC-2: a chart patch staged over MCP and a chart repair candidate, each applied in the candidate list.
    void chartRepairAndMcpPatchNameUnknownModel() {
        {  // MCP chart.patch
            DocSong s(funkSong(kLead), chart::Dialect::Funk);
            QVERIFY(s.ok);
            const auto h = s.head();
            const std::string text = cp::chartSourceOf(h.envelope.score).value();
            StableId lead = 0;
            for (const auto& t : h.envelope.score.tracks)
                for (const auto& n : t.notes)
                    if (n.motifId.rfind("chart:lead#", 0) == 0) lead = t.id;
            QVERIFY(lead != 0);
            const auto block = orch::chartpatch::findBlock(text, chart::Dialect::Funk, {"PAT", "lead"});
            QVERIFY(block.ok());
            Json args = Json::object();
            args["project_id"] = Json(h.workspace.str());
            args["base_revision"] = Json(h.revision.id.str());
            args["source_sha256"] = Json(sha256Hex(text));
            Json ref = Json::object();
            ref["kind"] = Json("PAT");
            ref["name"] = Json("lead");
            args["block"] = ref;
            args["old_block_sha256"] = Json(sha256Hex(orch::chartpatch::blockText(text, block.value())));
            args["new_block"] = Json("PAT lead TPT\nM A4 4 C5 4 r 8");
            Json scope = Json::object();
            Json lanes = Json::array();
            lanes.push(Json(static_cast<std::int64_t>(lead)));
            scope["lanes"] = lanes;
            scope["begin"] = Json(0);
            scope["end"] = Json(1000000);
            args["scope"] = scope;
            Json fields = Json::array();
            fields.push(Json("pitch"));
            args["fields"] = fields;
            static const mcp::ToolRegistry registry = mcp::builtinRegistry();
            mcp::ToolContext ctx;
            ctx.songWorkspace = &s.svc();
            const auto out = registry.call("chart.patch", args, ctx);
            QVERIFY(out && !out->isError);
            QCOMPARE(out->structured["verdict"].asString(), std::string("staged"));
            const Composition before = s.score();
            QVERIFY(listApply(s, out->structured["candidate"].asString()));
            const Json shown = s.revisionShow(s.head().revision.id.str());
            QCOMPARE(shown["author_type"].asString(), std::string("user"));
            QCOMPARE(shown["operation"].asString(), std::string("approval"));
            QCOMPARE(shown["provider"]["profile"].asString(), std::string("candidate.ai_verb"));
            QCOMPARE(shown["provider"]["model"].asString(), std::string(ws::kUnknownModel));
            QVERIFY(marksFollow(s.marks(), before, s.score(), roll::NoteAuthor::Model, roll::NoteAuthor::Person));
        }
        {  // studio chart repair over captured replies
            DocSong s(funkSong(kBadLead), chart::Dialect::Funk);
            QVERIFY(s.ok);
            const QString replies = s.dir.filePath(QStringLiteral("replies.json"));
            {
                Json all = Json::object();
                Json list = Json::array();
                Json one = Json::object();
                one["status"] = Json("ok");
                one["text"] = Json("PAT lead TPT\n" + kLead);
                list.push(one);
                all["replies"] = list;
                std::ofstream f(replies.toStdString(), std::ios::binary);
                f << all.dump();
            }
            Json env;
            std::string text;
            QCOMPARE(s.cli({"chart", "repair", "--replies", replies.toStdString()}, &env, &text), 0);
            QVERIFY2(env["result"]["outcome"].asString() == "repaired", text.substr(0, 600).c_str());
            auto flow = orch::CandidateFlow::open(s.svc(), "main");
            QVERIFY(flow.ok());
            std::string id;
            for (const auto& c : flow.value().list())
                if (c.state == orch::CandidateState::Open) id = c.record.id;
            QVERIFY(!id.empty());
            QVERIFY(listApply(s, id));
            const Json shown = s.revisionShow(s.head().revision.id.str());
            QCOMPARE(shown["author_type"].asString(), std::string("user"));
            QCOMPARE(shown["provider"]["model"].asString(), std::string(ws::kUnknownModel));
        }
    }

    // AC-3: the export with the setting on carries the mark naming the model.
    void exportCarriesMark() {
        DocSong s(fixture("industrial-small.mgchart"));
        QVERIFY(s.ok);
        QVERIFY(applySectionEdit(s));
        const Json mark = s.exportMid(s.dir.filePath(QStringLiteral("out")));
        QVERIFY(mark.isObject());
        QVERIFY2(mark["marked"].asBool(), mark.dump().c_str());
        QVERIFY2(mark["text"].asString().find("Mock-Claude-Code") != std::string::npos, mark.dump().c_str());
    }

    // AC-4: an applied offline variant names no model; nothing is marked.
    void variantStaysUnmarked() {
        DocSong s(fixture("industrial-small.mgchart"));
        QVERIFY(s.ok);
        auto flow = orch::CandidateFlow::open(s.svc(), "main");
        QVERIFY(flow.ok());
        edit::CandidateDetails d;
        d.tool = "variant.use";
        auto a = flow.value().keep(trackProposal(s, 0, 2), d, orch::CandidateSource::Variant);
        QVERIFY(a.ok());
        const Composition before = s.score();
        QVERIFY(listApply(s, a.value()));
        const auto m = s.headMeta();
        QVERIFY(m.operation == "approval" && m.authorType == ws::ActorKind::User);
        QVERIFY2(!m.provider.has_value(), "an offline variant names a model");
        QVERIFY(marksFollow(s.marks(), before, s.score(), roll::NoteAuthor::Person, roll::NoteAuthor::Person));
        const Json mark = s.exportMid(s.dir.filePath(QStringLiteral("out")));
        QVERIFY(mark.isObject());
        QVERIFY(!mark["marked"].asBool());
        QCOMPARE(mark["reason"].asString(), std::string("no_model_written_version"));
    }

    // AC-5: approvals stored before MG-4146 (no provider) are read from the kept candidate; never rewritten.
    void oldApprovalsRead() {
        DocSong s(fixture("industrial-small.mgchart"));
        QVERIFY(s.ok);
        auto flow = orch::CandidateFlow::open(s.svc(), "main");
        QVERIFY(flow.ok());
        // 1. an AI candidate naming a provider, applied the old way
        edit::CandidateDetails ai;
        ai.tool = "ai.verb.section_edit";
        ai.parameters["provider"] = "Mock Claude Code";
        Composition r1;
        auto a = flow.value().keep(trackProposal(s, 0, 1, &r1), ai, orch::CandidateSource::AiVerb);
        QVERIFY(a.ok());
        const std::string v1 = oldApproval(s, r1, a.value());
        QVERIFY(!v1.empty());
        // 2. an offline variant applied the old way
        edit::CandidateDetails var;
        var.tool = "variant.use";
        Composition r2;
        auto b = flow.value().keep(trackProposal(s, 1, 1, &r2), var, orch::CandidateSource::Variant);
        QVERIFY(b.ok());
        const std::string v2 = oldApproval(s, r2, b.value());
        QVERIFY(!v2.empty());
        // 3. an approval whose candidate is not kept
        Composition r3 = s.score();
        for (auto& n : r3.tracks[2].notes) n.pitch += 1;
        const std::string v3 = oldApproval(s, r3, "cand_not_kept_anywhere");
        QVERIFY(!v3.empty());
        std::map<std::string, std::string> stored;
        for (const auto& id : {v1, v2, v3}) {
            const Json shown = s.revisionShow(id);
            QVERIFY(!shown.contains("provider"));  // stored as stored: the person, no provider
            QCOMPARE(shown["author_type"].asString(), std::string("user"));
            stored[id] = shown.dump();
        }
        const auto who = s.marks();
        QVERIFY(who.known);
        for (std::size_t t = 0; t < 3; ++t) QVERIFY(!s.score().tracks[t].notes.empty());
        const Composition now = s.score();  // kept: a loop over s.score().tracks[...] would read a song already gone
        const auto ids = [&](std::size_t track) {
            std::vector<StableId> out;
            for (const auto& n : now.tracks[track].notes) out.push_back(n.id);
            return out;
        };
        for (std::size_t t = 0; t < 3; ++t) QVERIFY(!ids(t).empty());  // a loop over nothing would pass
        for (const StableId id : ids(0)) QVERIFY2(who.of(id) == roll::NoteAuthor::Model, "an old AI approval reads as the person's");
        for (const StableId id : ids(1)) QVERIFY2(who.of(id) == roll::NoteAuthor::Person, "an old variant approval is not the person's");
        for (const StableId id : ids(2)) QVERIFY2(who.of(id) == roll::NoteAuthor::Unknown, "an approval without its candidate is not unknown");
        const Json mark = s.exportMid(s.dir.filePath(QStringLiteral("out")));
        QVERIFY2(mark["marked"].asBool() && mark["text"].asString().find("Mock-Claude-Code") != std::string::npos, mark.dump().c_str());
        for (const auto& [id, before] : stored) QCOMPARE(s.revisionShow(id).dump(), before);  // never rewritten

        // a song whose only old approval has no kept candidate: author unknown, no mark
        DocSong u(fixture("industrial-small.mgchart"));
        QVERIFY(u.ok);
        Composition r4 = u.score();
        for (auto& n : r4.tracks[0].notes) n.pitch += 1;
        QVERIFY(!oldApproval(u, r4, "cand_not_kept_anywhere").empty());
        const auto whoU = u.marks();
        const Composition nowU = u.score();  // kept, as above
        QVERIFY(!nowU.tracks.empty() && !nowU.tracks[0].notes.empty());
        for (const auto& n : nowU.tracks[0].notes) QVERIFY(whoU.of(n.id) == roll::NoteAuthor::Unknown);
        const Json markU = u.exportMid(u.dir.filePath(QStringLiteral("out")));
        QVERIFY(markU.isObject() && !markU["marked"].asBool());
    }

    // AC-6: "New song with AI": Create and Apply in the window store the new song as the person's approval naming the
    // model; the roll marks every note as the model's and the export carries the mark.
    void newSongWindowNamesModel() {
        QTemporaryDir songs;
        QVERIFY(songs.isValid());
        StudioDocument doc;
        AiNewSongWindow win(&doc, [folder = songs.path()] { return folder; });
        win.panel()->setTransport(mock(fixture("replies/create_valid.txt")));
        win.prepareCreate(QStringLiteral("an industrial metal song at 140 BPM with a half-time bridge"));
        QVERIFY(win.panel()->confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!win.panel()->busy() && win.panel()->preview()->applyEnabled(), 10000);
        QSignalSpy stored(&win, &AiNewSongWindow::songStored);
        QVERIFY2(win.panel()->applyResult(), qPrintable(win.panel()->statusText()));
        QCOMPARE(stored.count(), 1);
        QVERIFY2(doc.workspaceService(), qPrintable(win.statusText()));
        auto& svc = *doc.workspaceService();
        const auto head = svc.snapshot("main").value();
        const auto m = svc.revisionMetadata(head.revision.id.str()).value();
        QVERIFY(m.authorType == ws::ActorKind::User);
        QVERIFY2(m.author != ws::kImportAuthor, m.author.c_str());
        QVERIFY2(m.provider.has_value(), "the AI's new song names no model");
        QCOMPARE(m.provider->model, std::string("Mock-Claude-Code"));
        LayeredRollWidget view;
        LayeredRollEditor editor(&doc, &view);
        (void)doc.followCommittedHead();
        QVERIFY(marksFollow(view.noteAuthorship(), Composition{}, head.envelope.score, roll::NoteAuthor::Model, roll::NoteAuthor::Model));
        const Json mark = exportMark(doc, songs.filePath(QStringLiteral("out")));
        QVERIFY2(mark.isObject() && mark["marked"].asBool(), mark.dump().c_str());
        QVERIFY2(mark["text"].asString().find("Mock-Claude-Code") != std::string::npos, mark.dump().c_str());
    }

    // AC-6: Open in the "ask for N" view stores a delivered song through the same function with the factory arm's route and
    // model (studio_shell.cpp); it is the model's work, not the person's import.
    // Through the "ask for N" view: the run is planned and made with one model; before Open the chosen model changes
    // (case 1) or Claude Code is disconnected (case 2). The opened song still names the model that made it. One song
    // opens per window, so each case has its own window and run.
    void factoryOpenNamesModel() {
        for (const std::string& later : {std::string("other-model"), std::string()}) {  // "" = disconnected
            QTemporaryDir d, songs;
            QVERIFY(d.isValid() && songs.isValid());
            QFile mockFile(d.filePath("mock.json"));
            QVERIFY(mockFile.open(QIODevice::WriteOnly));
            mockFile.write(Json(JsonObject{{"schema", Json("mg.factory.mock/1")}, {"default", Json(JsonObject{{"text", Json(fixture("replies/create_valid.txt"))}})}})
                               .dump()
                               .c_str());
            mockFile.close();
            auto chosen = std::make_shared<std::string>("maker-model");
            const QString runs = d.filePath("runs"), base = d.path();
            FactoryAskView::setEnvSource([runs, base, chosen](QWidget*) -> std::optional<FactoryAskView::Env> {
                FactoryAskView::Env env;
                env.runsFolder = runs;
                env.arm = [base, chosen]() -> Result<ai::factory::Arm> {
                    if (chosen->empty()) return Result<ai::factory::Arm>::fail("factory.cli_missing", "not connected");
                    Json j(JsonObject{{"schema", Json(ai::factory::kArmSchema)}, {"route", Json("mock")}, {"model", Json(*chosen)}, {"mock", Json("mock.json")}});
                    return ai::factory::parseArm(j, pathFromUtf8(base.toStdString()));
                };
                env.resolve = [](const ai::factory::Arm& arm, const std::filesystem::path&) { return ai::factory::makeMockRoute(arm); };
                return env;
            });
            MainWindow::Options o;
            o.settingsFile = d.filePath("settings.ini");
            o.journalPath = d.filePath("recovery.mgj");
            o.libraryPath = d.filePath("library.sqlite");
            o.extensionDir = d.filePath("extensions");
            o.autosaveMs = 0;
            o.audioDevice = false;
            o.shell = QStringLiteral("studio2");
            MainWindow w(o);
            w.studioShell()->setNewSongFolder(songs.path());
            VerbRoute route;
            route.chosen = [] { return true; };
            route.transport = [] { return std::static_pointer_cast<VerbTransport>(mock("unused")); };
            setVerbRoute("api", route);
            SimpleComposePage* page = w.studioShell()->composePage();
            page->promptEdit()->setPlainText(QStringLiteral("make 5 funk songs"));
            QVERIFY(page->create());
            FactoryAskView* view = w.studioShell()->factoryAskView();
            QVERIFY(view && view->isVisible());
            QVERIFY(view->approve());
            QVERIFY(view->waitIdle(60000));
            QVERIFY2(view->runState() == "waiting_for_release", qPrintable(view->statusText()));
            *chosen = later;  // between making and opening
            QVERIFY2(view->openDelivered(1), qPrintable(view->statusText()));
            QTRY_VERIFY(w.document()->workspaceService() != nullptr);
            auto& svc = *w.document()->workspaceService();
            const auto head = svc.snapshot("main").value();
            const auto m = svc.revisionMetadata(head.revision.id.str()).value();
            QVERIFY(m.author != ws::kImportAuthor);
            QVERIFY(m.provider.has_value());
            QCOMPARE(QString::fromStdString(m.provider->profile), QStringLiteral("factory.mock"));
            QCOMPARE(QString::fromStdString(m.provider->model), QStringLiteral("maker-model"));
            const Json mark = exportMark(*w.document(), d.filePath(QStringLiteral("export")));
            QVERIFY2(mark.isObject() && mark["marked"].asBool(), mark.dump().c_str());
            clearVerbRoute("api");
            FactoryAskView::setEnvSource({});
        }
    }
};

MG_QTEST_MAIN(test_mg4146_ai_authorship, TestMg4146AiAuthorship)
#include "test_mg4146_ai_authorship.moc"
