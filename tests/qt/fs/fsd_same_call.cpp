// MG-1144 FS-D: one identical validation call inside the fullsong window loop. Scripted mock adapters (fsd_* scripts),
// temporary folders and the transport spy only (no key file, no provider, no transport). One QTest program; each ctest
// runs one slot:
//   fullsong.fsd_same_call_both_arms   sameCall      US1 one counted check per draft in P, P+ and T; byte-equal issue text
//   fullsong.fsd_formatter             formatter     D1 line form, order, cut, unparsable line and the frozen format hash
//   fullsong.fsd_plan_feedback         planFeedback  US2 the P+ feedback turn, the 20-line cut, the bound N, no tools
//   fullsong.fsd_strict_options        strictOptions US2-US4 exit 2 / exit 7 before anything is written or sent
//   fullsong.fsd_matched_requests      matched       US3 (C7 extended) first requests byte-equal across P, P+ and T
//   fullsong.fsd_planted_negatives     negatives     US3 a changed format, sentence or arm validator is detected
//   fullsong.fsd_defaults              defaults      FR-011 no fsd block and today's lines without the new options
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "../../core_standalone/full_song_mocks.h"
#include "../../tools/real_validation.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/store.h"

using namespace mg;

namespace {

// Frozen copies (spec Assumptions: any change is a new MG id).
const char* kFrozenIssueTextSha256 = "f3e8ba12483a6b170b75f6e3168dacf2eac455d62be4ab7e68e24bb287aee37b";
const char* kFrozenFeedbackSentence = "The draft was checked and has these issues: <issue lines>. Fix them and answer again.";
const char* kFeedbackHead = "The draft was checked and has these issues: ";

QByteArray readBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
Json readJson(const QString& path) {
    auto j = Json::parse(readBytes(path).toStdString());
    return j.ok() ? j.value() : Json();
}
bool spyZero() {
    const auto c = mgrv::transportSpy();
    return c.chainBuilds == 0 && c.adapterSends == 0 && c.wireSends == 0 && c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0;
}
bool noTransport() {
    const auto c = mgrv::transportSpy();
    return c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0;
}
std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out;
    std::size_t from = 0;
    for (;;) {
        const auto nl = s.find('\n', from);
        out.push_back(s.substr(from, nl == std::string::npos ? std::string::npos : nl - from));
        if (nl == std::string::npos) return out;
        from = nl + 1;
    }
}
// The feedback turn's issue lines in a recorded request ("user: <sentence with lines>\n" is the last turn).
std::vector<std::string> feedbackLines(const std::string& request) {
    const auto at = request.rfind(std::string("user: ") + kFeedbackHead);
    if (at == std::string::npos) return {};
    const std::size_t from = at + 6 + std::string(kFeedbackHead).size();
    const auto end = request.rfind(". Fix them and answer again.");
    if (end == std::string::npos || end < from) return {};
    return splitLines(request.substr(from, end - from));
}
// The draft of the assistant turn just before the feedback turn, as the workflow checked it: the recorded request is the
// one the transport saw, where the privacy layer (MG-611) withholds the song's track names behind aliases, so the names
// are restored first.
std::string feedbackDraft(const std::string& request, const Composition& song) {
    const auto fb = request.rfind(std::string("user: ") + kFeedbackHead);
    const auto as = request.rfind("assistant: ", fb);
    if (fb == std::string::npos || as == std::string::npos) return {};
    return ai::replaceTrackNames(request.substr(as + 11, fb - as - 12), ai::effectiveTrackAliases(ai::songTrackAliases(song)), true);
}
struct Windows {
    Composition reference;
    std::vector<orch::StudyWindow> all;
    orch::StudyWindow first;   // the first harmony window: it runs against the skeleton draft
    QString twoKeys;           // keys:K1,K2 of two windows of different tracks
};
Windows windowsOfReference() {
    Windows w;
    w.reference = orch::offlineReference().value();
    w.all = orch::studyWindows(w.reference);
    for (const auto& x : w.all)
        if (x.kind == orch::TaskKind::Harmony && x.index == 0) {
            w.first = x;
            break;
        }
    std::string second;
    for (const auto& x : w.all)
        if (x.index == 0 && x.track != w.first.track && x.kind != orch::TaskKind::Harmony) {
            second = x.key;
            break;
        }
    w.twoKeys = QString::fromStdString("keys:" + w.first.key + "," + second);
    return w;
}

// The issue lines of every draft check of one in-process workflow run (MG-375 scripted mocks, workers 1), per window in
// draft order; `validator` is the FullSongOptions::draftValidator test seam (empty = the shared check).
using DraftLines = std::map<std::string, std::vector<std::vector<std::string>>>;
DraftLines draftLinesOf(orch::WorkflowVariant variant, const Composition& reference, const std::vector<orch::StudyWindow>& windows,
                        decltype(orch::FullSongOptions::draftValidator) validator = {}) {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    svc.emplace(ws::WorkspaceService::create(store, "study").take());
    orch::FullSongOptions o;
    o.variant = variant;
    o.critiqueRounds = 0;
    o.workers = 1;
    o.providers = [&reference, &windows, variant]() -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<full_song_mocks::WindowMock>(reference, windows, variant == orch::WorkflowVariant::ToolUse);
    };
    o.draftValidator = std::move(validator);
    DraftLines out;
    std::mutex m;
    o.onDraftChecked = [&](const orch::StudyWindow& w, const orch::DraftCheck& c) {
        std::lock_guard<std::mutex> lk(m);
        out[w.key].push_back(c.lines);
    };
    if (!orch::runFullSongWorkflow(*svc, o).ok()) out.clear();  // an empty map fails the caller's !p.empty() check
    return out;
}
// The arm whose per-draft issue text differs from arm P's ("" = none).
std::string differingArm(const DraftLines& p, const DraftLines& other, const std::string& arm) { return p == other ? std::string() : arm; }

}  // namespace

class TestFsdSameCall : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    int n_ = 0;
    Windows w_;
    QString fresh(const QString& stem) { return dir_.filePath(QString("%1-%2").arg(stem).arg(++n_)); }
    static int run(const QStringList& args) { return mgrv::run(QStringList{"real_validation", "fullsong"} + args); }
    static QStringList mock(const QString& out, const QString& variant, const QString& script, const QString& windows, int repairs = 1) {
        return {"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--mock-script", script, "--variant", variant,
                "--windows", windows, "--repairs", QString::number(repairs), "--critique", "0", "--out", out, "--work", out + "-work"};
    }
    struct Run {
        int rc = -1;
        std::vector<std::string> requests, tools;
        Json result;
    };
    Run recorded(const QStringList& args, const QString& out) {
        mgrv::testing::recordRequests(true);
        Run r;
        r.rc = run(args);
        r.requests = mgrv::testing::recordedRequests();
        r.tools = mgrv::testing::recordedToolNames();
        mgrv::testing::recordRequests(false);
        r.result = readJson(out + "/result.json");
        return r;
    }

private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        w_ = windowsOfReference();
        QVERIFY(!w_.first.key.empty());
        QVERIFY(w_.twoKeys.count(',') == 1 && !w_.twoKeys.endsWith(','));
    }
    void sameCall();
    void formatter();
    void planFeedback();
    void strictOptions();
    void matched();
    void negatives();
    void defaults();
};

// US1 (FR-001, FR-002, FR-010; SC-001, SC-002): every draft gets exactly one validation call, in every arm.
void TestFsdSameCall::sameCall() {
    for (const QString& variant : QStringList{"plan_only", "plan_feedback", "tool_use"}) {
        const QString out = fresh("same-" + variant);
        const Run r = recorded(mock(out, variant, "fsd_invalid_then_valid", w_.twoKeys) + QStringList{"--check-draft-metric", "yes"}, out);
        QCOMPARE(r.rc, 0);
        QVERIFY(noTransport());
        const Json& fsd = r.result["fsd"];
        QVERIFY2(fsd.isObject(), qPrintable(variant));
        int provider = 0;
        for (const auto& win : fsd["windows"].asArray()) {
            QCOMPARE(win["drafts"].asInt(), win["validation_calls"].asInt());  // SC-001
            if (win["native"].asBool()) {
                QCOMPARE(win["drafts"].asInt(), std::int64_t(0));
                continue;
            }
            ++provider;
            QVERIFY2(win["drafts"].asInt() == 2, qPrintable(variant + " " + QString::fromStdString(win["key"].asString())));  // invalid, then valid
            QCOMPARE(win["issues_total"].asInt(), std::int64_t(3));  // unknown track, out of the task scope, pitch out of range
        }
        QCOMPARE(provider, 2);
        QCOMPARE(fsd["windows"].asArray().size(), w_.all.size());  // every window, in window order
        QCOMPARE(QString::fromStdString(fsd["windows"].asArray().front()["key"].asString()), QString::fromStdString(w_.all.front().key));
        // P and T repair between attempts with the codes-only text in validator order (track issue first); P+ sends feedback.
        bool repairSeen = false, feedbackSeen = false;
        for (const auto& q : r.requests) {
            repairSeen = repairSeen || q.find("\"repair\":1") != std::string::npos;
            feedbackSeen = feedbackSeen || q.find(kFeedbackHead) != std::string::npos;
        }
        QCOMPARE(feedbackSeen, variant == "plan_feedback");
        QCOMPARE(repairSeen, variant != "plan_feedback");
        if (variant == "plan_feedback") {
            // SC-002: the feedback turn's lines are byte-equal to the shared check of the same draft against the same song
            // version and scope (the first harmony window runs against the skeleton draft).
            for (const auto& q : r.requests) {
                if (q.find(std::string("\"task\":\"") + w_.first.key + "\"") == std::string::npos || q.find(kFeedbackHead) == std::string::npos) continue;
                const auto check = orch::checkWindowDraft(orch::studySkeleton(w_.reference), orch::windowScope(w_.reference, w_.first), feedbackDraft(q, orch::studySkeleton(w_.reference)));
                QVERIFY(!check.accepted);
                // the recorded turn is what the transport saw: the same privacy layer (MG-611) every arm's turns pass
                // through, which withholds track names and replaces path-like text; the workflow's own turn is the
                // shared check's lines, so the recorded turn equals that turn after the same sanitising
                ai::StructuredRequest expected;
                expected.turns = {{"user", orch::planFeedbackTurn(check.lines), {}, {}}};
                expected.songTracks = ai::songTrackAliases(orch::studySkeleton(w_.reference));
                const std::string sent = ai::sanitizeRequest(expected, ai::PrivacyPolicy{}).turns.front().text;
                const auto at = q.rfind(std::string("user: ") + kFeedbackHead);
                QCOMPARE(QString::fromStdString(q.substr(at + 6, sent.size())), QString::fromStdString(sent));
                // ... and to the window_check_draft tool's issues for the same draft (the T arm's check tool)
                const auto probe = mgrv::testing::windowCheckDraftProbe(orch::studySkeleton(w_.reference), w_.first,
                                                                        orch::windowScope(w_.reference, w_.first), true, feedbackDraft(q, orch::studySkeleton(w_.reference)));
                std::vector<std::string> toolLines;
                const Json toolOut = Json::parse(probe.output).value();  // named: a range-for over a temporary would dangle
                for (const auto& l : toolOut["issues"].asArray()) toolLines.push_back(l.asString());
                QCOMPARE(QString::fromStdString(orch::planFeedbackTurn(toolLines)), QString::fromStdString(orch::planFeedbackTurn(check.lines)));
                QCOMPARE(toolLines.size(), check.lines.size());
                // ... and what the model sees is the same in both arms: the tool result passes the same privacy layer
                ai::StructuredRequest toolTurn;
                toolTurn.turns = {{"user", "", {}, {{"call-1", probe.output, false}}}};
                toolTurn.songTracks = expected.songTracks;
                const auto seen = Json::parse(ai::sanitizeRequest(toolTurn, ai::PrivacyPolicy{}).turns.front().toolResults.front().content);
                QVERIFY(seen.ok());
                std::vector<std::string> seenLines;
                for (const auto& l : seen.value()["issues"].asArray()) seenLines.push_back(l.asString());
                QCOMPARE(QString::fromStdString(orch::planFeedbackTurn(seenLines)), QString::fromStdString(sent));
                QCOMPARE(check.lines.size(), std::size_t(3));
                QVERIFY(check.lines[0] < check.lines[1]);                                 // sorted
                QVERIFY(check.codes.front() > check.codes.back() || check.codes.size() == 1);  // validator order differs
            }
        }
    }
}

// D1 (FR-003, FR-004, FR-005): line form, stable byte order, the cut, the unparsable line and the frozen hash.
void TestFsdSameCall::formatter() {
    const std::vector<orch::IngestIssue> issues = {{"ingest.track", "/patch/add/1/track", "unknown track"},
                                                   {"ingest.pitch", "/patch/add/0/pitch", "pitch outside 0..127"},
                                                   {"ingest.pitch", "/patch/add/0/pitch", "a pitch outside the track range"}};
    const auto lines = orch::formatIngestIssueLines(issues);
    QCOMPARE(lines.size(), std::size_t(3));
    QCOMPARE(QString::fromStdString(lines[0]), QString("ingest.pitch /patch/add/0/pitch: a pitch outside the track range"));
    QCOMPARE(QString::fromStdString(lines[1]), QString("ingest.pitch /patch/add/0/pitch: pitch outside 0..127"));
    QCOMPARE(QString::fromStdString(lines[2]), QString("ingest.track /patch/add/1/track: unknown track"));
    std::vector<orch::IngestIssue> many;
    for (int i = 24; i >= 0; --i) many.push_back({"ingest.pitch", "/patch/add/" + std::to_string(100 + i) + "/pitch", "pitch outside 0..127"});
    const auto cut = orch::formatIngestIssueLines(many);
    QCOMPARE(cut.size(), orch::kIssueLineLimit);
    QCOMPARE(orch::kIssueLineLimit, std::size_t(20));
    QVERIFY(std::is_sorted(cut.begin(), cut.end()));
    QVERIFY(cut.front().find("/patch/add/100/") != std::string::npos);
    QCOMPARE(QString::fromStdString(orch::formatUnparsableDraftLine()), QString("ingest.json: the draft is not valid JSON"));
    const std::string hash = orch::issueTextFormatSha256();
    QCOMPARE(QString::fromStdString(hash), QString(kFrozenIssueTextSha256));
    QVERIFY(std::all_of(hash.begin(), hash.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }));
    QCOMPARE(QString(orch::kPlanFeedbackSentence), QString(kFrozenFeedbackSentence));
    QCOMPARE(QString::fromStdString(orch::planFeedbackTurn({"a b: c", "d e: f"})),
             QString("The draft was checked and has these issues: a b: c\nd e: f. Fix them and answer again."));
}

// US2 (FR-006, FR-005): the P+ feedback turn, the 20-line cut with the full count recorded, the bound N, no tools.
void TestFsdSameCall::planFeedback() {
    {  // 25 planted issues: 20 sorted lines told, 25 recorded
        const QString out = fresh("pf-25");
        const Run r = recorded(mock(out, "plan_feedback", "fsd_25_issues", QString::fromStdString("keys:" + w_.first.key)), out);
        QCOMPARE(r.rc, 0);
        QCOMPARE(r.requests.size(), std::size_t(2));
        const auto lines = feedbackLines(r.requests[1]);
        QCOMPARE(lines.size(), std::size_t(20));
        QVERIFY(std::is_sorted(lines.begin(), lines.end()));
        for (const auto& t : r.tools) QVERIFY(t.empty());  // P+ sends no tools
        for (const auto& win : r.result["fsd"]["windows"].asArray())
            if (win["key"].asString() == w_.first.key) {
                QCOMPARE(win["issues_total"].asInt(), std::int64_t(25));
                QCOMPARE(win["drafts"].asInt(), std::int64_t(2));
            }
        QVERIFY(noTransport());
    }
    {  // every draft invalid: at most N requests per attempt, then the codes-only repair attempt
        const QString out = fresh("pf-all");
        const Run r = recorded(mock(out, "plan_feedback", "fsd_all_invalid", QString::fromStdString("keys:" + w_.first.key), 1) +
                                   QStringList{"--tool-turns", "3"},
                               out);
        QCOMPARE(r.requests.size(), std::size_t(6));  // 2 attempts x N = 3
        QVERIFY(r.requests[2].find(kFeedbackHead) != std::string::npos);
        QVERIFY(r.requests[3].find("\"repair\":1") != std::string::npos);
        QVERIFY(r.requests[3].find(kFeedbackHead) == std::string::npos);  // a new attempt starts from one user turn
        for (const auto& win : r.result["fsd"]["windows"].asArray())
            if (win["key"].asString() == w_.first.key) {
                QCOMPARE(win["drafts"].asInt(), std::int64_t(6));
                QCOMPARE(win["validation_calls"].asInt(), std::int64_t(6));
            }
        QCOMPARE(r.result["fsd"]["check_draft_metric"].asString(), std::string("yes"));
    }
    {  // the dry run prices each attempt at its bound: 2 attempts x N = 3, as the run above sends
        const QString out = fresh("pf-dry");
        QCOMPARE(run(mock(out, "plan_feedback", "window_ok", QString::fromStdString("keys:" + w_.first.key), 1) +
                     QStringList{"--tool-turns", "3", "--dry-run", "yes"}),
                 0);
        const Json dry = readJson(out + "/dry-run.json");
        QCOMPARE(dry["iteration_bound"].asInt(), std::int64_t(3));
        QCOMPARE(dry["cells"].asArray().size(), std::size_t(1));
        QCOMPARE(dry["cells"].asArray().front()["requests"].asInt(), std::int64_t(6));
        QVERIFY(noTransport());
    }
    {  // an accepted first draft: one request, no feedback turn
        const QString out = fresh("pf-ok");
        const Run r = recorded(mock(out, "plan_feedback", "window_ok", QString::fromStdString("keys:" + w_.first.key)), out);
        QCOMPARE(r.rc, 0);
        QCOMPARE(r.requests.size(), std::size_t(1));
        QVERIFY(r.requests[0].find(kFeedbackHead) == std::string::npos);
        QCOMPARE(QString::fromStdString(r.result["variant"].asString()), QString("plan_feedback"));
    }
}

// US2-US4 (FR-004, FR-007, FR-008; SC-005): refusals before anything is written or sent; the pinned hash.
void TestFsdSameCall::strictOptions() {
    const QString key = QString::fromStdString("keys:" + w_.first.key);
    struct Bad {
        QStringList extra;
        int rc;
    };
    const QList<Bad> bad = {{{"--variant", "maybe"}, 2},
                            {{"--check-draft-metric", "maybe"}, 2},
                            {{"--issue-text-sha256", "F3E8"}, 2},
                            {{"--issue-text-sha256", QString(64, 'a')}, 7}};
    for (const auto& b : bad) {
        const QString out = fresh("bad");
        QStringList args = mock(out, "plan_feedback", "window_ok", key);
        for (int i = 0; i + 1 < b.extra.size(); i += 2) {
            const int at = args.indexOf(b.extra[i]);
            if (at >= 0) args[at + 1] = b.extra[i + 1];
            else args << b.extra[i] << b.extra[i + 1];
        }
        QCOMPARE(run(args), b.rc);
        QVERIFY(spyZero());
        QVERIFY(!QFileInfo::exists(out));
    }
    // the right pin runs and is recorded with the build's hash
    const QString out = fresh("pinned");
    QCOMPARE(run(mock(out, "plan_only", "window_ok", key) + QStringList{"--issue-text-sha256", kFrozenIssueTextSha256}), 0);
    const Json fsd = readJson(out + "/result.json")["fsd"];
    QCOMPARE(QString::fromStdString(fsd["issue_text_sha256"].asString()), QString(kFrozenIssueTextSha256));
    QCOMPARE(QString::fromStdString(fsd["issue_text_pinned"].asString()), QString(kFrozenIssueTextSha256));
    QCOMPARE(QString::fromStdString(fsd["constants"]["plan_feedback_sentence"].asString()), QString(kFrozenFeedbackSentence));
    QVERIFY(!fsd["constants"]["shared_check_sentence"].asString().empty());
    QVERIFY(!fsd["constants"]["t_only_sentence"].asString().empty());
    // FR-008: --check-draft-metric no: schema with only `draft`, no metric clause, output with accepted, outcome, issues only;
    // yes (the default) keeps today's schema, description and fields
    {
        const Composition skeleton = orch::studySkeleton(w_.reference);
        // a window whose material has notes: the tool measures only a draft that adds some
        const auto withNotes = std::find_if(w_.all.begin(), w_.all.end(), [&](const orch::StudyWindow& w) {
            return !orch::windowPatch(w_.reference, w).add.empty();
        });
        QVERIFY(withNotes != w_.all.end());
        const orch::IngestScope noteScope = orch::windowScope(w_.reference, *withNotes);
        const std::string draft = orch::roleResultDocument("probe", {}, orch::windowPatch(w_.reference, *withNotes)).dump();
        const auto no = mgrv::testing::windowCheckDraftProbe(skeleton, *withNotes, noteScope, false, draft);
        const auto yes = mgrv::testing::windowCheckDraftProbe(skeleton, *withNotes, noteScope, true, draft);
        const Json noSchema = Json::parse(no.schema).value(), yesSchema = Json::parse(yes.schema).value();
        QCOMPARE(noSchema["properties"].asObject().size(), std::size_t(1));
        QVERIFY(noSchema["properties"].contains("draft"));
        QVERIFY(yesSchema["properties"].contains("family"));
        QVERIFY(no.description.find("metric") == std::string::npos);
        QVERIFY(yes.description.find("measures one metric family") != std::string::npos);
        const Json noOut = Json::parse(no.output).value(), yesOut = Json::parse(yes.output).value();
        QCOMPARE(noOut.asObject().size(), std::size_t(3));
        QVERIFY(noOut.contains("accepted") && noOut.contains("outcome") && noOut.contains("issues"));
        QVERIFY(noOut["accepted"].asBool());
        QVERIFY(yesOut["notes_added"].asInt() > 0);
        QVERIFY(yesOut.contains("metrics") && !yesOut["metrics"].asArray().empty());
        QVERIFY(noOut["issues"].dump() == yesOut["issues"].dump());
    }
    // --check-draft-metric no is recorded; with --rich-tools the check tool is still offered
    const QString o2 = fresh("metric-no");
    QCOMPARE(run(mock(o2, "tool_use", "window_ok", key) + QStringList{"--rich-tools", "yes", "--check-draft-metric", "no"}), 0);
    const Json res = readJson(o2 + "/result.json");
    QCOMPARE(res["fsd"]["check_draft_metric"].asString(), std::string("no"));
    bool offered = false;
    for (const auto& n : res["offered_tools"].asArray()) offered = offered || n.asString() == "window_check_draft";
    QVERIFY(offered);
}

// US3 (FR-009, SC-004): without tools and the T-only sentence, the first request of every attempt is byte-equal in P, P+, T.
void TestFsdSameCall::matched() {
    std::vector<std::string> base;
    for (const QString& variant : QStringList{"plan_only", "plan_feedback", "tool_use"}) {
        const QString out = fresh("matched-" + variant);
        const Run r = recorded(mock(out, variant, "window_ok", w_.twoKeys), out);
        QCOMPARE(r.rc, 0);
        QCOMPARE(r.requests.size(), std::size_t(2));
        auto sorted = r.requests;  // the two windows may run in either order
        std::sort(sorted.begin(), sorted.end());
        if (base.empty()) base = sorted;
        QVERIFY2(sorted == base, qPrintable(variant));
    }
    // every attempt: with every draft invalid and one repair, each arm's attempts start with the same two requests
    std::vector<std::string> attempts;
    for (const QString& variant : QStringList{"plan_only", "plan_feedback", "tool_use"}) {
        const QString out = fresh("matched-repair-" + variant);
        const Run r = recorded(mock(out, variant, "fsd_all_invalid", QString::fromStdString("keys:" + w_.first.key), 1), out);
        std::vector<std::string> firsts;
        for (const auto& q : r.requests)
            if (q.find(kFeedbackHead) == std::string::npos) firsts.push_back(q);  // without P+'s feedback requests
        QCOMPARE(firsts.size(), std::size_t(2));
        QVERIFY(firsts[1].find("\"repair\":1") != std::string::npos);
        if (attempts.empty()) attempts = firsts;
        QVERIFY2(firsts == attempts, qPrintable(variant));
    }
}

// US3 (SC-003): the three planted deviations are detected by the checks above, each with its own signal.
void TestFsdSameCall::negatives() {
    // a changed line format changes the format hash (fails the frozen-hash comparison of formatter())
    const std::vector<orch::IngestIssue> canon = {{"ingest.track", "/patch/add/1/track", "unknown track"},
                                                  {"ingest.pitch", "/patch/add/0/pitch", "pitch outside 0..127"},
                                                  {"ingest.pitch", "/patch/add/0/pitch", "a pitch outside the track range"}};
    std::string changed;
    for (const auto& l : orch::formatIngestIssueLines(canon)) changed += (changed.empty() ? "" : "\n") + l + ";";
    QVERIFY(sha256Hex(changed) != kFrozenIssueTextSha256);
    // a changed feedback sentence differs from the frozen copy
    std::string sentence = orch::kPlanFeedbackSentence;
    sentence.replace(sentence.find("Fix"), 3, "Mend");
    QVERIFY(sentence != kFrozenFeedbackSentence);
    // an arm-specific validator (the draftValidator seam, set for arm T only): the per-draft issue text of the same
    // scripted drafts differs from arm P's and the comparison names arm T; with the shared check it names no arm
    const DraftLines p = draftLinesOf(orch::WorkflowVariant::PlanOnly, w_.reference, w_.all);
    const DraftLines t = draftLinesOf(orch::WorkflowVariant::ToolUse, w_.reference, w_.all);
    QVERIFY(!p.empty());
    bool someIssue = false;
    for (const auto& [k, drafts] : p)
        for (const auto& lines : drafts) someIssue = someIssue || !lines.empty();
    QVERIFY(someIssue);  // the scripts plant first-attempt errors, so there is issue text to compare
    QCOMPARE(QString::fromStdString(differingArm(p, t, "tool_use")), QString());
    const DraftLines planted = draftLinesOf(orch::WorkflowVariant::ToolUse, w_.reference, w_.all,
                                            [](const Composition& base, const orch::IngestScope& scope, const std::string& text) {
                                                auto c = orch::checkWindowDraft(base, scope, text);
                                                if (!c.accepted) c.lines.push_back("ingest.t_only /draft: an extra rule of arm T");
                                                return c;
                                            });
    QCOMPARE(QString::fromStdString(differingArm(p, planted, "tool_use")), QString("tool_use"));
}

// FR-011 (SC-006): without the new options there is no fsd block and the run's records are as before.
void TestFsdSameCall::defaults() {
    const QString key = QString::fromStdString("keys:" + w_.first.key);
    for (const QString& variant : QStringList{"plan_only", "tool_use"}) {
        const QString out = fresh("default-" + variant);
        QCOMPARE(run(mock(out, variant, "window_repair", key)), 0);
        const Json res = readJson(out + "/result.json");
        QVERIFY(res.isObject());
        QVERIFY(!res.contains("fsd"));
        QVERIFY(res["report"].isObject());
    }
}

MG_QTEST_GUILESS_MAIN(fsd_same_call, TestFsdSameCall)
#include "fsd_same_call.moc"
