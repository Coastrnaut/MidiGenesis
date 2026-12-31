// MGL bridge (MG-328). See include/midigenesis/workspace/plan_bridge.h and
// specs/328-mg-328-mgl-bridge/contracts/plan-bridge.md.
#include "midigenesis/workspace/plan_bridge.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <optional>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/name_rules.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/damage_context.h"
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
    if (req.tuningKept) *req.tuningKept = mgl::tuningKeptText(loaded.diagnostics);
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
    if (req.personAccepts)  // MG-4378: the notes no longer come from the chart's text, but the AI writer stays named
        if (const auto writer = current.metadata.find(chartproj::kWriterKey); writer != current.metadata.end())
            loaded.composition->metadata[chartproj::kWriterKey] = writer->second;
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
        return told(bridge.commitCompiled(std::move(env).take(), req.baseToken, req.label, origin, recall, req.personAccepts));
    Composition music = withLocksOf(env.value().score, base.score);
    if (lockKeyText(orch::lockSummaryOf(music)) != lockKeyText(base.locks))  // a lock the song had is gone: the service decides
        return told(bridge.commitCompiled(std::move(env).take(), req.baseToken, req.label, origin, recall, req.personAccepts));
    auto first = compiledEnvelope(base, st.project->plan, std::move(music));
    if (!first.ok()) return first.error();
    auto compiled = bridge.commitCompiled(std::move(first).take(), req.baseToken, req.label, origin, recall, req.personAccepts);
    if (!compiled.ok()) return compiled;
    auto locked = bridge.commitEnvelope(std::move(env).take(), ChangeKind::LockChange, compiled.value().token.str(),
                                        lockLabel);
    if (!locked.ok())
        return Error{locked.error().code, "the plan was compiled as version " + compiled.value().revision.str() +
                                              ", but the locks it declares were not stored: " + locked.error().message};
    return told(std::move(locked));
}

// ---------------- drafts ----------------

static constexpr const char* kDraftKeyRule = "draft keys are 1..64 characters [a-z0-9._-]";
static constexpr const char* kDraftTextRule = "a draft is limited to 1 MiB";

// One entry of the bundle as dump() writes it: "<key>":"<text>".
static std::size_t entryBytes(std::string_view key, std::string_view text) {
    return Json(std::string(key)).dump().size() + 1 + Json(std::string(text)).dump().size();
}

Result<DraftBundle> DraftBundle::parse(std::string_view json) {
    using R = Result<DraftBundle>;
    if (json.size() > kMaxReadableDraftBundleBytes) return R::fail("ws.draft.limit", "the draft bundle exceeds 25 MiB");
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
            if (!validKey(k)) return R::fail("ws.draft.key", kDraftKeyRule);
            if (v.asString().size() > kMaxDraftTextBytes) return R::fail("ws.draft.limit", kDraftTextRule);
            b.entryBytes_ += entryBytes(k, v.asString());
            b.drafts_[k] = v.asString();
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

// The bundle around its entries: the names of the format, and a comma between two entries.
static std::size_t bundleBytes(std::size_t entries, std::size_t count) {
    static const std::size_t empty = DraftBundle{}.dump().size();
    return empty + entries + (count > 1 ? count - 1 : 0);
}

Status DraftBundle::set(std::string key, std::string text) {
    if (!validKey(key)) return Status::fail("ws.draft.key", kDraftKeyRule);
    if (text.size() > kMaxDraftTextBytes) return Status::fail("ws.draft.limit", kDraftTextRule);
    const std::size_t before = drafts_.count(key) ? entryBytes(key, drafts_.find(key)->second) : 0;
    const std::size_t entries = entryBytes_ - before + entryBytes(key, text);
    const std::size_t after = bundleBytes(entries, drafts_.size() + (before ? 0 : 1));
    if (after > kMaxDraftBundleBytes && after > storedBytes())
        return Status::fail("ws.draft.limit", "the texts of this branch would need more than 4 MiB when stored (a quote or a line break counts twice); shorten one of them");
    entryBytes_ = entries;
    drafts_[std::move(key)] = std::move(text);
    return okStatus();
}

std::size_t DraftBundle::storedBytes() const { return bundleBytes(entryBytes_, drafts_.size()); }

void DraftBundle::erase(std::string_view key) {
    auto it = drafts_.find(key);
    if (it == drafts_.end()) return;
    entryBytes_ -= entryBytes(it->first, it->second);
    drafts_.erase(it);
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

bool typedText(const DraftBundle& bundle) {
    return std::any_of(bundle.all().begin(), bundle.all().end(), [](const auto& t) { return t.first != "session.view"; });
}

Result<StoredDrafts> storedDrafts(WorkspaceService& service, std::string_view branch) {
    StoredDrafts out;
    std::optional<StoredDrafts> mark;      // the newest bundle without typed text: the answer when no older record has any
    std::optional<std::string> passed;     // the drafts of the last one passed over
    std::size_t looked = 0, different = 0;
    const auto markOnly = [&]() -> StoredDrafts {  // what can't be read under the mark is told with it (MG-4743)
        mark->unreadable = std::move(out.unreadable);
        return std::move(*mark);
    };
    for (std::size_t limit = 64;; limit *= 8) {
        auto list = service.draftCheckpoints(branch, limit);
        if (!list.ok()) return list.error();
        const auto& records = list.value();
        for (; looked < records.size(); ++looked) {
            const CheckpointRecord& r = records[looked];
            if (mark && r.draftHash == passed) continue;
            if (mark && ++different > kTextRowLimit) return markOnly();
            auto text = service.draftOf(r);
            // Only the content of this one checkpoint is passed over; any other read error is an error.
            if (!text.ok() && !isDamageCode(text.error().code)) return text.error();
            auto bundle = text.ok() ? DraftBundle::parse(text.value()) : Result<DraftBundle>(text.error());
            if (!bundle.ok()) {
                out.unreadable.push_back({r, bundle.error()});
                continue;
            }
            const auto removed = takeKeysOut(bundle.value());  // MG-5023
            if (!removed.ok()) return removed.error();
            out.keysRemoved = removed.value();
            out.bundle = std::move(bundle).take();
            out.record = r;
            out.first = r;
            for (std::size_t i = looked + 1; i < records.size() && records[i].draftHash == r.draftHash; ++i) out.first = records[i];
            if (typedText(out.bundle)) {
                out.underStartMark = mark.has_value();
                return out;
            }
            if (!mark) mark = out;
            passed = r.draftHash;
        }
        if (records.size() < limit) return mark ? markOnly() : out;
    }
}

Result<std::map<std::string, CheckpointRecord>> firstRecords(WorkspaceService& service, std::string_view branch, const StoredDrafts& stored) {
    std::map<std::string, CheckpointRecord> first;
    if (!stored.record) return first;
    std::set<std::string> open;  // keys whose row goes on
    for (const auto& [key, text] : stored.bundle.all()) {
        first.emplace(key, *stored.record);
        open.insert(key);
    }
    bool reached = false;
    std::size_t looked = 0, different = 0;
    std::optional<std::string> hash = stored.record->draftHash;  // of the last draft that was read
    std::optional<std::string> blank;                            // of the last one without typed text (MG-5220)
    for (std::size_t limit = 64; !open.empty(); limit *= 8) {
        auto list = service.draftCheckpoints(branch, limit);
        if (!list.ok()) return list.error();
        const auto& records = list.value();
        for (; looked < records.size() && !open.empty(); ++looked) {
            const CheckpointRecord& r = records[looked];
            if (!reached) {
                reached = r.id == stored.record->id;
                continue;
            }
            if (r.draftHash == blank) continue;
            if (r.draftHash != hash) {
                if (++different > kTextRowLimit) return first;
                auto text = service.draftOf(r);
                if (!text.ok() && !isDamageCode(text.error().code)) return text.error();
                auto bundle = text.ok() ? DraftBundle::parse(text.value()) : Result<DraftBundle>(text.error());
                if (!bundle.ok()) continue;
                if (!typedText(bundle.value())) {
                    blank = r.draftHash;
                    continue;
                }
                // MG-5023: `stored` was read without its keys. A record with the key still in its place holds the same text.
                if (const auto removed = takeKeysOut(bundle.value()); !removed.ok()) return removed.error();
                hash = r.draftHash;
                for (auto key = open.begin(); key != open.end();)
                    key = bundle->get(*key) == stored.bundle.get(*key) ? std::next(key) : open.erase(key);
            }
            for (const auto& key : open) first.insert_or_assign(key, r);
        }
        if (records.size() < limit) break;
    }
    return first;
}

namespace {

// True when the head of the branch, or a version before it back to `since`, stores exactly the plan of `source`. The plan is read
// from the text as compilePlan reads it, and compared by the hash under which a version stores its plan: no version is read.
Result<bool> planWasApplied(WorkspaceService& service, const std::string& source, const CheckpointRecord& since, std::size_t maxVersions) {
    auto typed = mgl::parseAny(source);
    if (!typed.ok()) return false;
    const bool madePrivate = typed.document->privateText;
    typed.document->privateText = false;
    const auto printed = mgl::formatText(*typed.document);
    if (!printed.ok()) return false;
    const auto stored = mgl::parseText(*printed.text);
    if (!stored.ok()) return false;
    if (madePrivate) {  // no version stores this mark; the song's own marks say it (MG-4340)
        auto song = service.snapshot(since.branch.str());
        if (!song.ok()) {
            if (isDamageCode(song.error().code)) return false;
            return song.error();
        }
        if (!hasPrivateMarks(song->envelope.score)) return false;
    }
    const std::string plan = contentHash(BlobKind::Plan, mgl::toJson(*stored.document).dump());
    auto reader = service.store().read();
    if (!reader.ok()) return reader.error();
    auto branches = reader.value()->branches();
    if (!branches.ok()) return branches.error();
    std::optional<RevisionId> at;
    for (const auto& b : branches.value())
        if (b.id == since.branch) at = b.head;
    for (std::size_t looked = 0; at && looked < maxVersions; ++looked) {
        auto version = reader.value()->revision(*at);
        if (!version.ok()) return version.error();
        if (!version.value()) return false;
        if (version.value()->planHash == plan) return true;
        if (*at == since.revision || version.value()->parents.empty()) return false;
        at = version.value()->parents.front();
    }
    return false;
}

}  // namespace

Result<RestoredTexts> restoredTexts(WorkspaceService& service, std::string_view branch, std::size_t maxVersions) {
    constexpr const char* kPlanText = "mgl.source";
    auto stored = storedDrafts(service, branch);
    if (!stored.ok()) return stored.error();
    RestoredTexts out;
    out.unreadable = stored->unreadable;
    if (typedText(stored->bundle)) out.older = stored->first;
    const auto plan = stored->bundle.get(kPlanText);
    if (!stored->record || (!stored->underStartMark && (!plan || plan->empty()))) return out;
    StoredDrafts asked = stored.value();
    if (!asked.underStartMark) {  // only the song text's row is needed: don't read back for the others at every opening
        asked.bundle = DraftBundle{};
        if (auto s = asked.bundle.set(kPlanText, *plan); !s.ok()) return s.error();
    }
    auto first = firstRecords(service, branch, asked);
    if (!first.ok()) return first.error();
    if (plan && !plan->empty()) {
        auto applied = planWasApplied(service, *plan, first->at(kPlanText), maxVersions);
        if (!applied.ok()) return applied.error();
        out.planApplied = applied.value();
    }
    if (!stored->underStartMark) return out;
    for (const auto& [key, text] : stored->bundle.all()) {
        if (key == "session.view" || text.empty() || (key == kPlanText && out.planApplied)) continue;
        out.broughtBack.push_back(key);
        out.savedAt = std::max(out.savedAt, first->at(key).createdAt, [](const UtcTime& a, const UtcTime& b) { return a.ms < b.ms; });
    }
    return out;
}

Result<DraftBundle> latestDrafts(WorkspaceService& service, std::string_view branch) {
    auto s = storedDrafts(service, branch);
    if (!s.ok()) return s.error();
    return std::move(s.value().bundle);
}

Result<DraftBundle> draftsToExtend(WorkspaceService& service, std::string_view branch, bool* keysRemoved) {
    if (keysRemoved) *keysRemoved = false;
    auto s = storedDrafts(service, branch);
    if (!s.ok()) return s.error();
    for (const auto& u : s->unreadable)
        if (isDamageCode(u.why.code)) return u.why;
    if (keysRemoved) *keysRemoved = s->keysRemoved;
    return std::move(s.value().bundle);
}

Result<CheckpointRecord> saveDraft(WorkspaceService& service, std::string_view branch, std::string key, std::string text,
                                   CheckpointReason reason) {
    auto b = draftsToExtend(service, branch);
    if (!b.ok()) return b.error();
    if (auto s = draftHoldsNoKey(key, text); !s.ok()) return s.error();
    if (auto s = b->set(std::move(key), std::move(text)); !s.ok()) return s.error();
    return service.checkpoint(branch, reason, b->dump(), Actor::user());
}

}  // namespace mg::ws
