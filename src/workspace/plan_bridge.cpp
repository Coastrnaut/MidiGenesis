// MGL bridge (MG-328). See include/midigenesis/workspace/plan_bridge.h and
// specs/328-mg-328-mgl-bridge/contracts/plan-bridge.md.
#include "midigenesis/workspace/plan_bridge.h"

#include <algorithm>
#include <optional>

#include "midigenesis/core/json.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/name_rules.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/provider_audit.h"

namespace mg::ws {

namespace {

// MG-4263 (lead ruling 2026-12-23): what the song remembers about earlier merges (merge.numbers, merge.decided) changes no
// note, so a merge that brings no music keeps an attached plan attached. merge.numbers stays in exported project files.
Composition withoutMergeMemory(Composition c) {
    c.metadata.erase(kMergeNumbersKey);
    c.metadata.erase(kMergeDecidedKey);
    return c;
}

Composition withoutLocks(Composition c) {
    for (auto& t : c.tracks) {
        t.locked = false;
        for (auto& n : t.notes) n.locked = false;
    }
    for (auto& ch : c.chords) ch.locked = false;
    for (auto& s : c.sections) s.locked = false;
    c.metadata.erase(kRegionLocksKey);  // MG-3933: locked bars are locks too; locking them changes no music
    c.metadata.erase(kPrivateMarksKey);  // MG-4303: marking a part private changes no music
    c.metadata.erase(kPlanMirrorKey);
    // MG-4123: words fitted to a part change no note, so a fit keeps the plan attached (the hook mark still counts).
    const std::string lyric = midi::kLyricEntryPrefix;
    for (auto it = c.metadata.lower_bound(lyric); it != c.metadata.end() && it->first.compare(0, lyric.size(), lyric) == 0;) it = c.metadata.erase(it);
    return c;
}

// Lock items of a summary as one comparable text (tracks, notes, chords, sections, regions).
std::string lockKeyText(const orch::LockSummary& l) { return orch::lockSummaryToJson(l).dump(); }

// `score` with the lock flags of `locksFrom`: a track, note, chord or section is locked exactly when the item with the
// same name, id, index or label is locked there. Region locks (score metadata) are left as they are.
Composition withLocksOf(Composition score, const Composition& locksFrom) {
    const auto l = orch::lockSummaryOf(locksFrom);
    auto has = [](const auto& v, const auto& x) { return std::find(v.begin(), v.end(), x) != v.end(); };
    for (auto& t : score.tracks) {
        t.locked = has(l.tracks, t.name);
        for (auto& n : t.notes) n.locked = has(l.notes, n.id);
    }
    for (std::size_t i = 0; i < score.chords.size(); ++i) score.chords[i].locked = has(l.chords, i);
    for (auto& sec : score.sections) sec.locked = has(l.sections, sec.label);
    return score;
}

bool validKey(std::string_view k) {
    return !k.empty() && k.size() <= kMaxDraftKeyBytes && std::all_of(k.begin(), k.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
    });
}

}  // namespace

PlanView planViewOf(const RevisionEnvelope& e) {
    PlanView v;
    v.state = e.planState;
    if (e.plan) {
        auto f = mgl::formatText(*e.plan);
        v.planText = f.ok() ? *f.text : mgl::dumpCanonical(*e.plan);
    }
    const auto told = [&e](std::string text) { return hasPrivateMarks(e.score) ? withPrivateLine(std::move(text)) : text; };  // MG-4340
    if (!v.planText.empty()) v.planText = told(std::move(v.planText));
    if (e.planState == PlanState::Detached) v.detachReason = e.detachReason;
    if (e.planState == PlanState::Detached && e.plan) {  // MG-2441: section lengths the song changed after the detach
        mgl::Document updated = *e.plan;
        for (auto& s : updated.sections) {
            const auto song = std::find_if(e.score.sections.begin(), e.score.sections.end(), [&](const mg::Section& x) { return x.label == s.name; });
            if (song == e.score.sections.end() || song->bars == s.bars) continue;
            v.sectionLengths.push_back(SectionLength{s.name, s.bars, song->bars});
            s.bars = song->bars;
        }
        if (!v.sectionLengths.empty() && mgl::validateSemantics(updated).ok()) {
            auto f = mgl::formatText(updated);
            if (f.ok()) v.updatedPlanText = told(*f.text);
        }
    }
    return v;
}

bool sameMusic(const Composition& a, const Composition& b) {
    return toJson(withoutLocks(withoutMergeMemory(a))).dump() == toJson(withoutLocks(withoutMergeMemory(b))).dump();
}

Result<RevisionEnvelope> compiledEnvelope(const RevisionEnvelope& base, const mgl::Document& plan, Composition compiled) {
    if (plan.privateText) markWholeSongPrivate(compiled);  // MG-4340: in the song its own marks say it, not the stored text
    mgl::Document own = plan;
    own.privateText = false;
    auto f = mgl::formatText(own);
    if (!f.ok()) return Result<RevisionEnvelope>::fail("ws.plan.print", "the plan cannot be printed as canonical MGL text");
    compiled.metadata[kPlanMirrorKey] = *f.text;
    return attachPlan(base, mgl::Project{std::move(own), std::move(compiled)});
}

Result<CommitResult> compilePlan(DocumentBridge& bridge, const CompileRequest& req) {
    using R = Result<CommitResult>;
    if (req.engineSwaps) req.engineSwaps->clear();
    if (req.source.size() > kMaxDraftTextBytes) return R::fail("ws.plan.too_large", "the plan text exceeds 1 MiB");
    if (planTextHoldsKey(req.source)) return R::fail("ws.plan.key_text", keyIssueText("plan text"));  // MG-5023: a version can't be changed later
    // MG-1236: the named audit row must exist, be completed and name a model; resolved before anything is written.
    std::optional<PlanOrigin> origin;
    if (req.planAuditId) {
        const std::string id = std::to_string(*req.planAuditId);
        ProviderAuditLog audit(bridge.service().store());
        auto row = audit.entry(*req.planAuditId);
        if (!row.ok()) return row.error();
        if (!row.value()) return R::fail("ws.plan.audit", "no provider audit row " + id + "; nothing was compiled");
        if (row.value()->outcome != AuditOutcome::Completed)
            return R::fail("ws.plan.audit", "provider audit row " + id + " is " + std::string(auditOutcomeName(row.value()->outcome)) +
                                                ", not completed; nothing was compiled");
        if (row.value()->model.empty()) return R::fail("ws.plan.audit", "provider audit row " + id + " names no model; nothing was compiled");
        origin = PlanOrigin{row.value()->model, *req.planAuditId};
        if (auto st = validatePlanOrigin(*origin); !st.ok()) return R::fail("ws.plan.audit", st.error().message);
    }
    const Composition& current = bridge.score();
    auto loaded = orch::wb::loadPlan(req.source, req.seed, &current, req.guardPadBass);  // existing compiler; locks kept or refused
    if (req.padBassRepairs) *req.padBassRepairs = loaded.padBassRepairs;
    if (!loaded.ok()) {
        std::string msg = "the plan was not compiled";
        for (const auto& d : loaded.diagnostics)
            if (d.severity == mgl::Severity::Error) {
                msg += ": " + mgl::formatDiagnostic(d);
                break;
            }
        return R::fail("ws.plan.invalid", msg);
    }
    auto st = orch::wb::planState(*loaded.composition);
    if (!st.project) return R::fail("ws.plan.compile", "the compiled plan could not be read back");
    // MG-1970: an invisible code point in the title or a reserved entry name is refused before anything is written,
    // unless the song's plan already has it (an older song stays editable).
    {
        std::optional<mgl::Document> parent;
        const std::string headPlan = planViewOf(bridge.head().envelope).planText;
        if (!headPlan.empty()) {
            auto p = mgl::parseAny(headPlan);
            if (p.ok()) parent = std::move(p.document);
        }
        const auto found = mgl::nameFindings(st.project->plan, parent ? &*parent : nullptr);
        if (!found.empty()) {
            std::string msg = "the plan was not stored: " + found.front().message;
            if (found.size() > 1) msg += " (and " + std::to_string(found.size() - 1) + " more)";
            return R::fail("ws.plan.name", msg);
        }
    }
    auto env = compiledEnvelope(bridge.head().envelope, st.project->plan, *loaded.composition);
    if (!env.ok()) return env.error();
    // Follow-up F2 (MG-552..557 journeys): a plan that declares LOCK changes the song's locks. The service accepts lock
    // changes only as the person's lock change (kind lock_change), so such a compile is stored as two versions on the
    // one commit path: first the compiled music with the locks the song already had (kind mgl_compile), then the plan's
    // locks on that music (kind lock_change, a lock-only change that keeps the plan attached). A plan without lock
    // changes stays one version. When the second step is refused, the first version (a complete, attached compile)
    // stays and the error says that the plan's locks were not stored.
    std::optional<CompileRecall> recall;  // MG-3053: only on the compiled version, never on the lock-change version
    if (req.sourceId) recall = CompileRecall{req.source, *req.sourceId};
    const auto told = [&](R r) {  // MG-4278: only a stored version has engines to tell about
        if (r.ok() && req.engineSwaps) *req.engineSwaps = loaded.engineSwaps;
        return r;
    };
    const RevisionEnvelope base = bridge.head().envelope;
    const std::string lockLabel = req.label + " (locks declared by the plan)";
    if (req.newDraft) {  // MG-4256: the draft and its version(s) together; the bridge's own branch stays as it is
        if (req.baseToken != bridge.token())
            return R::fail("ws.service.stale", "the song changed since this plan was compiled; no draft was stored");
        std::vector<ChangeRequest> versions(1);
        versions[0].baseToken = req.baseToken;
        versions[0].kind = ChangeKind::MglCompile;
        versions[0].reason = req.label;
        versions[0].planOrigin = origin;
        versions[0].recall = recall;
        Composition music = withLocksOf(env.value().score, base.score);
        const bool declaresLocks = lockKeyText(base.locks) != lockKeyText(env.value().locks) &&
                                   lockKeyText(orch::lockSummaryOf(music)) == lockKeyText(base.locks);
        if (declaresLocks) {
            auto first = compiledEnvelope(base, st.project->plan, std::move(music));
            if (!first.ok()) return first.error();
            versions[0].proposed = std::move(first).take();
            ChangeRequest locks;
            locks.kind = ChangeKind::LockChange;
            locks.reason = lockLabel;
            locks.proposed = std::move(env).take();
            versions.push_back(std::move(locks));
        } else {
            versions[0].proposed = std::move(env).take();
        }
        auto stored = bridge.service().commitSequenceOnNewBranch(req.newDraft->name, BranchKind::Draft, bridge.head().revision.id.str(),
                                                                 std::move(versions), req.newDraft->creator, Actor::user());
        if (!stored.ok() && stored.error().code == "ws.service.noop") return R::fail("ws.bridge.noop", "nothing changed");
        if (!stored.ok()) return stored.error();
        return told(stored.value().back());
    }
    if (lockKeyText(base.locks) == lockKeyText(env.value().locks))
        return told(bridge.commitCompiled(std::move(env).take(), req.baseToken, req.label, origin, recall));
    Composition music = withLocksOf(env.value().score, base.score);
    if (lockKeyText(orch::lockSummaryOf(music)) != lockKeyText(base.locks))  // a lock the song had is gone: the service decides
        return told(bridge.commitCompiled(std::move(env).take(), req.baseToken, req.label, origin, recall));
    auto first = compiledEnvelope(base, st.project->plan, std::move(music));
    if (!first.ok()) return first.error();
    auto compiled = bridge.commitCompiled(std::move(first).take(), req.baseToken, req.label, origin, recall);
    if (!compiled.ok()) return compiled;
    auto locked = bridge.commitEnvelope(std::move(env).take(), ChangeKind::LockChange, compiled.value().token.str(),
                                        lockLabel);
    if (!locked.ok())
        return Error{locked.error().code, "the plan was compiled as version " + compiled.value().revision.str() +
                                              ", but the locks it declares were not stored: " + locked.error().message};
    return told(std::move(locked));
}

// ---------------- drafts ----------------

Result<DraftBundle> DraftBundle::parse(std::string_view json) {
    using R = Result<DraftBundle>;
    if (json.size() > kMaxDraftBundleBytes) return R::fail("ws.draft.limit", "the draft bundle exceeds 4 MiB");
    auto j = Json::parse(std::string(json));
    if (!j || !j.value().isObject()) return R::fail("ws.draft.schema", "the draft is not a draft bundle");
    const auto& o = j.value();
    if (!o.contains("schema") || !o["schema"].isString() || o["schema"].asString() != kDraftBundleSchema)
        return R::fail("ws.draft.schema", "unknown draft bundle schema");
    DraftBundle b;
    if (o.contains("drafts")) {
        if (!o["drafts"].isObject()) return R::fail("ws.draft.schema", "drafts must be an object");
        for (const auto& [k, v] : o["drafts"].asObject()) {
            if (!v.isString()) return R::fail("ws.draft.schema", "draft values must be text");
            if (auto s = b.set(k, v.asString()); !s.ok()) return s.error();
        }
    }
    return b;
}

std::string DraftBundle::dump() const {
    Json d = Json::object();
    for (const auto& [k, v] : drafts_) d[k] = Json(v);
    Json o = Json::object();
    o["schema"] = Json(kDraftBundleSchema);
    o["drafts"] = std::move(d);
    return o.dump();
}

Status DraftBundle::set(std::string key, std::string text) {
    if (!validKey(key)) return Status::fail("ws.draft.key", "draft keys are 1..64 characters [a-z0-9._-]");
    if (text.size() > kMaxDraftTextBytes) return Status::fail("ws.draft.limit", "a draft is limited to 1 MiB");
    std::size_t total = text.size();
    for (const auto& [k, v] : drafts_)
        if (k != key) total += v.size();
    if (total > kMaxDraftBundleBytes) return Status::fail("ws.draft.limit", "all drafts together are limited to 4 MiB");
    drafts_[std::move(key)] = std::move(text);
    return okStatus();
}

void DraftBundle::erase(std::string_view key) {
    if (auto it = drafts_.find(key); it != drafts_.end()) drafts_.erase(it);
}

std::optional<std::string> DraftBundle::get(std::string_view key) const {
    auto it = drafts_.find(key);
    if (it == drafts_.end()) return std::nullopt;
    return it->second;
}

namespace {
constexpr std::string_view kPlanTextDraftKey = "mgl.source";
constexpr std::string_view kTextDraftKeys[] = {kPlanTextDraftKey, "composer.brief", "composer.resume"};  // the last two are JSON texts

std::string draftWithoutKeys(std::string_view key, std::string_view text) { return key == kPlanTextDraftKey ? planTextWithoutKeys(text) : jsonTextWithoutKeys(text); }

// True when a text of the bundle held a key.
Result<bool> takeKeysOut(DraftBundle& bundle) {
    bool removed = false;
    for (const std::string_view key : kTextDraftKeys) {
        const auto text = bundle.get(key);
        if (!text) continue;
        std::string clean = draftWithoutKeys(key, *text);
        if (clean == *text) continue;
        if (auto st = bundle.set(std::string(key), std::move(clean)); !st.ok()) return st.error();  // never longer: a key has more characters than the mark
        removed = true;
    }
    return removed;
}
}  // namespace

std::string checkpointDraftWithoutKeys(std::string draft) {
    auto b = DraftBundle::parse(draft);
    if (!b.ok()) return planTextWithoutKeys(draft);
    const auto removed = takeKeysOut(b.value());
    return removed.ok() && removed.value() ? b->dump() : draft;
}

Status draftHoldsNoKey(std::string_view key, std::string_view text) {
    if (std::find(std::begin(kTextDraftKeys), std::end(kTextDraftKeys), key) == std::end(kTextDraftKeys) || draftWithoutKeys(key, text) == text) return okStatus();
    return Status::fail("ws.draft.key_text", keyIssueText(key == "composer.brief" ? "song brief" : "plan text"));
}

Result<DraftBundle> latestDrafts(WorkspaceService& service, std::string_view branch, bool* keysRemoved) {
    if (keysRemoved) *keysRemoved = false;
    auto cp = service.latestCheckpoint(branch);
    if (!cp.ok()) return cp.error();
    if (!cp.value() || !cp.value()->draft) return DraftBundle{};
    auto b = DraftBundle::parse(*cp.value()->draft);
    if (!b.ok()) return DraftBundle{};  // a non-bundle draft (other writer) is not ours to interpret
    const auto removed = takeKeysOut(b.value());
    if (!removed.ok()) return removed.error();
    if (keysRemoved) *keysRemoved = removed.value();
    return b;
}

Result<CheckpointRecord> saveDraft(WorkspaceService& service, std::string_view branch, std::string key, std::string text,
                                   CheckpointReason reason) {
    auto b = latestDrafts(service, branch);
    if (!b.ok()) return b.error();
    if (auto s = draftHoldsNoKey(key, text); !s.ok()) return s.error();
    if (auto s = b->set(std::move(key), std::move(text)); !s.ok()) return s.error();
    return service.checkpoint(branch, reason, b->dump(), Actor::user());
}

}  // namespace mg::ws
