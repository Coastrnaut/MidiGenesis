// MG-1144 FS-D: one identical validation call inside the fullsong window loop. Scripted mock adapters (fsd_* scripts),
// temporary folders and the transport spy only (no key file, no provider, no transport). One QTest program; each ctest
// runs one slot:
//   fullsong.fsd_same_call_both_arms   sameCall      US1 one counted check per draft in P, P+ and T; byte-equal issue text
//   fullsong.fsd_record                record        the run record shows each check's outcome and reason, equal in every arm
//   fullsong.fsd_formatter             formatter     D1 line form, order, cut, unparsable line and the frozen format hash
//   fullsong.fsd_plan_feedback         planFeedback  US2 the P+ feedback turn, the 20-line cut, the bound N, no tools
//   fullsong.fsd_strict_options        strictOptions US2-US4 exit 2 / exit 7 before anything is written or sent
//   fullsong.fsd_matched_requests      matched       US3 (C7 extended) first requests byte-equal across P, P+ and T
//   fullsong.fsd_planted_negatives     negatives     US3 a changed format, sentence or arm validator is detected
//   fullsong.fsd_defaults              defaults      FR-011 no fsd block and today's lines without the new options
// MG-3820 (the position of each issue in that text):
//   fullsong.issue_text_positions         positions       P+ and T are sent the same lines, each with its position
//   fullsong.issue_text_positions_limits  positionLimits  counts, sort and cut first, no guessed position
//   fullsong.issue_text_hash              textHash        the old and the new hash in the record, the old pin refused
//   fullsong.repair_turn_location     repairTurnLocation    MG-3817 the repair turn names every issue's place when switched on
//   fullsong.repair_preserves_notes   repairPreservesNotes  MG-3818 the record lists what a repair did to the correct notes
//   fullsong.record_tool_selections   recordToolSelections  MG-3819 generator notes, tool selections and own notes told apart
//   backlog.cap_0056.ac02_accept_on_check_cli  acceptOnCheck  MG-1342 the draft the check accepted is the answer
// MG-4717 (no raw track name in text sent to a model):
//   fullsong.raw_name_planted       rawNamePlanted    US1 planted names, every attempt, three provider chains, outbound bytes
//   fullsong.raw_name_formatter     rawNameFormatter  US1 the window's words, entry places, today's bytes for plain names
//   fullsong.raw_name_private_mark  rawNamePrivate    US2 a marked song is refused before any send; the formatter never names it
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cctype>
#include <cstdio>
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
#include "midigenesis/ai/sent_names.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/window_answers.h"
#include "midigenesis/workspace/store.h"

using namespace mg;

namespace {

// Frozen copies (spec Assumptions: any change is a new MG id).
const char* kFrozenIssueTextSha256 = "f3e8ba12483a6b170b75f6e3168dacf2eac455d62be4ab7e68e24bb287aee37b";
const char* kFrozenPositionsSha256 = "b0053d7eac830b6c59b158b35e689a64165ad6426d155cf914097f0d6ab9b396";  // MG-3820
const char* kFrozenRepairTextSha256 = "01a51322219d2bf3992fd2f9ed14e02ecb96682ea4240fcd1a54f9af6cb197d2";  // MG-4717 (MG-3817 was 22d11c57...0284)
// MG-4717 FR-008: the first request of every window of the offline reference (the task field changed from the name key to
// track<i>); records of the old bytes are a separate arm, never pooled
const char* kFrozenFirstRequestSha256 = "3cc002735ebd5fe4ffa3652a7ee0ac0299fde853541aef3dd341866098c47de1";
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
// The user turn of the first request that asks for a repair, as the transport saw it ("" = none).
std::string repairTurn(const std::vector<std::string>& requests) {
    for (const auto& q : requests)
        if (q.find("\"repair\":1") != std::string::npos) return q.substr(q.rfind("user: "));
    return {};
}
// Its "issue_lines" ({} when it has none).
std::vector<std::string> repairLines(const std::string& turn) {
    const auto parsed = Json::parse(turn.substr(std::min<std::size_t>(6, turn.size())));
    std::vector<std::string> out;
    if (parsed.ok() && parsed.value().isObject())
        for (const auto& line : parsed.value()["issue_lines"].asArray()) out.push_back(line.asString());
    return out;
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
// `w`'s entry of the fsd record.
Json windowRecord(const Json& result, const std::string& key) {
    for (const auto& win : result["fsd"]["windows"].asArray())
        if (win["key"].asString() == key) return win;
    return Json();
}
struct Windows {
    Composition reference;
    std::vector<orch::StudyWindow> all;
    orch::StudyWindow first;   // the first harmony window: it runs against the skeleton draft
    orch::StudyWindow withNotes;  // the first window whose valid answer adds notes (the harmony windows' is empty)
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
    for (const auto& x : w.all)
        if (!orch::windowPatch(w.reference, x).add.empty()) {
            w.withNotes = x;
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
    void record();
    void formatter();
    void planFeedback();
    void strictOptions();
    void matched();
    void negatives();
    void defaults();
    void positions();
    void positionLimits();
    void textHash();
    void repairTurnLocation();
    void repairPreservesNotes();
    void recordToolSelections();
    void acceptOnCheck();
    void rawNamePlanted();
    void rawNameFormatter();
    void rawNamePrivate();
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
        int previousSeen = 0;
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
                if (q.find(std::string("\"task\":\"") + orch::windowSentTask(orch::studySkeleton(w_.reference), w_.first) + "\"") == std::string::npos || q.find(kFeedbackHead) == std::string::npos) continue;
                const auto check = orch::checkWindowDraft(orch::studySkeleton(w_.reference), orch::windowScope(w_.reference, w_.first), feedbackDraft(q, orch::studySkeleton(w_.reference)));
                QVERIFY(!check.accepted);
                // the model's previous answer stands before the feedback: the rejected draft with its wrong pitch
                const auto previous = Json::parse(feedbackDraft(q, orch::studySkeleton(w_.reference)));
                QVERIFY(previous.ok());
                const Json rejected = previous.value();
                QCOMPARE(rejected["patch"]["add"].asArray().back()["pitch"].asInt(), std::int64_t(200));
                ++previousSeen;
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
            QCOMPARE(previousSeen, 1);
        }
    }
}

// MG-3820 AC-1: the text the model is really sent (recorded at the adapter, after the privacy layer) ends each line with the
// position of the wrong note, the same bytes in arm P+ and in arm T's window_check_draft result.
void TestFsdSameCall::positions() {
    // a late window with notes of its own, so that a wrong count of the note, the section or the bar shows
    const auto late = std::find_if(w_.all.rbegin(), w_.all.rend(), [&](const orch::StudyWindow& w) {
        return w.section >= 1 && w.fromBar > 8 && !orch::windowPatch(w_.reference, w).add.empty();
    });
    QVERIFY(late != w_.all.rend());
    QVERIFY(late->section >= 1 && late->fromBar > 8);
    const QString key = QString::fromStdString("keys:" + late->key);
    const auto aliases = ai::effectiveTrackAliases(ai::songTrackAliases(w_.reference));
    // the script appends its two wrong notes, both at the window's first tick, to the window's own notes
    const std::size_t firstWrong = orch::windowPatch(w_.reference, *late).add.size();
    QVERIFY(firstWrong > 0);
    const std::string section = ", section " + std::to_string(late->section);
    const std::string place = "; counted from 1: bar " + std::to_string(late->fromBar) + ", beat 1)";
    const std::string noTrack = "ingest.track [path] the track does not exist in the base version (counted from 0: added note " +
                                std::to_string(firstWrong) + section + place;
    const std::string badPitch = "ingest.range [path] pitch must be 0..127 (counted from 0: added note " + std::to_string(firstWrong + 1) + section +
                                 "; track " + ai::replaceTrackNames(late->track, aliases, false) + place;

    const QString outP = fresh("positions-p");
    const Run p = recorded(mock(outP, "plan_feedback", "fsd_check_tool", key) + QStringList{"--check-draft-metric", "no"}, outP);
    QCOMPARE(p.rc, 0);
    QCOMPARE(p.requests.size(), std::size_t(2));
    const std::vector<std::string> toP = feedbackLines(p.requests[1]);
    QCOMPARE(toP.size(), std::size_t(3));
    QVERIFY2(std::count(toP.begin(), toP.end(), noTrack) == 1, qPrintable(QString::fromStdString(p.requests[1].substr(p.requests[1].size() - 900))));
    QVERIFY(std::count(toP.begin(), toP.end(), badPitch) == 1);

    const QString outT = fresh("positions-t");
    const Run t = recorded(mock(outT, "tool_use", "fsd_check_tool", key) + QStringList{"--rich-tools", "yes", "--check-draft-metric", "no"}, outT);
    QCOMPARE(t.rc, 0);
    QCOMPARE(t.requests.size(), std::size_t(2));
    const std::string head = "tool_result: ";
    const auto at = t.requests[1].rfind(head);
    QVERIFY(at != std::string::npos);
    const std::size_t from = at + head.size();
    const auto result = Json::parse(t.requests[1].substr(from, t.requests[1].find('\n', from) - from));
    QVERIFY(result.ok());
    const Json sent = result.value();
    std::vector<std::string> toT;
    for (const auto& line : sent["issues"].asArray()) toT.push_back(line.asString());
    QVERIFY(toT == toP);
    QVERIFY(!sent["accepted"].asBool());
}

// MG-3820 AC-1, AC-2: every kind of entry, its counts, and what gets no position.
void TestFsdSameCall::positionLimits() {
    Composition song;
    song.tracks.resize(1);
    song.tracks[0].name = "Piano";
    song.sections.resize(2);
    song.sections[0].bars = 1;
    song.sections[1].startBar = 1;
    song.sections[1].bars = 1;
    const Json draft = Json::parse(R"({"findings":[{"bar":2,"message":"m","track":"Piano"},{"bar":0,"message":"m"}],"patch":{"add":[
        {"track":"Piano","start":600},{"track":"private words","start":7680},{"track":"Piano","start":-1},{"track":5,"start":"x"}],
        "remove":[7],"modify":[{"id":7,"pitch":200},{"id":7,"start":2400}]}})").value();
    const auto at = [&](const char* path) { return QString::fromStdString(orch::issuePosition(song, draft, {"c", path, "m"})); };
    QCOMPARE(at("/patch/add/0/pitch"), QString("counted from 0: added note 0, section 0; track Piano; counted from 1: bar 1, beat 2"));
    QCOMPARE(at("/patch/add/1/track"), QString("counted from 0: added note 1; counted from 1: bar 5, beat 1"));  // no section, not the song's track
    QCOMPARE(at("/patch/add/2/start"), QString("counted from 0: added note 2; track Piano"));                    // no valid start
    QCOMPARE(at("/patch/add/3"), QString("counted from 0: added note 3"));
    QCOMPARE(at("/patch/remove/0"), QString("counted from 0: removed note 0"));  // the draft gives only an id
    QCOMPARE(at("/patch/modify/0/pitch"), QString("counted from 0: changed note 0"));
    QCOMPARE(at("/patch/modify/1/start"), QString("counted from 0: changed note 1, section 1; counted from 1: bar 2, beat 2"));
    QCOMPARE(at("/findings/0/bar"), QString("counted from 0: finding 0, section 1; track Piano; counted from 1: bar 2"));  // a finding has no beat
    QCOMPARE(at("/findings/1/bar"), QString("counted from 0: finding 1"));
    const char* const none[] = {"", "/patch", "/footprint", "/summary", "/patch/add", "/patch/add/4/pitch", "/patch/add/x", "/patch/add/0x", "lock:note:7"};
    for (const char* path : none) {
        QCOMPARE(at(path), QString());
        const auto line = orch::formatIssueLinesWithPositions(song, draft, {{"c", path, "m"}});
        QVERIFY(line == orch::formatIngestIssueLines({{"c", path, "m"}}));
    }
    QCOMPARE(QString::fromStdString(orch::formatUnparsableDraftLine()), QString("ingest.json: the draft is not valid JSON"));
    QVERIFY(orch::checkWindowDraft(song, orch::IngestScope::song("r"), "not JSON").lines == std::vector<std::string>{orch::formatUnparsableDraftLine()});
    // sorted and cut first: with 25 issues each told line is the line without a position plus its own suffix
    Json many = Json::object();
    orch::NotePatch patch;
    std::vector<orch::IngestIssue> issues;
    for (int i = 0; i < 25; ++i) {
        patch.add.push_back({"Piano", 200, 480 * i, 60, 90});
        issues.push_back({"ingest.range", "/patch/add/" + std::to_string(i) + "/pitch", "pitch must be 0..127"});
    }
    many["patch"] = orch::notePatchToJson(patch);
    const auto bare = orch::formatIngestIssueLines(issues), told = orch::formatIssueLinesWithPositions(song, many, issues);
    QCOMPARE(told.size(), orch::kIssueLineLimit);
    for (std::size_t i = 0; i < told.size(); ++i) {
        const std::string number = bare[i].substr(24, bare[i].find("/pitch") - 24);  // after "ingest.range /patch/add/"
        const std::string start = bare[i] + " (counted from 0: added note " + number;
        QVERIFY2(told[i].rfind(start, 0) == 0, qPrintable(QString::fromStdString(told[i])));
        QVERIFY(told[i][start.size()] == ',' || told[i][start.size()] == ';');
    }
}

// MG-3820 AC-3: the record holds the hash of the text in use beside the hash of the text without positions; a run pinned to
// the old text is refused.
void TestFsdSameCall::textHash() {
    QCOMPARE(QString::fromStdString(orch::issueTextWithPositionsSha256()), QString(kFrozenPositionsSha256));
    QCOMPARE(QString::fromStdString(orch::issueTextFormatSha256()), QString(kFrozenIssueTextSha256));
    const QString key = QString::fromStdString("keys:" + w_.first.key);
    const QString out = fresh("hash"), rich = fresh("hash-rich"), old = fresh("hash-old");
    QCOMPARE(run(mock(out, "plan_feedback", "window_ok", key)), 0);
    QCOMPARE(run(mock(rich, "tool_use", "window_ok", key) + QStringList{"--rich-tools", "yes"}), 0);
    const Json fsd = readJson(out + "/result.json")["fsd"], text = readJson(rich + "/result.json")["issue_text"];
    for (const Json* record : {&fsd, &text}) {
        QCOMPARE(QString::fromStdString((*record)["issue_text_sha256"].asString()), QString(kFrozenPositionsSha256));
        QCOMPARE(QString::fromStdString((*record)["issue_text_without_positions_sha256"].asString()), QString(kFrozenIssueTextSha256));
    }
    QCOMPARE(run(mock(old, "plan_feedback", "window_ok", key) + QStringList{"--issue-text-sha256", kFrozenIssueTextSha256}), 7);
    QVERIFY(!QFileInfo::exists(old));
    // FR-008: a checkpoint of a run with other issue text is refused by name; nothing is written or sent.
    for (const QStringList& kind : {QStringList{"plan_feedback"}, QStringList{"tool_use", "--rich-tools", "yes"}}) {
        const QString cp = fresh("text-checkpoint.jsonl"), refused = fresh("hash-refused");
        const auto resumed = [&](const QString& to) { return run(mock(to, kind.first(), "window_ok", key) + kind.mid(1) + QStringList{"--checkpoint", cp}); };
        QCOMPARE(resumed(fresh("hash-first")), 0);
        QCOMPARE(resumed(fresh("hash-again")), 0);  // the same text resumes
        QFile file(cp);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QByteArray other = file.readAll();
        file.close();
        const QByteArray setting = QByteArray("\"issue_text_in_use_sha256\":\"");
        QCOMPARE(other.count(setting + kFrozenPositionsSha256), 1);
        other.replace(setting + kFrozenPositionsSha256, setting + kFrozenIssueTextSha256);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QCOMPARE(file.write(other), qint64(other.size()));
        file.close();
        QCOMPARE(resumed(refused), 2);
        QVERIFY(noTransport());
        QVERIFY(!QFileInfo::exists(refused) && !QFileInfo::exists(refused + "-work"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.readAll() == other);
    }
}

// MG-3817: with the option, the repair turn between two attempts names the place of every issue, the same bytes in every arm;
// without it, or with no, the turn keeps its codes only.
void TestFsdSameCall::repairTurnLocation() {
    const auto late = std::find_if(w_.all.rbegin(), w_.all.rend(), [&](const orch::StudyWindow& w) {
        return w.section >= 1 && w.fromBar > 8 && !orch::windowPatch(w_.reference, w).add.empty();
    });
    QVERIFY(late != w_.all.rend());
    const QString key = QString::fromStdString("keys:" + late->key);
    const std::string track = ai::replaceTrackNames(late->track, ai::effectiveTrackAliases(ai::songTrackAliases(w_.reference)), false);
    const std::size_t firstWrong = orch::windowPatch(w_.reference, *late).add.size();
    const std::string bar = std::to_string(late->fromBar), section = "section " + std::to_string(late->section);
    const std::string window = "the window: counted from 0: " + section + "; track " + track + "; counted from 1: bar " + bar +
                               ", beat 1 to the end of bar " + std::to_string(late->toBar);
    const std::string noTrack = "ingest.track [path] the track does not exist in the base version (counted from 0: added note " +
                                std::to_string(firstWrong) + ", " + section + "; counted from 1: bar " + bar + ", beat 1; " + window + ")";
    const std::string badPitch = "ingest.range [path] pitch must be 0..127 (counted from 0: added note " + std::to_string(firstWrong + 1) + ", " + section +
                                 "; track " + track + "; counted from 1: bar " + bar + ", beat 1)";
    const auto study = [&](const QString& variant, const QString& script, const QStringList& more) {
        const QString out = fresh("location-" + variant);
        QStringList args = mock(out, variant, script, key) + QStringList{"--check-draft-metric", "yes"} + more;
        if (variant == "plan_feedback") args << "--tool-turns" << "1";  // one draft per attempt, so the repair turn follows
        return recorded(args, out);
    };
    // the script, the number of lines and a line that must be there
    struct Case {
        QString script;
        std::size_t lines;
        std::vector<std::string> expected;
    };
    const std::vector<Case> cases = {{"fsd_invalid_then_valid", 3, {noTrack, badPitch}},
                                     {"fsd_25_issues", 25, {}},
                                     {"window_repair", 1, {"ingest.json: the draft is not valid JSON (" + window + ")"}}};
    for (const Case& c : cases) {
        std::string on, off;
        for (const QString& variant : QStringList{"plan_only", "plan_feedback", "tool_use"}) {
            const QString what = c.script + " " + variant;
            const Run with = study(variant, c.script, {"--repair-turn-location", "yes"});
            QVERIFY2(with.rc == 0, qPrintable(what));
            const std::string turn = repairTurn(with.requests);
            const auto lines = repairLines(turn);
            QVERIFY2(lines.size() == c.lines, qPrintable(what + ": " + QString::fromStdString(turn.substr(0, 1500))));
            for (const auto& e : c.expected)
                QVERIFY2(std::count(lines.begin(), lines.end(), e) == 1, qPrintable(what + ": " + QString::fromStdString(turn.substr(0, 3000))));
            for (const auto& line : lines)  // every line: a section, a track, a bar and a beat
                for (const std::string& part : {std::string("section "), "track " + track, std::string("bar "), std::string("beat ")})
                    QVERIFY2(line.find(part) != std::string::npos, qPrintable(QString::fromStdString(line)));
            if (on.empty()) on = turn;
            QVERIFY2(turn == on, qPrintable(what));
            QCOMPARE(QString::fromStdString(with.result["fsd"]["repair_turn_location"].asString()), QString("yes"));
            QCOMPARE(QString::fromStdString(with.result["fsd"]["repair_turn_text_sha256"].asString()), QString(kFrozenRepairTextSha256));

            // off: the codes only, and the same bytes whether the option is absent or no
            const Run without = study(variant, c.script, {});
            const std::string plain = repairTurn(without.requests);
            QVERIFY(!plain.empty());
            QVERIFY(plain.find("issue_lines") == std::string::npos && plain.find("counted from") == std::string::npos);
            if (off.empty()) off = plain;
            QVERIFY2(plain == off, qPrintable(what));
            QVERIFY(!without.result["fsd"].contains("repair_turn_location") && !without.result["fsd"].contains("repair_turn_text_sha256"));
            if (c.script != cases.front().script) continue;
            const Run no = study(variant, c.script, {"--repair-turn-location", "no"});
            QVERIFY2(without.requests == no.requests, qPrintable(what));
            QCOMPARE(QString::fromStdString(no.result["fsd"]["repair_turn_location"].asString()), QString("no"));
            QVERIFY(!no.result["fsd"].contains("repair_turn_text_sha256"));
        }
    }
    QVERIFY(noTransport());
    // the privacy rule: the layer every request passes sends a track name a person chose under its alias, in the entry's place
    // and in the window's
    Composition named;
    named.tracks.resize(1);
    named.tracks[0].name = "Song for Greta";
    named.tracks[0].id = 7;  // MG-4717: the window names its track by id
    named.sections.resize(1);
    named.sections[0].bars = 4;
    orch::NotePatch patch;
    patch.add = {{"Song for Greta", 200, 0, 480, 90}, {"no_such_track", 60, 0, 480, 90}};
    Json draft = Json::object();
    draft["patch"] = orch::notePatchToJson(patch);
    orch::StudyWindow place;  // MG-4717: built here, not copied from a window of the run (its key is never sent)
    place.track = "Song for Greta";
    place.trackId = 7;
    place.role = late->role;
    place.kind = late->kind;
    place.fromBar = 1;
    place.toBar = 4;
    const auto told = orch::formatRepairIssueLines(named, draft, {{"ingest.range", "/patch/add/0/pitch", "m"}, {"ingest.track", "/patch/add/1/track", "m"}},
                                                    {0, "Song for Greta", 1, 4, 7});
    ai::StructuredRequest request;
    request.turns = {{"user", orch::windowRequestText(named, place, 1, {"ingest.range", "ingest.track"}, told), {}, {}}};
    request.songTracks = ai::songTrackAliases(named);
    const std::string turn = "user: " + ai::sanitizeRequest(request, ai::PrivacyPolicy{}).turns.front().text;
    std::string lowered = turn;  // any case, also inside a word joined with '_' (J4717 B1: "song_for_greta")
    std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    QVERIFY2(lowered.find("greta") == std::string::npos, qPrintable(QString::fromStdString(turn)));
    QVERIFY2(turn.find("\"task\":\"track0@1-4\"") != std::string::npos, qPrintable(QString::fromStdString(turn)));
    const auto lines = repairLines(turn);
    QCOMPARE(lines.size(), std::size_t(2));
    for (const auto& line : lines) QVERIFY(line.find("track " + request.songTracks.front().alias) != std::string::npos);
    QCOMPARE(QString::fromStdString(orch::repairIssueTextSha256()), QString(kFrozenRepairTextSha256));

    // a wrong value: exit 2, nothing written
    const QString bad = fresh("location-bad");
    QCOMPARE(run(mock(bad, "plan_only", "window_ok", key) + QStringList{"--repair-turn-location", "maybe"}), 2);
    QVERIFY(!QFileInfo::exists(bad));

    // a run resumes only with the same setting
    const QString cp = fresh("location-checkpoint.jsonl"), refused = fresh("location-refused");
    const auto resumed = [&](const QString& to, const QString& value) {
        return run(mock(to, "plan_only", "window_ok", key) + QStringList{"--repair-turn-location", value, "--checkpoint", cp});
    };
    QCOMPARE(resumed(fresh("location-first"), "yes"), 0);
    QCOMPARE(resumed(fresh("location-again"), "yes"), 0);
    QCOMPARE(resumed(refused, "no"), 2);
    QVERIFY(!QFileInfo::exists(refused));

    // the dry run prices the longer request
    const auto dryRun = [&](const QString& value) {
        const QString out = fresh("location-dry");
        const int rc = run(mock(out, "plan_only", "window_ok", key) + QStringList{"--repair-turn-location", value, "--dry-run", "yes"});
        const Json dry = readJson(out + "/dry-run.json");
        return rc == 0 && dry["cells"].asArray().size() == 1 ? dry["cells"].asArray().front() : Json();
    };
    const Json yesCell = dryRun("yes"), noCell = dryRun("no");
    QVERIFY(yesCell.isObject() && noCell.isObject());
    QVERIFY(yesCell["requests"].asInt() == noCell["requests"].asInt());
    QVERIFY2(yesCell["first_input_tokens"].asInt() > noCell["first_input_tokens"].asInt(), qPrintable(QString::fromStdString(yesCell.dump())));
}

// MG-3818: a repaired answer is compared with the rejected one, entry by entry that no issue named.
void TestFsdSameCall::repairPreservesNotes() {
    Composition song;
    song.tracks.resize(2);
    song.tracks[0].name = "Piano";
    song.tracks[1].name = "Bass";
    const auto parsed = [](const char* text) { return Json::parse(text).value(); };
    const auto show = [](const std::vector<orch::AnswerEntry>& list) {
        QString out;
        for (const auto& e : list) {
            out += QString::fromStdString(e.kind) + " " + QString::number(e.number);
            for (const auto& f : e.fields) out += " " + QString::fromStdString(f);
            out += ";";
        }
        return out;
    };
    // 0 unchanged (and moved in the list), 1 wrong, 2 pitch changed, 3 moved in time, 4 removed, 5 and 6 equal notes of which one is kept
    const Json before = parsed(R"({"patch":{"add":[
        {"track":"Piano","start":0,"duration":480,"pitch":60,"velocity":90},{"track":"Piano","start":0,"duration":480,"pitch":200,"velocity":90},
        {"track":"Piano","start":480,"duration":480,"pitch":62,"velocity":90},{"track":"Bass","start":960,"duration":480,"pitch":40,"velocity":90},
        {"track":"Bass","start":1440,"duration":480,"pitch":30,"velocity":90},{"track":"Piano","start":1920,"duration":10,"pitch":70,"velocity":90},
        {"track":"Piano","start":1920,"duration":10,"pitch":70,"velocity":90}],
        "remove":[7,8,9],"modify":[{"id":1,"pitch":60},{"id":2,"pitch":61},{"id":3,"velocity":200},{"id":4,"pitch":5}]}})");
    const Json after = parsed(R"({"patch":{"add":[
        {"track":"Piano","start":1920,"duration":10,"pitch":70,"velocity":90},{"track":"Piano","start":480,"duration":480,"pitch":63,"velocity":80},
        {"track":"Bass","start":970,"duration":480,"pitch":40,"velocity":90},{"track":"Piano","start":0,"duration":480,"pitch":60,"velocity":90}],
        "remove":[8],"modify":[{"id":2,"pitch":61,"velocity":70},{"id":1,"pitch":60},{"id":3,"velocity":100}]}})");
    const std::vector<orch::IngestIssue> issues = {{"ingest.range", "/patch/add/1/pitch", "m"}, {"ingest.remove", "/patch/remove/0", "m"},
                                                   {"ingest.range", "/patch/modify/2/velocity", "m"}};
    const auto r = orch::compareRepair(song, before, issues, after);
    QCOMPARE(show(r.unchanged), QString("added note 0;added note 5;removed note 1;changed note 0;"));
    QCOMPARE(show(r.changed), QString("added note 2 pitch velocity;added note 3 start;changed note 1 velocity;"));
    QCOMPARE(show(r.removed), QString("added note 4;added note 6;removed note 2;changed note 3;"));
    QVERIFY(!r.issuesCut);
    QVERIFY(orch::compareRepair(song, before, {{"ingest.truncated", "", "m"}}, after).issuesCut);
    // the sent name of a track and its name in the song are the same track
    const ai::SentTrackNames names(song);
    Json sentName = before;
    for (Json& note : sentName["patch"]["add"].mutArray()) note["track"] = names.at(note["track"].asString() == "Piano" ? 0 : 1);
    QCOMPARE(orch::compareRepair(song, before, issues, sentName).changed.size(), std::size_t(0));
    QCOMPARE(orch::compareRepair(song, before, issues, sentName).removed.size(), std::size_t(0));

    // the run record: the script changes the first correct note's pitch and leaves out the last one
    const std::size_t notes = orch::windowPatch(w_.reference, w_.withNotes).add.size();
    QVERIFY(notes >= 3);
    const QString key = QString::fromStdString("keys:" + w_.withNotes.key);
    std::string first;
    for (const QString& variant : QStringList{"plan_only", "plan_feedback", "tool_use"}) {
        const auto study = [&](const QString& script) {
            const QString out = fresh("repair-" + variant);
            QStringList args = mock(out, variant, script, key) + QStringList{"--check-draft-metric", "yes"};
            if (variant != "plan_only") args << "--tool-turns" << "3";
            const Run ran = recorded(args, out);
            return ran.rc == 0 ? ran.result : Json();
        };
        const Json changedRun = study("fsd_repair_changes_note"), faithful = study("fsd_invalid_then_valid"), malformed = study("window_repair");
        const Json window = windowRecord(changedRun, w_.withNotes.key), kept = windowRecord(faithful, w_.withNotes.key);
        QVERIFY2(window["repairs"].asArray().size() == 1, qPrintable(variant + " " + QString::fromStdString(window.dump().substr(0, 2000))));
        const Json repair = window["repairs"].asArray().front();
        QCOMPARE(repair["from_check"].asInt(), std::int64_t(0));
        QCOMPARE(repair["to_check"].asInt(), std::int64_t(1));
        QCOMPARE(QString::fromStdString(repair["changed"].dump()), QString("[{\"fields\":[\"pitch\"],\"kind\":\"added note\",\"number\":0}]"));
        QCOMPARE(QString::fromStdString(repair["removed"].dump()), QString("[{\"kind\":\"added note\",\"number\":%1}]").arg(notes - 1));
        QCOMPARE(repair["unchanged"].asArray().size(), notes - 2);
        QVERIFY(!repair["issues_cut"].asBool());
        if (first.empty()) first = repair.dump();
        QVERIFY2(repair.dump() == first, qPrintable(variant));
        const Json good = kept["repairs"].asArray().front();
        QCOMPARE(good["unchanged"].asArray().size(), notes);
        QVERIFY(good["changed"].asArray().empty() && good["removed"].asArray().empty());
        QVERIFY(windowRecord(malformed, w_.withNotes.key)["repairs"].asArray().empty());  // no readable rejected answer

        // FR-005: both checks name the song version the window was written against
        std::string base;
        for (const Json* w : {&window, &kept}) {
            const Json revisions = (*w)["base_revisions"];
            QCOMPARE(revisions.asArray().size(), std::size_t(2));
            const std::string hash = revisions.asArray().front().asString();
            QCOMPARE(hash.size(), std::size_t(64));
            QVERIFY(revisions.asArray().back().asString() == hash);
            QVERIFY((*w)["repairs"].asArray().front()["base_revision_kept"].asBool());
            if (base.empty()) base = hash;
            QVERIFY(hash == base);
        }
    }
    QVERIFY(noTransport());
    // ... and that version is the draft the window's batch started from
    ws::MemoryWorkspaceStore store;
    auto service = ws::WorkspaceService::create(store, "study").take();
    orch::FullSongOptions o;
    o.variant = orch::WorkflowVariant::PlanOnly;
    o.critiqueRounds = 0;
    o.workers = 1;
    o.providers = [this]() -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<full_song_mocks::WindowMock>(w_.reference, w_.all, false); };
    const auto report = orch::runFullSongWorkflow(service, o);
    QVERIFY(report.ok());
    std::string planHash;
    for (const auto& s : report.value().stages)
        if (s.name == "plan") planHash = s.draftHash;
    int checked = 0;
    for (std::size_t i = 0; i < report.value().windows.size(); ++i) {
        const auto& record = report.value().windows[i];
        if (record.window.key != w_.first.key) continue;  // the first batch runs against the plan's draft
        ++checked;
        QVERIFY(!record.baseRevisions.empty());
        for (const auto& hash : record.baseRevisions) QCOMPARE(QString::fromStdString(hash), QString::fromStdString(planHash));
    }
    QCOMPARE(checked, 1);

    // an unreadable answer between two readable ones: the third answer is compared with the first (planted at the check)
    int drafts = 0;
    const std::string good = orch::roleResultDocument("planted", {}, orch::windowPatch(w_.reference, w_.withNotes)).dump();
    o.maxRepairs = 2;
    o.providerWindows = [this](const orch::StudyWindow& w) { return w.key == w_.withNotes.key; };
    o.draftValidator = [&](const Composition& base, const orch::IngestScope& scope, const std::string&) {
        orch::DraftCheck c = orch::checkWindowDraft(base, scope, ++drafts == 2 ? std::string("not JSON") : good);
        if (drafts == 1) c.accepted = false;
        return c;
    };
    ws::MemoryWorkspaceStore secondStore;
    auto secondService = ws::WorkspaceService::create(secondStore, "study").take();
    const auto second = orch::runFullSongWorkflow(secondService, o);
    QVERIFY(second.ok());
    QCOMPARE(drafts, 3);
    for (const auto& record : second.value().windows) {
        if (record.window.key != w_.withNotes.key) {
            QVERIFY(record.repairs.empty());
            continue;
        }
        QCOMPARE(record.repairs.size(), std::size_t(1));
        QCOMPARE(record.repairs.front().fromCheck, std::size_t(0));
        QCOMPARE(record.repairs.front().toCheck, std::size_t(2));
        QCOMPARE(record.repairs.front().unchanged.size(), notes);
    }
}

// MG-3819: the origin of each note of the accepted answer.
void TestFsdSameCall::recordToolSelections() {
    const auto call = [](orch::WindowToolNotes& notes, const char* tool, const char* input, const char* result, bool ok = true) {
        notes.call(tool, Json::parse(input).value(), ai::ToolOutcome{ok, result});
    };
    const auto note = [](Tick start, int pitch) { return orch::NoteAdd{"Lead", pitch, start, 10, 90}; };
    orch::WindowToolNotes notes;
    call(notes, "generator_melody", R"({"seed":1})",
         R"({"notes":[{"start":0,"duration":10,"pitch":60,"velocity":90},{"start":1,"duration":10,"pitch":61,"velocity":90}],"provenance":{"seed":1}})");
    // the generator's note given to another tool stays the generator's; a note first given to a tool stays a selection
    call(notes, "melody_vary", R"({"notes":[{"start":0,"duration":10,"pitch":60,"velocity":90},{"start":2,"duration":10,"pitch":62,"velocity":90}]})", "{}");
    call(notes, "generator_melody", R"({"seed":2})", R"({"notes":[{"start":2,"duration":10,"pitch":62,"velocity":90}],"provenance":{"seed":2}})");
    // a whole answer inside a call selects nothing, as an object or as text; nor does a failed call's text
    call(notes, "window_check_draft", R"({"draft":"{\"patch\":{\"add\":[{\"start\":3,\"duration\":10,\"pitch\":63,\"velocity\":90}]}}"})", "{}");
    call(notes, "score_notes", "{}", R"({"notes":[{"start":4,"duration":10,"pitch":64,"velocity":90}]})", false);
    call(notes, "score_notes", "{}", "not JSON");
    // ... but the notes the model gave to a failed call are its selection
    call(notes, "melody_vary", R"({"notes":[{"start":5,"duration":10,"pitch":65,"velocity":90}]})", "failed", false);
    QCOMPARE(notes.calls(), 7);
    QVERIFY(notes.originsOf({note(5, 65)}, true).toolSelection == std::vector<std::size_t>{0});
    QVERIFY(!notes.originsOf({}, false).allToolCallsSeen);
    const auto told = notes.originsOf({note(0, 60), note(1, 61), note(2, 62), note(3, 63), note(4, 64), note(1, 60)}, true);  // the last: a changed generator note
    QVERIFY(told.generator == (std::vector<std::size_t>{0, 1}));
    QVERIFY(told.toolSelection == (std::vector<std::size_t>{2}));
    QVERIFY(told.answer == (std::vector<std::size_t>{3, 4, 5}));
    QVERIFY(told.generatorTools == std::vector<std::string>{"generator_melody"} && told.selectionTools == std::vector<std::string>{"melody_vary"});

    // a scripted model that runs the real generator, reads the lead's notes and adds one note of its own
    const auto leadNotes = [&](int fromBar) {
        std::size_t n = 0;
        for (const auto& w : w_.all)
            if (w.kind == orch::TaskKind::Motif && w.fromBar == fromBar) n = orch::windowPatch(w_.reference, w).add.size();
        return n;
    };
    const auto window = std::find_if(w_.all.begin(), w_.all.end(), [&](const orch::StudyWindow& w) {
        return w.kind == orch::TaskKind::Orchestration && leadNotes(w.fromBar) >= 4;
    });
    QVERIFY(window != w_.all.end());
    const QString key = QString::fromStdString("keys:" + window->key);
    const QString outT = fresh("origins-t"), outP = fresh("origins-p");
    const Run t = recorded(mock(outT, "tool_use", "fsd_generator_and_tool", key) + QStringList{"--rich-tools", "yes", "--check-draft-metric", "no"}, outT);
    const Run p = recorded(mock(outP, "plan_only", "fsd_generator_and_tool", key) + QStringList{"--check-draft-metric", "no"}, outP);
    QCOMPARE(t.rc, 0);
    QCOMPARE(p.rc, 0);
    QVERIFY(noTransport());
    const Json accepted = windowRecord(t.result, window->key)["checks"];
    QVERIFY2(accepted.asArray().size() == 1 && accepted.asArray().front()["outcome"].asString() == "accepted",
             qPrintable(QString::fromStdString(accepted.dump() + "\n" + (t.requests.empty() ? std::string() : t.requests.back().substr(0, 6000)))));
    QCOMPARE(QString::fromStdString(windowRecord(t.result, window->key)["note_origins"].dump()),
             QString("{\"all_tool_calls_seen\":true,\"answer\":[5],\"generator\":[0,1,2],\"generator_tools\":[\"generator_melody\"],"
                     "\"selection_tools\":[\"score_notes\"],\"tool_selection\":[3,4]}"));
    QCOMPARE(QString::fromStdString(windowRecord(p.result, window->key)["note_origins"].dump()),
             QString("{\"all_tool_calls_seen\":true,\"answer\":[0],\"generator\":[],\"generator_tools\":[],\"selection_tools\":[],\"tool_selection\":[]}"));
    // every window composed by the native engine: all its notes, and only those, are generator output
    int nativeWithNotes = 0;
    for (const auto& w : w_.all) {
        if (w.key == window->key) continue;
        const Json origins = windowRecord(t.result, w.key)["note_origins"];
        const std::size_t count = orch::windowPatch(w_.reference, w).add.size();
        QCOMPARE(origins["generator"].asArray().size(), count);
        QVERIFY(origins["tool_selection"].asArray().empty() && origins["answer"].asArray().empty());
        QCOMPARE(QString::fromStdString(origins["generator_tools"].dump()), QString(count ? "[\"native engine\"]" : "[]"));
        nativeWithNotes += count > 0;
    }
    QVERIFY(nativeWithNotes > 0);

    // an answer restored without running its tools: the record says that not every call was seen
    ws::MemoryWorkspaceStore store;
    auto service = ws::WorkspaceService::create(store, "study").take();
    orch::FullSongOptions o;
    o.variant = orch::WorkflowVariant::ToolUse;
    o.critiqueRounds = 0;
    o.workers = 1;
    o.providerWindows = [&](const orch::StudyWindow& w) { return w.key == w_.withNotes.key; };
    o.providers = [this]() -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<full_song_mocks::WindowMock>(w_.reference, w_.all, true); };
    o.toolLoopRunner = [this](ai::ModelProvider&, const ai::StructuredRequest&, const std::vector<ai::ClientTool>&, const ai::ToolLoopOptions&) {
        ai::ToolLoopResult restored;
        restored.ok = true;
        restored.toolCallsExecuted = 1;
        restored.text = orch::roleResultDocument("restored", {}, orch::windowPatch(w_.reference, w_.withNotes)).dump();
        return restored;
    };
    const auto report = orch::runFullSongWorkflow(service, o);
    QVERIFY(report.ok());
    int restoredWindows = 0;
    for (const auto& record : report.value().windows)
        if (record.window.key == w_.withNotes.key) {
            ++restoredWindows;
            QVERIFY(!record.origins.allToolCallsSeen);
            QCOMPARE(record.origins.answer.size(), orch::windowPatch(w_.reference, w_.withNotes).add.size());
        }
    QCOMPARE(restoredWindows, 1);
}

// FR-010, FR-014: the run record shows each check's outcome and reason, the same in every arm, for wrong notes and for an
// answer that is not JSON; a rejected draft leaves nothing in the song.
void TestFsdSameCall::record() {
    QVERIFY(!w_.withNotes.key.empty());
    const QString key = QString::fromStdString("keys:" + w_.withNotes.key);
    std::string first, malformed, finalHash;
    for (const QString& variant : QStringList{"plan_only", "plan_feedback", "tool_use"}) {
        const auto study = [&](const QString& script) {
            const QString out = fresh("record-" + variant);
            QStringList args = mock(out, variant, script, key) + QStringList{"--check-draft-metric", "yes"};
            if (variant != "plan_only") args << "--tool-turns" << "3";  // plan_only sends one request per attempt
            const Run r = recorded(args, out);
            return r.rc == 0 ? r.result : Json();
        };
        const Json clean = study("window_ok"), wrong = study("fsd_invalid_then_valid"), bad = study("window_repair");
        const Json wrongWindow = windowRecord(wrong, w_.withNotes.key), badWindow = windowRecord(bad, w_.withNotes.key);
        QCOMPARE(wrongWindow["checks"].asArray().size(), std::size_t(2));
        const Json rejected = wrongWindow["checks"].asArray().front(), accepted = wrongWindow["checks"].asArray().back();
        QCOMPARE(QString::fromStdString(rejected["outcome"].asString()), QString("quarantined"));
        QCOMPARE(rejected["issues"].asArray().size(), std::size_t(3));
        const std::string text = rejected["issues"].dump();
        QVERIFY(text.find("/pitch: pitch must be 0..127") != std::string::npos);
        QCOMPARE(QString::fromStdString(accepted["outcome"].asString()), QString("accepted"));
        QCOMPARE(accepted["issues"].asArray().size(), std::size_t(0));
        QVERIFY(badWindow["checks"].asArray().size() >= 2);
        const Json notJson = badWindow["checks"].asArray().front();
        QCOMPARE(QString::fromStdString(notJson.dump()),
                 QString("{\"issues\":[\"ingest.json: the draft is not valid JSON\"],\"outcome\":\"quarantined\"}"));
        if (first.empty()) {
            first = rejected.dump();
            malformed = notJson.dump();
            finalHash = clean["report"]["final"]["hash"].asString();
            QVERIFY(!finalHash.empty());
        }
        QVERIFY2(rejected.dump() == first, qPrintable(variant));
        QVERIFY2(notJson.dump() == malformed, qPrintable(variant));
        for (const Json* run : {&clean, &wrong, &bad})
            QCOMPARE(QString::fromStdString((*run)["report"]["final"]["hash"].asString()), QString::fromStdString(finalHash));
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
        // the first 20 of the shared check's lines, in its order, as the privacy layer sends them
        const Composition skeleton = orch::studySkeleton(w_.reference);
        const auto check = orch::checkWindowDraft(skeleton, orch::windowScope(w_.reference, w_.first), feedbackDraft(r.requests[1], skeleton));
        QCOMPARE(check.issuesTotal, std::size_t(25));
        ai::StructuredRequest expected;
        expected.turns = {{"user", orch::planFeedbackTurn(check.lines), {}, {}}};
        expected.songTracks = ai::songTrackAliases(skeleton);
        const std::string sent = ai::sanitizeRequest(expected, ai::PrivacyPolicy{}).turns.front().text;
        QVERIFY(feedbackLines("user: " + sent + "\n") == lines);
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

// MG-1342: with --accept-on-check yes the draft window_check_draft accepted is the answer byte for byte and nothing more is
// asked; the records say so. Without the option nothing changes. Refused where the run cannot stop between tool turns.
void TestFsdSameCall::acceptOnCheck() {
    const QString key = QString::fromStdString("keys:" + w_.withNotes.key);
    const QStringList tools{"--rich-tools", "yes", "--check-draft-metric", "no"};
    const auto answers = [](const QString& out) {
        std::vector<Json> rows;
        for (const auto& line : readBytes(out + "/records/answers.jsonl").split('\n'))
            if (auto j = Json::parse(line.toStdString()); j.ok() && j.value().isObject()) rows.push_back(j.value());
        return rows;
    };
    const QString outOn = fresh("accept-on");
    const Run on = recorded(mock(outOn, "tool_use", "accept_on_check", key) + tools + QStringList{"--accept-on-check", "yes"}, outOn);
    QCOMPARE(on.rc, 0);
    QCOMPARE(on.requests.size(), std::size_t(2));  // the rejected draft, the accepted draft, no answer turn
    QVERIFY(on.result["accept_on_check"].asBool());
    const auto rowsOn = answers(outOn);
    QVERIFY2(rowsOn.size() == 1, readBytes(outOn + "/records/answers.jsonl").constData());
    QCOMPARE(QString::fromStdString(rowsOn[0]["answer_source"].asString()), QString("check"));
    QCOMPARE(rowsOn[0]["from_check"].asInt(), std::int64_t(2));
    QVERIFY(rowsOn[0]["accepted"].asBool());
    QVERIFY(!rowsOn[0]["request_id"].asString().empty());
    const QByteArray kept = readBytes(outOn + "/records/" + QString::fromStdString(rowsOn[0]["bytes_file"].asString()));
    QVERIFY2(kept.startsWith("  {") && kept.endsWith("} \n") && kept.contains("scripted mock window"), kept.constData());
    QCOMPARE(windowRecord(on.result, w_.withNotes.key)["validation_calls"].asInt(), std::int64_t(1));

    const QString outOff = fresh("accept-off");
    const Run off = recorded(mock(outOff, "tool_use", "accept_on_check", key) + tools, outOff);
    QCOMPARE(off.rc, 0);
    QCOMPARE(off.requests.size(), std::size_t(3));
    QVERIFY(!off.result.contains("accept_on_check"));
    const auto rowsOff = answers(outOff);
    QCOMPARE(rowsOff.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(rowsOff[0]["answer_source"].asString()), QString("provider"));
    QVERIFY(!rowsOff[0].contains("from_check"));
    QVERIFY(readBytes(outOff + "/records/" + QString::fromStdString(rowsOff[0]["bytes_file"].asString())).contains("a later answer"));

    // Refused before anything is written or sent.
    const QStringList yes{"--accept-on-check", "yes"};
    const QStringList cli{"--provider", "claude", "--mock", "yes", "--backend", "cli", "--cli-program", QStringLiteral(MG_FAKE_CLAUDE),
                          "--cli-program-args", QStringLiteral(MG_FAKE_CLAUDE_PROGRAM), "--cli-version", "0.0.0-fake (test)", "--windows", key,
                          "--variant", "tool_use", "--dry-run", "yes"};
    const QString outBad = fresh("accept-bad"), outCli = fresh("accept-cli");
    for (const QStringList& args : {mock(outBad, "plan_only", "window_ok", key) + yes, mock(outBad, "tool_use", "window_ok", key) + yes,
                                    mock(outBad, "tool_use", "window_ok", key) + tools + QStringList{"--accept-on-check", "maybe"},
                                    mock(outBad, "tool_use", "window_ok", key) + tools + yes + QStringList{"--comparison", "yes"},
                                    cli + tools + yes + QStringList{"--out", outBad}}) {
        QCOMPARE(run(args), 2);
        QVERIFY(spyZero());
        QVERIFY(!QFileInfo::exists(outBad));
    }
    QCOMPARE(run(cli + tools + QStringList{"--out", outCli}), 0);  // the option alone is what the CLI backend refuses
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
    QCOMPARE(run(mock(out, "plan_only", "window_ok", key) + QStringList{"--issue-text-sha256", kFrozenPositionsSha256}), 0);
    const Json fsd = readJson(out + "/result.json")["fsd"];
    QCOMPARE(QString::fromStdString(fsd["issue_text_sha256"].asString()), QString(kFrozenPositionsSha256));
    QCOMPARE(QString::fromStdString(fsd["issue_text_pinned"].asString()), QString(kFrozenPositionsSha256));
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

// ---------------- MG-4717: no raw track name in text sent to a model ----------------
namespace {
// Every request the provider below the chain receives, as wire text: system, each turn's role and text, earlier tool-call
// inputs, tool results and tool descriptions. songTracks, content and the other local fields are never sent.
class CaptureProvider final : public ai::ModelProvider {
public:
    std::vector<std::string> sent;
    std::string name() const override { return "capture"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        std::string bytes = "system: " + r.system + "\n";
        for (const auto& t : r.turns) {
            bytes += t.role + ": " + t.text + "\n";
            for (const auto& c : t.toolCalls) bytes += "tool_call " + c.name + " " + c.input.dump() + "\n";
            for (const auto& x : t.toolResults) bytes += "tool_result " + x.content + "\n";
        }
        for (const auto& d : r.tools) bytes += "tool " + d.name + ": " + d.description + "\n";
        sent.push_back(std::move(bytes));
        return ai::StructuredResponse{true, "{}"};
    }
};
// Check (1) of the spec (J4717 revision): a word ends at any character that is not a letter or a digit, '_' included.
bool wordByte(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }
std::string lowerText(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
// Whole-word, case-insensitive occurrences of `name` in `bytes`, raw and in its JSON-escaped form ('_' splits words).
int wholeWordCount(const std::string& bytes, const std::string& name) {
    std::string escaped = Json(name).dump();
    escaped = escaped.substr(1, escaped.size() - 2);
    std::vector<std::string> forms{name};
    if (escaped != name) forms.push_back(escaped);
    const std::string hay = lowerText(bytes);
    int n = 0;
    for (const auto& form : forms) {
        if (form.empty()) continue;
        const std::string needle = lowerText(form);
        for (std::size_t at = hay.find(needle); at != std::string::npos; at = hay.find(needle, at + 1)) {
            const bool startOk = at == 0 || !wordByte(needle.front()) || !wordByte(hay[at - 1]);
            const bool endOk = at + needle.size() >= hay.size() || !wordByte(needle.back()) || !wordByte(hay[at + needle.size()]);
            if (startOk && endOk) ++n;
        }
    }
    return n;
}
// Check (2): a plain case-insensitive substring search, raw and JSON-escaped, for fields built from a name.
bool hasSubstring(const std::string& field, const std::string& name) {
    std::string escaped = Json(name).dump();
    escaped = escaped.substr(1, escaped.size() - 2);
    const std::string hay = lowerText(field);
    return hay.find(lowerText(name)) != std::string::npos || hay.find(lowerText(escaped)) != std::string::npos;
}
// The sent task: "track", optional digits, "@", digits, "-", digits.
bool taskForm(const std::string& t) {
    std::size_t i = 0;
    if (t.rfind("track", 0) != 0) return false;
    i = 5;
    while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) ++i;
    if (i >= t.size() || t[i++] != '@') return false;
    const std::size_t a = i;
    while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) ++i;
    if (i == a || i >= t.size() || t[i++] != '-') return false;
    const std::size_t b = i;
    while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) ++i;
    return i > b && i == t.size();
}
Track plantedTrack(const std::string& name, StableId id, TrackRole role) {
    Track t;
    t.name = name;
    t.id = id;
    t.role = role;
    return t;
}
Composition plantedSong(std::vector<Track> tracks) {
    Composition c;
    c.tracks = std::move(tracks);
    c.sections.resize(1);
    c.sections[0].bars = 4;
    return c;
}
orch::StudyWindow plantedWindow(const Track& t) {
    orch::StudyWindow w;
    w.track = t.name;
    w.trackId = t.id;
    w.kind = orch::TaskKind::Motif;
    w.role = "melody";
    w.fromBar = 1;
    w.toBar = 4;
    w.key = "planted@1-4";
    return w;
}
// The user turn of each attempt of one window, as the route builds it: the first request, a repair after a draft that is not
// JSON, a repair after a draft with issues (the draft names the window by its own name and a track the song does not have),
// and the plan-feedback turn after that draft (the check's lines, full_song_workflow.cpp:783). The draft itself, resent as
// the model's own words, is not part of the planted bytes.
std::vector<std::string> attemptTurns(const Composition& base, const orch::StudyWindow& w) {
    const orch::WindowPlace place{w.section, w.track, w.fromBar, w.toBar, w.trackId};
    orch::NotePatch patch;
    patch.add = {{w.track, 200, 0, 480, 90}, {"no_such_track", 60, 0, 480, 90}};
    Json draft = Json::object();
    draft["patch"] = orch::notePatchToJson(patch);
    const std::vector<orch::IngestIssue> issues = {{"ingest.range", "/patch/add/0/pitch", "m"}, {"ingest.track", "/patch/add/1/track", "m"}};
    return {orch::windowRequestText(base, w, 0),
            orch::windowRequestText(base, w, 1, {"ingest.json"}, orch::formatRepairIssueLines(base, Json(), {}, place)),
            orch::windowRequestText(base, w, 2, {"ingest.range", "ingest.track"}, orch::formatRepairIssueLines(base, draft, issues, place)),
            orch::planFeedbackTurn(orch::checkWindowDraft(base, orch::IngestScope::bars(w.role, w.fromBar, w.toBar, {w.track}), draft.dump()).lines)};
}
enum class Chain { Withheld, Shared, None };
// The bytes the provider receives for every attempt through one chain.
std::vector<std::string> outbound(const Composition& base, const orch::StudyWindow& w, Chain chain, const std::vector<std::string>& terms = {}) {
    CaptureProvider capture;
    ai::PrivacyPolicy policy;
    policy.shareTrackNames = chain == Chain::Shared;
    policy.personalTerms = terms;
    ai::PrivacyFilteredProvider filtered(capture, policy);
    ai::ModelProvider& below = chain == Chain::None ? static_cast<ai::ModelProvider&>(capture) : filtered;
    ai::SongScopedProvider scoped(below, base, [] { return PrivateMarks{}; });
    for (const auto& turn : attemptTurns(base, w)) {
        ai::StructuredRequest r;
        r.model = "mock-model";
        r.system = "Write the window.";
        r.turns = {{"user", turn, {}, {}}};
        (void)scoped.send(r);
    }
    return capture.sent;
}
}  // namespace

// US1 (FR-001..FR-004, FR-007; SC-001, SC-003): planted names never reach a model, in any attempt, through any chain.
void TestFsdSameCall::rawNamePlanted() {
    // Each plant fails with the fix removed in the chains it names (J4717): duplicates in chains b and c, where no alias stands
    // in; the multi-word name through the task field with names withheld and with a personal term shared.
    struct Plant {
        const char* what;
        Composition reference, base;
        std::size_t window;                 // index of the window's track in the reference
        std::string words, task;            // the model-facing track words and the sent task (chains b and c, no terms)
        std::vector<std::string> never;     // in no chain
        std::vector<std::string> withheld;  // also not in the withheld chain
        std::vector<std::string> terms = {};   // the person's personal terms in the shared chain
        std::vector<std::string> shared = {};  // also not in the shared chain
    };
    const std::string control = std::string("Line\nTwo") + '\x07' + "Bell";
    std::vector<Plant> plants;
    {
        const Composition song = plantedSong({plantedTrack("Velvet", 11, TrackRole::Lead), plantedTrack("Velvet", 12, TrackRole::Bass)});
        plants.push_back({"duplicate", song, song, 1, "track at position 1 (counted from 0)", "track1@1-4", {"Velvet"}, {}});
    }
    {
        const Composition ref = plantedSong({plantedTrack("Harbour", 21, TrackRole::Lead), plantedTrack("Line", 22, TrackRole::Bass)});
        Composition renamed = ref;
        renamed.tracks[0].name = "Quay";
        plants.push_back({"renamed", ref, renamed, 0, "Quay", "track0@1-4", {"Harbour"}, {"Quay"}});
        Composition gone = ref;
        gone.tracks[0] = plantedTrack("Quay", 23, TrackRole::Lead);
        plants.push_back({"renamed, id gone", ref, gone, 0, "the window's track", "track@1-4", {"Harbour", "Quay"}, {}});
    }
    {
        const Composition song = plantedSong({plantedTrack("Jo", 31, TrackRole::Lead), plantedTrack("Bassline", 32, TrackRole::Bass)});
        plants.push_back({"two characters", song, song, 0, "track at position 0 (counted from 0)", "track0@1-4", {"Jo"}, {}});
    }
    {
        const Composition song = plantedSong({plantedTrack(control, 41, TrackRole::Lead), plantedTrack(control, 42, TrackRole::Bass)});
        plants.push_back({"control characters", song, song, 1, "track at position 1 (counted from 0)", "track1@1-4", {control, "Line\nTwo", "Bell"}, {}});
    }
    {
        const Composition song = plantedSong({plantedTrack("Song for Greta", 51, TrackRole::Lead), plantedTrack("Bassline", 52, TrackRole::Bass)});
        plants.push_back({"multi-word", song, song, 0, "Song for Greta", "track0@1-4", {}, {"Song for Greta", "greta"}, {"Greta"}, {"greta"}});
    }
    const QString logDir = qEnvironmentVariable("MG4717_OUTBOUND_DIR");
    for (const auto& p : plants) {
        const orch::StudyWindow w = plantedWindow(p.reference.tracks[p.window]);
        for (const Chain chain : {Chain::Withheld, Chain::Shared, Chain::None}) {
            const auto sent = outbound(p.base, w, chain, chain == Chain::Shared ? p.terms : std::vector<std::string>{});
            const QString what = QString("%1, chain %2").arg(p.what).arg(static_cast<int>(chain));
            QVERIFY2(sent.size() == 4, qPrintable(what));
            std::vector<std::string> banned = p.never;
            if (chain == Chain::Withheld) banned.insert(banned.end(), p.withheld.begin(), p.withheld.end());
            if (chain == Chain::Shared) banned.insert(banned.end(), p.shared.begin(), p.shared.end());
            for (std::size_t a = 0; a < sent.size(); ++a) {
                const QString at = what + QString(", attempt %1: ").arg(a) + QString::fromStdString(sent[a]);
                for (const auto& name : banned) QVERIFY2(wholeWordCount(sent[a], name) == 0, qPrintable(at));
                const std::size_t from = sent[a].find("user: ") + 6;
                const std::string text = sent[a].substr(from);
                if (a == 3) {  // the plan-feedback turn: plain text; its lines hold no name of the window
                    for (const auto& name : banned) QVERIFY2(!hasSubstring(text, name), qPrintable(at));
                    continue;
                }
                const auto turn = Json::parse(sent[a].substr(from, sent[a].find('\n', from) - from));
                QVERIFY2(turn.ok(), qPrintable(at));
                const std::string task = turn.value()["task"].asString(), track = turn.value()["track"].asString();
                QVERIFY2(taskForm(task), qPrintable(at));
                std::vector<std::string> fields{task, track};
                for (const auto& line : turn.value()["issue_lines"].asArray()) fields.push_back(line.asString());
                for (const auto& name : banned)
                    for (const auto& f : fields) QVERIFY2(!hasSubstring(f, name), qPrintable(at));
                for (const auto& issue : turn.value()["issues"].asArray()) QVERIFY2(issue.asString().rfind("ingest.", 0) == 0, qPrintable(at));
                if (chain == Chain::Withheld || (chain == Chain::Shared && !p.terms.empty())) continue;  // replaced words
                QVERIFY2(track == p.words, qPrintable(at));
                QVERIFY2(task == p.task, qPrintable(at));
                for (const auto& line : turn.value()["issue_lines"].asArray())
                    QVERIFY2(line.asString().find("track " + p.words + "; counted from 1") != std::string::npos, qPrintable(at));
            }
            if (!logDir.isEmpty()) {
                QDir().mkpath(logDir);
                QFile f(QDir(logDir).filePath(QString("%1-chain%2.txt").arg(QString(p.what).replace(' ', '_').replace(',', "")).arg(static_cast<int>(chain))));
                if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
                    for (const auto& b : sent) f.write(QByteArray::fromStdString(b + "\n----\n"));
            }
        }
    }
}

// US1 (FR-001, FR-002, FR-005; SC-003): the window's words, the entry places, and today's bytes for unique plain names.
void TestFsdSameCall::rawNameFormatter() {
    const Composition dup = plantedSong({plantedTrack("Velvet", 11, TrackRole::Lead), plantedTrack("Velvet", 12, TrackRole::Bass)});
    QCOMPARE(QString::fromStdString(orch::windowTrackWords(dup, {0, "Velvet", 1, 4, 12})), QString("track at position 1 (counted from 0)"));
    QCOMPARE(QString::fromStdString(orch::windowTrackWords(dup, {0, "Velvet", 1, 4, 99})), QString("the window's track"));
    QCOMPARE(QString::fromStdString(orch::windowTrackWords(dup, {0, "Velvet", 1, 4, 0})), QString("the window's track"));
    const Composition jo = plantedSong({plantedTrack("Jo", 31, TrackRole::Lead), plantedTrack("Bassline", 32, TrackRole::Bass)});
    QCOMPARE(QString::fromStdString(orch::windowTrackWords(jo, {0, "Jo", 1, 4, 31})), QString("track at position 0 (counted from 0)"));
    // the name string is never the fallback, also when it names another track of the song
    QCOMPARE(QString::fromStdString(orch::windowTrackWords(jo, {0, "Bassline", 1, 4, 31})), QString("track at position 0 (counted from 0)"));
    QCOMPARE(QString::fromStdString(orch::windowTrackWords(jo, {0, "Jo", 1, 4, 32})), QString("Bassline"));
    // an entry naming a track whose sent name is under 3 characters leaves the name out and carries the window's place
    orch::NotePatch patch;
    patch.add = {{"Jo", 200, 0, 480, 90}};
    Json draft = Json::object();
    draft["patch"] = orch::notePatchToJson(patch);
    const auto joLines = orch::formatRepairIssueLines(jo, draft, {{"ingest.range", "/patch/add/0/pitch", "m"}}, {0, "Jo", 1, 4, 31});
    QCOMPARE(joLines.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(joLines[0]),
             QString("ingest.range /patch/add/0/pitch: m (counted from 0: added note 0, section 0; counted from 1: bar 1, beat 1; the window: counted from 0: "
                     "section 0; track track at position 0 (counted from 0); counted from 1: bar 1, beat 1 to the end of bar 4)"));
    QCOMPARE(wholeWordCount(joLines[0], "Jo"), 0);
    QCOMPARE(QString::fromStdString(orch::issuePosition(jo, draft, {"ingest.range", "/patch/add/0/pitch", "m"})),
             QString("counted from 0: added note 0, section 0; counted from 1: bar 1, beat 1"));

    // SC-003: a unique plain name of 3+ characters and no marks gives today's bytes
    const Composition plain = plantedSong({plantedTrack("Piano", 1, TrackRole::Piano), plantedTrack("Bass", 2, TrackRole::Bass)});
    orch::NotePatch pianoPatch;
    pianoPatch.add = {{"Piano", 200, 0, 480, 90}, {"no_such_track", 60, 0, 480, 90}};
    Json pianoDraft = Json::object();
    pianoDraft["patch"] = orch::notePatchToJson(pianoPatch);
    const std::string place = "the window: counted from 0: section 0; track Piano; counted from 1: bar 1, beat 1 to the end of bar 4";
    const auto lines = orch::formatRepairIssueLines(plain, pianoDraft, {{"ingest.range", "/patch/add/0/pitch", "m"}, {"ingest.track", "/patch/add/1/track", "m"}},
                                                    {0, "Piano", 1, 4, 1});
    QCOMPARE(lines.size(), std::size_t(2));
    QCOMPARE(QString::fromStdString(lines[0]),
             QString("ingest.range /patch/add/0/pitch: m (counted from 0: added note 0, section 0; track Piano; counted from 1: bar 1, beat 1)"));
    QCOMPARE(QString::fromStdString(lines[1]),
             QString::fromStdString("ingest.track /patch/add/1/track: m (counted from 0: added note 1, section 0; counted from 1: bar 1, beat 1; " + place + ")"));
    QCOMPARE(QString::fromStdString(orch::formatRepairIssueLines(plain, Json(), {}, {0, "Piano", 1, 4, 1}).front()),
             QString::fromStdString("ingest.json: the draft is not valid JSON (" + place + ")"));
    // FR-008: the first-request bytes of every window of the offline reference, versioned like the repair text
    {
        const auto ref = orch::offlineReference();
        QVERIFY(ref.ok());
        const Composition skeleton = orch::studySkeleton(ref.value());
        std::string all;
        std::string old;  // the same requests as they were before MG-4717: the task was the plan's key, the track the song's own name
        for (const auto& win : orch::studyWindows(ref.value())) {
            const std::string now = orch::windowRequestText(skeleton, win);
            all += now + "\n";
            Json before = Json::parse(now).value();
            before["task"] = win.key;
            before["track"] = win.track;
            old += before.dump() + "\n";
            QCOMPARE(orch::windowOfSentTask(skeleton, orch::studyWindows(ref.value()), Json::parse(now).value()["task"].asString())->key, win.key);
        }
        const std::string firstSha = sha256Hex(all);
        std::printf("mg4717 first-request bytes sha256 %s (before MG-4717 %s)\n", firstSha.c_str(), sha256Hex(old).c_str());
        QVERIFY(!orch::windowOfSentTask(skeleton, orch::studyWindows(ref.value()), "track@1-8"));
        QCOMPARE(QString::fromStdString(firstSha), QString(kFrozenFirstRequestSha256));
    }
    // the request turn: the bytes of the text before MG-4717 (track the song's own name), except the task, which is now the
    // track's position (J4717 B1: never built from a name)
    orch::StudyWindow w = plantedWindow(plain.tracks[0]);
    w.key = "piano@1-4";
    w.role = "harmony";
    for (int repair : {0, 1}) {
        Json before = Json::object();
        before["task"] = "track0@1-4";
        before["track"] = w.track;
        before["role"] = w.role;
        before["section"] = w.section;
        before["from_bar"] = w.fromBar;
        before["to_bar"] = w.toBar;
        before["instruction"] = "Return one mg.role.result/1 document adding this track's notes for these bars only.";
        if (repair) {
            before["repair"] = repair;
            Json is = Json::array();
            is.push(Json("ingest.range"));
            before["issues"] = is;
            Json ls = Json::array();
            for (const auto& l : lines) ls.push(Json(l));
            before["issue_lines"] = ls;
        }
        const std::string now = repair ? orch::windowRequestText(plain, w, 1, {"ingest.range"}, lines) : orch::windowRequestText(plain, w);
        QCOMPARE(QString::fromStdString(now), QString::fromStdString(before.dump()));
    }
}

// US2 (FR-005; SC-001, SC-002): a song with a private mark is refused before any send on the route; called directly, the
// formatter never writes the name of a track with a private part, unique or not.
void TestFsdSameCall::rawNamePrivate() {
    // the route
    ws::MemoryWorkspaceStore store;
    auto service = ws::WorkspaceService::create(store, "study").take();
    Composition marked = plantedSong({plantedTrack("Secret Choir", 5, TrackRole::Pad), plantedTrack("Piano", 6, TrackRole::Piano)});
    ws::ChangeRequest change{"main", service.snapshot("main").value().token.str(), ws::envelopeFromScore(marked).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
    QVERIFY(service.commit(change, ws::Actor::user()).ok());
    PrivateMark mark;
    mark.id = "pm1";
    mark.kind = PrivateMarkKind::Track;
    mark.tracks = {5};
    mark.at = "2026-12-25T06:00:00Z";
    ws::PrivateMarksChange add;
    add.branch = "main";
    add.add = mark;
    QVERIFY(service.changePrivateMarks(add, ws::Actor::user()).ok());
    int built = 0;
    orch::FullSongOptions o;
    o.variant = orch::WorkflowVariant::PlanOnly;
    o.critiqueRounds = 0;
    o.workers = 1;
    o.repairTurnLocation = true;
    o.providers = [&built]() -> std::unique_ptr<ai::ModelProvider> {
        ++built;
        return std::make_unique<CaptureProvider>();
    };
    const auto refused = orch::runFullSongWorkflow(service, o);
    QVERIFY(!refused.ok());
    QCOMPARE(QString::fromStdString(refused.error().code), QString("private.part"));  // for its private marks, and for nothing else
    QCOMPARE(built, 0);  // no provider was made, so nothing was sent

    // the formatter, called directly
    Composition song = plantedSong({plantedTrack("Secret Choir", 5, TrackRole::Pad), plantedTrack("Piano", 6, TrackRole::Piano)});
    QVERIFY(setPrivateMarks(song, {mark}).ok());
    orch::NotePatch patch;
    patch.add = {{"Secret Choir", 200, 0, 480, 90}, {"Piano", 300, 0, 480, 90}};
    Json draft = Json::object();
    draft["patch"] = orch::notePatchToJson(patch);
    const std::vector<orch::IngestIssue> issues = {{"ingest.range", "/patch/add/0/pitch", "m"}, {"ingest.range", "/patch/add/1/pitch", "m"}};
    // the marked name is unique, so only the private-part check keeps it out (a doubled name is left out for being doubled)
    for (const Composition* s : {&song}) {
        std::vector<std::string> lines = orch::formatRepairIssueLines(*s, draft, issues, {0, "Secret Choir", 1, 4, 5});
        for (const auto& l : orch::formatRepairIssueLines(*s, Json(), {}, {0, "Secret Choir", 1, 4, 5})) lines.push_back(l);
        lines.push_back(orch::windowRequestText(*s, plantedWindow(s->tracks[0]), 1, {"ingest.range"}, lines));
        for (const auto& l : lines) {
            QVERIFY2(wholeWordCount(l, "Secret Choir") == 0, qPrintable(QString::fromStdString(l)));
            if (l.find("the window:") != std::string::npos)
                QVERIFY2(l.find("track track at position 0 (counted from 0);") != std::string::npos, qPrintable(QString::fromStdString(l)));
        }
    }
    // marks that can't be read count as private
    Composition unreadable = plantedSong({plantedTrack("Secret Choir", 5, TrackRole::Pad)});
    unreadable.metadata[kPrivateMarksKey] = "not a list";
    QCOMPARE(QString::fromStdString(orch::windowTrackWords(unreadable, {0, "Secret Choir", 1, 4, 5})), QString("track at position 0 (counted from 0)"));
}

MG_QTEST_GUILESS_MAIN(fsd_same_call, TestFsdSameCall)
#include "fsd_same_call.moc"
