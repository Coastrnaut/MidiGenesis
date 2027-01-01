// Full song workflow (MG-375). Contract: specs/375-mg-375-full-song-workflow/contracts/full-song.md.
#include "midigenesis/orchestration/full_song_workflow.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <iterator>
#include <memory>
#include <mutex>
#include <utility>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/core/early_note.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/role_schedule.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::orch {

namespace ai = mg::ai;

std::string_view workflowVariantName(WorkflowVariant v) {
    switch (v) {
        case WorkflowVariant::Offline: return "offline";
        case WorkflowVariant::PlanOnly: return "plan_only";
        case WorkflowVariant::ToolUse: return "tool_use";
        case WorkflowVariant::PlanFeedback: return "plan_feedback";
    }
    return "offline";
}

std::string planFeedbackTurn(const std::vector<std::string>& issueLines) {
    std::string joined;
    for (std::size_t i = 0; i < issueLines.size(); ++i) joined += (i ? "\n" : "") + issueLines[i];
    std::string t = kPlanFeedbackSentence;
    const std::string slot = "<issue lines>";
    t.replace(t.find(slot), slot.size(), joined);
    return t;
}

DraftCheck checkWindowDraft(const Composition& base, const IngestScope& scope, const std::string& text) {
    DraftCheck c;
    auto doc = Json::parse(text);
    if (!doc.ok()) {
        c.lines = {formatUnparsableDraftLine()};
        c.codes = {"ingest.json"};
        c.issuesTotal = 1;
        return c;
    }
    c.parsed = true;
    c.value = doc.value();
    const IngestResult r = ingestRoleResultJson(base, scope, c.value);
    c.accepted = r.ok();
    c.outcome = r.outcome;
    c.lines = formatIssueLinesWithPositions(base, c.value, r.issues);
    c.issuesTotal = r.issues.size();
    for (const auto& i : r.issues) c.codes.push_back(i.code);
    c.issues = r.issues;
    if (c.accepted) c.patch = r.patch;
    return c;
}

gen::ComposeRequest referenceStudyRequest() {
    gen::ComposeRequest req;
    req.title = "Five-minute seven-track study";
    req.preset = "progressive_trance";
    req.tempo = 128;
    req.key = KeySignature{2, "minor"};
    req.seed = 2026;
    req.roles = {TrackRole::Drums, TrackRole::Bass, TrackRole::Piano, TrackRole::Lead, TrackRole::Strings, TrackRole::Pad, TrackRole::Arpeggio};
    return req;
}

Result<Composition> offlineReference() { return gen::composeSong(referenceStudyRequest()); }

Composition studySkeleton(const Composition& reference) {
    Composition c = reference;
    for (auto& t : c.tracks) t.notes.clear();
    return c;
}

namespace {

TaskKind kindOf(TrackRole r) {
    switch (r) {
        case TrackRole::Drums: return TaskKind::Rhythm;
        case TrackRole::Bass: return TaskKind::Bass;
        case TrackRole::Piano: return TaskKind::Harmony;
        case TrackRole::Lead: return TaskKind::Motif;
        default: return TaskKind::Orchestration;
    }
}

std::string keyName(const std::string& track) {
    std::string out;
    for (char c : track) {
        const unsigned char u = static_cast<unsigned char>(c);
        out.push_back(std::isalnum(u) ? static_cast<char>(std::tolower(u)) : '_');
    }
    return out.empty() ? std::string("track") : out;
}

const Track* trackNamed(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

// MG-5403: true when section `index` + 1 starts exactly where section `index` ends.
bool nextSectionFollows(const Composition& c, std::size_t index) {
    return index + 1 < c.sections.size() && c.sections[index + 1].startBar == c.sections[index].startBar + c.sections[index].bars;
}

// MG-5403: true when the note was played a little early for the section that starts at `line`. Notes on one start and pitch are one
// sounding note (MG-2166), so the longest of them decides for all.
bool earlyForSection(const Track& t, const Note& n, Tick line) {
    if (n.start >= line || line - n.start > kMaxEarlyTicks) return false;
    return std::any_of(t.notes.begin(), t.notes.end(),
                       [&](const Note& m) { return m.start == n.start && m.pitch == n.pitch && startsEarlyFor(m.start, m.end(), line); });
}

std::string sectionLabel(const Section& s, int index) {
    std::string l = s.label.empty() ? "section" + std::to_string(index + 1) : s.label;
    if (l.size() > 64) l.resize(64);
    return l;
}

}  // namespace

std::vector<StudyWindow> studyWindows(const Composition& reference, int windowBars) {
    std::vector<StudyWindow> out;
    if (windowBars < 1) return out;
    // Piano windows first: the other kinds depend on them in the plan.
    std::vector<const Track*> order;
    for (const auto& t : reference.tracks)
        if (t.role == TrackRole::Piano) order.push_back(&t);
    for (const auto& t : reference.tracks)
        if (t.role != TrackRole::Piano) order.push_back(&t);
    for (const Track* t : order) {
        int index = 0;
        for (std::size_t s = 0; s < reference.sections.size(); ++s) {
            const Section& sec = reference.sections[s];
            for (int from = sec.startBar + 1; from <= sec.startBar + sec.bars; from += windowBars) {
                StudyWindow w;
                w.track = t->name;
                w.trackId = t->id;
                w.kind = kindOf(t->role);
                w.role = std::string(roleForTaskKind(w.kind));
                w.section = static_cast<int>(s);
                w.index = index++;
                w.fromBar = from;
                w.toBar = std::min(from + windowBars - 1, sec.startBar + sec.bars);
                w.key = keyName(t->name) + "@" + std::to_string(w.fromBar) + "-" + std::to_string(w.toBar);
                out.push_back(std::move(w));
            }
        }
    }
    return out;
}

Result<TaskGraph> studyPlan(const std::vector<StudyWindow>& windows) {
    TaskGraph g;
    std::map<std::pair<int, int>, std::string> pianoByBars;
    for (const auto& w : windows)
        if (w.kind == TaskKind::Harmony) pianoByBars[{w.fromBar, w.toBar}] = w.key;
    for (const auto& w : windows) {
        PlannedTask t;
        t.key = w.key;
        t.kind = w.kind;
        t.region = TaskRegion::section("w" + std::to_string(w.section + 1), w.fromBar, w.toBar);
        t.role = w.role;
        if (w.kind == TaskKind::Bass || w.kind == TaskKind::Rhythm || w.kind == TaskKind::Orchestration) {
            auto it = pianoByBars.find({w.fromBar, w.toBar});
            if (it != pianoByBars.end()) t.prerequisites.push_back(it->second);
        }
        if (auto s = g.addTask(std::move(t)); !s.ok()) return s.error();
    }
    return g;
}

NotePatch windowPatch(const Composition& reference, const StudyWindow& w, int* clipped) {
    NotePatch p;
    const Track* t = trackNamed(reference, w.track);
    if (!t || w.section < 0 || w.section >= static_cast<int>(reference.sections.size())) return p;
    const Section& sec = reference.sections[static_cast<std::size_t>(w.section)];
    const Tick from = reference.timeMap.barToTick(w.fromBar - 1);
    const Tick to = reference.timeMap.barToTick(w.toBar);
    const Tick sectionEnd = reference.timeMap.barToTick(sec.startBar + sec.bars);
    // MG-5403: a first note that was played a little early belongs to the section it opens, not to the bar it starts in.
    const bool opensSection = w.section > 0 && w.fromBar == sec.startBar + 1;
    const bool beforeSection = to == sectionEnd && nextSectionFollows(reference, static_cast<std::size_t>(w.section));
    for (const auto& n : t->notes) {
        const bool startsHere = n.start >= from && n.start < to;
        const bool mine = startsHere ? !(beforeSection && earlyForSection(*t, n, sectionEnd)) : opensSection && earlyForSection(*t, n, from);
        if (!mine) continue;
        Tick dur = n.duration;
        if (n.start + dur > sectionEnd) {
            dur = sectionEnd - n.start;
            if (clipped) ++*clipped;
        }
        // MG-2166: a reference note on the same start and pitch as one already in this window is one sounding note
        // (the proposal check refuses a patch that writes two); the longer one is kept.
        auto same = std::find_if(p.add.begin(), p.add.end(), [&](const NoteAdd& a) { return a.start == n.start && a.pitch == n.pitch; });
        if (same != p.add.end()) {
            if (dur > same->duration) {
                same->duration = dur;
                same->velocity = n.velocity;
            }
            continue;
        }
        p.add.push_back(NoteAdd{w.track, n.pitch, n.start, dur, n.velocity});
    }
    return p;
}

IngestScope windowScope(const Composition& reference, const StudyWindow& w) {
    int last = w.toBar;
    if (w.section >= 0 && w.section < static_cast<int>(reference.sections.size())) {
        const Section& sec = reference.sections[static_cast<std::size_t>(w.section)];
        for (const auto& a : windowPatch(reference, w).add) {
            const int bar = reference.timeMap.tickToBar(std::max<Tick>(a.start, a.start + a.duration - 1)).bar + 1;
            last = std::max(last, bar);
        }
        last = std::min(last, sec.startBar + sec.bars);
    }
    IngestScope scope = IngestScope::bars(w.role, w.fromBar, last, {w.track});
    if (w.section > 0 && w.section < static_cast<int>(reference.sections.size()) &&
        w.fromBar == reference.sections[static_cast<std::size_t>(w.section)].startBar + 1)
        scope.earlyTicks = kMaxEarlyTicks;  // MG-5403
    return scope;
}

std::string windowSentTask(const Composition& base, const StudyWindow& w) {
    std::string task = "track";  // the window's track is not in the snapshot
    for (std::size_t i = 0; i < base.tracks.size(); ++i)
        if (w.trackId != 0 && base.tracks[i].id == w.trackId) task = "track" + std::to_string(i);
    return task + "@" + std::to_string(w.fromBar) + "-" + std::to_string(w.toBar);
}

const StudyWindow* windowOfSentTask(const Composition& base, const std::vector<StudyWindow>& windows, const std::string& task) {
    const StudyWindow* found = nullptr;
    for (const auto& w : windows) {
        if (windowSentTask(base, w) != task) continue;
        if (found) return nullptr;
        found = &w;
    }
    return found;
}

std::string windowRequestText(const Composition& base, const StudyWindow& w, int repair, const std::vector<std::string>& issues,
                              const std::vector<std::string>& issueLines) {
    // MG-4717: the track is named by its model-facing words (never the window's name string). The sent task never carries a
    // name: "track<i>" with i the track's position in the base snapshot, or "track" when the window's track is not there
    // (a key made from a name joins its words with '_', which the privacy layer does not match). The internal key (w.key) is
    // unchanged and never sent.
    const std::string words = windowTrackWords(base, {w.section, w.track, w.fromBar, w.toBar, w.trackId});
    Json j = Json::object();
    j["task"] = windowSentTask(base, w);
    j["track"] = words;
    j["role"] = w.role;
    j["section"] = w.section;
    j["from_bar"] = w.fromBar;
    j["to_bar"] = w.toBar;
    j["instruction"] = "Return one mg.role.result/1 document adding this track's notes for these bars only.";
    if (repair > 0) {
        j["repair"] = repair;
        Json is = Json::array();
        for (const auto& i : issues) is.push(Json(i));
        j["issues"] = is;
        if (!issueLines.empty()) {
            Json lines = Json::array();
            for (const auto& line : issueLines) lines.push(Json(line));
            j["issue_lines"] = lines;
        }
    }
    return j.dump();
}

std::string windowRequestTextSha256() {
    // Two tracks of one name, so that the first is named by its position; a track with a name of its own; a window without a track.
    Composition song;
    song.tracks.resize(3);
    for (std::size_t i = 0; i < 3; ++i) {
        song.tracks[i].name = i < 2 ? "Piano" : "Bass";
        song.tracks[i].id = static_cast<StableId>(i + 1);
    }
    song.sections.resize(1);
    song.sections[0].bars = 4;
    std::string texts;
    for (const StableId id : {StableId{1}, StableId{3}, StableId{9}}) {
        StudyWindow w;
        w.track = "Piano";
        w.role = "pad";
        w.toBar = 4;
        w.trackId = id;
        texts += windowRequestText(song, w) + "\n" + windowRequestText(song, w, 1, {"ingest.json"}, {"a line"}) + "\n";
    }
    return sha256Hex(texts);
}

Json FullSongReport::toJson() const {
    Json j = Json::object();
    j["schema"] = "mg.fullsong.report/1";
    j["variant"] = std::string(workflowVariantName(variant));
    j["mock"] = mock;
    if (mock) j["mock_statement"] = kMockStatement;
    j["real_run"] = realRun;
    Json st = Json::array();
    for (const auto& s : stages) {
        Json o = Json::object();
        o["name"] = s.name;
        o["jobs"] = static_cast<std::int64_t>(s.jobs);
        o["merged"] = static_cast<std::int64_t>(s.merged);
        o["conflicts"] = static_cast<std::int64_t>(s.conflicts);
        o["quarantined"] = static_cast<std::int64_t>(s.quarantined);
        o["failed"] = static_cast<std::int64_t>(s.failed);
        o["budget_exhausted"] = static_cast<std::int64_t>(s.budgetExhausted);
        o["cancelled"] = static_cast<std::int64_t>(s.cancelled);
        o["analysis"] = static_cast<std::int64_t>(s.analysis);
        o["draft_branch"] = s.draftBranch;
        o["draft_hash"] = s.draftHash;
        st.push(o);
    }
    j["stages"] = st;
    Json fin = Json::object();
    fin["branch"] = finalBranch;
    fin["revision"] = finalRevision;
    fin["hash"] = finalHash;
    j["final"] = fin;
    j["critique_stop"] = critiqueStop;
    j["critique_detail"] = critiqueDetail;  // MG-834
    j["rounds_run"] = static_cast<std::int64_t>(roundsRun);
    j["tracks"] = static_cast<std::int64_t>(tracks);
    j["bars"] = bars;
    j["seconds"] = seconds;
    Json sb = Json::array();
    for (int b : sectionBars) sb.push(Json(b));
    j["section_bars"] = sb;
    j["notes"] = static_cast<std::int64_t>(notes);
    j["notes_outside_section"] = static_cast<std::int64_t>(notesOutsideSection);
    j["clipped_notes"] = static_cast<std::int64_t>(clippedNotes);
    j["calls"] = calls;
    j["tool_calls"] = toolCalls;
    j["repair_turns"] = repairTurns;
    j["tokens"] = tokens;
    j["cost_estimate_micros"] = costEstimateMicros;
    j["cost_basis"] = kCostBasis;
    Json m = Json::object();
    for (const auto& [k, v] : metrics) m[k] = v;
    j["metrics"] = m;
    // MG-4432: only when something is missing or was left empty, so the report of a complete song keeps its bytes.
    if (songOutcome(*this) != SongOutcome::Complete || !leftEmpty.empty()) addSongOutcome(j, *this);
    j["basis"] = kMeasurementBasis;
    if (stageFailure) {  // MG-1457: only after a salvaged stage failure, so other reports keep their bytes
        Json f = Json::object();
        f["stage"] = stageFailure->stage;
        f["code"] = stageFailure->code;
        f["message"] = stageFailure->message;
        Json k = Json::array();
        for (const auto& d : stageFailure->kept) {
            Json o = Json::object();
            o["stage"] = d.stage;
            o["branch"] = d.branch;
            o["revision"] = d.revision;
            o["unfinished"] = d.unfinished;
            k.push(o);
        }
        f["kept"] = k;
        j["stage_failure"] = f;
    }
    auto stopJson = [](const TimeStop& stop) {
        Json t = Json::object();
        t["message"] = stop.message;
        Json cs = Json::array();
        for (int c : stop.completeSections) cs.push(Json(c));
        t["complete_sections"] = cs;
        t["last_complete_section"] = stop.lastCompleteSection ? Json(*stop.lastCompleteSection) : Json();
        Json rem = Json::array();
        for (const auto& r : stop.remaining) {
            Json o = Json::object();
            o["section"] = r.section;
            o["track"] = r.track;
            o["from_bar"] = r.fromBar;
            o["to_bar"] = r.toBar;
            o["stage"] = r.stage;
            o["key"] = r.key;
            rem.push(o);
        }
        t["remaining"] = rem;
        return t;
    };
    if (timeStop) j["time_stop"] = stopJson(*timeStop);        // MG-1631: only after a time stop, so other reports keep their bytes
    if (cancelStop) j["cancel_stop"] = stopJson(*cancelStop);  // MG-3028: only after a cancel
    return j;
}

Json compareReports(const FullSongReport& a, const FullSongReport& b) {
    Json j = Json::object();
    j["schema"] = "mg.fullsong.compare/1";
    j["a"] = std::string(workflowVariantName(a.variant));
    j["b"] = std::string(workflowVariantName(b.variant));
    j["mock"] = a.mock || b.mock;
    if (a.mock || b.mock) j["mock_statement"] = kMockStatement;
    j["real_run"] = kRealRunStatus;
    Json deltas = Json::object();
    for (const auto& [k, va] : a.metrics) {
        auto it = b.metrics.find(k);
        if (it != b.metrics.end()) deltas[k] = it->second - va;
    }
    j["metric_deltas"] = deltas;
    j["metrics_compared"] = static_cast<std::int64_t>(deltas.size());
    j["calls_delta"] = b.calls - a.calls;
    j["tool_calls_delta"] = b.toolCalls - a.toolCalls;
    j["repair_turns_delta"] = b.repairTurns - a.repairTurns;
    j["tokens_delta"] = b.tokens - a.tokens;
    j["cost_estimate_micros_delta"] = b.costEstimateMicros - a.costEstimateMicros;
    j["cost_basis"] = kCostBasis;
    j["final_hash_equal"] = a.finalHash == b.finalHash;
    j["basis"] = kMeasurementBasis;
    return j;
}

namespace {

struct Stage {
    const char* name;
    std::vector<std::vector<TaskKind>> batches;  // run one after the other; a later batch reads the earlier one's merged draft
};

// MG-1237: harmony and lead windows cover the same bars. In one batch the lead would be written against the harmony
// before the merge and held back as context_stale, so the lead windows run after the harmony windows are merged.
const std::vector<Stage>& workflowStages() {
    static const std::vector<Stage> stages{{"foundation", {{TaskKind::Harmony}, {TaskKind::Motif}}},
                                           {"rhythm", {{TaskKind::Bass, TaskKind::Rhythm}}},
                                           {"orchestration", {{TaskKind::Orchestration}}}};
    return stages;
}

bool scopesMeet(const IngestScope& a, const IngestScope& b) {
    return a.tracks == b.tracks && a.fromBar <= b.toBar && b.fromBar <= a.toBar;
}

// MG-4768: a window whose declared bars meet an earlier one of the batch, because a note rings into it, moves to a later batch.
std::vector<std::vector<const StudyWindow*>> apart(const std::vector<const StudyWindow*>& batch, const std::map<std::string, IngestScope>& scopes) {
    std::vector<std::vector<const StudyWindow*>> out;
    for (const StudyWindow* w : batch) {
        std::size_t at = 0;  // after the last batch with a window it meets, so that windows of one part keep their order
        for (std::size_t i = 0; i < out.size(); ++i)
            if (std::any_of(out[i].begin(), out[i].end(), [&](const StudyWindow* o) { return scopesMeet(scopes.at(o->key), scopes.at(w->key)); })) at = i + 1;
        if (at == out.size()) out.emplace_back();
        out[at].push_back(w);
    }
    return out;
}

// MG-4768: no two windows of the song may have the same bars of a part as their own. Before the first draft and the first request.
Status refuseOverlappingWindows(const std::vector<StudyWindow>& windows) {
    RoleSchedule s;
    for (const auto& w : windows) s.entries.push_back({w.key, w.role, {w.track}, w.fromBar, w.toBar, static_cast<int>(s.entries.size()) + 1});
    return validateRoleSchedule(s);
}

// The windows of one parallel batch: even or odd windows of the given kinds. MG-4432: a harmony batch holds one track,
// because two harmony tracks over the same bars would hold each other back (MG-1237); the second is written after the
// first is merged.
std::vector<std::vector<const StudyWindow*>> stageBatches(const std::vector<StudyWindow>& windows, const Stage& stage, int parity,
                                                          const std::map<std::string, IngestScope>& scopes) {
    std::vector<std::vector<const StudyWindow*>> out;
    for (const auto& kinds : stage.batches) {
        std::vector<const StudyWindow*> batch;
        for (const auto& w : windows) {
            if (w.index % 2 != parity || std::find(kinds.begin(), kinds.end(), w.kind) == kinds.end()) continue;
            if (w.kind == TaskKind::Harmony && !batch.empty() && batch.back()->track != w.track) {
                out.push_back(std::move(batch));
                batch.clear();
            }
            batch.push_back(&w);
        }
        if (!batch.empty()) out.push_back(std::move(batch));
    }
    std::vector<std::vector<const StudyWindow*>> separate;
    for (const auto& batch : out)
        for (auto& part : apart(batch, scopes)) separate.push_back(std::move(part));
    return separate;
}

// MG-1370: a refusal is known only by the answer's stop reason or the failure kind, never by its text.
bool isRefusal(const ai::StructuredResponse& r) {
    return r.ok ? r.stopReason == ai::StopReason::Refusal : r.failure.kind == ai::FailureKind::Refusal;
}

// The declined windows of a song and the flag every job looks at before it sends.
class SongStop {
public:
    void declined(const std::string& key, std::string code) {
        std::lock_guard<std::mutex> lock(mutex_);
        codes_.emplace(key, std::move(code));
        stopped_.store(true);
    }
    bool stopped() const { return stopped_.load(); }
    const std::map<std::string, std::string>& codes() const { return codes_; }  // read after the workers joined

private:
    std::atomic<bool> stopped_{false};
    std::mutex mutex_;
    std::map<std::string, std::string> codes_;
};

// MG-3028: the caller's cancel check. The parts run on several threads: it is asked by one at a time, and never again once
// it has answered true.
class CancelCheck {
public:
    explicit CancelCheck(std::function<bool()> asked) : asked_(std::move(asked)) {}
    bool ask() {
        std::lock_guard<std::mutex> lock(mutex_);
        hit_ = hit_ || (asked_ && asked_());
        return hit_;
    }
    bool hit() {
        std::lock_guard<std::mutex> lock(mutex_);
        return hit_;
    }

private:
    std::function<bool()> asked_;
    std::mutex mutex_;
    bool hit_ = false;
};

// Wraps the provider of one window: sends nothing once the song has stopped, and stops the song on a refusal. A tool
// conversation sends through it too, so every turn is covered.
class StopOnRefusalProvider final : public ai::ModelProvider {
public:
    StopOnRefusalProvider(ai::ModelProvider& inner, SongStop& stop, std::string key) : inner_(inner), stop_(stop), key_(std::move(key)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void countIn(WindowAttempt& attempt) { attempt_ = &attempt; }  // MG-3020
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        if (stop_.stopped())
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, kSongStoppedCode, "the song stopped; nothing was sent"));
        ai::StructuredResponse r = inner_.send(req);
        count(r);
        if (isRefusal(r)) stop_.declined(key_, r.ok ? std::string("refusal") : r.failure.code);
        return r;
    }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }

private:
    ai::ModelProvider& inner_;
    void count(const ai::StructuredResponse& r) {
        if (!attempt_) return;
        const std::string& code = r.failure.code;
        if (r.ok || r.usage.reported || !ai::failedBeforeSending(r.failure)) attempt_->requestsSent = attempt_->requestsSent.value_or(0) + 1;
        // These can come before or after the sending, so a count of 0 would claim too much.
        else if (attempt_->requestsSent.value_or(0) == 0 && (code.rfind("cli.", 0) == 0 || code.rfind("response.", 0) == 0)) attempt_->requestsSent.reset();
    }
    SongStop& stop_;
    std::string key_;
    WindowAttempt* attempt_ = nullptr;
};

// MG-4432: compares what was planned with what the final draft holds.
void recordMissingParts(FullSongReport& report, const Composition& reference, const Composition& finalScore, const std::vector<StudyWindow>& windows,
                        const std::map<std::string, JobReport>& ends) {
    JobReport notRun;  // a range without a job: the song stopped before it
    notRun.outcome = JobOutcome::Cancelled;
    notRun.errorCode = kSongStoppedCode;
    for (std::size_t i = 0; i < reference.sections.size(); ++i) {  // MG-1592
        const Section& s = reference.sections[i];
        SectionState state;
        state.label = sectionLabel(s, static_cast<int>(i));
        state.fromBar = s.startBar + 1;
        state.toBar = s.startBar + s.bars;
        report.sections.push_back(std::move(state));
    }
    for (const auto& w : windows) {
        SectionState& section = report.sections[static_cast<std::size_t>(w.section)];
        const auto it = ends.find(w.key);
        const JobReport& end = it == ends.end() ? notRun : it->second;
        if (end.outcome == JobOutcome::Merged) {
            ++section.planned;
            ++section.written;
            section.draftBranch = report.finalBranch;
            continue;
        }
        if (end.errorCode == kSongStoppedCode && windowPatch(reference, w).add.empty()) continue;  // never asked for, nothing planned
        MissingPart p = missingPartOf(w, sectionLabel(reference.sections[static_cast<std::size_t>(w.section)], w.section), end, windows);
        if (end.outcome == JobOutcome::Analysis) {
            if (windowPatch(reference, w).add.empty()) continue;  // nothing was planned here
            const Track* t = trackNamed(finalScore, w.track);
            if (t && !t->notes.empty()) {
                ++section.planned;
                ++section.empty;
                report.leftEmpty.push_back(std::move(p));
                continue;
            }
        }
        ++section.planned;
        ++(isPausedReason(p.reason) ? section.paused : section.failed);
        report.missing.push_back(std::move(p));
    }
}

// MG-5362: how a job ended for the song. In a group whose draft moved nothing was joined, so a merged part is held back.
JobOutcome songJobOutcome(const BatchReport& br, const JobReport& j) {
    return br.baseMoved && j.outcome == JobOutcome::Merged ? JobOutcome::Conflict : j.outcome;
}
std::string songJobCode(const BatchReport& br, const JobReport& j) {
    return br.baseMoved && j.outcome == JobOutcome::Merged ? kDraftMovedCode : j.errorCode;
}

void tally(StageReport& sr, const BatchReport& br) {
    for (const auto& j : br.jobs) {
        ++sr.jobs;
        switch (songJobOutcome(br, j)) {
            case JobOutcome::Merged: ++sr.merged; break;
            case JobOutcome::Conflict: ++sr.conflicts; break;
            case JobOutcome::Quarantined: ++sr.quarantined; break;
            case JobOutcome::Failed: ++sr.failed; break;
            case JobOutcome::BudgetExhausted: ++sr.budgetExhausted; break;
            case JobOutcome::Cancelled: ++sr.cancelled; break;
            case JobOutcome::Analysis: ++sr.analysis; break;
        }
    }
}

}  // namespace

// MG-834 (R6-258, RP-178 F5-09): the composed draft carries no MGL plan, so every revision round stopped at
// no_candidate ("no planned engine"). The critique loop gets a regeneration plan instead: the decompiled time map,
// key, sections and harmony of the draft with each track's recorded engine and without the exact-note directives
// (the plan is used only to regenerate a window with another seed; the draft's notes stay the loop's score).
static std::optional<mgl::Document> critiquePlanFor(const Composition& score) {
    auto d = mgl::decompile(score);
    if (!d.ok()) return std::nullopt;
    mgl::Document plan = std::move(*d.document);
    plan.patches.clear();
    for (std::size_t i = 0; i < d.trackNames.size() && i < score.tracks.size(); ++i) {
        if (score.tracks[i].engine.empty() || score.tracks[i].engine == "pipeline") continue;
        for (auto& t : plan.tracks)
            if (t.name == d.trackNames[i]) t.engine = score.tracks[i].engine;
    }
    return plan;
}

namespace {

// MG-3700: one lock key of orch::lockViolations ("chord:I", "track:NAME", "note:ID", "section:L", "region:ID") in plain
// words, for the refusal of a compose on a song with locked material. Bars are 1-based.
std::string describeComposeLock(const Composition& head, const Composition& reference, const std::string& key) {
    const auto rest = [&](std::string_view prefix) { return key.substr(prefix.size()); };
    if (key.rfind("chord:", 0) == 0) {
        std::size_t i = 0;
        try {
            i = static_cast<std::size_t>(std::stoull(rest("chord:")));
        } catch (...) {
            return key;
        }
        if (i >= head.chords.size()) return key;
        const ChordEvent& ch = head.chords[i];
        const int bar = head.timeMap.tickToBar(ch.start).bar;
        std::string out = "the locked chord " + ch.symbol + " of bar " + std::to_string(bar + 1);
        const Tick at = reference.timeMap.barToTick(bar);
        const auto it = std::find_if(reference.chords.begin(), reference.chords.end(),
                                     [&](const ChordEvent& c) { return c.start <= at && at < c.start + std::max<Tick>(c.duration, 1); });
        if (it == reference.chords.end()) return out + " (the new song has no chord there)";
        return out + " (the new song puts " + it->symbol + " there)";
    }
    if (key == kTuningLockKey) return tuningChangeText(head, reference);  // MG-4818
    if (key.rfind("track:", 0) == 0) return "the locked track " + rest("track:");
    if (key.rfind("note:", 0) == 0) {
        for (const auto& t : head.tracks)
            for (const auto& n : t.notes)
                if ("note:" + std::to_string(n.id) == key)
                    return "a locked note of track " + t.name + " in bar " + std::to_string(head.timeMap.tickToBar(n.start).bar + 1);
        return key;
    }
    if (key.rfind("section:", 0) == 0) {
        const std::string label = rest("section:");
        for (const auto& sec : head.sections)
            if (sec.label == label)
                return "the locked section " + label + " (bars " + std::to_string(sec.startBar + 1) + "-" +
                       std::to_string(sec.startBar + sec.bars) + ")";
        return "the locked section " + label;
    }
    if (key.rfind("region:", 0) == 0) return "the region lock " + rest("region:");
    return key;
}

// MG-3019: reports one stage after the other to FullSongOptions::onStage; does nothing without it.
class StageReporter {
public:
    StageReporter(const FullSongOptions& o, int count) : options_(o) { now_.count = count; }

    void start(std::string name, std::size_t planned) {
        if (!options_.onStage) return;
        const int index = started_ ? now_.index + 1 : 1;
        const int count = now_.count;
        now_ = StageProgress{};
        now_.name = std::move(name);
        now_.index = index;
        now_.count = count;
        now_.planned = planned;
        started_ = clock();
        send("running");
    }
    // The counts so far; `written` includes parts that had no notes to write.
    void counts(std::size_t written, std::size_t deferred, std::size_t notAccepted) {
        if (!options_.onStage) return;
        now_.written = written;
        now_.deferred = deferred;
        now_.notAccepted = notAccepted;
        send("running");
    }
    void end(std::size_t written, std::size_t deferred, std::size_t notAccepted, bool failed = false) {
        if (!options_.onStage) return;
        now_.written = written;
        now_.deferred = deferred;
        now_.notAccepted = notAccepted;
        send(failed ? "failed" : deferred == 0 ? "done" : (written + notAccepted == 0 ? "deferred" : "partly deferred"));
    }
    // MG-3028: a stage that a cancel skips is shown only as not run; it never reads as running.
    void notRun(std::string name, std::size_t planned) {
        if (!options_.onStage) return;
        const int index = started_ ? now_.index + 1 : 1;
        const int count = now_.count;
        now_ = StageProgress{};
        now_.name = std::move(name);
        now_.index = index;
        now_.count = count;
        now_.planned = planned;
        started_ = clock();
        end(0, planned, 0);
    }

private:
    std::int64_t clock() const {
        if (options_.clock) return options_.clock();
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void send(const char* state) {
        now_.state = state;
        now_.seconds = static_cast<double>(clock() - *started_) / 1000.0;
        options_.onStage(now_);
    }
    const FullSongOptions& options_;
    StageProgress now_;
    std::optional<std::int64_t> started_;
};

std::size_t writtenParts(const StageReport& s) { return s.merged + s.analysis; }
std::size_t notAcceptedParts(const StageReport& s) { return s.conflicts + s.quarantined + s.failed + s.cancelled; }

// MG-3700: compose writes a whole new song, so a song with any locked material is refused before anything is written,
// naming the first locked item the new song would change (or, when it would change none, the first lock it would drop).
Status refuseComposeOnLocks(const Composition& head, const LockSummary& locks, const Composition& reference) {
    if (locks.tracks.empty() && locks.notes.empty() && locks.chords.empty() && locks.sections.empty() && locks.regions.empty())
        return okStatus();
    const std::vector<std::string> changed = lockViolations(head, reference);
    std::string item;
    if (!changed.empty()) {
        item = describeComposeLock(head, reference, changed.front());
        if (changed.size() > 1)
            item += "; and " + std::to_string(changed.size() - 1) + " more locked item" + (changed.size() == 2 ? "" : "s");
    } else {
        std::string key;
        if (!locks.tracks.empty()) key = "track:" + locks.tracks.front();
        else if (!locks.notes.empty()) key = "note:" + std::to_string(locks.notes.front());
        else if (!locks.chords.empty()) key = "chord:" + std::to_string(locks.chords.front());
        else if (!locks.sections.empty()) key = "section:" + locks.sections.front();
        else key = "region:" + locks.regions.front().substr(0, locks.regions.front().find('#'));
        item = describeComposeLock(head, reference, key) + " (compose would remove its lock)";
    }
    return Status::fail("ws.service.locked", "compose writes a new song, which would change locked material: " + item +
                                         "; nothing was written. Unlock it in the studio, or compose into a new song folder.");
}

}  // namespace

std::string StageFailure::text() const {
    std::string t = "The compose stopped in the " + stage + " stage: " + code + ": " + message + ". Kept drafts:";
    for (const auto& d : kept) t += "\n  " + d.stage + (d.unfinished ? " (unfinished)" : "") + ": draft branch " + d.branch;
    return t;
}

std::vector<std::size_t> windowRunOrder(const std::vector<StudyWindow>& windows, const std::map<std::string, IngestScope>& scopes) {
    std::vector<std::size_t> order;
    std::map<std::string, IngestScope> declared = scopes;
    for (const auto& w : windows) declared.emplace(w.key, IngestScope::bars(w.role, w.fromBar, w.toBar, {w.track}));
    for (const auto& stage : workflowStages())
        for (int parity = 0; parity < 2; ++parity)
            for (const auto& batch : stageBatches(windows, stage, parity, declared))
                for (const StudyWindow* w : batch) order.push_back(static_cast<std::size_t>(w - windows.data()));
    return order;
}

Result<FullSongReport> runFullSongWorkflow(ws::WorkspaceService& service, const FullSongOptions& options) {
    using R = Result<FullSongReport>;
    if (options.workers < 1 || options.workers > kMaxParallelWorkers || options.maxRepairs < 0 || options.maxRepairs > kMaxWorkflowRepairs ||
        options.critiqueRounds < 0 || options.critiqueRounds > kMaxWorkflowCritiqueRounds || options.maxOutputTokens < 1 ||
        options.inputTokenEstimate < 0)
        return R::fail("orch.fullsong.options", "workers 1..16, repairs 0..4, critique rounds 0..3, positive token limits");
    if (options.acceptedDraftOf && options.variant != WorkflowVariant::ToolUse)
        return R::fail("orch.fullsong.options", "accept on check needs the tool-use variant");
    if (options.variant != WorkflowVariant::Offline && !options.providers)
        return R::fail("orch.fullsong.provider", "the provider variants need a provider factory (scripted mocks unless an approved budget exists)");
    const ai::PrivateMarksSource privateMarks = service.privateMarksSource();  // MG-4338
    if (options.variant != WorkflowVariant::Offline)
        if (auto no = ai::privateRefusal(ai::SongContent::askedIn(privateMarks))) return *no;
    SharedBudget budget(options.budget, options.clock);  // MG-1631: the time limit counts from the start of the compose
    auto cancel = std::make_shared<CancelCheck>(options.cancelRequested);  // MG-3028
    gen::ComposeReport made;
    auto ref = gen::composeSong(options.request ? *options.request : referenceStudyRequest(), &made);
    if (!ref.ok()) return R::fail("orch.fullsong.reference", ref.error().message);
    const Composition reference = std::move(ref).take();
    const std::vector<StudyWindow> windows = options.planWindows ? options.planWindows(reference) : studyWindows(reference);
    auto plan = studyPlan(windows);
    if (!plan.ok()) return plan.error();
    if (auto apartFromEachOther = refuseOverlappingWindows(windows); !apartFromEachOther.ok()) return apartFromEachOther.error();
    std::map<std::string, IngestScope> scopes;
    for (const auto& w : windows) scopes.emplace(w.key, windowScope(reference, w));
    ws::IdGenerator& ids = ws::processIdGenerator();

    FullSongReport report;
    report.variant = options.variant;
    report.title = reference.title;
    report.mock = options.variant != WorkflowVariant::Offline && options.providersAreMocks;

    StageReporter progress(options, options.critiqueRounds > 0 ? 5 : 4);  // MG-3019

    // ---- plan: the skeleton draft (never main) ----
    auto mainHead = service.snapshot("main");
    if (!mainHead.ok()) return mainHead.error();
    if (auto locked = refuseComposeOnLocks(mainHead.value().envelope.score, mainHead.value().envelope.locks, reference); !locked.ok())
        return locked.error();
    progress.start("plan", 1);
    auto skeletonEnv = ws::envelopeFromScore(studySkeleton(reference), mainHead.value().envelope.constraints);
    if (!skeletonEnv.ok()) return skeletonEnv.error();
    auto skeleton = ws::saveCandidate(service, mainHead.value(), "song/plan", skeletonEnv.value(), "lead_composer", "five-minute study: plan skeleton");
    if (!skeleton.ok()) return skeleton.error();
    StageReport planStage;
    planStage.name = "plan";
    planStage.draftBranch = skeleton.value().branch;
    planStage.draftHash = skeleton.value().hash;
    report.stages.push_back(planStage);
    progress.end(1, 0, 0);
    auto base = service.snapshot(skeleton.value().branch);
    if (!base.ok()) return base.error();

    SongStop songStop;  // MG-1370
    std::atomic<std::int64_t> toolCalls{0}, repairs{0};
    // MG-1134: one record per window; each job writes only its own entry, so the workers need no lock.
    std::map<std::string, WindowReport> records;
    std::set<std::string> nothingToWrite;  // MG-3020: windows of the engine for bars in which the track rests; no stop makes them missing
    int clipped = 0;
    for (const auto& w : windows) {
        const bool nothingPlanned = windowPatch(reference, w, &clipped).add.empty();
        WindowReport& r = records[w.key];
        r.window = w;
        r.declaredToBar = scopes.at(w.key).toBar;
        // MG-3020: until its turn comes, a window was not asked for. It keeps this when the song stops before it.
        r.provider = options.variant != WorkflowVariant::Offline && (!options.providerWindows || options.providerWindows(w));
        r.outcome = !r.provider && nothingPlanned ? JobOutcome::Analysis : JobOutcome::Cancelled;
        if (r.outcome == JobOutcome::Cancelled) r.errorCode = kSongStoppedCode;
        else nothingToWrite.insert(w.key);
    }
    report.clippedNotes = static_cast<std::size_t>(clipped);

    std::map<std::string, JobReport> ends;  // MG-4432: how each window's job ended
    // MG-1457: the drafts written so far (plan, then each completed stage), kept when a later stage fails.
    std::vector<KeptDraft> kept{{"plan", base.value().branch.name, base.value().revision.id.str()}};
    std::optional<StageFailure> failed;
    // Off: the error is returned unchanged. On: the failure is recorded and the stage loop ends.
    // The parts of the group that failed are failed parts: they may have been sent, so they never read as not asked for.
    auto stageError = [&](const std::string& stage, const Error& e, const std::vector<RoleJob>& group) -> std::optional<Error> {
        if (!options.salvageOnStageFailure) return e;
        failed = StageFailure{stage, e.code, e.message, {}};
        for (const auto& job : group) {
            records[job.key].outcome = JobOutcome::Failed;
            records[job.key].errorCode = e.code;
            JobReport& end = ends[job.key];
            end.outcome = JobOutcome::Failed;
            end.errorCode = e.code;
        }
        return std::nullopt;
    };
    const auto ended = [&] { return songStop.stopped() || report.draftMoved || failed; };  // MG-5362, MG-1457: nothing more is asked
    for (const auto& stage : workflowStages()) {
        if (ended()) break;
        StageReport sr;
        sr.name = stage.name;
        progress.start(stage.name, static_cast<std::size_t>(std::count_if(windows.begin(), windows.end(), [&stage](const StudyWindow& w) {
                           return std::any_of(stage.batches.begin(), stage.batches.end(),
                                              [&w](const auto& kinds) { return std::find(kinds.begin(), kinds.end(), w.kind) != kinds.end(); });
                       })));
        for (int parity = 0; parity < 2; ++parity)
            for (const auto& batch : stageBatches(windows, stage, parity, scopes)) {
                if (ended()) break;
                std::vector<RoleJob> jobs;
                for (const StudyWindow* window : batch) {
                    const StudyWindow& w = *window;
                    RoleJob job;
                    job.key = w.key;
                    job.task = ids.next<ws::IdKind::Task>().take();
                    job.role = w.role;
                    job.kind = JobKind::Generation;
                    job.scope = scopes.at(w.key);
                    job.mock = report.mock;
                    WindowReport* record = &records[w.key];
                    if (options.variant == WorkflowVariant::Offline || (options.providerWindows && !options.providerWindows(w))) {
                        job.providerProfile = "offline";
                        job.model = "native";
                        job.work = [&reference, w, record](const ws::Snapshot&, SharedBudget&) -> Result<Json> {
                            record->patch = windowPatch(reference, w);
                            record->origins = nativeOrigins(record->patch.add.size());
                            return roleResultDocument("native engine window", {}, record->patch);
                        };
                    } else {
                        job.providerProfile = report.mock ? "mock" : "provider";
                        job.model = report.mock ? "scripted-mock" : "provider";
                        const IngestScope scope = job.scope;
                        job.work = [&options, &toolCalls, &repairs, &songStop, &privateMarks, w, scope, record](const ws::Snapshot& b, SharedBudget& shared) -> Result<Json> {
                            std::unique_ptr<ai::ModelProvider> provider = options.providers();
                            if (!provider) return Error{"orch.fullsong.provider", "the provider factory returned nothing"};
                            // MG-611/MG-179: requests carry the song's tracks so a privacy layer withholds their names.
                            ai::SongScopedProvider scopedProvider(*provider, b.envelope.score, privateMarks);
                            SharedBudgetProvider budgeted(scopedProvider, shared, options.inputTokenEstimate);
                            StopOnRefusalProvider guarded(budgeted, songStop, w.key);
                            std::vector<std::string> issues, issueLines;  // of the last rejected draft, for the repair turn
                            Json last;
                            std::optional<std::pair<std::size_t, DraftCheck>> rejected;  // MG-3818: the last readable rejected draft
                            WindowToolNotes toolNotes;  // MG-3819: over all attempts of the window
                            int toolCallsMade = 0;  // run or replayed
                            // MG-1144 (FR-001, FR-002): exactly one validation call per received draft, the same in every arm;
                            // drafts and calls are counted together in this window's own record.
                            const auto checkDraft = [&options, &b, &w, &scope, &rejected, record](const std::string& draft) {
                                DraftCheck c = options.draftValidator ? options.draftValidator(b.envelope.score, scope, draft)
                                                                      : checkWindowDraft(b.envelope.score, scope, draft);
                                ++record->drafts;
                                ++record->validationCalls;
                                record->issuesTotal += c.issuesTotal;
                                record->checks.push_back({std::string(ingestOutcomeName(c.outcome)), c.lines});
                                record->baseRevisions.push_back(b.revision.envelopeHash);
                                if (c.parsed) {
                                    const std::size_t number = record->checks.size() - 1;
                                    if (rejected) {
                                        RepairComparison change = compareRepair(b.envelope.score, rejected->second.value, rejected->second.issues, c.value);
                                        change.fromCheck = rejected->first;
                                        change.toCheck = number;
                                        change.baseRevisionKept = record->baseRevisions[change.fromCheck] == record->baseRevisions[number];
                                        record->repairs.push_back(std::move(change));
                                    }
                                    if (c.accepted) rejected.reset();
                                    else rejected.emplace(number, c);
                                }
                                if (options.onDraftChecked) options.onDraftChecked(w, c);
                                return c;
                            };
                            for (int attempt = 0; attempt <= options.maxRepairs; ++attempt) {
                                if (songStop.stopped()) return Error{kSongStoppedCode, "the song stopped; nothing was sent"};
                                if (attempt > 0) ++repairs;
                                ai::StructuredRequest req;
                                req.maxTokens = options.maxOutputTokens;
                                req.turns = {{"user", windowRequestText(b.envelope.score, w, attempt, issues, issueLines), {}, {}}};
                                std::string text;
                                std::optional<DraftCheck> checked;  // P+ checks its drafts inside the attempt
                                WindowAttempt& att = record->attempts.emplace_back();
                                if (!options.toolLoopRunner) att.requestsSent = 0;
                                guarded.countIn(att);
                                const auto failed = [&att](const ai::ProviderFailure& f) {
                                    att.failureCode = f.code;
                                    att.failureKind = f.kind;
                                    att.beforeSending = ai::failedBeforeSending(f);
                                };
                                if (options.variant == WorkflowVariant::PlanOnly) {
                                    auto r = guarded.send(req);
                                    att.text = r.text;
                                    if (!r.ok) failed(r.failure);
                                    if (isRefusal(r)) return Error{kSongRefusedCode, "the AI service declined the request"};
                                    if (!r.ok) return Error{r.failure.code, "the provider request failed"};
                                    text = r.text;
                                } else if (options.variant == WorkflowVariant::PlanFeedback) {
                                    // MG-1144 (FR-006): no tools; up to N requests per attempt (the MG-1133 bound, the same as the
                                    // T arm's toolLoop.maxIterations); after a rejected draft the draft and one feedback turn
                                    // with the shared issue lines are appended and the request is sent again.
                                    const int bound = std::clamp(options.toolLoop.maxIterations, 1, 32);
                                    for (int sent = 1;; ++sent) {
                                        auto r = guarded.send(req);
                                        att.text = r.text;
                                        if (!r.ok) failed(r.failure);
                                        if (isRefusal(r)) return Error{kSongRefusedCode, "the AI service declined the request"};
                                        if (!r.ok) return Error{r.failure.code, "the provider request failed"};
                                        checked = checkDraft(r.text);
                                        if (checked->accepted || sent >= bound) break;
                                        req.turns.push_back({"assistant", r.text, {}, {}});
                                        req.turns.push_back({"user", planFeedbackTurn(checked->lines), {}, {}});
                                    }
                                } else {
                                    auto tools = options.windowToolSet ? options.windowToolSet(b, w, scope)
                                                                       : critiqueClientTools(CritiqueToolContext{&b.envelope.score, nullptr});
                                    if (!options.windowToolSet && options.extraWindowTools) {
                                        auto more = options.extraWindowTools(b, w, scope);
                                        tools.insert(tools.end(), std::make_move_iterator(more.begin()), std::make_move_iterator(more.end()));
                                    }
                                    for (auto& tool : tools)
                                        tool.handler = [run = std::move(tool.handler), name = tool.definition.name, &toolNotes](const Json& input) {
                                            ai::ToolOutcome result = run(input);
                                            toolNotes.call(name, input, result);
                                            return result;
                                        };
                                    ai::ToolLoopOptions loop = options.toolLoop;
                                    std::optional<std::string> checkedDraft;  // MG-1342: the first draft a check accepted
                                    if (options.acceptedDraftOf)
                                        loop.stopAfterTool = [&options, &att, &checkedDraft, ran = 0](const ai::ToolCall& call, const ai::ToolOutcome& result) mutable {
                                            ++ran;
                                            const bool stop = options.toolLoop.stopAfterTool && options.toolLoop.stopAfterTool(call, result);
                                            if (!checkedDraft) {
                                                checkedDraft = options.acceptedDraftOf(call, result);
                                                if (checkedDraft) att.fromCheck = ran;
                                            }
                                            return stop || checkedDraft.has_value();
                                        };
                                    auto lr = options.toolLoopRunner ? options.toolLoopRunner(guarded, req, tools, loop) : ai::runToolLoop(guarded, req, tools, loop);
                                    if (checkedDraft && lr.ok && lr.stoppedByTool) {
                                        lr.text = std::move(*checkedDraft);
                                        for (const auto& turn : lr.transcript)
                                            if (turn.role == "assistant") att.checkedReply = turn.text;
                                    } else {
                                        att.fromCheck = -1;
                                    }
                                    toolCalls += lr.toolCallsExecuted;
                                    att.toolCalls = lr.toolCallsExecuted;
                                    toolCallsMade += lr.toolCallsExecuted + lr.replayedToolResults;
                                    record->origins.allToolCallsSeen = toolNotes.calls() == toolCallsMade;
                                    att.stoppedAtToolLimit = lr.limitReached || lr.failure.code == "cli.max_turns";  // MG-3518
                                    att.text = lr.text;
                                    if (!lr.ok) failed(lr.failure);
                                    if (!lr.ok && lr.failure.kind == ai::FailureKind::Refusal) {
                                        songStop.declined(w.key, lr.failure.code);  // also a loop runner that does not send through `guarded`
                                        return Error{kSongRefusedCode, "the AI service declined the request"};
                                    }
                                    if (!lr.ok) return Error{lr.failure.code, "the tool loop failed"};
                                    text = lr.text;
                                }
                                const DraftCheck check = checked ? std::move(*checked) : checkDraft(text);
                                if (options.repairTurnLocation)
                                    issueLines = formatRepairIssueLines(b.envelope.score, check.value, check.issues, {w.section, w.track, w.fromBar, w.toBar, w.trackId});
                                if (!check.parsed) {
                                    issues = check.codes;  // {"ingest.json"}, as before
                                    att.issues = issues;
                                    continue;
                                }
                                last = check.value;
                                if (check.accepted) {
                                    att.passed = true;
                                    record->patch = check.patch;
                                    record->origins = toolNotes.originsOf(check.patch.add, toolNotes.calls() == toolCallsMade);
                                    return last;
                                }
                                issues = check.codes;  // validator order: the repair turn's text is unchanged
                                att.issues = issues;
                            }
                            if (last.isObject()) return last;  // still invalid: the batch quarantines it and reports it
                            return Error{"ingest.json", "no parsable answer after the repairs"};
                        };
                    }
                    jobs.push_back(std::move(job));
                }
                if (jobs.empty()) continue;
                // MG-1631: every window checks the time limit before it starts; a refused window writes nothing.
                for (auto& job : jobs)
                    job.work = [inner = std::move(job.work), limit = options.budget.maxWallMs, free = nothingToWrite.count(job.key) > 0](
                                   const ws::Snapshot& b, SharedBudget& shared) -> Result<Json> {
                        if (shared.timeUp() && !free)
                            return Error{"orch.parallel.budget_time", "the time limit of " + std::to_string(limit) + " ms was reached before this part started"};
                        return inner(b, shared);
                    };
                // MG-3028: the caller's cancel check is asked first; once it answers true no further part starts. A part that was
                // already sent finishes with its repairs: the shared budget itself is not cancelled.
                if (options.cancelRequested)
                    for (auto& job : jobs)
                        job.work = [inner = std::move(job.work), cancel, free = nothingToWrite.count(job.key) > 0](const ws::Snapshot& b, SharedBudget& shared) -> Result<Json> {
                            if (cancel->ask() && !free) {
                                return Error{"orch.parallel.cancelled", "the compose was cancelled before this part started"};
                            }
                            return inner(b, shared);
                        };
                ParallelOptions po;
                po.workers = options.workers;
                po.storeJobCandidates = false;  // the merged draft is the stage's durable result
                auto br = runParallelBatch(service, ids, plan.value(), base.value(), jobs, budget, po);
                if (!br.ok()) {
                    if (auto e = stageError(stage.name, br.error(), jobs)) return *e;
                    break;
                }
                tally(sr, br.value());
                progress.counts(writtenParts(sr), sr.budgetExhausted, notAcceptedParts(sr));
                for (const auto& j : br.value().jobs) {
                    const std::string code = songJobCode(br.value(), j);
                    records[j.key].outcome = songJobOutcome(br.value(), j);
                    records[j.key].errorCode = code;
                    JobReport& end = ends[j.key] = j;  // MG-4933: with the part it clashes with and the shared bars
                    end.outcome = records[j.key].outcome;
                    end.errorCode = code;
                }
                if (br.value().baseMoved) {  // MG-5362: the changed draft is the newest one, so it is the one the song names
                    report.draftMoved = true;
                    auto now = service.snapshot(base.value().branch.name);
                    if (!now.ok()) {
                        if (auto e = stageError(stage.name, now.error(), jobs)) return *e;
                        break;
                    }
                    base = std::move(now);
                } else if (br.value().mergedBranch) {
                    auto next = service.snapshot(*br.value().mergedBranch);
                    if (!next.ok()) {
                        if (auto e = stageError(stage.name, next.error(), jobs)) return *e;
                        break;
                    }
                    base = std::move(next);
                }
            }
        sr.draftBranch = base.value().branch.name;
        sr.draftHash = base.value().revision.envelopeHash;
        report.stages.push_back(sr);
        // MG-1457: of a failed stage only a draft that holds something new is kept, and it is called unfinished.
        if (!failed || kept.back().revision != base.value().revision.id.str())
            kept.push_back({stage.name, base.value().branch.name, base.value().revision.id.str(), failed.has_value()});
        progress.end(writtenParts(sr), sr.budgetExhausted, notAcceptedParts(sr), failed.has_value());
    }

    // ---- MG-1631: time stop record (the merged windows stay on the drafts; the rest is listed apart) ----
    if (budget.timeUp()) {
        TimeStop ts;
        std::map<int, bool> complete;
        for (const auto& w : windows) {
            const WindowReport& r = records[w.key];
            auto [it, fresh] = complete.emplace(w.section, true);
            (void)fresh;
            if (r.outcome != JobOutcome::Merged && r.outcome != JobOutcome::Analysis) it->second = false;
            if (r.outcome == JobOutcome::BudgetExhausted) {
                const char* stage = (w.kind == TaskKind::Harmony || w.kind == TaskKind::Motif) ? "foundation"
                                    : (w.kind == TaskKind::Bass || w.kind == TaskKind::Rhythm)  ? "rhythm"
                                                                                                : "orchestration";
                ts.remaining.push_back({w.section, w.track, w.fromBar, w.toBar, stage, w.key});
            }
        }
        if (!ts.remaining.empty()) {
            for (const auto& [section, done] : complete)
                if (done) ts.completeSections.push_back(section);
            if (!ts.completeSections.empty()) ts.lastCompleteSection = ts.completeSections.back();
            const std::int64_t ms = options.budget.maxWallMs;
            ts.message = ms % 1000 == 0 ? "the time limit of " + std::to_string(ms / 1000) + " seconds was reached; the compose stopped before the next part"
                                        : "the time limit of " + std::to_string(ms) + " ms was reached; the compose stopped before the next part";
            report.timeStop = std::move(ts);
        }
    }

    // ---- MG-3028: cancel stop record (the parts written before the cancel stay on the drafts) ----
    if (cancel->hit()) {
        CancelStop cs;
        std::map<int, bool> complete;
        for (const auto& w : windows) {
            const WindowReport& r = records[w.key];
            auto [it, fresh] = complete.emplace(w.section, true);
            (void)fresh;
            if (r.outcome != JobOutcome::Merged && r.outcome != JobOutcome::Analysis) it->second = false;
            // Only what the cancel stopped: a part that was not asked for after a declined request is cancelled too (MG-1370).
            if (r.outcome == JobOutcome::Cancelled && r.errorCode != kSongStoppedCode) {
                const char* stage = (w.kind == TaskKind::Harmony || w.kind == TaskKind::Motif) ? "foundation"
                                    : (w.kind == TaskKind::Bass || w.kind == TaskKind::Rhythm)  ? "rhythm"
                                                                                                : "orchestration";
                cs.remaining.push_back({w.section, w.track, w.fromBar, w.toBar, stage, w.key});
            }
        }
        if (!cs.remaining.empty()) {
            for (const auto& [section, done] : complete)
                if (done) cs.completeSections.push_back(section);
            if (!cs.completeSections.empty()) cs.lastCompleteSection = cs.completeSections.back();
            cs.message = "the compose was cancelled; it stopped before the next part";
            report.cancelStop = std::move(cs);
        }
    }

    // MG-4274: what the generator said holds for the windows it filled; a provider's window and one not written have no engine.
    report.engineSwaps = gen::engineSwaps(made);
    for (const auto& w : windows) {
        const WindowReport& r = records[w.key];
        if (r.provider || (r.outcome != JobOutcome::Merged && r.outcome != JobOutcome::Analysis))
            gen::writeOverEngineSwaps(report.engineSwaps, w.track, w.fromBar, w.toBar, {});
    }

    for (const auto& w : windows)  // MG-1370: the first declined window in plan order is the one named
        if (const auto it = songStop.codes().find(w.key); !report.stop && it != songStop.codes().end())
            report.stop = StopRecord{w.key, w.track, w.fromBar, w.toBar, it->second};

    if (failed) {  // MG-1457: the song is the last kept draft
        failed->kept = kept;
        report.stageFailure = std::move(failed);
    }

    // ---- final draft and review ----
    const ws::Snapshot finalDraft = base.value();
    report.finalBranch = finalDraft.branch.name;
    report.finalRevision = finalDraft.revision.id.str();
    report.finalHash = finalDraft.revision.envelopeHash;
    if (report.timeStop) {  // MG-1631: no review after a time stop
        report.critiqueStop = kTimeStopCritique;
        report.critiqueDetail = "the review stage did not run: the time limit was reached";
        if (options.critiqueRounds > 0) {
            progress.start("review", static_cast<std::size_t>(options.critiqueRounds));
            progress.end(0, static_cast<std::size_t>(options.critiqueRounds), 0);
        }
    } else if (report.stageFailure && !report.cancelStop) {  // MG-1457: no review after a stage failure
        if (options.critiqueRounds > 0) {
            progress.start("review", static_cast<std::size_t>(options.critiqueRounds));
            progress.end(0, static_cast<std::size_t>(options.critiqueRounds), 0);
        }
    } else if (report.cancelStop || cancel->ask()) {  // MG-3028
        report.critiqueStop = kCancelStopCritique;
        report.critiqueDetail = "the review stage did not run: the compose was cancelled";
        if (options.critiqueRounds > 0) progress.notRun("review", static_cast<std::size_t>(options.critiqueRounds));
    } else if (report.stop || report.draftMoved) {  // MG-1370, MG-5362: nothing more is asked; the review stage is shown as not run
        if (options.critiqueRounds > 0) {
            progress.start("review", static_cast<std::size_t>(options.critiqueRounds));
            progress.end(0, static_cast<std::size_t>(options.critiqueRounds), 0);
        }
    } else if (options.critiqueRounds > 0) {
        progress.start("review", static_cast<std::size_t>(options.critiqueRounds));
        CritiqueLoopConfig cc;
        cc.loop = "study-review";
        cc.task = ids.next<ws::IdKind::Task>().take();
        cc.base = finalDraft;
        cc.plan = critiquePlanFor(finalDraft.envelope.score);  // MG-834
        cc.options.maxRounds = options.critiqueRounds;
        cc.options.patience = 1;
        cc.options.margin = 0.0;
        cc.options.seed = 1;
        cc.engineSwaps = &report.engineSwaps;
        if (options.cancelRequested) cc.cancelRequested = [&cancel] { return cancel->ask(); };
        auto cr = DurableCritiqueLoop(service).run(cc);
        if (!cr.ok()) return cr.error();
        report.critiqueStop = cr.value().stop ? cr.value().stop->stop : std::string("unfinished");
        report.roundsRun = cr.value().rounds.size();  // MG-834: the stop is reported with its detail, never silently
        report.critiqueDetail = cr.value().stop ? cr.value().stop->detail + " (" + std::to_string(cr.value().stop->finalFindings) + " findings left)"
                                                : std::string("the loop did not record a stop");
        if (cancel->ask()) {  // MG-3028: also when it came during the last round
            report.critiqueStop = kCancelDuringCritique;
            report.critiqueDetail = "the compose was cancelled during the review; " + std::to_string(report.roundsRun) + " of " +
                                    std::to_string(options.critiqueRounds) + " review rounds ran, and the song is whole";
        }
        StageReport rv;
        rv.name = "review";
        rv.jobs = cr.value().rounds.size();
        for (const auto& r : cr.value().rounds) {
            rv.merged += r.kept ? 1 : 0;
            if (r.kept && r.candidateBranch && r.candidateHash) {  // the newest kept revision (its own draft branch, never main)
                rv.draftBranch = *r.candidateBranch;
                rv.draftHash = *r.candidateHash;
            }
        }
        report.stages.push_back(rv);
        progress.end(rv.jobs, 0, 0);
    }

    const Composition& c = finalDraft.envelope.score;
    recordMissingParts(report, reference, c, windows, ends);
    report.tracks = c.tracks.size();
    report.bars = c.totalBars();
    report.seconds = c.timeMap.tickToSeconds(c.timeMap.barToTick(report.bars));
    for (const auto& s : c.sections) report.sectionBars.push_back(s.bars);
    for (const auto& t : c.tracks) {
        for (const auto& n : t.notes) {
            ++report.notes;
            for (std::size_t i = 0; i < c.sections.size(); ++i) {
                const Section& s = c.sections[i];
                const Tick from = c.timeMap.barToTick(s.startBar), to = c.timeMap.barToTick(s.startBar + s.bars);
                if (n.start < from || n.start >= to) continue;
                Tick end = to;
                if (nextSectionFollows(c, i) && startsEarlyFor(n.start, n.end(), to))  // MG-5403: it opens the next section
                    end = c.timeMap.barToTick(c.sections[i + 1].startBar + c.sections[i + 1].bars);
                if (n.end() > end) ++report.notesOutsideSection;
                break;
            }
        }
    }
    for (const auto& v : analysis::computeSymbolicMetrics(c))
        if (!v.unknown && std::isfinite(v.value)) report.metrics[v.id] = v.value;
    const SharedBudgetUsage u = budget.usage();
    report.calls = u.calls;
    report.tokens = u.tokens + u.reservedTokens;
    report.costEstimateMicros = report.tokens;  // illustrative: 1 micro-unit per token
    report.toolCalls = toolCalls.load();
    report.repairTurns = repairs.load();
    for (const auto& w : windows) {
        const WindowReport& r = records[w.key];
        report.fsdWindows.push_back({w.key, !r.provider, r.drafts, r.validationCalls, r.issuesTotal, r.checks, r.baseRevisions, r.repairs, r.origins});  // MG-1144
        report.windows.push_back(std::move(records[w.key]));
    }
    return report;
}

}  // namespace mg::orch
