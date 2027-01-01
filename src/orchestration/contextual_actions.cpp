// Contextual AI actions (MG-594). See include/midigenesis/orchestration/contextual_actions.h.
#include "midigenesis/orchestration/contextual_actions.h"

#include <algorithm>
#include <set>
#include <tuple>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/text.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/refused_answer.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/lock_send_check.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

int lastBar(const Composition& c) { return std::max(1, c.totalBars()); }

std::string joinNames(const std::vector<std::string>& v) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (i) out += i + 1 == v.size() ? " and " : ", ";
        out += v[i];
    }
    return out;
}

std::string barsText(int a, int b) { return a == b ? "bar " + std::to_string(a) : "bars " + std::to_string(a) + "-" + std::to_string(b); }

const Track* trackOfNote(const Composition& c, StableId id, const Note** note) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) {
                if (note) *note = &n;
                return &t;
            }
    return nullptr;
}

const Track* trackById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

// Splits `names` (song order) into unlocked tracks and locked ones.
void splitLocked(const Composition& c, const std::set<StableId>& ids, ContextTarget& t) {
    for (const auto& tr : c.tracks) {
        if (!ids.count(tr.id)) continue;
        (tr.locked ? t.lockedTracks : t.tracks).push_back(tr.name);
    }
}

TaskKind kindForRole(TrackRole r) {
    switch (r) {
        case TrackRole::Bass: return TaskKind::Bass;
        case TrackRole::Drums:
        case TrackRole::Percussion: return TaskKind::Rhythm;
        case TrackRole::Lead: return TaskKind::Motif;
        case TrackRole::Chords:
        case TrackRole::Piano:
        case TrackRole::Pad:
        case TrackRole::Guitar: return TaskKind::Harmony;
        default: return TaskKind::Orchestration;
    }
}

const Track* trackByName(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

std::string roleFor(const Composition& c, const ContextActionRequest& r, const ContextTarget& t) {
    if (r.action == ContextActionKind::Revise) return kDefaultInstructionRole;
    const Track* first = t.tracks.empty() ? nullptr : trackByName(c, t.tracks.front());
    return std::string(roleForTaskKind(first ? kindForRole(first->role) : TaskKind::Orchestration));
}

TaskKind kindFor(const Composition& c, const ContextActionRequest& r, const ContextTarget& t) {
    if (r.action == ContextActionKind::Revise) return TaskKind::Expression;
    const Track* first = t.tracks.empty() ? nullptr : trackByName(c, t.tracks.front());
    return first ? kindForRole(first->role) : TaskKind::Orchestration;
}

IngestScope scopeFor(const ContextTarget& t, const std::string& role) {
    if (t.kind == ContextTargetKind::Track) return IngestScope::song(role);
    return IngestScope::ownedBars(role, t.fromBar, t.toBar);
}

// The instruction when the person wrote none (MG-3551): the action, the bars and the roles. Names come from the file and
// are not part of it; the request carries them as data.
std::string defaultInstruction(const Composition& song, const ContextActionRequest& r, const ContextTarget& t) {
    std::vector<std::string> roles;
    for (const auto& tr : song.tracks) {
        const bool chosen = !tr.locked && std::find(t.tracks.begin(), t.tracks.end(), tr.name) != t.tracks.end();
        if (chosen && std::find(roles.begin(), roles.end(), roleName(tr.role)) == roles.end()) roles.push_back(roleName(tr.role));
    }
    return contextActionLabel(r.action, r.target) + ": " + barsText(t.fromBar, t.toBar) + " (" + text::join(roles, ", ") + ")";
}

RegionInstruction instructionFor(const Composition& song, const ContextActionRequest& r, const ContextTarget& t, const std::string& role) {
    RegionInstruction in;
    in.text = r.text.empty() ? defaultInstruction(song, r, t) : r.text;
    if (in.text.size() > kMaxInstructionTextBytes) in.text.resize(kMaxInstructionTextBytes);
    in.fromBar = t.fromBar;
    in.toBar = t.toBar;
    in.tracks = t.tracks;
    if (r.action == ContextActionKind::Revise) in.notes = t.notes;
    in.role = role;
    return in;
}

// MG-4378 (US2 scenario 3, the offline Revise): the correction changes only the selected notes, each whole, so a selected
// note that rings on past its bar stays inside what was chosen (checked up to its last sounding bar).
RegionInstruction withWholeNotes(const Composition& base, const RegionInstruction& in) {
    RegionInstruction whole = in;
    for (StableId id : in.notes) {
        const Note* n = nullptr;
        if (trackOfNote(base, id, &n) && n && n->duration > 0)
            whole.toBar = std::max(whole.toBar, base.timeMap.tickToBar(n->start + n->duration - 1).bar + 1);
    }
    return whole;
}

std::string engineFor(const ContextActionRequest& r) {
    if (r.route == ContextRoute::Provider) return "provider role result through the host's provider chain (MG-453 payload)";
    switch (r.action) {
        case ContextActionKind::Regenerate: return "MG-113 selective regeneration (MG-457 variant job, offline)";
        case ContextActionKind::Vary: return "MG-457 variant job of MG-113 selective regenerations (offline)";
        case ContextActionKind::Revise: return "MG-456 native correction (offline)";
    }
    return "offline";
}

std::string routeTextFor(const ContextActionRequest& r) {
    if (r.route == ContextRoute::Offline) return "offline engine (no model)";
    std::string t = "provider " + r.providerProfile + (r.model.empty() ? ", model not named" : ", model " + r.model);
    if (r.mock) t += " (mock provider, not a real model)";
    return t;
}

void countPatch(const NotePatch& p, ContextAlternative& a) {
    a.added = p.add.size();
    a.removed = p.remove.size();
    a.modified = p.modify.size();
}

// Classifies an accepted ingestion against the base: a real change or none.
// `checked`: the change that `r` judges.
void classify(const Composition& base, const NotePatch& checked, const IngestResult& r, ContextAlternative& a) {
    if (r.outcome != IngestOutcome::Accepted || !r.candidate) {
        a.outcome = "refused";
        a.code = r.issues.empty() ? "ingest.refused" : r.issues.front().code;
        a.reason = refusalText(refusalReasons(base, &checked, r.issues));
        return;
    }
    a.patch = r.patch;
    countPatch(r.patch, a);
    a.outcome = patchBetween(base, *r.candidate).empty() ? "no_change" : "change";
}

Json idsJson(const std::vector<StableId>& v) {
    Json a = Json::array();
    for (auto id : v) a.push(Json(static_cast<std::int64_t>(id)));
    return a;
}

[[maybe_unused]] std::vector<StableId> idsFrom(const Json& j) {
    std::vector<StableId> out;
    if (j.isArray())
        for (const auto& v : j.asArray()) out.push_back(static_cast<StableId>(v.asInt()));
    return out;
}

std::optional<ContextActionKind> actionFromName(const std::string& n) {
    if (n == "regenerate") return ContextActionKind::Regenerate;
    if (n == "vary") return ContextActionKind::Vary;
    if (n == "revise") return ContextActionKind::Revise;
    return std::nullopt;
}
std::optional<ContextTargetKind> targetFromName(const std::string& n) {
    if (n == "selection") return ContextTargetKind::Selection;
    if (n == "section") return ContextTargetKind::Section;
    if (n == "track") return ContextTargetKind::Track;
    return std::nullopt;
}
ContextSurface surfaceFromName(const std::string& n) {
    if (n == "classic_roll") return ContextSurface::ClassicRoll;
    if (n == "timeline") return ContextSurface::Timeline;
    return ContextSurface::LayeredRoll;
}

}  // namespace

Result<std::string> suggestedContextWords(const Composition& song, const ContextActionRequest& request) {
    auto target = resolveContextTarget(song, request.context, request.target);
    if (!target.ok()) return target.error();
    return defaultInstruction(song, request, target.value());
}

std::string_view contextSurfaceName(ContextSurface s) {
    switch (s) {
        case ContextSurface::LayeredRoll: return "layered_roll";
        case ContextSurface::ClassicRoll: return "classic_roll";
        case ContextSurface::Timeline: return "timeline";
    }
    return "layered_roll";
}
std::string_view contextTargetName(ContextTargetKind k) {
    switch (k) {
        case ContextTargetKind::Selection: return "selection";
        case ContextTargetKind::Section: return "section";
        case ContextTargetKind::Track: return "track";
    }
    return "selection";
}
std::string_view contextActionName(ContextActionKind k) {
    switch (k) {
        case ContextActionKind::Regenerate: return "regenerate";
        case ContextActionKind::Vary: return "vary";
        case ContextActionKind::Revise: return "revise";
    }
    return "regenerate";
}
std::string_view contextRouteName(ContextRoute r) { return r == ContextRoute::Provider ? "provider" : "offline"; }
std::string contextActionLabel(ContextActionKind a, ContextTargetKind t) {
    std::string verb = a == ContextActionKind::Regenerate ? "Regenerate" : a == ContextActionKind::Vary ? "Vary" : "Revise";
    return verb + " " + std::string(contextTargetName(t));
}
std::string_view contextActionStateName(ContextActionState s) {
    switch (s) {
        case ContextActionState::Interrupted: return "interrupted";
        case ContextActionState::Uncertain: return "uncertain";
        case ContextActionState::Stored: return "stored";
        case ContextActionState::Refused: return "refused";
        case ContextActionState::Failed: return "failed";
    }
    return "interrupted";
}

// ---------------- targets ----------------

Result<ContextTarget> resolveContextTarget(const Composition& song, const EditorContext& ctx, ContextTargetKind kind) {
    ContextTarget t;
    t.kind = kind;
    std::set<StableId> trackIds;
    // The bars and tracks of the selected notes (used by the selection target and as fallbacks).
    int selFrom = 0, selTo = 0;
    std::vector<std::pair<StableId, StableId>> selected;  // (track, note)
    for (StableId id : ctx.notes) {
        const Note* n = nullptr;
        const Track* tr = trackOfNote(song, id, &n);
        if (!tr) continue;
        const int bar = song.timeMap.tickToBar(n->start).bar + 1;
        selFrom = selFrom == 0 ? bar : std::min(selFrom, bar);
        selTo = std::max(selTo, bar);
        selected.emplace_back(tr->id, id);
    }
    switch (kind) {
        case ContextTargetKind::Selection: {
            if (selected.empty()) return fail("ctx.empty", "select notes first");
            t.fromBar = selFrom;
            t.toBar = selTo;
            for (const auto& [tr, n] : selected) trackIds.insert(tr);
            splitLocked(song, trackIds, t);
            for (const auto& [tr, n] : selected) {
                const Track* x = trackById(song, tr);
                if (x && !x->locked) t.notes.push_back(n);
            }
            break;
        }
        case ContextTargetKind::Section: {
            if (ctx.fromBar != 0 || ctx.toBar != 0) {
                if (ctx.fromBar < 1 || ctx.toBar < ctx.fromBar || ctx.toBar > kMaxInstructionBar)
                    return fail("ctx.bars", "the bar range " + std::to_string(ctx.fromBar) + "-" + std::to_string(ctx.toBar) + " is not valid");
                t.fromBar = ctx.fromBar;
                t.toBar = ctx.toBar;
            } else if (!selected.empty()) {
                t.fromBar = selFrom;
                t.toBar = selTo;
            } else {
                return fail("ctx.empty", "choose a section or a bar range first");
            }
            if (ctx.newest == tl::SelectionPart::Range) {  // MG-4079: the range's own tracks, not the lanes selected before
                const auto playing = tl::tracksStartingIn(song, ctx.rangeTracks, t.fromBar - 1, t.toBar);
                trackIds.insert(playing.begin(), playing.end());
                if (playing.empty())
                    for (StableId id : ctx.rangeTracks)
                        if (trackById(song, id)) trackIds.insert(id);
            } else {
                for (StableId id : ctx.tracks)
                    if (trackById(song, id)) trackIds.insert(id);
            }
            if (trackIds.empty()) {
                const Tick a = song.timeMap.barToTick(t.fromBar - 1), b = song.timeMap.barToTick(t.toBar);
                for (const auto& tr : song.tracks)
                    for (const auto& n : tr.notes)
                        if (n.start >= a && n.start < b) {
                            trackIds.insert(tr.id);
                            break;
                        }
            }
            if (trackIds.empty())
                for (const auto& tr : song.tracks) trackIds.insert(tr.id);
            splitLocked(song, trackIds, t);
            break;
        }
        case ContextTargetKind::Track: {
            StableId id = ctx.activeTrack;
            if (!id && !ctx.tracks.empty()) id = ctx.tracks.front();
            if (!id && !selected.empty()) id = selected.front().first;
            if (!id || !trackById(song, id)) return fail("ctx.empty", "choose a track first");
            t.fromBar = 1;
            t.toBar = lastBar(song);
            trackIds.insert(id);
            splitLocked(song, trackIds, t);
            break;
        }
    }
    if (t.tracks.empty() && !regionLocksOf(song).ok())  // MG-5098: nobody can unlock what cannot be read
        return fail("ctx.locked", std::string(kRegionLocksUnreadable) + ". " + regionLocksWayOut("ask again"));
    if (t.tracks.empty())
        return fail("ctx.locked", "every track in the target is locked (" + joinNames(t.lockedTracks) + "); unlock one to use AI actions");
    if (t.toBar > kMaxInstructionBar) return fail("ctx.bars", "the target ends after bar " + std::to_string(kMaxInstructionBar));
    std::vector<std::string> shown;  // one short line each, also when a file holds a tricky name (MG-3551)
    for (const auto& name : t.tracks) shown.push_back(text::cutBetweenLetters(text::oneLine(name), 64));
    t.label = joinNames(shown) + ", " + (kind == ContextTargetKind::Track ? "whole song (" + barsText(t.fromBar, t.toBar) + ")" : barsText(t.fromBar, t.toBar));
    if (kind == ContextTargetKind::Selection) t.label += " (" + std::to_string(t.notes.size()) + " selected notes)";
    return t;
}

std::vector<TargetAvailability> contextTargets(const Composition& song, const EditorContext& ctx) {
    std::vector<TargetAvailability> out;
    std::vector<ContextTargetKind> order = {ContextTargetKind::Selection, ContextTargetKind::Section, ContextTargetKind::Track};
    if (ctx.newest == tl::SelectionPart::Range) std::swap(order[0], order[1]);  // MG-4079
    for (auto k : order) {
        auto r = resolveContextTarget(song, ctx, k);
        TargetAvailability a;
        a.kind = k;
        a.available = r.ok();
        a.chosen = ctx.newest != tl::SelectionPart::None && k == order.front();
        if (r.ok()) {
            a.bars = barsText(r.value().fromBar, r.value().toBar);
        } else {
            a.code = r.error().code;
            a.reason = r.error().message;
        }
        out.push_back(std::move(a));
    }
    return out;
}

// ---------------- requests ----------------

Status validateContextRequest(const ContextActionRequest& r) {
    if (r.action == ContextActionKind::Vary) {
        if (r.count < 1 || r.count > kMaxContextAlternatives) return Status::fail("ctx.count", "ask for 1 to 8 alternatives");
    } else if (r.count != 1) {
        return Status::fail("ctx.count", std::string(contextActionName(r.action)) + " makes exactly one candidate");
    }
    if (r.seed > kMaxContextSeed) return Status::fail("ctx.seed", "the seed must be at most 2^53-1");
    if (r.text.size() > kMaxContextTextBytes) return Status::fail("ctx.text", "the words are limited to 2000 bytes");
    if (r.action == ContextActionKind::Revise && r.steering.any())
        return Status::fail("ctx.steering", "density, register and contour steer a regeneration; revise uses its typed edit or words");
    // MG-3111: a notes-per-bar range is whole numbers 1 to 32, low not above high, and replaces the density choice.
    if (r.steering.perBarLow != 0 || r.steering.perBarHigh != 0) {
        if (r.steering.perBarLow < 1 || r.steering.perBarLow > r.steering.perBarHigh || r.steering.perBarHigh > 32)
            return Status::fail("ctx.steering", "the notes-per-bar range needs whole numbers 1 to 32, low not above high");
        if (r.steering.density != edit::SteerDensity::Free)
            return Status::fail("ctx.steering", "a notes-per-bar range replaces the density choice; leave density free");
    }
    if (r.model.size() > kMaxCandidateModelBytes) return Status::fail("ctx.profile", "the model label is limited to 128 bytes");
    if (r.route == ContextRoute::Offline) {
        if (r.providerProfile != kOfflineProfile) return Status::fail("ctx.profile", "the offline route names no provider profile");
        if (r.action == ContextActionKind::Revise && !r.edit) return Status::fail("ctx.edit", "choose the typed edit to apply offline");
        if (r.action != ContextActionKind::Revise && r.edit) return Status::fail("ctx.edit", "only revise takes a typed edit");
    } else {
        if (r.edit) return Status::fail("ctx.edit", "the provider route takes words, not a typed edit");
        if (r.text.empty()) return Status::fail("ctx.text", "write what the model should do");
        if (r.providerProfile == kOfflineProfile || !isValidProviderProfileId(r.providerProfile))
            return Status::fail("ctx.profile", "choose a provider profile");
    }
    return okStatus();
}

Json contextRequestToJson(const ContextActionRequest& r) {
    Json j = Json::object();
    j["action"] = Json(contextActionName(r.action));
    j["target"] = Json(contextTargetName(r.target));
    Json c = Json::object();
    c["surface"] = Json(contextSurfaceName(r.context.surface));
    c["notes"] = idsJson(r.context.notes);
    c["tracks"] = idsJson(r.context.tracks);
    c["activeTrack"] = Json(static_cast<std::int64_t>(r.context.activeTrack));
    c["fromBar"] = Json(r.context.fromBar);
    c["toBar"] = Json(r.context.toBar);
    j["context"] = c;
    j["text"] = Json(r.text);
    j["seed"] = Json(static_cast<std::int64_t>(r.seed));
    j["count"] = Json(r.count);
    if (r.edit) {
        Json e = Json::object();
        e["kind"] = Json(nativeCorrectionName(r.edit->kind));
        e["amount"] = Json(r.edit->amount);
        j["edit"] = e;
    }
    if (r.steering.any()) j["steering"] = edit::steeringToJson(r.steering);  // MG-2582: absent = the record as before
    j["route"] = Json(contextRouteName(r.route));
    j["providerProfile"] = Json(r.providerProfile);
    j["model"] = Json(r.model);
    j["mock"] = Json(r.mock);
    return j;
}

int ContextActionPreview::changing() const {
    return static_cast<int>(std::count_if(alternatives.begin(), alternatives.end(), [](const ContextAlternative& a) { return a.outcome == "change"; }));
}

std::string ContextActionPreview::nothingText() const {
    if (request.route != ContextRoute::Offline || changing() > 0) return "";
    const auto isRefused = [](const ContextAlternative& a) { return a.outcome == "refused"; };
    const auto first = std::find_if(alternatives.begin(), alternatives.end(), isRefused);
    if (first == alternatives.end()) return "Nothing would change; there is nothing to create.";
    const std::string why = (first->reason.empty() ? first->code : first->reason) + ".";
    const auto refused = static_cast<std::size_t>(std::count_if(alternatives.begin(), alternatives.end(), isRefused));
    if (refused == alternatives.size()) return "Refused: " + why;
    return "No alternative changes the song; " + std::to_string(refused) + " of " + std::to_string(alternatives.size()) + " were refused: " + why;
}

ContextActionRequest contextActionRequest(const EditorContext& context, ContextActionKind action, ContextTargetKind target, std::uint64_t seed) {
    ContextActionRequest r;
    r.action = action;
    r.target = target;
    r.context = context;
    if (target == ContextTargetKind::Section && context.newest == tl::SelectionPart::Range) r.context.tracks = context.rangeTracks;  // MG-4079: as stored
    r.count = action == ContextActionKind::Vary ? 3 : 1;
    r.seed = seed;
    if (action == ContextActionKind::Revise) r.edit = NativeCorrection{NativeCorrectionKind::Transpose, 2};
    return r;
}

std::optional<ContextTargetKind> toolbarTarget(const std::vector<TargetAvailability>& availability) {
    for (const auto& a : availability) {
        if (a.available) return a.kind;
        if (a.chosen && a.code != "ctx.empty") return std::nullopt;  // MG-4079: refused, so no other target instead
    }
    return std::nullopt;
}

EditorContext editorContextFromSelection(const tl::SharedSelection& s, ContextSurface surface) {
    EditorContext c;
    c.surface = surface;
    c.notes = s.notes();
    c.tracks = s.tracks();
    c.activeTrack = s.activeTrack();
    c.newest = s.newest();
    if (s.range()) {
        c.rangeTracks = s.range()->tracks;
        c.fromBar = s.range()->firstBar + 1;
        c.toBar = std::max(c.fromBar, s.range()->endBar);
        c.widened = !s.range()->barAligned;
    }
    return c;
}

std::pair<Tick, Tick> contextRangeTicks(const Composition& song, const ContextTarget& target) {
    return {song.timeMap.barToTick(target.fromBar - 1), song.timeMap.barToTick(target.toBar)};
}

namespace {
// MG-4740: the locks that refuse every answer to a request for this target, as ctx.locked. Answers change notes only.
Status lockInTheWay(const Composition& song, const ContextTarget& target, const std::vector<StableId>& chosenNotes) {
    ws::SendReach reach;
    for (const Track& t : song.tracks)
        if (std::find(target.tracks.begin(), target.tracks.end(), t.name) != target.tracks.end()) reach.tracks.push_back(t.id);
    std::tie(reach.begin, reach.end) = contextRangeTicks(song, target);
    reach.notes = chosenNotes;
    reach.add = reach.remove = reach.pitch = reach.velocity = reach.length = reach.timing = true;
    std::string why = ws::lockInTheWayOfSend(song, reach);
    return why.empty() ? okStatus() : Status::fail("ctx.locked", std::move(why));
}
}  // namespace

std::string contextRangeText(const Composition& song, const ContextTarget& target, bool widened) {
    // Runs of bars with one meter, 1-based.
    struct Run { int from, to, num, den; };
    std::vector<Run> runs;
    for (int b = target.fromBar; b <= target.toBar; ++b) {
        const MeterChange m = song.timeMap.meterAtBar(b - 1);
        if (!runs.empty() && runs.back().num == m.numerator && runs.back().den == m.denominator) runs.back().to = b;
        else runs.push_back({b, b, m.numerator, m.denominator});
    }
    auto meter = [](const Run& r) { return std::to_string(r.num) + "/" + std::to_string(r.den); };
    std::string t = barsText(target.fromBar, target.toBar);
    if (runs.size() == 1) {
        t += " in " + meter(runs.front());
    } else {
        t += " (";
        for (std::size_t i = 0; i < runs.size(); ++i) t += (i ? ", " : "") + barsText(runs[i].from, runs[i].to) + " in " + meter(runs[i]);
        t += ")";
    }
    t += ", from bar " + std::to_string(target.fromBar) + " beat 1 to the end of bar " + std::to_string(target.toBar);
    if (widened) t += "; the selection was widened to whole bars";
    return t;
}

std::string ContextActionPreview::text() const {
    std::string t = contextActionLabel(request.action, request.target) + ": " + target.label + "\n";
    if (!rangeText.empty()) t += "Range: " + rangeText + "\n";
    t += "Song version: " + base.str() + " on " + branch + "\n";
    t += "Route: " + routeText + "\n";
    t += "Engine: " + engine + "\n";
    if (request.steering.any()) t += "Asked for: " + request.steering.text() + ", compared with the notes there now\n";
    if (!target.lockedTracks.empty()) t += "Locked and left alone: " + joinNames(target.lockedTracks) + "\n";
    if (request.action != ContextActionKind::Revise && request.target == ContextTargetKind::Selection && request.route == ContextRoute::Offline)
        t += "Regeneration replaces every unlocked note starting in " + barsText(target.fromBar, target.toBar) + " of the target tracks.\n";
    for (const auto& a : alternatives) {
        t += "Alternative " + std::to_string(a.index + 1);
        if (request.action != ContextActionKind::Revise) t += " (seed " + std::to_string(a.seed) + ")";
        t += ": ";
        if (a.outcome == "change")
            t += std::to_string(a.added) + " added, " + std::to_string(a.removed) + " removed, " + std::to_string(a.modified) + " changed";
        else if (a.outcome == "no_change")
            t += "no change";
        else
            t += "refused (" + a.code + ")" + (a.reason.empty() ? std::string() : ": " + a.reason);
        if (!a.skipped.empty()) t += "; " + std::to_string(a.skipped.size()) + " locked notes skipped";
        t += "\n";
        for (const auto& s : a.steered) t += "  " + s.text + "\n";
    }
    if (request.route == ContextRoute::Provider) {
        t += "Sent only after you press Create: " + std::to_string(payload.size()) + " bytes, fingerprint " + payloadHash.substr(0, 12) + "\n";
        t += scopeText + "\n";
    }
    t += "Nothing has been stored or sent. Creating stores the request, then candidates that wait for your approval; the song itself does not change.";
    return t;
}

namespace {
// Codes that say too little by themselves: the action's record keeps the sentence, and the action window shows it. MG-4844 (ruling 639): no
// usable AI, and AI switched off, are told with the reason.
bool toldWithReason(const std::string& code) {
    return code == ai::kPrivacyTextTooLong || code == "ctx.locked" || code == kContextModelChanged || code == kContextNoProvider || code == kContextSwitchedOff;
}
}  // namespace

std::string ContextActionView::stateText() const {
    switch (state) {
        case ContextActionState::Interrupted: return "interrupted: the request was saved but no outcome was recorded; nothing continues without you";
        case ContextActionState::Uncertain:
            return "uncertain: a provider request may have been sent (and charged); it is never resent automatically";
        case ContextActionState::Stored:
            return "stored: " + std::to_string(candidates.size()) + " candidate" + (candidates.size() == 1 ? "" : "s") + " waiting for approval" +
                   (failure.empty() ? std::string() : "; stopped early (" + failure + "), nothing was sent again") +
                   (unstored > 0 ? ". " + unstoredText() : std::string()) +
                   (refused > 0 ? "; " + std::to_string(refused) + (refused == 1 ? " answer was" : " answers were") + " refused. " + refusedText()
                                : std::string());
        case ContextActionState::Refused:
            return "refused (" + code + "): no candidate was stored" + (refused > 0 ? ". " + refusedText() : reason.empty() ? std::string() : ". " + reason);
        case ContextActionState::Failed:
            return "failed (" + code + "): no candidate was stored" +
                   (refused > 0 ? ". " + refusedText()
                    : toldWithReason(code) && !reason.empty() ? ": " + reason  // MG-4314: what to do is in the reason
                                                                         : std::string()) +
                   (unstored > 0 ? (refused > 0 ? " " : ". ") + unstoredText() : std::string());
    }
    return "interrupted";
}

namespace {
std::string unstoredSentence(int unstored, const std::string& why) {
    if (unstored <= 0) return {};
    return std::to_string(unstored) + (unstored == 1 ? " more answer" : " more answers") + " arrived but could not be stored: " + why + ".";
}
}  // namespace

namespace {
// MG-4378
std::string notRequestedSentence(int n) {
    if (n <= 0) return {};
    return " " + std::to_string(n) + (n == 1 ? " more alternative was" : " more alternatives were") + " not requested, because the song refused an answer.";
}
}  // namespace

std::string UnfinishedAction::refusedText() const {
    const auto r = Json::parse(result);
    const int n = r.ok() ? static_cast<int>(r.value()["refused"].asInt(0)) : 0;
    if (n <= 0) return {};
    return (n == 1 ? "An earlier answer was refused. " : std::to_string(n) + " earlier answers were refused. ") +
           refusedAnswerPlace(n, static_cast<int>(r.value()["refusedWithNotes"].asInt(0))) +
           notRequestedSentence(static_cast<int>(r.value()["notRequested"].asInt(0)));
}

std::string ContextActionView::unstoredText() const { return unstoredSentence(unstored, failureReason); }

std::string ContextActionView::refusedText() const {
    return refused > 0 ? reason + ". " + refusedAnswerPlace(refused, refusedWithNotes) + notRequestedSentence(notRequested) : std::string();
}

// ---------------- service ----------------

ContextActionService::ContextActionService(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime ContextActionService::now() const { return clock_ ? clock_() : ws::utcNow(); }

Status ContextActionService::append(const char* kind, const Json& payload) {
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, song_->info().id.str(), payload.dump(), now()}); !s.ok()) return s;
    return tx.value()->commit();
}

Result<ContextActionPreview> ContextActionService::preview(std::string_view branch, const ContextActionRequest& req, bool providerAvailable) {
    if (auto s = validateContextRequest(req); !s.ok()) return s.error();
    auto snap = song_->snapshot(branch);
    if (!snap.ok()) return snap.error();
    const Composition& base = snap.value().envelope.score;
    auto target = resolveContextTarget(base, req.context, req.target);
    if (!target.ok()) return target.error();
    if (req.action != ContextActionKind::Revise && variantChoices(base, target.value().tracks) > kMaxVariantTracks)
        return fail("ctx.tracks", "regeneration works on at most 8 tracks or groups of tracks at once; select fewer, or group them");
    if (req.route == ContextRoute::Provider) {  // MG-4338: before the payload is written and shown
        if (auto no = ai::privateRefusal(ai::SongContent::of(base, song_->privateMarksSource()))) return *no;
        if (auto no = ai::privateTextRefusal({req.text})) return *no;
    }
    if (req.route == ContextRoute::Provider && !providerAvailable)
        return fail("ctx.provider_unavailable", "no provider is available; the offline engine can do this without a model");
    if (req.route == ContextRoute::Provider)  // MG-4740: no preview of a request whose every answer the locks refuse
        if (auto st = lockInTheWay(base, target.value(), instructionFor(base, req, target.value(), roleFor(base, req, target.value())).notes); !st.ok())
            return st.error();

    ContextActionPreview p;
    p.request = req;
    p.target = target.value();
    p.branch = std::string(branch);
    p.base = snap.value().revision.id;
    p.role = roleFor(base, req, p.target);
    p.engine = engineFor(req);
    p.routeText = routeTextFor(req);
    const bool widened = req.context.widened && req.target == ContextTargetKind::Section;  // MG-4079: only the range was widened
    p.rangeText = contextRangeText(base, p.target, widened);
    const RegionInstruction instruction = instructionFor(base, req, p.target, p.role);
    if (req.route == ContextRoute::Offline) {
        if (req.action == ContextActionKind::Revise) {
            ContextAlternative a;
            a.seed = req.seed;
            auto patch = nativeCorrectionPatch(base, instruction, *req.edit);
            if (!patch.ok()) {
                a.outcome = "refused";
                a.code = patch.error().code;
                a.reason = patch.error().message;
            } else {
                a.skipped = patch.value().skipped;
                if (patch.value().patch.empty()) {
                    a.outcome = "no_change";
                } else {
                    classify(base, patch.value().patch, checkInstructionPatch(base, withWholeNotes(base, instruction), patch.value().patch), a);
                }
            }
            p.alternatives.push_back(std::move(a));
        } else {
            const auto generator = nativeVariantGenerator();
            for (int i = 0; i < req.count; ++i) {
                ContextAlternative a;
                a.index = i;
                a.seed = req.seed + static_cast<std::uint64_t>(i);
                VariantWork w;
                w.index = i;
                w.seed = a.seed;
                w.base = snap.value();
                w.scope = scopeFor(p.target, p.role);
                w.tracks = p.target.tracks;
                w.role = p.role;
                w.steering = req.steering;
                auto product = generator(w);
                if (!product.ok()) {
                    a.outcome = "refused";
                    a.code = product.error().code;
                    a.reason = product.error().message;
                } else {
                    const IngestResult result = ingestRoleResultJson(base, w.scope, product.value().roleResult);
                    auto patch = notePatchFromJson(product.value().roleResult["patch"]);
                    classify(base, patch.ok() ? patch.value() : NotePatch{}, result, a);
                    if (req.steering.any() && a.outcome == "change") {
                        const auto [from, to] = contextRangeTicks(base, p.target);
                        for (const auto& name : p.target.tracks)
                            a.steered.push_back(edit::measureSteering(base, *result.candidate, trackByName(base, name)->id, from, to, req.steering));
                    }
                }
                p.alternatives.push_back(std::move(a));
            }
        }
    } else {
        auto ip = instructionPayload(base, instruction, snap.value().revision.id.str());
        if (!ip.ok()) return fail("ctx.target", ip.error().message);
        Json j = Json::object();
        j["schema"] = Json(kContextPayloadSchema);
        j["action"] = Json(contextActionName(req.action));
        j["text"] = Json(req.text);
        j["count"] = Json(req.count);
        j["seed"] = Json(static_cast<std::int64_t>(req.seed));
        j["region"] = ip.value().payload;
        if (req.steering.any()) {
            Json steering = edit::steeringToJson(req.steering);
            steering["asked"] = Json(req.steering.text() + ", compared with the notes in the region now");
            j["steering"] = steering;
        }
        p.payload = j.dump();
        p.payloadHash = sha256Hex(p.payload);
        p.scopeText = ip.value().scopeText;
    }
    p.digest = sha256Hex(p.base.str() + "\n" + p.branch + "\n" + contextRequestToJson(req).dump());
    return p;
}

Result<ContextActionView> ContextActionService::create(std::string_view branch, const ContextActionRequest& req, std::string_view digest,
                                                       const TaskActor& actor, const ContextProviderSeam& seam,
                                                       std::optional<UnfinishedAction>* unfinished) {
    if (unfinished) unfinished->reset();
    if (actor.kind != TaskActorKind::User) return fail("ctx.not_permitted", "only the person creates AI actions");
    if (song_->readOnly()) return fail("ws.service.read_only", "the project is open read-only; AI actions cannot store candidates");
    auto pv = preview(branch, req, static_cast<bool>(seam));
    if (!pv.ok()) return pv.error();
    const ContextActionPreview& p = pv.value();
    if (p.digest != digest) return fail("ctx.stale", "the song or the request changed since the preview; preview again");
    if (req.route == ContextRoute::Offline && p.changing() == 0)
        return fail("ctx.no_change", "no alternative changes anything (locked or identical material); nothing was stored");

    auto snap = song_->snapshotAt(p.base.str());
    if (!snap.ok()) return snap.error();
    const Composition& base = snap.value().envelope.score;
    const RegionInstruction instruction = instructionFor(base, req, p.target, p.role);

    // 1. The person's request first (MG-453 record).
    auto saved = saveRegionInstruction(*song_, *ids_, branch, instruction, actor, now());
    if (!saved.ok()) return saved.error();

    // 2. One task over the target in the selection-edits session; creating after the preview is the person's plan approval.
    PlannedTask task;
    task.key = "context." + std::string(contextActionName(req.action));
    task.kind = kindFor(base, req, p.target);
    task.region = p.target.kind == ContextTargetKind::Track
                      ? TaskRegion::wholeSong()
                      : TaskRegion::section(std::string(contextTargetName(req.target)) + " " + barsText(p.target.fromBar, p.target.toBar),
                                            p.target.fromBar, p.target.toBar);
    task.role = p.role;
    auto added = addEdit(branch, task, req.seed, actor);
    if (!added.ok()) return added.error();
    const ws::SessionId sid = added.value().first;
    const ws::TaskId tid = added.value().second;

    ContextActionView view;
    Json rec = Json::object();
    rec["schema"] = Json(kContextActionSchema);
    rec["request"] = contextRequestToJson(req);
    rec["label"] = Json(p.target.label);
    rec["branch"] = Json(p.branch);
    rec["base"] = Json(p.base.str());
    rec["role"] = Json(p.role);
    rec["engine"] = Json(p.engine);
    rec["session"] = Json(sid.str());
    rec["task"] = Json(tid.str());
    rec["instruction"] = Json(saved.value().hash);
    rec["digest"] = Json(p.digest);
    if (auto s = append(kContextActionEvent, rec); !s.ok()) return s.error();
    auto listed = list();
    if (!listed.ok()) return listed.error();
    const std::string actionId = listed.value().back().id;

    if (auto s = startTask(sid, tid, actor); !s.ok()) return s.error();

    // 3. Results.
    std::vector<std::string> stored;
    std::string code;
    std::string outcome = "stored";
    std::string failure;  // MG-4048: the code that ended a stored action early
    std::string reason;   // MG-4131: why the first refused answer was refused, in words
    std::string failureReason;  // MG-4400: why an answer could not be stored
    std::vector<UnstoredAnswer> waiting;  // MG-4400, MG-4448: answers that arrived and could not be stored
    int refused = 0, refusedWithNotes = 0;  // MG-4131: received answers that were refused and kept
    int notRequested = 0;                   // MG-4378
    std::int64_t requests = 0;
    std::int64_t tokens = 0;
    bool tokensKnown = true;
    const IngestScope scope = scopeFor(p.target, p.role);
    std::optional<ws::PersonsStep> step;  // MG-4378: the answers are proposals of this action, when a person started it
    if (req.person) step = ws::PersonsStep{*req.person, actionId};
    auto keep = [&](const std::string& hash) {
        if (std::find(stored.begin(), stored.end(), hash) == stored.end()) stored.push_back(hash);
    };
    if (req.route == ContextRoute::Offline && req.action != ContextActionKind::Revise) {
        VariantJobService jobs(*song_, *sessions_, *ids_, clock_);
        VariantJobSpec spec;
        spec.task = tid;
        spec.count = req.count;
        spec.baseSeed = req.seed;
        spec.tracks = p.target.tracks;
        spec.steering = req.steering;
        auto job = jobs.request(spec, actor);
        if (!job.ok()) return job.error();
        VariantRunOptions run;
        run.person = req.person;  // MG-4378
        auto ran = jobs.run(job.value().id, nativeVariantGenerator(), actor, run);
        if (!ran.ok()) return ran.error();
        for (const auto& row : ran.value().rows) {
            if (!row.result) continue;
            if (row.result->outcome == VariantOutcome::Stored) keep(row.result->candidate);
            else if (code.empty()) {
                code = row.result->code;
                reason = row.result->message;
            }
        }
    } else if (req.route == ContextRoute::Offline) {
        auto patch = nativeCorrectionPatch(base, instruction, *req.edit);
        if (!patch.ok()) {
            code = patch.error().code;
            reason = patch.error().message;
        } else {
            IngestResult accepted = checkInstructionPatch(base, withWholeNotes(base, instruction), patch.value().patch);
            if (accepted.outcome != IngestOutcome::Accepted) {
                code = accepted.issues.empty() ? "ingest.refused" : accepted.issues.front().code;
                reason = refusalText(refusalReasons(base, &patch.value().patch, accepted.issues));
            } else {
                CandidateStoreOptions o;
                o.requireTaskRow = true;
                o.step = step;
                auto c = storeIngestedCandidate(*song_, *ids_, tid, CandidateProvenance{p.role, "offline", "native", false}, snap.value(), accepted, now(), o);
                if (c.ok()) {
                    keep(c.value().recordHash);
                } else {
                    if (isStoringTrouble(c.error())) return c.error();
                    code = c.error().code;  // MG-4378: the song refused it; the same edit can be made again for nothing
                    reason = c.error().message;
                }
            }
        }
    } else {
        // Provider route: the intent is durable before the host's seam is called.
        auto v = sessions_->load(sid);
        if (!v.ok()) return v.error();
        if (auto s = sessions_->markDispatchIntent(tid, v.value().task(tid)->transitionCount()); !s.ok()) return s.error();
        Json d = Json::object();
        d["schema"] = Json(kContextDispatchSchema);
        d["action"] = Json(actionId);
        d["payloadHash"] = Json(p.payloadHash);
        d["providerProfile"] = Json(req.providerProfile);
        d["model"] = Json(req.model);
        d["mock"] = Json(req.mock);
        if (auto s = append(kContextDispatchEvent, d); !s.ok()) return s.error();
        ContextProviderCall call{std::string(contextActionName(req.action)), p.role, req.providerProfile, req.model, req.mock, p.payload, p.payloadHash,
                                 ai::SongContent::of(base, song_->privateMarksSource()),
                                 req.count, req.seed};
        call.material = ai::sendrights::materialOf(&base, edit::canonicalEventHash(base), song_->info().id.str());  // MG-4036
        call.songTracks = ai::songTrackAliases(base);  // MG-611
        // MG-4048: each answer is judged and stored as it arrives, before the seam sends the next request, so an answer
        // already paid for survives a later failure or a stop of the program. A store error stops the sending.
        std::optional<Error> storeError;
        std::optional<Error> songRefused;  // MG-4378: it would refuse the next alternatives too, so they are not paid for
        std::size_t judged = 0;
        // MG-4131: an answer that was received but refused is kept in the song too, at the same moment as an accepted one.
        // MG-4448: after the first store error the later answers wait beside it; they are not tried one by one.
        auto keepRefused = [&](RefusedAnswer r, const std::string& served, const std::string& text) -> Status {
            r.of = actionId;
            r.task = tid;
            r.title = contextActionLabel(req.action, req.target) + ": " + p.target.label;
            r.model = served.empty() && r.code != ai::kPinNotReportedCode ? req.model : served;  // MG-4969: no model was named
            r.mock = req.mock;
            if (!storeError)
                if (auto s = keepRefusedAnswer(*song_, *ids_, r, now()); !s.ok()) storeError = s.error();
            if (storeError) {
                waiting.push_back({text, {}, {}, std::move(r)});
                return *storeError;
            }
            ++refused;
            refusedWithNotes += r.notes ? 1 : 0;
            if (reason.empty()) reason = refusalText(r.reasons);
            return okStatus();
        };
        auto judge = [&](const Json& rr, const std::string& served) -> Status {
            ++judged;
            IngestResult r = ingestRoleResultJson(base, scope, rr);
            Json answer = rr;
            if (r.outcome == IngestOutcome::Accepted && !instruction.notes.empty()) {
                answer["patch"] = notePatchToJson(r.patch);  // the reasons of this check count the changes in this order
                r = checkInstructionPatch(base, instruction, r.patch);
            }
            if (r.outcome != IngestOutcome::Accepted || !r.candidate) {
                if (code.empty()) code = r.issues.empty() ? "ingest.refused" : r.issues.front().code;
                return keepRefused(describeRefusedAnswer(base, answer, r.issues), served, rr.dump(2));
            }
            const CandidateProvenance from = withServedModel({p.role, req.providerProfile, req.model, req.mock}, served);
            CandidateStoreOptions o;
            o.requireTaskRow = true;
            o.step = step;
            if (!storeError) {
                auto stored1 = storeIngestedCandidate(*song_, *ids_, tid, from, snap.value(), r, now(), o);
                if (stored1.ok()) {
                    keep(stored1.value().recordHash);
                    return okStatus();
                }
                if (!isStoringTrouble(stored1.error())) {  // MG-4378: refused by the song: answered and paid for, so it is kept
                    if (code.empty()) code = stored1.error().code;
                    songRefused = stored1.error();
                    if (auto s = keepRefused(describeRefusedAnswer(base, answer, {IngestIssue{stored1.error().code, "", stored1.error().message}}), served, rr.dump(2)); !s.ok())
                        return s;
                    return *songRefused;
                }
                storeError = stored1.error();
            }
            waiting.push_back({rr.dump(2), from, std::move(r), {}});
            return *storeError;
        };
        call.onAnswer = judge;
        call.stillAllowed = [&]() -> Status {  // MG-4740: the consent questions and earlier answers take time
            auto head = song_->snapshot(branch);
            if (!head.ok()) return head.error();
            return lockInTheWay(head.value().envelope.score, p.target, instruction.notes);
        };
        auto reply = seam(call);
        if (!reply.ok() && (storeError || songRefused)) {
            requests = static_cast<std::int64_t>(judged);
            tokensKnown = false;
        } else if (!reply.ok()) {
            outcome = "failed";
            code = reply.error().code;
            if (toldWithReason(code)) reason = reply.error().message;  // MG-4844
            tokensKnown = false;
        } else {
            requests = reply.value().requests;
            tokensKnown = reply.value().tokens.has_value();
            tokens = reply.value().tokens.value_or(0);
            // Seams that do not use onAnswer return every answer here; they are judged now, as before.
            for (std::size_t i = 0; i < reply.value().roleResults.size(); ++i) {
                const std::string served = i < reply.value().servedModels.size() ? reply.value().servedModels[i] : std::string();
                (void)judge(reply.value().roleResults[i], served);
            }
            // MG-1366: an answer without a word is told as before (below); there is nothing to keep of it.
            if (reply.value().failure && !songRefused && reply.value().failure->code != ai::kEmptyReplyCode) {
                failure = reply.value().failure->code.empty() ? std::string("provider.failed") : reply.value().failure->code;
                const ContextProviderFailure& why = *reply.value().failure;
                if (why.otherModel || contextFailureIsRefusedReply(failure)) {  // received and paid for, but not readable or refused by the chain
                    RefusedAnswer unread;
                    if (why.answer) unread = describeRefusedAnswer(base, *why.answer, {});  // MG-4969: its notes
                    unread.code = failure;
                    unread.reasons = {reply.value().failure->message};
                    (void)keepRefused(std::move(unread), why.servedModel, why.replyText);
                }
                if (stored.empty()) {
                    outcome = "failed";
                    code = failure;
                    if (toldWithReason(failure) && reason.empty()) reason = reply.value().failure->message;  // MG-4314
                }
            }
            if (judged == 0 && code.empty()) {
                code = "ctx.empty_reply";
                reason = "the model sent no answer";
            }
        }
        if (songRefused) {
            const int planned = reply.ok() && reply.value().planned > 0 ? reply.value().planned : req.count;
            notRequested = std::max(0, planned - static_cast<int>(std::max<std::int64_t>(requests, static_cast<std::int64_t>(judged))));
        }
        if (storeError) {  // MG-4400: what was kept before still ends as usual below
            if (!unfinished && stored.empty() && refused == 0) return *storeError;  // nobody to hand the answer to
            failure = storeError->code;
            failureReason = storeError->message;
            if (stored.empty()) {
                outcome = "failed";
                code = failure;
            }
        }
    }

    // 4. Held for approval, or the task fails.
    if (!stored.empty()) {
        outcome = "stored";
        code.clear();
    } else {
        if (outcome != "failed") outcome = "refused";
        if (code.empty()) code = "ctx.no_change";
    }
    Json res = Json::object();
    res["schema"] = Json(kContextResultSchema);
    res["action"] = Json(actionId);
    res["outcome"] = Json(outcome);
    Json cands = Json::array();
    for (const auto& h : stored) cands.push(Json(h));
    res["candidates"] = cands;
    res["code"] = Json(code);
    if (!failure.empty() && outcome == "stored") res["failure"] = Json(failure);  // MG-4048; absent in older records
    if (!reason.empty()) res["reason"] = Json(reason);  // MG-4131, as the two below
    if (refused > 0) {
        res["refused"] = Json(refused);
        res["refusedWithNotes"] = Json(refusedWithNotes);
    }
    if (notRequested > 0) res["notRequested"] = Json(notRequested);
    res["requests"] = Json(requests);
    res["tokens"] = tokensKnown ? Json(tokens) : Json(nullptr);
    if (!failureReason.empty()) res["failureReason"] = Json(failureReason);  // MG-4400; absent in older records, as the next
    if (!waiting.empty()) res["unstored"] = Json(static_cast<int>(waiting.size()));
    UnfinishedAction end;
    end.id = actionId;
    end.session = sid;
    end.candidates = stored;
    end.result = res.dump();
    end.asked = req.count;
    end.unstoredText = unstoredSentence(static_cast<int>(waiting.size()), failureReason);
    end.unstoredReason = failureReason;
    end.task = tid;
    if (!stored.empty()) end.stage = stored.front();
    end.plan = std::move(task);
    end.branch = branch;
    end.seed = req.seed;
    end.base = std::move(snap).take();
    end.step = step;
    end.title = contextActionLabel(req.action, req.target) + ": " + p.target.label;
    const bool handOver = unfinished && !waiting.empty();  // MG-4448
    if (handOver) end.unstored = std::move(waiting);
    if (handOver && stored.empty()) {
        *unfinished = std::move(end);
        return Error{"ctx.answer_unstored", "the answer arrived but is not stored in the song: " + failureReason};
    }
    if (auto s = finish(end); !s.ok()) {
        if (stored.empty()) {  // MG-4400: refused answers that are kept are named, also when the end can't be recorded
            Error why = s.error();
            if (refused > 0) why.message += ". " + refusedAnswerPlace(refused, refusedWithNotes) + notRequestedSentence(notRequested);
            return why;
        }
        const std::string said = std::to_string(stored.size()) + (stored.size() == 1 ? " answer is" : " answers are") +
                                 (end.listed ? " stored and listed in Approvals, but the action's end isn't recorded yet: "
                                             : " stored in the song but not listed in Approvals yet: ") + end.reason;
        if (unfinished) *unfinished = std::move(end);
        return Error{"ctx.kept_unlisted", said};
    }
    if (handOver) *unfinished = std::move(end);
    return load(actionId);
}

Status ContextActionService::moveTask(const ws::SessionId& session, const ws::TaskId& task, TaskState from, TaskState to, const std::string& why) {
    auto v = sessions_->load(session);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(task);
    if (!t || t->state != from) return okStatus();
    GuidedMode guided(*song_, *sessions_, *ids_, clock_);
    auto r = guided.transition(task, from, t->transitionCount(), to, TaskActor::systemActor(), why);
    if (!r.ok()) return r.error();
    return okStatus();
}

Status ContextActionService::startTask(const ws::SessionId& session, const ws::TaskId& task, const TaskActor& actor) {
    GuidedMode guided(*song_, *sessions_, *ids_, clock_);
    if (auto d = guided.decidePlan(session, DecisionChoice::Approve, actor, "created by the person after the preview of a contextual AI action"); !d.ok())
        return d.error();
    if (auto s = moveTask(session, task, TaskState::Queued, TaskState::Ready, "contextual AI action created"); !s.ok()) return s;
    return moveTask(session, task, TaskState::Ready, TaskState::Running, "contextual AI action started");
}

Status ContextActionService::finish(UnfinishedAction& action) {
    const auto failed = [&](const Error& why) {
        action.reason = why.message;
        return Status(why);
    };
    if (action.recorded) return okStatus();
    auto result = Json::parse(action.result);
    if (!result.ok()) return failed({"ctx.record", "the action's result is unreadable"});
    if (!action.candidates.empty() && !action.listed) {
        ApprovalInboxActions inbox(*song_, *sessions_, *ids_, clock_);
        if (auto st = inbox.stageResult(action.session, action.stage); !st.ok()) return failed(st.error());
        action.listed = true;
    }
    if (action.candidates.empty()) {
        if (!action.unstored.empty()) return failed({"ctx.answer_unstored", "an answer of the action is not stored yet"});
        const Json& r = result.value();
        if (auto st = moveTask(action.session, action.task, TaskState::Running, TaskState::Failed,
                               "contextual AI action " + r["outcome"].asString() + ": " + r["code"].asString()); !st.ok())
            return failed(st.error());
    }
    if (auto st = append(kContextResultEvent, result.value()); !st.ok()) return failed(st.error());
    action.recorded = true;
    return okStatus();
}

// The action's own task while it runs or waits for approval. Once its other answers are decided it takes no more candidates.
Status ContextActionService::openTaskFor(UnfinishedAction& a) {
    if (!a.stage.empty() && !a.listed) return okStatus();  // finish() still has to list what this task holds
    auto v = sessions_->load(a.session);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(a.task);
    if (t && v.value().record.status == ws::SessionStatus::Active) {
        if (t->state == TaskState::Running || t->state == TaskState::WaitingApproval) return okStatus();
        if (t->state == TaskState::Queued || t->state == TaskState::Ready) return startTask(a.session, a.task, TaskActor::user());  // begun by an earlier try
    }
    auto added = addEdit(a.branch, a.plan, a.seed, TaskActor::user());
    if (!added.ok()) return added.error();
    a.session = added.value().first;
    a.task = added.value().second;
    a.listed = false;
    a.stage.clear();
    return startTask(a.session, a.task, TaskActor::user());
}

Status ContextActionService::storeLate(UnfinishedAction& a, const UnstoredAnswer& answer, Json& record) {
    const auto keep = [&](const RefusedAnswer& r) -> Status {
        if (auto s = keepRefusedAnswer(*song_, *ids_, r, now()); !s.ok()) return s;
        record["refused"] = Json(record["refused"].asInt(0) + 1);
        record["refusedWithNotes"] = Json(record["refusedWithNotes"].asInt(0) + (r.notes ? 1 : 0));
        if (record["reason"].asString().empty()) record["reason"] = Json(refusalText(r.reasons));
        if (a.candidates.empty() && record["requests"].asInt(0) + record["notRequested"].asInt(0) >= a.asked) {
            record["outcome"] = Json(contextFailureIsRefusedReply(r.code) ? "failed" : "refused");
            record["code"] = Json(r.code);
        }
        return okStatus();
    };
    if (answer.refused) return keep(*answer.refused);
    if (auto s = openTaskFor(a); !s.ok()) return s;
    CandidateStoreOptions o;
    o.requireTaskRow = true;
    o.step = a.step;  // MG-4378
    auto stored = storeIngestedCandidate(*song_, *ids_, a.task, answer.provenance, *a.base, answer.accepted, now(), o);
    if (!stored.ok()) {
        if (isStoringTrouble(stored.error())) return stored.error();
        // MG-4378: the song refuses it, and would at each further try: it is kept as a refused answer, as in create().
        const auto reply = Json::parse(answer.text);
        RefusedAnswer r = describeRefusedAnswer(a.base->envelope.score, reply.ok() ? reply.value() : Json::object(),
                                                {IngestIssue{stored.error().code, "", stored.error().message}});
        r.of = a.id;
        r.task = a.task;
        r.title = a.title;
        r.model = answer.provenance.model;
        r.mock = answer.provenance.mock;
        return keep(r);
    }
    const std::string& hash = stored.value().recordHash;
    if (std::find(a.candidates.begin(), a.candidates.end(), hash) == a.candidates.end()) a.candidates.push_back(hash);
    if (!a.listed && a.stage.empty()) a.stage = hash;
    Json all = Json::array();
    for (const auto& c : a.candidates) all.push(Json(c));
    record["candidates"] = all;
    if (record["outcome"].asString() != "stored") {
        record["failure"] = Json(record["code"].asString());
        record["outcome"] = Json("stored");
        record["code"] = Json("");
    }
    return okStatus();
}

Status ContextActionService::storeUnstored(UnfinishedAction& action) {
    auto record = Json::parse(action.result);
    if (!record.ok()) return Status::fail("ctx.record", "the action's result is unreadable");
    Json& r = record.value();
    Status tried = okStatus();
    bool progress = false;
    while (!action.unstored.empty()) {
        tried = storeLate(action, action.unstored.front(), r);
        if (!tried.ok()) break;
        action.unstored.erase(action.unstored.begin());
        progress = true;
    }
    if (!tried.ok()) action.unstoredReason = tried.error().message;
    const int left = static_cast<int>(action.unstored.size());
    action.unstoredText = unstoredSentence(left, action.unstoredReason);
    if (progress) {
        action.recorded = false;
        r["unstored"] = Json(left);
        if (left > 0) r["failureReason"] = Json(action.unstoredReason);
        else r.mutObject().erase("failureReason");
        if (left == 0 && r["requests"].asInt(0) >= action.asked) r.mutObject().erase("failure");  // nothing is missing any more
        action.result = r.dump();
        if (left == 0 || !action.candidates.empty())
            if (auto s = finish(action); !s.ok() && tried.ok()) return s;
    } else if (left == 0) {
        return finish(action);
    }
    return tried;
}

Status ContextActionService::discardUnstored(UnfinishedAction& action) {
    action.unstored.clear();
    action.unstoredText.clear();
    return finish(action);
}

bool contextFailureIsRefusedReply(const std::string& code) {
    return code == kContextReplyCutOff || code == kContextReplyMalformed || code.rfind("response.", 0) == 0 || code == "provider.malformed";
}

Result<std::set<ws::SessionId>> contextActionSessions(ws::WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    std::set<ws::SessionId> out;
    for (const auto& e : evs.value()) {
        if (e.kind != kContextActionEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok()) return fail("ctx.record", "a contextual action record is unreadable");
        if (auto id = ws::SessionId::parse(j.value()["session"].asString()); id.ok()) out.insert(id.value());
    }
    return out;
}

Result<std::pair<ws::SessionId, ws::TaskId>> ContextActionService::addEdit(std::string_view branch, PlannedTask task, std::uint64_t seed,
                                                                          const TaskActor& actor) {
    auto edits = contextActionSessions(song_->store());
    if (!edits.ok()) return edits.error();
    auto all = sessions_->list();
    if (!all.ok()) return all.error();
    auto snap = song_->snapshot(branch);
    if (!snap.ok()) return snap.error();
    for (auto rec = all.value().rbegin(); rec != all.value().rend(); ++rec) {  // the newest first
        if (rec->status != ws::SessionStatus::Active || rec->mode != ws::SessionMode::Guided) continue;
        if (rec->branch != snap.value().branch.id || !edits.value().count(rec->id)) continue;
        auto view = sessions_->load(rec->id);
        if (!view.ok()) return view.error();
        if (view.value().brief != kSelectionEditsBrief || view.value().tasks.size() >= kMaxSelectionEdits) continue;
        task.key += "." + std::to_string(view.value().tasks.size() + 1);
        auto added = sessions_->addTask(rec->id, task, seed, actor);
        if (!added.ok()) return added.error();
        return std::pair{rec->id, added.value()};
    }
    TaskGraph graph;
    if (auto s = graph.addTask(std::move(task)); !s.ok()) return s.error();
    DurableSessionConfig cfg;
    cfg.mode = ws::SessionMode::Guided;
    cfg.branch = std::string(branch);
    cfg.brief = kSelectionEditsBrief;
    cfg.seed = seed;
    auto session = sessions_->create(cfg, graph, actor);
    if (!session.ok()) return session.error();
    return std::pair{session.value().record.id, session.value().tasks.front().record.id};
}

Result<std::vector<ContextActionView>> ContextActionService::list() {
    auto rd = song_->store().read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    std::vector<ContextActionView> out;
    const auto& all = evs.value();
    for (auto it = all.rbegin(); it != all.rend(); ++it) {
        const bool act = it->kind == kContextActionEvent, dis = it->kind == kContextDispatchEvent, res = it->kind == kContextResultEvent;
        if (!act && !dis && !res) continue;
        auto parsed = Json::parse(it->payload);
        if (!parsed.ok() || !parsed->isObject()) return fail("ctx.record", "a contextual action record is unreadable");
        const Json& j = parsed.value();
        if (act) {
            ContextActionView v;
            v.id = it->id.str();
            const Json& r = j["request"];
            auto a = actionFromName(r["action"].asString());
            auto t = targetFromName(r["target"].asString());
            auto sid = ws::SessionId::parse(j["session"].asString());
            auto tid = ws::TaskId::parse(j["task"].asString());
            if (!a || !t || !sid.ok() || !tid.ok()) return fail("ctx.record", "a contextual action record is incomplete");
            v.action = *a;
            v.target = *t;
            v.surface = surfaceFromName(r["context"]["surface"].asString());
            v.route = r["route"].asString() == "provider" ? ContextRoute::Provider : ContextRoute::Offline;
            v.providerProfile = r["providerProfile"].asString();
            v.model = r["model"].asString();
            v.mock = r["mock"].asBool();
            v.count = static_cast<int>(r["count"].asInt(1));
            v.label = j["label"].asString();
            v.branch = j["branch"].asString();
            v.base = j["base"].asString();
            v.role = j["role"].asString();
            v.engine = j["engine"].asString();
            v.digest = j["digest"].asString();
            v.instruction = j["instruction"].asString();
            v.session = sid.value();
            v.task = tid.value();
            v.at = it->createdAt;
            out.push_back(std::move(v));
            continue;
        }
        const std::string aid = j["action"].asString();
        auto st = std::find_if(out.begin(), out.end(), [&](const ContextActionView& v) { return v.id == aid; });
        if (st == out.end()) return fail("ctx.record", "a contextual action record names an unknown action");
        if (dis) {
            st->dispatched = true;
            if (st->state == ContextActionState::Interrupted) st->state = ContextActionState::Uncertain;
            continue;
        }
        const std::string outcome = j["outcome"].asString();
        st->state = outcome == "stored" ? ContextActionState::Stored : outcome == "refused" ? ContextActionState::Refused : ContextActionState::Failed;
        st->candidates.clear();
        if (j["candidates"].isArray())
            for (const auto& c : j["candidates"].asArray()) st->candidates.push_back(c.asString());
        st->code = j["code"].asString();
        st->requests = j["requests"].asInt(0);
        st->failure = j["failure"].asString();  // MG-4048; "" when absent
        st->failureReason = j["failureReason"].asString();  // MG-4400; "" and 0 when absent
        st->unstored = static_cast<int>(j["unstored"].asInt(0));
        st->reason = j["reason"].asString();    // MG-4131; "" and 0 when absent
        st->refused = static_cast<int>(j["refused"].asInt(0));
        st->refusedWithNotes = static_cast<int>(j["refusedWithNotes"].asInt(0));
        st->notRequested = static_cast<int>(j["notRequested"].asInt(0));
        if (j["tokens"].isNull()) st->tokens.reset();
        else st->tokens = j["tokens"].asInt(0);
    }
    return out;
}

Result<ContextActionView> ContextActionService::load(std::string_view actionId) {
    auto all = list();
    if (!all.ok()) return all.error();
    for (auto& v : all.value())
        if (v.id == actionId) return v;
    return fail("ctx.unknown", "no contextual action " + std::string(actionId));
}

}  // namespace mg::orch
