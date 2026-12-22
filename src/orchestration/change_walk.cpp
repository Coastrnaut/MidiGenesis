// Change walk (MG-2498). See include/midigenesis/orchestration/change_walk.h.
#include "midigenesis/orchestration/change_walk.h"

#include <algorithm>
#include <map>
#include <tuple>
#include <utility>

#include "midigenesis/pianoroll/gesture.h"

namespace mg::orch {
namespace {

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

struct Placed {
    std::string track;
    Note note;
};

void barBeat(const Composition& c, Tick t, int& bar, int& beat) {
    const auto bp = c.timeMap.tickToBar(t);
    bar = bp.bar + 1;
    const Tick perBeat = std::max<Tick>(1, c.timeMap.ticksPerBeat(bp.bar));
    beat = static_cast<int>(bp.tickInBar / perBeat) + 1;
}

std::string where(const WalkStep& s) { return " at bar " + std::to_string(s.bar) + " beat " + std::to_string(s.beat); }

}  // namespace

std::size_t ChangeWalk::accepted() const {
    return static_cast<std::size_t>(std::count_if(steps.begin(), steps.end(), [](const WalkStep& s) { return s.decision == WalkDecision::Accepted; }));
}
std::size_t ChangeWalk::rejected() const {
    return static_cast<std::size_t>(std::count_if(steps.begin(), steps.end(), [](const WalkStep& s) { return s.decision == WalkDecision::Rejected; }));
}
std::size_t ChangeWalk::undecided() const { return steps.size() - accepted() - rejected(); }

std::string ChangeWalk::summary() const {
    std::string t;
    if (!steps.empty() && current < steps.size())
        t = "Step " + std::to_string(current + 1) + " of " + std::to_string(steps.size()) + ": " + steps[current].cue + " " + steps[current].label + " ";
    return t + "(" + std::to_string(accepted()) + " accepted, " + std::to_string(rejected()) + " rejected, " + std::to_string(undecided()) +
           " undecided)";
}

Result<ChangeWalk> startChangeWalk(ws::WorkspaceService& song, std::string_view candidateRecordHash) {
    auto loaded = loadCandidate(song, candidateRecordHash);
    if (!loaded.ok()) return loaded.error();
    auto base = song.snapshotAt(loaded.value().record.baseRevision.str());
    if (!base.ok()) return base.error();
    const Composition& before = base.value().envelope.score;
    ChangeWalk w;
    w.candidate = std::string(candidateRecordHash);
    w.record = loaded.value().record;
    w.patch = loaded.value().patch;
    if (w.patch.empty()) return fail<ChangeWalk>("review.walk.empty", "this proposal changes no notes");
    std::map<StableId, Placed> was;
    for (const auto& t : before.tracks)
        for (const auto& n : t.notes) was[n.id] = {t.name, n};
    std::vector<std::pair<std::tuple<int, int, std::string, int, std::size_t>, WalkStep>> keyed;
    for (std::size_t i = 0; i < w.patch.remove.size(); ++i) {
        WalkStep s;
        s.kind = WalkOpKind::Removed;
        s.op = i;
        s.note = w.patch.remove[i];
        s.cue = "x";
        auto it = was.find(s.note);
        if (it != was.end()) {
            s.track = it->second.track;
            barBeat(before, it->second.note.start, s.bar, s.beat);
            s.label = "remove " + s.track + " note " + std::to_string(s.note) + " (" + roll::pitchName(it->second.note.pitch) + ")" + where(s);
        } else {
            s.label = "remove note " + std::to_string(s.note);
        }
        keyed.push_back({{s.bar, s.beat, s.track, 0, i}, s});
    }
    for (std::size_t i = 0; i < w.patch.modify.size(); ++i) {
        const auto& m = w.patch.modify[i];
        WalkStep s;
        s.kind = WalkOpKind::Changed;
        s.op = i;
        s.note = m.id;
        s.cue = "~";
        auto it = was.find(m.id);
        Note a, b;
        if (it != was.end()) {
            s.track = it->second.track;
            a = it->second.note;
        }
        b = a;
        if (m.pitch) b.pitch = *m.pitch;
        if (m.start) b.start = *m.start;
        if (m.duration) b.duration = *m.duration;
        if (m.velocity) b.velocity = *m.velocity;
        barBeat(before, b.start, s.bar, s.beat);
        std::string what;
        if (a.pitch != b.pitch) what += " pitch " + roll::pitchName(a.pitch) + " -> " + roll::pitchName(b.pitch) + ";";
        if (a.start != b.start) what += " start " + std::to_string(a.start) + " -> " + std::to_string(b.start) + ";";
        if (a.duration != b.duration) what += " length " + std::to_string(a.duration) + " -> " + std::to_string(b.duration) + ";";
        if (a.velocity != b.velocity) what += " velocity " + std::to_string(a.velocity) + " -> " + std::to_string(b.velocity) + ";";
        if (what.empty()) what = " no field;";
        what.pop_back();
        s.label = "change " + s.track + " note " + std::to_string(m.id) + ":" + what + where(s);
        keyed.push_back({{s.bar, s.beat, s.track, 1, i}, s});
    }
    for (std::size_t i = 0; i < w.patch.add.size(); ++i) {
        const auto& a = w.patch.add[i];
        WalkStep s;
        s.kind = WalkOpKind::Added;
        s.op = i;
        s.track = a.track;
        s.cue = "+";
        barBeat(before, a.start, s.bar, s.beat);
        s.label = "add " + a.track + " " + roll::pitchName(a.pitch) + where(s) + " (length " + std::to_string(a.duration) + " ticks)";
        keyed.push_back({{s.bar, s.beat, s.track, 2, i}, s});
    }
    std::stable_sort(keyed.begin(), keyed.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    for (auto& [k, s] : keyed) {
        s.number = w.steps.size() + 1;
        w.steps.push_back(std::move(s));
    }
    return w;
}

void nextUndecided(ChangeWalk& walk) {
    const std::size_t n = walk.steps.size();
    for (std::size_t k = 1; k <= n; ++k) {
        const std::size_t i = (walk.current + k) % n;
        if (walk.steps[i].decision == WalkDecision::Undecided) {
            walk.current = i;
            return;
        }
    }
}

void previous(ChangeWalk& walk) {
    if (walk.current > 0) --walk.current;
}

Status decide(ChangeWalk& walk, std::size_t number, WalkDecision decision) {
    if (number < 1 || number > walk.steps.size())
        return Status::fail("review.walk.step", "there is no step " + std::to_string(number) + " in this walk of " + std::to_string(walk.steps.size()));
    walk.steps[number - 1].decision = decision;
    walk.current = number - 1;
    if (decision != WalkDecision::Undecided) nextUndecided(walk);
    return okStatus();
}

NotePatch walkPatch(const ChangeWalk& walk) {
    std::vector<bool> add(walk.patch.add.size()), rem(walk.patch.remove.size()), mod(walk.patch.modify.size());
    for (const auto& s : walk.steps) {
        if (s.decision != WalkDecision::Accepted) continue;
        if (s.kind == WalkOpKind::Added) add[s.op] = true;
        else if (s.kind == WalkOpKind::Removed) rem[s.op] = true;
        else mod[s.op] = true;
    }
    NotePatch p;
    for (std::size_t i = 0; i < add.size(); ++i)
        if (add[i]) p.add.push_back(walk.patch.add[i]);
    for (std::size_t i = 0; i < rem.size(); ++i)
        if (rem[i]) p.remove.push_back(walk.patch.remove[i]);
    for (std::size_t i = 0; i < mod.size(); ++i)
        if (mod[i]) p.modify.push_back(walk.patch.modify[i]);
    return p;
}

std::string walkLabel(const ChangeWalk& walk, std::string_view label) {
    std::string nums;
    for (const auto& s : walk.steps)
        if (s.decision == WalkDecision::Accepted) nums += (nums.empty() ? "" : ", ") + std::to_string(s.number);
    std::string t = label.empty() ? std::string() : std::string(label) + " - ";
    return t + "Walk of proposal " + walk.candidate.substr(0, 12) + ": accepted steps " + nums + " of " + std::to_string(walk.steps.size());
}

Result<ws::CommitResult> applyChangeWalk(ws::DocumentBridge& person, const ChangeWalk& walk, const TaskActor& caller, std::string_view label) {
    using R = Result<ws::CommitResult>;
    if (caller.kind != TaskActorKind::User) return R::fail("review.walk.not_permitted", "only the person applies the changes they chose");
    if (walk.undecided() > 0)
        return R::fail("review.walk.undecided", std::to_string(walk.undecided()) + " step(s) still need a choice before the walk can be applied");
    if (walk.accepted() == 0) return R::fail("review.walk.empty", "no change was accepted, so there is nothing to apply");
    // A record that names no branch was prepared for main (Clarifications Q1); checked before anything is written.
    if (!walk.record.branch && person.head().branch.kind != ws::BranchKind::Main)
        return R::fail("ws.bridge.branch", "this proposal was prepared for the main branch; the active branch is '" + person.head().branch.name + "'");
    const std::string text = walkLabel(walk, label);
    if (walk.accepted() == walk.steps.size()) return approveCandidate(person, walk.record, text);
    auto base = person.service().snapshotAt(walk.record.baseRevision.str());
    if (!base.ok()) return base.error();
    const NotePatch part = walkPatch(walk);
    auto checked = checkNotePatch(base.value().envelope.score, IngestScope::song(walk.record.provenance.role), part);
    if (checked.outcome != IngestOutcome::Accepted || !checked.candidate) {
        std::string why = checked.issues.empty() ? std::string("the accepted part does not pass the proposal checks") : checked.issues.front().code;
        return R::fail("review.walk.revalidate", "the accepted changes cannot be applied on their own: " + why);
    }
    return person.approve(*checked.candidate, walk.record.baseToken, text, walk.record.branch);
}

}  // namespace mg::orch
