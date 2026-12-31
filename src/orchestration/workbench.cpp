// Composer workbench core (MG-293). Contract: specs/293-mg-293-composer-workbench/contracts/workbench.md.
#include "midigenesis/orchestration/workbench.h"

#include <algorithm>
#include <stdexcept>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/lock_check.h"

namespace mg::orch::wb {

namespace {

mgl::Diagnostic diag(std::string code, std::string message, std::string hint = {}) {
    mgl::Diagnostic d;
    d.code = std::move(code);
    d.message = std::move(message);
    d.hint = std::move(hint);
    return d;
}

Json noteJson(const Note& n) {
    Json e = Json::object();
    e["id"] = static_cast<std::int64_t>(n.id);
    e["start"] = static_cast<std::int64_t>(n.start);
    e["duration"] = static_cast<std::int64_t>(n.duration);
    e["pitch"] = n.pitch;
    e["velocity"] = n.velocity;
    e["articulation"] = static_cast<int>(n.articulation);
    e["motif"] = n.motifId;
    return e;
}

Json chordsJson(const std::vector<std::string>& chords) {
    Json a = Json::array();
    for (const auto& s : chords) a.push(Json(s));
    return a;
}

std::string joinChords(const std::vector<std::string>& chords) {
    std::string s;
    for (const auto& c : chords) s += (s.empty() ? "" : " ") + c;
    return s;
}

// MG-3933: what one region lock (or locked section) protects in its bars. A time lock protects when the notes sound, an edit
// lock what they are, a full lock both.
Json protectedBars(const Composition& c, const RegionLock& lock, const std::string& name) {
    Json e = Json::object();
    e["lock"] = name;
    e["start"] = static_cast<std::int64_t>(lock.start);
    e["end"] = static_cast<std::int64_t>(lock.end);
    Json notes = Json::array(), controls = Json::array(), chords = Json::array();
    for (const Track& t : c.tracks) {
        if (!regionLockCovers(lock, t.id)) continue;
        for (const Note& n : t.notes) {
            if (!(lock.kinds & kRegionNotes) || !noteSoundsIn(n, lock)) continue;
            Json one = Json::object();
            one["track"] = static_cast<std::int64_t>(t.id);
            one["id"] = static_cast<std::int64_t>(n.id);
            if (lock.aspect != "edit") {
                one["start"] = static_cast<std::int64_t>(n.start);
                one["duration"] = static_cast<std::int64_t>(n.duration);
            }
            if (lock.aspect != "time") {
                one["pitch"] = n.pitch;
                one["velocity"] = n.velocity;
                one["articulation"] = static_cast<int>(n.articulation);
                one["motif"] = n.motifId;
            }
            notes.push(one);
        }
        for (const ControlEvent& x : t.controls) {
            if (!(lock.kinds & kRegionControls) || x.tick < lock.start || x.tick >= lock.end) continue;
            Json one = Json::object();
            one["track"] = static_cast<std::int64_t>(t.id);
            one["tick"] = static_cast<std::int64_t>(x.tick);
            one["type"] = static_cast<int>(x.type);
            one["a"] = x.a;
            one["b"] = x.b;
            controls.push(one);
        }
    }
    Composition sounding;  // only the chords of these bars, without their own lock mark
    for (ChordEvent chord : c.chords) {
        const bool inside = chord.start < lock.end && chord.start + std::max<Tick>(chord.duration, 1) > lock.start;
        chord.locked = false;
        if ((lock.kinds & kRegionChords) && inside) sounding.chords.push_back(std::move(chord));
    }
    if (!sounding.chords.empty()) chords = toJson(sounding)["chords"];
    e["notes"] = notes;
    e["controls"] = controls;
    e["chords"] = chords;
    return e;
}

// MG-3933: ok when `after` keeps everything that is locked in `before`. The rule that every save asks names the lock; the
// record of locked material also holds the locked bars of the plan's harmony, which that rule does not know.
Status keepsLocks(const Composition& before, const Composition& after) {
    if (auto kept = checkLocksBeforeSaving(before, after); !kept.ok()) return kept;
    if (lockDigest(after) != lockDigest(before)) return Status::fail("locks.refused", "the proposal would change locked material");
    return okStatus();
}

// Applies `tx` to a copy of `p`; true when it applies and leaves every locked item of `song` unchanged.
bool applies(const mgl::Project& p, const mgl::Transaction& tx, const Composition& song) {
    mgl::Project copy = p;
    auto r = mgl::applyTransaction(copy, tx);
    return r.ok && keepsLocks(song, withPlan(copy)).ok();
}

const Track* scoreTrack(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

Proposal makeProposal(const std::string& role, std::string title, std::string rationale, const std::string& base,
                      std::vector<mgl::TxOp> ops) {
    Proposal p;
    p.role = role;
    p.title = std::move(title);
    p.rationale = std::move(rationale);
    p.provenance.role = role;
    p.provenance.source = ProvenanceSource::Offline;
    p.transaction.baseRevision = base;
    p.transaction.ops = std::move(ops);
    return p;
}

}  // namespace

// ---------------- plan storage, fingerprint, locks ----------------

PlanState planState(const Composition& c) {
    PlanState st;
    auto it = c.metadata.find(kPlanMetadataKey);
    if (it == c.metadata.end()) return st;
    st.hasPlan = true;
    auto parsed = mgl::parseText(it->second);
    if (!parsed.ok()) {
        st.diagnostics = parsed.diagnostics;
        if (st.diagnostics.empty()) st.diagnostics.push_back(diag("workbench.bad_plan", "the stored plan does not load"));
        return st;
    }
    st.project = mgl::Project{*parsed.document, c};
    return st;
}

Composition withPlan(const mgl::Project& p) {
    auto f = mgl::formatText(p.plan);
    if (!f.ok()) throw std::logic_error("workbench: plan cannot be printed");
    Composition c = p.score;
    c.metadata[kPlanMetadataKey] = *f.text;
    return c;
}

std::string fingerprint(const Composition& c) {
    auto st = planState(c);
    if (st.project) return mgl::revisionOf(*st.project);
    return "r1-noplan-" + sha256Hex(toJson(c).dump());
}

std::string lockSnapshot(const Composition& c) {
    Json j = Json::object();
    Json lockedTracks = Json::array(), lockedNotes = Json::array(), chords = Json::array(), sections = Json::array();
    const Json all = toJson(c);
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const auto& t = c.tracks[i];
        if (t.locked) {
            lockedTracks.push(all["tracks"].asArray()[i]);
            continue;
        }
        Json notes = Json::array();
        for (const auto& n : t.notes)
            if (n.locked) notes.push(noteJson(n));
        if (notes.size() == 0) continue;
        Json e = Json::object();
        e["track"] = t.name;
        e["notes"] = notes;
        lockedNotes.push(e);
    }
    for (std::size_t i = 0; i < c.chords.size(); ++i)
        if (c.chords[i].locked) chords.push(all["chords"].asArray()[i]);
    for (std::size_t i = 0; i < c.sections.size(); ++i)
        if (c.sections[i].locked) sections.push(all["sections"].asArray()[i]);
    Json planLocks = Json::array();
    auto st = planState(c);
    if (st.project) {
        for (const auto& h : st.project->plan.harmonies) {
            if (h.locks.empty()) continue;
            const auto bars = mgl::expandHarmonyBars(h);
            for (const auto& l : h.locks)
                for (int b = l.from; b <= l.to; ++b) {
                    Json e = Json::object();
                    e["harmony"] = h.name;
                    e["bar"] = b;
                    e["chords"] = (b >= 1 && b <= static_cast<int>(bars.size())) ? chordsJson(bars[static_cast<std::size_t>(b - 1)]) : Json::array();
                    planLocks.push(e);
                }
        }
    }
    j["tracks"] = lockedTracks;
    j["notes"] = lockedNotes;
    j["chords"] = chords;
    j["sections"] = sections;
    j["planLocks"] = planLocks;
    // MG-3933: only when there is something to write, so that other songs keep their recorded digests
    Json regions = Json::array(), bars = Json::array();
    for (const auto& key : regionLockSummaryKeys(c)) regions.push(Json(key));
    for (const auto& lock : lockedSectionRegions(c)) bars.push(protectedBars(c, lock, "section:" + lock.reason));
    if (const auto locks = regionLocksOf(c); locks.ok())
        for (const auto& lock : locks.value()) bars.push(protectedBars(c, lock, "region:" + lock.id));
    if (regions.size() > 0) j["regions"] = regions;
    if (bars.size() > 0) j["bars"] = bars;
    return j.dump();
}

std::string lockDigest(const Composition& c) { return sha256Hex(lockSnapshot(c)); }

LoadResult loadPlan(std::string_view text, std::uint64_t seed, const Composition* current, std::optional<bool> guardPadBass) {
    LoadResult r;
    auto pl = mgl::loadPlanSource(text);
    r.diagnostics = pl.diagnostics;
    if (!pl.document) {
        if (!hasErrors(r.diagnostics)) r.diagnostics.push_back(diag("workbench.bad_plan", "the plan does not load"));
        return r;
    }
    mgl::CompileOptions o;
    o.seed = seed;
    if (current && mgl::compositionHasLocks(*current)) o.base = current;
    const gen::PadBassGuard guard = gen::padBassGuardFor(current, guardPadBass, {});  // MG-1544: also without locks
    o.guardPadBass = guard.on;
    o.oneNoteRiff = guard.oneNoteRiff;
    auto c = mgl::compile(*pl.document, o);
    r.padBassRepairs = c.padBassRepairs;
    r.engineSwaps = mgl::engineSwaps(c);
    r.diagnostics.insert(r.diagnostics.end(), c.diagnostics.begin(), c.diagnostics.end());
    if (!c.ok()) return r;
    auto f = mgl::formatText(*pl.document);
    if (!f.ok()) {
        r.diagnostics.insert(r.diagnostics.end(), f.diagnostics.begin(), f.diagnostics.end());
        return r;
    }
    Composition out = *c.composition;
    if (current) keepSongRights(out, *current);  // MG-4351: a song without a folder has no other step that does it
    out.metadata[kPlanMetadataKey] = *f.text;
    // The stored text must reload (it is what every later revision is computed from).
    if (!planState(out).project) {
        r.diagnostics.push_back(diag("workbench.bad_plan", "the canonical plan text does not reload"));
        return r;
    }
    r.composition = std::move(out);
    return r;
}

Error planPathRefusal(const LoadResult& r) {
    std::optional<std::string> lock;
    std::string first;
    for (const auto& d : r.diagnostics) {
        if (d.severity != mgl::Severity::Error) continue;
        if (first.empty()) first = d.code + ": " + d.message;
        if (!lock && d.code.find(".locked") != std::string::npos) lock = d.code + ": " + d.message;
    }
    if (lock) return Error{"ws.service.locked", "the plan would change locked material (" + *lock + "); nothing was written"};
    return Error{"ws.plan.invalid", "the plan was not compiled: " + first + "; nothing was written"};
}

// ---------------- proposals ----------------

ProposalSet offlineProposals(const Composition& c, std::uint64_t seed) {
    ProposalSet set;
    auto st = planState(c);
    if (!st.project) {
        set.note = st.hasPlan ? "the stored plan does not load" : "no plan is stored with the piece";
        return set;
    }
    const mgl::Project& p = *st.project;
    const std::string base = mgl::revisionOf(p);

    std::optional<mgl::TxOp> harmonyOp, expressionOp, rhythmOp;
    std::string harmonyTitle, expressionTitle, rhythmTitle;

    // harmony_specialist: one unlocked top-level bar takes a different chord list already used in the same progression.
    for (const auto& h : p.plan.harmonies) {
        const auto bars = mgl::expandHarmonyBars(h);
        for (std::size_t b = 0; b < bars.size() && !harmonyOp; ++b) {
            const int bar = static_cast<int>(b) + 1;
            if (std::any_of(h.locks.begin(), h.locks.end(), [&](const mgl::LockRange& l) { return bar >= l.from && bar <= l.to; })) continue;
            for (std::size_t k = 0; k < bars.size(); ++k) {
                if (k == b || bars[k] == bars[b] || bars[k].empty()) continue;
                mgl::TxOp op;
                op.kind = mgl::TxOpKind::ReviseChord;
                op.harmony = h.name;
                op.bar = bar;
                op.chords = bars[k];
                if (applies(p, mgl::Transaction{base, {op}}, c)) {
                    harmonyOp = op;
                    harmonyTitle = "Harmony '" + h.name + "' bar " + std::to_string(bar) + ": " + joinChords(bars[b]) + " -> " + joinChords(bars[k]);
                }
                break;  // only the first differing chord list is tried per bar
            }
        }
        if (harmonyOp) break;
    }
    // expression_specialist: soften the first unlocked track that has unlocked notes.
    for (const auto& t : p.plan.tracks) {
        const Track* s = scoreTrack(c, t.name);
        if (!s || s->locked || std::none_of(s->notes.begin(), s->notes.end(), [](const Note& n) { return !n.locked; })) continue;
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::AdjustTrack;
        op.track = t.name;
        op.velocityOffset = -8;
        if (applies(p, mgl::Transaction{base, {op}}, c)) {
            expressionOp = op;
            expressionTitle = "Soften track '" + t.name + "' (velocity -8)";
            break;
        }
    }
    // rhythm_specialist: regenerate one section of the first unlocked engine track with a new seed.
    for (const auto& t : p.plan.tracks) {
        if (!t.engine || t.engine->empty() || rhythmOp) continue;
        const Track* s = scoreTrack(c, t.name);
        if (!s || s->locked) continue;
        for (const auto& sec : p.plan.sections) {
            mgl::TxOp op;
            op.kind = mgl::TxOpKind::RegeneratePhrase;
            op.track = t.name;
            op.section = sec.name;
            op.seed = seed + 101;
            if (applies(p, mgl::Transaction{base, {op}}, c)) {
                rhythmOp = op;
                rhythmTitle = "Regenerate '" + t.name + "' in section " + sec.name + " (seed " + std::to_string(seed + 101) + ")";
                break;
            }
        }
    }

    if (harmonyOp)
        set.proposals.push_back(makeProposal("harmony_specialist", harmonyTitle,
                                             "Reuse a chord the progression already contains on an unlocked bar to vary the harmonic rhythm.", base, {*harmonyOp}));
    if (expressionOp)
        set.proposals.push_back(makeProposal("expression_specialist", expressionTitle,
                                             "Lower the dynamic level of one unlocked track to give the other parts more room.", base, {*expressionOp}));
    if (rhythmOp)
        set.proposals.push_back(makeProposal("rhythm_specialist", rhythmTitle,
                                             "Offer a different realisation of one engine phrase; locked notes are kept.", base, {*rhythmOp}));
    if (harmonyOp && expressionOp) {
        mgl::Transaction both{base, {*harmonyOp, *expressionOp}};
        if (applies(p, both, c))
            set.proposals.push_back(makeProposal("revision_specialist", "Combined revision: " + harmonyTitle + "; " + expressionTitle,
                                                 "One minimal patch combining the harmony and expression proposals.", base, both.ops));
    }
    if (set.proposals.size() > kMaxProposals) set.proposals.resize(kMaxProposals);
    for (std::size_t i = 0; i < set.proposals.size(); ++i) set.proposals[i].id = "p" + std::to_string(i + 1);
    if (set.proposals.empty()) set.note = "no unlocked material accepts an offline proposal";
    return set;
}

std::string transactionDigest(const mgl::Transaction& t) { return sha256Hex(mgl::transactionToJson(t).dump()); }

// ---------------- revise ----------------

Status revise(Proposal& p, const OpRevision& r) {
    if (r.op >= p.transaction.ops.size()) return Status::fail("workbench.revise.bad_op", "the proposal has no operation " + std::to_string(r.op));
    if (r.remove) {
        p.transaction.ops.erase(p.transaction.ops.begin() + static_cast<std::ptrdiff_t>(r.op));
        return okStatus();
    }
    mgl::TxOp op = p.transaction.ops[r.op];
    const bool chordFields = r.bar || r.chords;
    const bool trackFields = r.velocityOffset || r.transpose || r.program || r.mute;
    const bool seedField = r.seed.has_value();
    if (!chordFields && !trackFields && !seedField) return Status::fail("workbench.revise.not_applicable", "nothing to revise");
    const auto kindName = mgl::txOpName(op.kind);
    switch (op.kind) {
        case mgl::TxOpKind::ReviseChord:
            if (trackFields || seedField) return Status::fail("workbench.revise.not_applicable", "only bar and chords can be revised on " + kindName);
            if (r.bar && *r.bar < 1) return Status::fail("workbench.revise.range", "bar must be >= 1");
            if (r.chords && (r.chords->empty() || std::any_of(r.chords->begin(), r.chords->end(), [](const std::string& s) { return s.empty(); })))
                return Status::fail("workbench.revise.range", "chords must be non-empty");
            if (r.bar) op.bar = *r.bar;
            if (r.chords) op.chords = *r.chords;
            break;
        case mgl::TxOpKind::AdjustTrack:
            if (chordFields || seedField) return Status::fail("workbench.revise.not_applicable", "only velocity, transpose, program and mute can be revised on " + kindName);
            if (r.velocityOffset && (*r.velocityOffset < -126 || *r.velocityOffset > 126)) return Status::fail("workbench.revise.range", "velocity offset must be in -126..126");
            if (r.transpose && (*r.transpose < -127 || *r.transpose > 127)) return Status::fail("workbench.revise.range", "transpose must be in -127..127");
            if (r.program && (*r.program < 0 || *r.program > 127)) return Status::fail("workbench.revise.range", "program must be in 0..127");
            if (r.velocityOffset) op.velocityOffset = *r.velocityOffset;
            if (r.transpose) op.transpose = *r.transpose;
            if (r.program) op.program = *r.program;
            if (r.mute) op.mute = *r.mute;
            break;
        case mgl::TxOpKind::RegeneratePhrase:
            if (chordFields || trackFields) return Status::fail("workbench.revise.not_applicable", "only the seed can be revised on " + kindName);
            op.seed = *r.seed;
            break;
        case mgl::TxOpKind::ReplaceMotif:
            return Status::fail("workbench.revise.not_applicable", kindName + " is not revisable in the workbench");
    }
    p.transaction.ops[r.op] = op;
    return okStatus();
}

// ---------------- compare / approve ----------------

CriticSummary criticSummary(const Composition& c) {
    CriticSummary s;
    CriticInput in;
    in.score = c;
    auto rep = critique(in);
    s.findings = rep.findings.size();
    for (std::size_t i = 0; i < rep.findings.size() && i < kCriticTop; ++i) s.top.push_back(rep.findings[i].text);
    s.basis = rep.basis;
    s.error = rep.error;
    return s;
}

Preview preview(const Composition& current, const Proposal& p, bool withCritic) {
    Preview pv;
    pv.proposalId = p.id;
    pv.txDigest = transactionDigest(p.transaction);
    pv.beforeRevision = fingerprint(current);
    auto st = planState(current);
    if (!st.project) {
        pv.diagnostics = st.diagnostics;
        pv.diagnostics.push_back(diag("workbench.no_plan", st.hasPlan ? "the stored plan does not load" : "no plan is stored with the piece", "load a plan first"));
        return pv;
    }
    if (p.transaction.ops.empty()) {
        pv.diagnostics.push_back(diag("workbench.empty_proposal", "the proposal has no operations", "generate proposals again"));
        return pv;
    }
    mgl::Project copy = *st.project;
    auto rec = mgl::applyTransaction(copy, p.transaction);
    if (!rec.ok) {
        pv.diagnostics = rec.diagnostics;
        return pv;
    }
    Composition cand = withPlan(copy);
    if (auto kept = keepsLocks(current, cand); !kept.ok()) {
        pv.diagnostics.push_back(diag("workbench.lock_changed", kept.error().message));
        return pv;
    }
    pv.diff = rec.diff;
    pv.diagnostics = rec.diagnostics;  // notes only, such as mgl.tx.voicing_region
    pv.engineSwaps = rec.engineSwaps;
    pv.afterRevision = fingerprint(cand);
    if (withCritic) {
        pv.currentCritic = criticSummary(current);
        pv.candidateCritic = criticSummary(cand);
    }
    pv.candidate = std::move(cand);
    pv.ok = true;
    return pv;
}

Result<Composition> approvedComposition(const Composition& current, const Proposal& p, const std::optional<Preview>& pv) {
    if (!pv || pv->proposalId != p.id) return Result<Composition>::fail("workbench.no_preview", "compare the proposal before approving it");
    if (!pv->ok || !pv->candidate) return Result<Composition>::fail("workbench.refused_preview", "the compared proposal was refused; revise it and compare again");
    if (pv->beforeRevision != fingerprint(current) || pv->txDigest != transactionDigest(p.transaction))
        return Result<Composition>::fail("workbench.stale_preview", "the piece or the proposal changed since it was compared; compare again");
    if (auto kept = keepsLocks(current, *pv->candidate); !kept.ok())
        return Result<Composition>::fail("workbench.lock_changed", kept.error().message);
    return *pv->candidate;
}

}  // namespace mg::orch::wb
