// Composition state (MG-202). See include/midigenesis/orchestration/state.h and
// specs/202-mg-202-composition-state/contracts/state-api.md.
#include "midigenesis/orchestration/state.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <limits>
#include <set>
#include <utility>

#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/midi/tuning_table.h"
#include "midigenesis/core/section_place.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/theory/theory.h"

namespace mg::orch {

namespace {

constexpr std::array<const char*, 14> kKindNames = {"genre", "mood", "tempo", "key", "meter", "duration", "form",
                                                    "energy", "narrative", "motif", "harmony", "range", "exclude", "other"};

StateError fail(std::string code, std::string message, std::vector<mgl::Diagnostic> ds = {}) {
    return StateError{std::move(code), std::move(message), std::move(ds)};
}

bool isRoleId(std::string_view s) {
    if (s.empty() || s.size() > kMaxRoleIdLength) return false;
    if (s[0] < 'a' || s[0] > 'z') return false;
    return std::all_of(s.begin(), s.end(), [](char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_'; });
}

StateError validateConstraint(const IntentConstraint& c, const StateLimits& limits) {
    if (!mgl::isIdentifier(c.id)) return fail("orch.state.bad_constraint", "constraint id '" + c.id + "' is not an identifier (1..64)");
    if (c.value.empty() || c.value.size() > kMaxConstraintValueBytes || !mgl::isValidUtf8(c.value))
        return fail("orch.state.bad_constraint", "constraint '" + c.id + "' value must be 1..500 bytes of UTF-8");
    if (!isValidAuthor(c.owner)) return fail("orch.state.bad_constraint", "constraint '" + c.id + "' owner must be \"user\" or a role id");
    if (c.rationale.size() > limits.maxRationaleBytes || !mgl::isValidUtf8(c.rationale))
        return fail("orch.state.bad_constraint", "constraint '" + c.id + "' rationale is too long or not UTF-8");
    if (static_cast<int>(c.kind) < 0 || static_cast<std::size_t>(c.kind) >= kKindNames.size())
        return fail("orch.state.bad_constraint", "constraint '" + c.id + "' has an unknown kind");
    return {};
}

StateError validateConstraintSet(const std::vector<IntentConstraint>& cs, const StateLimits& limits) {
    if (cs.size() > limits.maxConstraints) return fail("orch.state.limit", "more than " + std::to_string(limits.maxConstraints) + " constraints");
    std::set<std::string> ids;
    for (const auto& c : cs) {
        if (auto e = validateConstraint(c, limits); !e.ok()) return e;
        if (!ids.insert(c.id).second) return fail("orch.state.bad_constraint", "duplicate constraint id '" + c.id + "'");
    }
    return {};
}

std::string lockKey(LockTarget t, const LockEdit& e) {
    switch (t) {
        case LockTarget::Track: return "track:" + e.name;
        case LockTarget::Note: return "note:" + std::to_string(e.noteId);
        case LockTarget::Chord: return "chord:" + std::to_string(e.chordIndex);
        case LockTarget::Section: return "section:" + e.name;
    }
    return {};
}

// Applies lock edits to `c`; returns the keys whose flag changed, or an error.
// MG-829: `identities` receives the identity keys of the tracks whose flag changed (exempt per track, also for shared
// names). A track is named by id (LockEdit::trackId) or by a name that exactly one track has.
StateError applyLockEdits(Composition& c, const std::vector<LockEdit>& edits, std::vector<std::string>& changed,
                          std::vector<std::string>& identities) {
    for (const auto& e : edits) {
        bool* flag = nullptr;
        std::string key;
        switch (e.target) {
            case LockTarget::Track: {
                std::size_t hits = 0, at = 0;
                for (std::size_t i = 0; i < c.tracks.size(); ++i)
                    if (e.trackId != 0 ? c.tracks[i].id == e.trackId : c.tracks[i].name == e.name) {
                        ++hits;
                        at = i;
                    }
                if (hits > 1) {
                    if (e.trackId != 0)
                        return fail("orch.state.invalid_request", "track id " + std::to_string(e.trackId) + " is used by " + std::to_string(hits) + " tracks");
                    return fail("orch.state.invalid_request",
                                "track name '" + e.name + "' matches " + std::to_string(hits) + " tracks; name the track by id");
                }
                if (hits == 1) {
                    flag = &c.tracks[at].locked;
                    key = trackLockKey(c, at);
                    identities.push_back(trackIdentityKey(c, at));
                }
                if (!flag && e.trackId != 0) return fail("orch.state.invalid_request", "lock target track id " + std::to_string(e.trackId) + " does not exist");
                break;
            }
            case LockTarget::Note:
                for (auto& t : c.tracks)
                    for (auto& n : t.notes)
                        if (n.id == e.noteId) flag = &n.locked;
                break;
            case LockTarget::Chord:
                if (e.chordIndex < c.chords.size()) flag = &c.chords[e.chordIndex].locked;
                break;
            case LockTarget::Section: {  // by a name that one section has, or by its place "Chorus, bar 17" (MG-3561)
                const auto at = findSection(c.sections, e.name);
                if (!at.ok()) {
                    if (at.error().code == "section.several") return fail("orch.state.invalid_request", at.error().message);
                    break;
                }
                Section& s = c.sections[at.value()];
                flag = &s.locked;
                key = "section:" + s.label;
                identities.push_back(sectionLockKey(s));
                break;
            }
        }
        if (!flag) return fail("orch.state.invalid_request", "lock target " + lockKey(e.target, e) + " does not exist");
        if (*flag != e.locked) {
            *flag = e.locked;
            const std::string k = key.empty() ? lockKey(e.target, e) : key;
            if (std::find(changed.begin(), changed.end(), k) == changed.end()) changed.push_back(k);
        }
    }
    return {};
}

// Applies constraint edits with the authorship rules; `changed` receives the ids whose content changed.
StateError applyConstraintEdits(std::vector<IntentConstraint>& cs, const std::vector<ConstraintEdit>& edits, const std::string& author,
                                const StateLimits& limits, std::vector<std::string>& changed) {
    const bool isUser = author == kUserAuthor;
    for (const auto& e : edits) {
        auto it = std::find_if(cs.begin(), cs.end(), [&](const IntentConstraint& c) { return c.id == e.constraint.id; });
        if (e.op == ConstraintEdit::Op::Remove) {
            if (it == cs.end()) return fail("orch.state.invalid_request", "constraint '" + e.constraint.id + "' does not exist");
            if (!isUser && it->owner != author)
                return fail("orch.state.not_permitted", "'" + author + "' may not remove constraint '" + it->id + "' owned by '" + it->owner + "'");
            changed.push_back(it->id);
            cs.erase(it);
            continue;
        }
        if (auto v = validateConstraint(e.constraint, limits); !v.ok()) return v;
        if (!isUser && (e.constraint.owner != author || (it != cs.end() && it->owner != author)))
            return fail("orch.state.not_permitted", "'" + author + "' may only add or change constraints it owns ('" + e.constraint.id + "')");
        if (it == cs.end()) {
            cs.push_back(e.constraint);
            changed.push_back(e.constraint.id);
        } else if (!(*it == e.constraint)) {
            *it = e.constraint;
            changed.push_back(e.constraint.id);
        }
    }
    std::sort(cs.begin(), cs.end(), [](const IntentConstraint& a, const IntentConstraint& b) { return a.id < b.id; });
    if (cs.size() > limits.maxConstraints) return fail("orch.state.limit", "more than " + std::to_string(limits.maxConstraints) + " constraints");
    std::sort(changed.begin(), changed.end());
    changed.erase(std::unique(changed.begin(), changed.end()), changed.end());
    return {};
}

std::string joinList(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ",") + x;
    return s;
}

std::string summarize(const ChangeKind kind, const mgl::ScoreDiff& d, const std::vector<std::string>& constraints, const std::vector<std::string>& locks) {
    std::string s = changeKindName(kind) + ": notes +" + std::to_string(d.notesAdded.size()) + " -" + std::to_string(d.notesRemoved.size()) + " ~" +
                    std::to_string(d.notesModified.size()) + "; chords changed " + std::to_string(d.chordsChanged.size()) + "; tracks [" +
                    joinList(d.tracksChanged) + "]; sections [" + joinList(d.sectionsChanged) + "]; plan paths " + std::to_string(d.planPaths.size());
    if (!constraints.empty()) s += "; constraints [" + joinList(constraints) + "]";
    if (!locks.empty()) s += "; locks [" + joinList(locks) + "]";
    return s;
}

std::optional<std::uint64_t> pendingNumber(const std::string& id) {
    if (id.size() < 2 || id[0] != 'p') return std::nullopt;
    std::uint64_t n = 0;
    auto [p, ec] = std::from_chars(id.data() + 1, id.data() + id.size(), n);
    if (ec != std::errc() || p != id.data() + id.size() || n == 0) return std::nullopt;
    return n;
}

Json motifNotesJson(const std::vector<mgl::MotifNote>& notes) { return Json(mgl::motifContent(notes)); }

}  // namespace

bool isValidAuthor(std::string_view author) { return author == kUserAuthor || isRoleId(author); }

std::string constraintKindName(ConstraintKind k) {
    const auto i = static_cast<std::size_t>(k);
    return i < kKindNames.size() ? kKindNames[i] : "other";
}

std::optional<ConstraintKind> constraintKindFromName(std::string_view name) {
    for (std::size_t i = 0; i < kKindNames.size(); ++i)
        if (name == kKindNames[i]) return static_cast<ConstraintKind>(i);
    return std::nullopt;
}

std::string changeKindName(ChangeKind k) {
    switch (k) {
        case ChangeKind::Transaction: return "transaction";
        case ChangeKind::PlanRevision: return "plan_revision";
        case ChangeKind::ConstraintUpdate: return "constraint_update";
        case ChangeKind::LockUpdate: return "lock_update";
        case ChangeKind::Revert: return "revert";
    }
    return "transaction";
}

std::string pendingStatusName(PendingStatus s) {
    switch (s) {
        case PendingStatus::Pending: return "pending";
        case PendingStatus::Applied: return "applied";
        case PendingStatus::Rejected: return "rejected";
        case PendingStatus::Stale: return "stale";
    }
    return "pending";
}

Json constraintToJson(const IntentConstraint& c) {
    Json j = Json::object();
    j["id"] = c.id;
    j["kind"] = constraintKindName(c.kind);
    j["value"] = c.value;
    j["hard"] = c.hard;
    j["owner"] = c.owner;
    j["rationale"] = c.rationale;
    return j;
}

LockSummary lockSummaryOf(const Composition& c) {
    LockSummary l;
    for (const auto& t : c.tracks) {
        if (t.locked) l.tracks.push_back(t.name);
        for (const auto& n : t.notes)
            if (n.locked) l.notes.push_back(n.id);
    }
    std::sort(l.notes.begin(), l.notes.end());
    for (std::size_t i = 0; i < c.chords.size(); ++i)
        if (c.chords[i].locked) l.chords.push_back(i);
    for (const auto& sec : c.sections)
        if (sec.locked) l.sections.push_back(sec.label);
    l.regions = regionLockSummaryKeys(c);  // MG-443
    return l;
}

Json lockSummaryToJson(const LockSummary& l) {
    Json locks = Json::object();
    Json lt = Json::array(), ln = Json::array(), lc = Json::array(), ls = Json::array();
    for (const auto& t : l.tracks) lt.push(t);
    for (auto n : l.notes) ln.push(static_cast<std::uint64_t>(n));
    for (auto c : l.chords) lc.push(static_cast<std::uint64_t>(c));
    for (const auto& x : l.sections) ls.push(x);
    locks["tracks"] = lt;
    locks["notes"] = ln;
    locks["chords"] = lc;
    locks["sections"] = ls;
    if (!l.regions.empty()) {  // MG-443: only when present, so existing summaries and hashes are unchanged
        Json lr = Json::array();
        for (const auto& x : l.regions) lr.push(x);
        locks["regions"] = lr;
    }
    return locks;
}

StateError validateConstraints(const std::vector<IntentConstraint>& constraints, const StateLimits& limits) {
    return validateConstraintSet(constraints, limits);
}

std::optional<IntentConstraint> constraintFromJson(const Json& j) {
    if (!j.isObject() || !j["id"].isString() || !j["kind"].isString() || !j["value"].isString() || !j["hard"].isBool() ||
        !j["owner"].isString() || !j["rationale"].isString())
        return std::nullopt;
    const auto kind = constraintKindFromName(j["kind"].asString());
    if (!kind) return std::nullopt;
    return IntentConstraint{j["id"].asString(), *kind, j["value"].asString(), j["hard"].asBool(), j["owner"].asString(),
                            j["rationale"].asString()};
}

Snapshot buildSnapshot(mgl::Project project, std::vector<IntentConstraint> constraints, std::uint64_t sequence, std::uint64_t parent) {
    Snapshot s;
    s.sequence = sequence;
    s.parent = parent;
    s.contentRevision = mgl::revisionOf(project);
    const auto res = mgl::resolveMotifs(project.plan);
    for (const auto& [name, m] : res.motifs) s.motifs.push_back({name, false, m.notes, m.identity, m.lineage});
    for (const auto& [name, ph] : res.phrases) s.motifs.push_back({name, true, ph.notes, ph.identity, {}});
    const Composition& c = project.score;
    s.timeline.totalBars = c.totalBars();
    s.timeline.ppq = c.timeMap.ppq();
    s.timeline.key = theory::spellPitchClass(c.key.tonic, theory::keyPrefersFlats(c.key.tonic, c.key.scale)) + " " + c.key.scale;
    for (const auto& m : c.timeMap.meters())
        s.timeline.meters.push_back(std::to_string(m.numerator) + "/" + std::to_string(m.denominator) + "@" + std::to_string(m.bar));
    for (const auto& t : c.timeMap.tempos()) s.timeline.tempos.push_back(t.bpm());
    for (const auto& sec : c.sections) s.timeline.sections.push_back({sec.label, sec.type, sec.startBar, sec.bars, sec.energy, sec.tension, sec.locked});
    s.locks = lockSummaryOf(c);
    std::sort(constraints.begin(), constraints.end(), [](const IntentConstraint& a, const IntentConstraint& b) { return a.id < b.id; });
    s.constraints = std::move(constraints);
    s.project = std::move(project);
    return s;
}

Json snapshotToJson(const Snapshot& s) {
    Json j = Json::object();
    j["sequence"] = s.sequence;
    j["parent"] = s.parent;
    j["content_revision"] = s.contentRevision;
    j["plan"] = mgl::toJson(s.project.plan);
    j["score"] = toJson(s.project.score);
    Json motifs = Json::array();
    for (const auto& m : s.motifs) {
        Json e = Json::object();
        e["name"] = m.name;
        e["phrase"] = m.phrase;
        e["identity"] = m.identity;
        e["content"] = motifNotesJson(m.notes);
        Json lin = Json::array();
        for (const auto& l : m.lineage) lin.push(l);
        e["lineage"] = lin;
        motifs.push(e);
    }
    j["motifs"] = motifs;
    Json tl = Json::object();
    tl["total_bars"] = s.timeline.totalBars;
    tl["ppq"] = s.timeline.ppq;
    tl["key"] = s.timeline.key;
    Json meters = Json::array();
    for (const auto& m : s.timeline.meters) meters.push(m);
    tl["meters"] = meters;
    Json tempos = Json::array();
    for (double t : s.timeline.tempos) tempos.push(t);
    tl["tempos"] = tempos;
    Json secs = Json::array();
    for (const auto& sec : s.timeline.sections) {
        Json e = Json::object();
        e["label"] = sec.label;
        e["type"] = sec.type;
        e["start_bar"] = sec.startBar;
        e["bars"] = sec.bars;
        e["energy"] = sec.energy;
        e["tension"] = sec.tension;
        e["locked"] = sec.locked;
        secs.push(e);
    }
    tl["sections"] = secs;
    j["timeline"] = tl;
    Json cs = Json::array();
    for (const auto& c : s.constraints) cs.push(constraintToJson(c));
    j["constraints"] = cs;
    j["locks"] = lockSummaryToJson(s.locks);
    return j;
}

ChangeRequest requestOn(const Snapshot& s, std::string author, ChangeKind kind) {
    ChangeRequest r;
    r.author = std::move(author);
    r.baseSequence = s.sequence;
    r.baseRevision = s.contentRevision;
    r.kind = kind;
    r.transaction.baseRevision = s.contentRevision;
    return r;
}

// ---------------- MG-829 track identity ----------------
namespace {

std::size_t countName(const Composition& c, const std::string& name) {
    return static_cast<std::size_t>(std::count_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.name == name; }));
}
bool usableId(const Composition& c, std::size_t i) {
    const StableId id = c.tracks[i].id;
    if (id == 0) return false;
    return std::count_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == id; }) == 1;
}
// 1-based occurrence of track i among the tracks with its name (stored order).
std::size_t occurrence(const Composition& c, std::size_t i) {
    std::size_t k = 0;
    for (std::size_t j = 0; j <= i; ++j)
        if (c.tracks[j].name == c.tracks[i].name) ++k;
    return k;
}
// The track of `after` that is track i of `before` (plan D2), or null.
const Track* counterpart(const Composition& before, std::size_t i, const Composition& after) {
    const Track& b = before.tracks[i];
    const bool idOk = usableId(before, i);
    if (idOk) {
        const Track* hit = nullptr;
        std::size_t n = 0;
        for (const auto& t : after.tracks)
            if (t.id == b.id) {
                hit = &t;
                ++n;
            }
        if (n == 1) return hit;
    }
    if (countName(before, b.name) == 1 && countName(after, b.name) == 1)
        for (const auto& t : after.tracks)
            if (t.name == b.name) return &t;
    if (idOk) return nullptr;
    const std::size_t k = occurrence(before, i);
    std::size_t seen = 0;
    for (const auto& t : after.tracks)
        if (t.name == b.name && ++seen == k) return &t;
    return nullptr;
}

}  // namespace

std::string trackIdentityKey(const Composition& c, std::size_t index) {
    if (usableId(c, index)) return "trackid:" + std::to_string(c.tracks[index].id);
    return "trackname:" + c.tracks[index].name + "#" + std::to_string(occurrence(c, index));
}

std::set<std::string> lockedTrackKeys(const Composition& c) {
    std::set<std::string> out;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].locked) out.insert(trackIdentityKey(c, i));
    return out;
}

std::string sectionLockKey(const Section& s) { return "sectionat:" + std::to_string(s.startBar + 1) + ":" + s.label; }

SectionLockChanges sectionLockChanges(const Composition& before, const Composition& after) {
    SectionLockChanges out;
    auto holds = [](const Composition& c, const Section& s) { return std::find(c.sections.begin(), c.sections.end(), s) != c.sections.end(); };
    for (const Section& was : before.sections) {
        Section other = was;
        other.locked = !was.locked;
        if (holds(after, was) || !holds(after, other) || holds(before, other)) continue;
        (was.locked ? out.cleared : out.set).push_back(sectionLockKey(was));
    }
    return out;
}

std::string trackLockKey(const Composition& c, std::size_t index) {
    const std::string& name = c.tracks[index].name;
    if (countName(c, name) == 1) return "track:" + name;
    return "track:" + name + "#" + std::to_string(index + 1);
}

std::vector<std::string> pitchLocks(const Composition& song, const std::vector<std::string>& exempt) {
    std::vector<std::string> out;
    const auto isExempt = [&](const std::string& k) { return std::find(exempt.begin(), exempt.end(), k) != exempt.end(); };
    const auto pitched = [](const Track& t) { return t.channel != kPercussionChannel; };
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& t = song.tracks[i];
        if (!pitched(t) || t.notes.empty()) continue;
        const std::string key = trackLockKey(song, i);
        if (t.locked && !isExempt(key) && !isExempt(trackIdentityKey(song, i))) out.push_back(key);
        for (const auto& n : t.notes)
            if (const std::string k = "note:" + std::to_string(n.id); n.locked && !isExempt(k)) out.push_back(k);
    }
    const auto soundsIn = [&](const RegionLock& bars) {
        for (const auto& t : song.tracks)
            if (pitched(t) && regionLockCovers(bars, t.id))
                for (const auto& n : t.notes)
                    if (noteSoundsIn(n, bars)) return true;
        return false;
    };
    for (const auto& s : song.sections) {
        const std::string key = "section:" + s.label;
        if (!s.locked || isExempt(key) || isExempt(sectionLockKey(s))) continue;
        if (s.startBar < 0 || s.bars <= 0 || s.startBar > std::numeric_limits<int>::max() - s.bars) continue;
        RegionLock bars;
        bars.start = song.timeMap.barToTick(s.startBar);
        bars.end = song.timeMap.barToTick(s.startBar + s.bars);
        if (soundsIn(bars)) out.push_back(key);
    }
    const auto regions = regionLocksOf(song);
    if (!regions.ok()) {  // what they protect cannot be read, so they protect everything
        const auto keys = regionLockSummaryKeys(song);
        if (std::none_of(keys.begin(), keys.end(), [&](const std::string& k) { return isExempt("region:" + k); })) out.push_back("region:malformed");
        return out;
    }
    for (const auto& l : regions.value()) {
        if (!(l.kinds & kRegionNotes) || l.aspect == "time" || isExempt("region:" + l.id + "#" + regionLockDigest(l))) continue;
        if (soundsIn(l)) out.push_back("region:" + l.id);
    }
    return out;
}

std::vector<std::string> lockViolations(const Composition& before, const Composition& after, const std::vector<std::string>& exempt) {
    std::vector<std::string> out;
    auto isExempt = [&](const std::string& k) { return std::find(exempt.begin(), exempt.end(), k) != exempt.end(); };
    // MG-829 (R6-253, RP-178 F2-02): locked tracks are matched by track id (name fallbacks per the header), so two
    // tracks with the same name no longer freeze each other.
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        const Track& t = before.tracks[i];
        if (!t.locked) continue;
        const std::string key = trackLockKey(before, i);
        if (isExempt(key) || isExempt(trackIdentityKey(before, i))) continue;
        const Track* a = counterpart(before, i, after);
        if (!a || !(*a == t)) out.push_back(key);
    }
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        const Track& t = before.tracks[i];
        if (std::none_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.locked; })) continue;
        std::map<StableId, const Note*> afterNotes;  // MG-4820: of the same track only; in another track the note plays another sound
        if (const Track* now = counterpart(before, i, after))
            for (const auto& n : now->notes) afterNotes.emplace(n.id, &n);
        for (const auto& n : t.notes) {
            if (!n.locked) continue;
            const std::string k = "note:" + std::to_string(n.id);
            if (isExempt(k)) continue;
            auto it = afterNotes.find(n.id);
            if (it == afterNotes.end() || !(*it->second == n)) out.push_back(k);
        }
    }
    for (std::size_t i = 0; i < before.chords.size(); ++i) {
        const auto& ch = before.chords[i];
        const std::string k = "chord:" + std::to_string(i);
        if (!ch.locked || isExempt(k)) continue;
        if (std::find(after.chords.begin(), after.chords.end(), ch) == after.chords.end()) out.push_back(k);
    }
    for (const auto& sec : before.sections) {
        const std::string k = "section:" + sec.label;
        if (!sec.locked || isExempt(k) || isExempt(sectionLockKey(sec))) continue;
        // Any equal section counts, not the first of that name: a song may have two called "Chorus" (MG-3558).
        if (std::find(after.sections.begin(), after.sections.end(), sec) == after.sections.end()) {
            out.push_back(k);
            continue;
        }
        // FR-006 (Round 5 fix): a locked section also locks the material in its bar range on every track, with the
        // MG-443 region bounds (notes by sounding interval, controller events by tick, chords by interval), so a
        // whole-score change cannot rewrite the notes of a locked section while keeping its record.
        if (sec.startBar < 0 || sec.bars <= 0 || sec.startBar > std::numeric_limits<int>::max() - sec.bars) continue;
        RegionLock span;
        span.start = before.timeMap.barToTick(sec.startBar);
        span.end = before.timeMap.barToTick(sec.startBar + sec.bars);
        span.kinds = kRegionAllKinds;
        if (regionMaterialChanged(before, after, span)) out.push_back(k);
    }
    for (auto& v : regionLockViolations(before, after, exempt)) out.push_back(std::move(v));  // MG-443
    if (!midi::sameTuning(before, after) && !pitchLocks(before, exempt).empty()) out.push_back(kTuningLockKey);  // MG-4818
    return out;
}

CreateResult CompositionState::create(mgl::Project initial, std::vector<IntentConstraint> constraints, StateLimits limits) {
    CreateResult r;
    if (limits.retainedSnapshots < 1 || limits.retainedSnapshots > 256 || limits.maxPending < 1 || limits.maxHistory < 1) {
        r.error = fail("orch.state.limit", "limits out of range (retained snapshots 1..256, pending and history >= 1)");
        return r;
    }
    if (auto e = validateConstraintSet(constraints, limits); !e.ok()) {
        r.error = e;
        return r;
    }
    std::unique_ptr<CompositionState> st(new CompositionState(limits));
    auto snap = std::make_shared<const Snapshot>(buildSnapshot(std::move(initial), std::move(constraints), 1, 0));
    st->current_ = snap;
    st->initial_ = snap;
    st->retained_[1] = snap;
    RevisionRecord rec;
    rec.sequence = 1;
    rec.contentRevision = snap->contentRevision;
    rec.author = kUserAuthor;
    rec.kind = "initial";
    rec.summary = "initial";
    st->history_.push_back(rec);
    r.state = std::move(st);
    return r;
}

SnapshotPtr CompositionState::current() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return current_;
}

SnapshotPtr CompositionState::snapshotAt(std::uint64_t sequence) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = retained_.find(sequence);
    return it == retained_.end() ? nullptr : it->second;
}

void CompositionState::retain(const SnapshotPtr& s) {
    retained_[s->sequence] = s;
    // keep the initial, the current and the `retainedSnapshots` most recent others
    std::vector<std::uint64_t> others;
    for (const auto& [seq, p] : retained_)
        if (seq != initial_->sequence && seq != current_->sequence) others.push_back(seq);
    if (others.size() > limits_.retainedSnapshots)
        for (std::size_t i = 0; i + limits_.retainedSnapshots < others.size(); ++i) retained_.erase(others[i]);
}

StageResult CompositionState::stage(const ChangeRequest& request) {
    StageResult out;
    auto refuse = [&](StateError e) {
        out.error = std::move(e);
        return out;
    };
    if (!isValidAuthor(request.author)) return refuse(fail("orch.state.invalid_request", "author must be \"user\" or a lowercase role id (1..32)"));
    if (request.rationale.size() > limits_.maxRationaleBytes) return refuse(fail("orch.state.limit", "rationale longer than " + std::to_string(limits_.maxRationaleBytes) + " bytes"));
    if (!mgl::isValidUtf8(request.rationale)) return refuse(fail("orch.state.invalid_request", "rationale is not UTF-8"));
    SnapshotPtr cur;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        cur = current_;
        const auto open = std::count_if(pending_.begin(), pending_.end(), [](const auto& kv) { return kv.second.info.status == PendingStatus::Pending; });
        if (static_cast<std::size_t>(open) >= limits_.maxPending) return refuse(fail("orch.state.limit", "too many pending changes"));
    }
    if (request.baseSequence != cur->sequence || request.baseRevision != cur->contentRevision)
        return refuse(fail("orch.state.stale", "the change was prepared on sequence " + std::to_string(request.baseSequence) + " but the current sequence is " +
                                                   std::to_string(cur->sequence) + "; re-read the snapshot and propose again"));
    if (request.kind != ChangeKind::LockUpdate && !request.lockEdits.empty())
        return refuse(fail("orch.state.invalid_request", "lock edits are only allowed in a lock update"));
    const bool constraintsAllowed = request.kind == ChangeKind::Transaction || request.kind == ChangeKind::PlanRevision || request.kind == ChangeKind::ConstraintUpdate;
    if (!constraintsAllowed && !request.constraintEdits.empty())
        return refuse(fail("orch.state.invalid_request", "constraint edits are not allowed in a " + changeKindName(request.kind)));

    mgl::Project next = cur->project;
    std::vector<std::string> exempt, locksChanged;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278
    switch (request.kind) {
        case ChangeKind::Transaction: {
            if (request.transaction.ops.empty()) return refuse(fail("orch.state.invalid_request", "transaction has no operations"));
            mgl::Transaction tx = request.transaction;
            if (tx.baseRevision.empty()) tx.baseRevision = request.baseRevision;
            if (tx.baseRevision != request.baseRevision) return refuse(fail("orch.state.stale", "transaction base revision differs from the request base"));
            auto rec = mgl::applyTransaction(next, tx);
            if (!rec.ok) return refuse(fail("orch.state.mgl", "the MGL transaction was refused", rec.diagnostics));
            engineSwaps = std::move(rec.engineSwaps);
            break;
        }
        case ChangeKind::PlanRevision: {
            if (!request.plan) return refuse(fail("orch.state.invalid_request", "plan revision without a plan"));
            mgl::CompileOptions o;
            o.seed = request.seed.value_or(cur->project.score.seed != 0 ? cur->project.score.seed : 1);
            // Resubmitting the same plan with the same seed is a no-op request (recompiling would only renumber notes).
            if (mgl::sameAst(*request.plan, cur->project.plan) && o.seed == cur->project.score.seed && request.constraintEdits.empty())
                return refuse(fail("orch.state.empty_change", "the plan and seed are unchanged"));
            o.base = &cur->project.score;
            const gen::PadBassGuard guard = gen::padBassGuardOf(cur->project.score);  // MG-1544: also when compiled fresh below
            o.guardPadBass = guard.on;
            o.oneNoteRiff = guard.oneNoteRiff;
            auto c = mgl::compile(*request.plan, o);
            // A plan that changes PPQ, tempo or meter cannot be compiled over the old time map (MG-157); it is compiled
            // fresh and the independent lock invariant below refuses it if any locked material would be lost.
            const bool timelineChanged = !c.ok() && std::any_of(c.diagnostics.begin(), c.diagnostics.end(),
                                                                [](const mgl::Diagnostic& d) { return d.code == "mgl.compile.timeline_mismatch"; });
            if (timelineChanged) {
                o.base = nullptr;
                c = mgl::compile(*request.plan, o);
            }
            if (!c.ok()) return refuse(fail("orch.state.mgl", "the revised plan does not compile over the current score", c.diagnostics));
            engineSwaps = mgl::engineSwaps(c);
            next.plan = *request.plan;
            next.score = std::move(*c.composition);
            keepImportOrigin(next.score, cur->project.score);  // MG-4036: also when compiled fresh
            keepSongRights(next.score, cur->project.score);  // MG-4351
            break;
        }
        case ChangeKind::ConstraintUpdate:
            if (request.constraintEdits.empty()) return refuse(fail("orch.state.invalid_request", "constraint update without edits"));
            break;
        case ChangeKind::LockUpdate: {
            if (request.author != kUserAuthor) return refuse(fail("orch.state.not_permitted", "only the user may lock or unlock material"));
            if (request.lockEdits.empty()) return refuse(fail("orch.state.invalid_request", "lock update without edits"));
            std::vector<std::string> identities;
            if (auto e = applyLockEdits(next.score, request.lockEdits, locksChanged, identities); !e.ok()) return refuse(e);
            // "section:Chorus" would also exempt the other locked Chorus; the identity keys name the one that was meant.
            for (const auto& k : locksChanged)
                if (k.rfind("section:", 0) != 0) exempt.push_back(k);
            exempt.insert(exempt.end(), identities.begin(), identities.end());
            break;
        }
        case ChangeKind::Revert: {
            SnapshotPtr target = snapshotAt(request.revertTo);
            if (!target) return refuse(fail("orch.state.evicted", "revision " + std::to_string(request.revertTo) + " is not retained"));
            next = target->project;
            break;
        }
    }
    std::vector<IntentConstraint> constraints = cur->constraints;
    std::vector<std::string> constraintsChanged;
    if (auto e = applyConstraintEdits(constraints, request.constraintEdits, request.author, limits_, constraintsChanged); !e.ok()) return refuse(e);
    if (auto v = lockViolations(cur->project.score, next.score, exempt); !v.empty())
        return refuse(fail("orch.state.lock_violation", "the change would alter locked material: " + joinList(v)));
    // Going back to an earlier state is never refused for how locked bars are heard (MG-3561).
    if (request.kind != ChangeKind::Revert)
        if (auto st = checkHeardAsBefore(cur->project.score, next.score, request.kind == ChangeKind::PlanRevision ? ControllerSource::PlanOnly : ControllerSource::Song); !st.ok())
            return refuse(fail("orch.state.lock_violation", st.error().message));

    ChangePreview preview;
    preview.diff = mgl::diffProjects(cur->project, next);
    preview.constraintsChanged = constraintsChanged;
    preview.locksChanged = locksChanged;
    preview.resultRevision = mgl::revisionOf(next);
    if (preview.diff.empty() && preview.resultRevision == cur->contentRevision && constraintsChanged.empty() && locksChanged.empty())
        return refuse(fail("orch.state.empty_change", "the change produces no difference"));
    preview.engineSwaps = std::move(engineSwaps);
    preview.summary = summarize(request.kind, preview.diff, constraintsChanged, locksChanged);
    auto result = std::make_shared<const Snapshot>(buildSnapshot(std::move(next), std::move(constraints), 0, 0));

    std::lock_guard<std::mutex> lock(mutex_);
    if (current_ != cur) return refuse(fail("orch.state.stale", "a change was committed while this one was being staged"));
    const auto open = std::count_if(pending_.begin(), pending_.end(), [](const auto& kv) { return kv.second.info.status == PendingStatus::Pending; });
    if (static_cast<std::size_t>(open) >= limits_.maxPending) return refuse(fail("orch.state.limit", "too many pending changes"));
    Pending p;
    p.info.id = "p" + std::to_string(nextPending_);
    p.info.author = request.author;
    p.info.kind = request.kind;
    p.info.baseSequence = request.baseSequence;
    p.info.baseRevision = request.baseRevision;
    p.info.rationale = request.rationale;
    p.info.preview = std::move(preview);
    p.result = std::move(result);
    out.pending = p.info;
    pending_.emplace(nextPending_++, std::move(p));
    return out;
}

StateError CompositionState::checkApproval(const Approval& approval) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return approvalError(approval);
}

StateError CompositionState::approvalError(const Approval& approval) const {
    const auto n = pendingNumber(approval.pendingId);
    const auto it = n ? pending_.find(*n) : pending_.end();
    if (it == pending_.end()) return fail("orch.state.unknown_pending", "no pending change '" + approval.pendingId + "'");
    const PendingInfo& info = it->second.info;
    if (info.status != PendingStatus::Pending)
        return fail("orch.state.not_pending", "change '" + info.id + "' is " + pendingStatusName(info.status));
    if (approval.approver.empty() || approval.contentRevision != info.baseRevision)
        return fail("orch.state.bad_approval", "an approval needs an approver and the content revision the change was staged on");
    if (current_->sequence != info.baseSequence || current_->contentRevision != info.baseRevision)
        return fail("orch.state.stale", "change '" + info.id + "' was staged on sequence " + std::to_string(info.baseSequence) +
                                            " but the current sequence is " + std::to_string(current_->sequence));
    if (history_.size() >= limits_.maxHistory) return fail("orch.state.limit", "revision history is full");
    return {};
}

CommitResult CompositionState::approve(const Approval& approval) {
    CommitResult out;
    std::lock_guard<std::mutex> lock(mutex_);
    out.error = approvalError(approval);
    if (!out.error.ok()) {
        if (out.error.code == "orch.state.stale") pending_.at(*pendingNumber(approval.pendingId)).info.status = PendingStatus::Stale;
        return out;
    }
    Pending& p = pending_.at(*pendingNumber(approval.pendingId));
    Snapshot s = *p.result;
    s.sequence = current_->sequence + 1;
    s.parent = current_->sequence;
    auto snap = std::make_shared<const Snapshot>(std::move(s));
    current_ = snap;
    retain(snap);
    RevisionRecord rec;
    rec.sequence = snap->sequence;
    rec.parent = snap->parent;
    rec.contentRevision = snap->contentRevision;
    rec.author = p.info.author;
    rec.kind = changeKindName(p.info.kind);
    rec.rationale = p.info.rationale;
    rec.approver = approval.approver;
    rec.pendingId = p.info.id;
    rec.summary = p.info.preview.summary;
    history_.push_back(std::move(rec));
    p.info.status = PendingStatus::Applied;
    p.result.reset();
    out.snapshot = snap;
    return out;
}

CommitResult CompositionState::takeLocks(const Composition& song) {
    CommitResult out;
    std::lock_guard<std::mutex> lock(mutex_);
    mgl::Project next = current_->project;
    next.score = withLocksOf(song, std::move(next.score));
    if (toJson(next.score).dump() == toJson(current_->project.score).dump()) {
        out.error = fail("orch.state.empty_change", "the locks are the same already");
        return out;
    }
    if (history_.size() >= limits_.maxHistory) {
        out.error = fail("orch.state.limit", "revision history is full");
        return out;
    }
    auto snap = std::make_shared<const Snapshot>(buildSnapshot(std::move(next), current_->constraints, current_->sequence + 1, current_->sequence));
    current_ = snap;
    retain(snap);
    RevisionRecord rec;
    rec.sequence = snap->sequence;
    rec.parent = snap->parent;
    rec.contentRevision = snap->contentRevision;
    rec.author = kUserAuthor;
    rec.kind = changeKindName(ChangeKind::LockUpdate);
    rec.summary = "locks taken over from the open song";
    history_.push_back(std::move(rec));
    out.snapshot = snap;
    return out;
}

StateError CompositionState::reject(const std::string& pendingId) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto n = pendingNumber(pendingId);
    auto it = n ? pending_.find(*n) : pending_.end();
    if (it == pending_.end()) return fail("orch.state.unknown_pending", "no pending change '" + pendingId + "'");
    if (it->second.info.status != PendingStatus::Pending)
        return fail("orch.state.not_pending", "change '" + pendingId + "' is " + pendingStatusName(it->second.info.status));
    it->second.info.status = PendingStatus::Rejected;
    it->second.result.reset();
    return {};
}

std::vector<PendingInfo> CompositionState::pending() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<PendingInfo> out;
    for (const auto& [k, p] : pending_) out.push_back(p.info);
    return out;
}

SnapshotPtr CompositionState::pendingResult(const std::string& pendingId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& [k, p] : pending_)
        if (p.info.id == pendingId && p.info.status == PendingStatus::Pending) return p.result;
    return nullptr;
}

std::vector<RevisionRecord> CompositionState::history() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return history_;
}

}  // namespace mg::orch
