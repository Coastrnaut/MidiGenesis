// Generation specialists in the AI song session (MG-614). See include/midigenesis/orchestration/specialist_stage.h.
#include "midigenesis/orchestration/specialist_stage.h"

#include <algorithm>
#include <cstdio>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/orchestration/bass_specialist.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/form_specialist.h"
#include "midigenesis/orchestration/melody_specialist.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/orchestration/rhythm_specialist.h"
#include "midigenesis/core/portable_math.h"  // MG-1246
#include "specialist_util.h"

namespace mg::orch {

namespace {

constexpr const char* kForm = "form_specialist";
constexpr const char* kMelody = "melody_specialist";
constexpr const char* kBass = "bass_specialist";
constexpr const char* kRhythm = "rhythm_specialist";
constexpr const char* kOrchestrator = "orchestrator";

bool isDrum(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }
bool isPitched(const Track& t) { return !isDrum(t) && t.role != TrackRole::Bass; }

// 1-based score bars [from, to] of a plan section.
struct Window {
    std::string section;
    int from = 0, to = 0;
};

std::vector<Window> windowsOf(const Snapshot& s) {
    std::vector<Window> out;
    for (const auto& p : detail::planSections(s.project.plan)) out.push_back({p.name, p.startBar, p.startBar + p.bars - 1});
    return out;
}

int notesIn(const Composition& c, const Track& t, const Window& w) {
    int n = 0;
    for (const auto& note : t.notes) {
        const int bar = detail::barOf(c, note.start);
        n += (bar >= w.from && bar <= w.to) ? 1 : 0;
    }
    return n;
}

// Windows (plan sections) in which the track has notes, in plan order.
std::vector<Window> playedWindows(const Snapshot& s, const Track& t) {
    std::vector<Window> out;
    for (const auto& w : windowsOf(s))
        if (notesIn(s.project.score, t, w) > 0) out.push_back(w);
    return out;
}

double medianPitch(const Track& t) {
    if (t.notes.empty()) return 0;
    std::vector<int> p;
    for (const auto& n : t.notes) p.push_back(n.pitch);
    std::nth_element(p.begin(), p.begin() + static_cast<std::ptrdiff_t>(p.size() / 2), p.end());
    return p[p.size() / 2];
}

SpecialistAssignment none(const std::string& role, std::string why) {
    SpecialistAssignment a;
    a.role = role;
    a.reason = std::move(why);
    return a;
}

SpecialistAssignment on(const std::string& role, const Track& t, const Window& w) {
    SpecialistAssignment a;
    a.role = role;
    a.track = t.name;
    a.section = w.section;
    a.fromBar = w.from;
    a.toBar = w.to;
    return a;
}

double round3(double v) { return std::round(v * 1000.0) / 1000.0; }

const std::string& titleOf(const std::string& role) {
    static const std::string fallback = "specialist";
    const auto* p = findRoleProfile(role);
    return p ? p->title : fallback;
}

std::optional<std::string> themeOf(const Snapshot& s, const std::string& track) {
    const auto* t = detail::planTrack(s.project.plan, track);
    if (!t || !t->theme) return std::nullopt;
    return *t->theme;
}

// The role's native candidate for its window, offline. Empty when the specialist API has none (reason in `why`); with a
// candidate `why` is empty or a note about it for the run log.
std::optional<std::pair<ChangeRequest, std::string>> nativeCandidate(const std::string& role, const Snapshot& s, const SpecialistAssignment& a,
                                                                      const RoleContext& offline, std::uint64_t seed, std::string& why) {
    if (role == kBass) {
        BassRequest r;
        r.track = a.track;
        r.section = a.section;
        r.candidates = 2;
        const auto res = proposeBassLines(s, r, offline);
        if (res.ok() && !res.candidates.empty())
            return std::make_pair(bassProposal(s, res.candidates.front()), "bass line for " + a.track + " in " + a.section + " (" + res.candidates.front().strategy + ")");
        why = res.ok() ? "no bass candidate kept" : res.error.code;
    } else if (role == kRhythm) {
        RhythmRequest r;
        r.track = a.track;
        r.section = a.section;
        r.candidates = 2;
        const auto res = proposeRhythms(s, r, offline);
        if (res.ok() && !res.candidates.empty())
            return std::make_pair(rhythmProposal(s, res.candidates.front()), "rhythm for " + a.track + " in " + a.section + " (" + res.candidates.front().strategy + ")");
        why = res.ok() ? "no rhythm candidate kept" : res.error.code;
    } else if (role == kOrchestrator) {
        OrcRequest r;
        r.track = a.track;
        r.section = a.section;
        r.candidates = 2;
        const auto res = proposeOrchestration(s, r, offline);
        if (res.ok() && !res.candidates.empty())
            return std::make_pair(orchestrationProposal(s, res.candidates.front()),
                                  "orchestration of " + a.track + " in " + a.section + " (" + res.candidates.front().strategy + ")");
        why = res.ok() ? "no orchestration candidate kept" : res.error.code;
    } else if (role == kForm) {
        const auto* t = detail::trackByName(s.project.score, a.track);
        const auto played = t ? playedWindows(s, *t) : std::vector<Window>{};
        if (played.size() >= 2 && played.front().section != a.section) {
            FormRequest r;
            r.device = "development";
            r.section = a.section;
            r.reference = played.front().section;
            r.track = a.track;
            r.candidates = 2;
            const auto res = proposeForm(s, r, offline);
            if (res.ok() && !res.candidates.empty())
                return std::make_pair(formProposal(s, res.candidates.front()),
                                      "develop " + a.section + " from " + r.reference + " on " + a.track + " (" + res.candidates.front().strategy + ")");
            why = res.ok() ? "no form candidate kept" : res.error.code;
        } else {
            why = "the track plays in one section only";
        }
    } else if (role == kMelody) {
        if (const auto theme = themeOf(s, a.track)) {
            const auto notes = themeNotes(s, *theme);
            if (notes && notes->size() >= 2) {
                MelodyRequest r;
                r.key = s.project.score.key;
                int lo = 127, hi = 0;
                for (const auto& n : *notes)
                    if (n.pitch) {
                        lo = std::min(lo, *n.pitch);
                        hi = std::max(hi, *n.pitch);
                    }
                r.low = std::max(0, std::min(lo, hi - 12) - 2);
                r.high = std::min(127, std::max(hi, r.low + 12) + 2);
                r.candidates = 2;
                RevisionConstraints rc;
                rc.preserveHead = 2;
                rc.maxLeap = 9;
                RoleContext mctx = offline;
                mctx.seed = seed;  // deterministic per session seed and role
                const auto res = reviseTheme(*notes, rc, r, mctx);
                if (res.ok() && !res.candidates.empty()) {
                    // MG-2370 FR-003: the run log says what the score of the kept candidate is; the proposal's text is unchanged.
                    char score[32];
                    std::snprintf(score, sizeof score, "%.2f", res.candidates.front().score);
                    why = "score of the new theme " + *theme + ": " + score + " (" + res.candidates.front().scoreBasis + ")";
                    return std::make_pair(melodyProposal(s, *theme, res.candidates.front()), "revise theme " + *theme + " of " + a.track + " (head kept)");
                }
                why = res.ok() ? "no theme candidate kept" : res.error.code;
            } else {
                why = "theme has fewer than 2 notes";
            }
        } else {
            why = "track plays no THEME";
        }
    }
    return std::nullopt;
}

}  // namespace

const std::vector<std::string>& specialistRoles() {
    static const std::vector<std::string> r = {kForm, kMelody, kBass, kRhythm, kOrchestrator};
    return r;
}

bool isSpecialistRole(std::string_view role) {
    const auto& r = specialistRoles();
    return std::find(r.begin(), r.end(), role) != r.end();
}

std::vector<std::string> aiSongSessionRoles() {
    // The runnable roles in their documented order without the plan stage: the default session's roles with the
    // specialists between the music theorist and the transition specialist.
    std::vector<std::string> v;
    const auto defaults = defaultSessionRoles();
    for (const auto& r : coordinatorRoles())
        if (isSpecialistRole(r) || std::find(defaults.begin(), defaults.end(), r) != defaults.end()) v.push_back(r);
    return v;
}

std::vector<AiSongRoleChoice> aiSongRoleChoices() {
    const auto defaults = aiSongSessionRoles();
    std::vector<AiSongRoleChoice> v;
    for (const auto& p : builtinRoleProfiles()) {
        AiSongRoleChoice c;
        c.role = p.id;
        c.title = p.title;
        c.alwaysOn = p.id == kReviewerRole || p.id == kCoordinatorRole;
        c.defaultOn = c.alwaysOn || std::find(defaults.begin(), defaults.end(), p.id) != defaults.end();
        v.push_back(std::move(c));
    }
    return v;
}

Result<std::vector<std::string>> aiSongRolesFor(const std::vector<std::string>& chosen) {
    using R = Result<std::vector<std::string>>;
    bool working = false;
    for (const auto& r : chosen) {
        if (!findRoleProfile(r)) return R::fail("orch.roles.unknown", "'" + r.substr(0, 32) + "' is not a role profile");
        if (r != kReviewerRole && r != kCoordinatorRole) working = true;
    }
    if (!working) return R::fail("orch.roles.empty", "choose at least one role besides the reviewer and the coordinator");
    auto has = [&](const std::string& r) { return std::find(chosen.begin(), chosen.end(), r) != chosen.end(); };
    std::vector<std::string> v;
    for (const auto& r : coordinatorRoles())
        if (has(r)) v.push_back(r);
    if (has(kCoordinatorRole)) v.emplace_back(kCoordinatorRole);
    return v;
}

std::vector<SongSpecialist> songSpecialists(const std::vector<std::string>& roleOrder, const std::vector<std::string>& skippedRoles,
                                            const std::vector<std::string>& startedRoles) {
    const auto holds = [](const std::vector<std::string>& roles, const std::string& role) {
        return std::find(roles.begin(), roles.end(), role) != roles.end();
    };
    // Who does the part when the specialist is not in the session.
    std::vector<SongSpecialist> list = {
        {"harmony_specialist", false, "the chords come from the plan; the music theorist may propose changes"},
        {"percussion_specialist", false, "the drum part comes from the plan; the rhythm specialist may propose changes"},
        {"counterpoint_specialist", false, "second voices come from the plan; no role checks or writes them"},
        {"expression_specialist", false, "loudness, timing and note lengths come from the plan; no role shapes them"}};
    for (auto& s : list) {
        if (!holds(roleOrder, s.role)) continue;
        s.run = holds(startedRoles, s.role);
        if (s.run)
            s.reason.clear();
        else
            s.reason = holds(skippedRoles, s.role) ? "the session had no steps left" : "the session ended before its turn";
    }
    return list;
}

std::vector<SongSpecialist> songSpecialistsWithoutRoles() {
    auto list = songSpecialists({}, {}, {});
    for (auto& s : list) s.reason = "this command makes the song from the plan and runs no role";
    return list;
}

std::string songSpecialistsText(const std::vector<SongSpecialist>& specialists) {
    std::string text;
    for (const auto& s : specialists) {
        if (s.run) continue;
        std::string name = s.role;
        std::replace(name.begin(), name.end(), '_', ' ');
        text += (text.empty() ? "Not run for this song: " : ", ") + name + " (" + s.reason + ")";
    }
    return text.empty() ? text : text + ".";
}

Json songSpecialistsJson(const std::vector<SongSpecialist>& specialists) {
    Json list = Json::array();
    for (const auto& s : specialists) {
        Json entry = Json::object();
        entry["role"] = s.role;
        entry["run"] = s.run;
        if (!s.run) entry["reason"] = s.reason;
        list.push(entry);
    }
    return list;
}

std::vector<SpecialistAssignment> assignSpecialists(const Snapshot& s) {
    const Composition& c = s.project.score;
    std::set<std::string> taken;
    auto firstWindow = [&](const Track& t) {
        const auto w = playedWindows(s, t);
        return w.empty() ? std::optional<Window>{} : std::optional<Window>{w.front()};
    };
    auto pick = [&](auto pred) -> const Track* {
        for (const auto& t : c.tracks)
            if (!taken.count(t.name) && pred(t) && firstWindow(t)) return &t;
        return nullptr;
    };
    std::map<std::string, SpecialistAssignment> by;
    // melody: the first lead track, else the highest pitched non-bass, non-drum track
    const Track* mel = pick([](const Track& t) { return t.role == TrackRole::Lead; });
    if (!mel) {
        for (const auto& t : c.tracks)
            if (isPitched(t) && firstWindow(t) && (!mel || medianPitch(t) > medianPitch(*mel))) mel = &t;
    }
    if (mel) {
        taken.insert(mel->name);
        by[kMelody] = on(kMelody, *mel, *firstWindow(*mel));
    } else {
        by[kMelody] = none(kMelody, "no track: the song has no pitched melody track with notes");
    }
    if (const Track* b = pick([](const Track& t) { return t.role == TrackRole::Bass; })) {
        taken.insert(b->name);
        by[kBass] = on(kBass, *b, *firstWindow(*b));
    } else {
        by[kBass] = none(kBass, "no track: the song has no bass track with notes");
    }
    if (const Track* d = pick([](const Track& t) { return isDrum(t); })) {
        taken.insert(d->name);
        by[kRhythm] = on(kRhythm, *d, *firstWindow(*d));
    } else {
        by[kRhythm] = none(kRhythm, "no track: the song has no drum track with notes");
    }
    if (const Track* o = pick([](const Track& t) { return isPitched(t); })) {
        taken.insert(o->name);
        by[kOrchestrator] = on(kOrchestrator, *o, *firstWindow(*o));
    } else {
        by[kOrchestrator] = none(kOrchestrator, "no track: no pitched accompaniment track is left");
    }
    // form: the last section of a remaining pitched track (else of the melody track, in a different section)
    const Track* f = pick([&](const Track& t) { return isPitched(t) && playedWindows(s, t).size() >= 2; });
    if (!f && mel && playedWindows(s, *mel).size() >= 2) f = mel;
    if (f) {
        const auto played = playedWindows(s, *f);
        by[kForm] = on(kForm, *f, played.back());
    } else {
        by[kForm] = none(kForm, "no track: no track plays in two or more sections");
    }
    std::vector<SpecialistAssignment> out;
    for (const auto& r : specialistRoles()) out.push_back(by[r]);
    return out;
}

Json specialistGuardFacts(const Snapshot& s, const SpecialistAssignment& a) {
    const Composition& c = s.project.score;
    Json j = Json::object();
    j["label"] = std::string(kGuardFactsLabel);
    j["track"] = a.track;
    j["section"] = a.section;
    int planBars = 0;
    for (const auto& p : detail::planSections(s.project.plan)) planBars += p.bars;
    int songBars = 0;
    for (const auto& sec : c.sections) songBars = std::max(songBars, sec.startBar + sec.bars);
    j["song_bars"] = songBars;
    j["plan_bars"] = planBars;
    const Track* t = a.track.empty() ? nullptr : detail::trackByName(c, a.track);
    std::vector<Note> notes = t ? t->notes : std::vector<Note>{};
    std::sort(notes.begin(), notes.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch > y.pitch; });
    j["notes"] = static_cast<std::int64_t>(notes.size());
    const bool drum = t && isDrum(*t);
    int lo = 127, hi = 0;
    std::set<int> bars;
    for (const auto& n : notes) {
        lo = std::min(lo, n.pitch);
        hi = std::max(hi, n.pitch);
        bars.insert(detail::barOf(c, n.start));
    }
    j["low"] = notes.empty() ? Json() : Json(lo);
    j["high"] = notes.empty() ? Json() : Json(hi);
    j["range"] = notes.empty() ? 0 : hi - lo;
    j["bars_covered"] = static_cast<std::int64_t>(bars.size());
    // the line: the highest note at each onset
    std::vector<int> line;
    for (std::size_t i = 0; i < notes.size(); ++i)
        if (i == 0 || notes[i].start != notes[i - 1].start) line.push_back(notes[i].pitch);
    if (drum || line.size() < 2) {
        j["stepwise_share"] = Json();
        j["interval_entropy"] = Json();
    } else {
        std::map<int, int> hist;
        int steps = 0;
        for (std::size_t i = 1; i < line.size(); ++i) {
            const int d = std::abs(line[i] - line[i - 1]);
            steps += (d >= 1 && d <= 2) ? 1 : 0;
            ++hist[std::min(d, 12)];
        }
        const double n = static_cast<double>(line.size() - 1);
        double h = 0;
        for (const auto& [k, v] : hist) {
            const double p = v / n;
            h -= p * pmath::log2(p);
        }
        j["stepwise_share"] = round3(steps / n);
        j["interval_entropy"] = round3(h / pmath::log2(13.0));  // normalized over 13 interval classes (0..12+)
    }
    // strong-beat chord tones: notes on beat 1 or 3 (4/4: half-bar) that belong to the sounding chord
    if (drum || notes.empty() || c.chords.empty()) {
        j["strong_beat_chord_tones"] = Json();
    } else {
        int strong = 0, fit = 0;
        for (const auto& n : notes) {
            const auto pos = c.timeMap.tickToBar(n.start);
            const Tick bar = c.timeMap.ticksPerBar(pos.bar);
            const Tick beat = c.timeMap.ticksPerBeat(pos.bar);
            if (beat <= 0 || pos.tickInBar % beat != 0 || (bar >= 4 * beat && (pos.tickInBar / beat) % 2 != 0)) continue;
            const ChordEvent* ch = nullptr;
            for (const auto& e : c.chords)
                if (n.start >= e.start && n.start < e.start + e.duration) ch = &e;
            if (!ch) continue;
            ++strong;
            fit += std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), n.pitch % 12) != ch->pitchClasses.end() ? 1 : 0;
        }
        j["strong_beat_chord_tones"] = strong ? Json(round3(static_cast<double>(fit) / strong)) : Json();
    }
    // register overlap: share of the track's notes inside another pitched track's pitch range
    if (drum || notes.empty()) {
        j["register_overlap"] = Json();
    } else {
        std::vector<std::pair<int, int>> others;
        for (const auto& o : c.tracks) {
            if (o.name == a.track || isDrum(o) || o.notes.empty()) continue;
            int l = 127, h = 0;
            for (const auto& n : o.notes) {
                l = std::min(l, n.pitch);
                h = std::max(h, n.pitch);
            }
            others.push_back({l, h});
        }
        int inside = 0;
        for (const auto& n : notes)
            inside += std::any_of(others.begin(), others.end(), [&](const auto& r) { return n.pitch >= r.first && n.pitch <= r.second; }) ? 1 : 0;
        j["register_overlap"] = round3(static_cast<double>(inside) / static_cast<double>(notes.size()));
    }
    return j;
}

SpecialistOutput runSpecialist(const std::string& role, const Snapshot& s, const RoleContext& ctx, std::uint64_t seed) {
    SpecialistOutput out;
    for (const auto& a : assignSpecialists(s))
        if (a.role == role) out.assignment = a;
    const auto& a = out.assignment;
    if (a.role.empty()) {
        out.notes.push_back("not a specialist role");
        return out;
    }
    // MG-3843: the provenance names the role, so every request it makes carries the MG-833 role label (askProvider).
    out.provenance.role = a.role;
    if (a.track.empty()) {
        out.notes.push_back(a.reason + "; analysis only");
        return out;
    }
    out.facts = specialistGuardFacts(s, a);
    out.notes.push_back("guard facts (" + std::string(kGuardFactsLabel) + ") for " + a.track + " in " + a.section + ": " + out.facts.dump());
    // Provider consultation (MG-611 tool loop when tools are attached): the role's window and its guard facts.
    Json brief = Json::object();
    brief["role"] = role;
    brief["track"] = a.track;
    brief["section"] = a.section;
    brief["from_bar"] = a.fromBar;
    brief["to_bar"] = a.toBar;
    brief["task"] = "Improve this track in this section only. Use the guard facts; stage a change with the propose tool if it helps.";
    brief["guard_facts"] = out.facts;
    if (role == kMelody) {
        // MG-625: the melody role sees the chord on every beat of its window (lab K5), so strong beats can land on
        // chord tones. Bars are score bars (1-based); at most 64 slots.
        const Composition& c = s.project.score;
        std::vector<MelodyChordSlot> slots;
        int beatsPerBar = 4;
        for (int b = a.fromBar; b >= 1 && b <= a.toBar && slots.size() < 64; ++b) {
            const Tick start = c.timeMap.barToTick(b - 1);
            const Tick beat = c.timeMap.ticksPerBeat(b - 1);
            const Tick len = c.timeMap.ticksPerBar(b - 1);
            if (beat <= 0 || len <= 0) break;
            beatsPerBar = static_cast<int>(len / beat);
            for (int k = 0; k < beatsPerBar && slots.size() < 64; ++k) {
                const Tick t = start + static_cast<Tick>(k) * beat;
                for (const auto& e : c.chords)
                    if (t >= e.start && t < e.start + e.duration) {
                        slots.push_back(MelodyChordSlot{b, k + 1, e.symbol, e.pitchClasses});
                        break;
                    }
            }
        }
        if (!slots.empty()) brief["chords_per_beat"] = formatChordSlots(slots, beatsPerBar);
    }
    // MG-628: the specialist's commentary prompt carries the songwriter rules of its part (role.commentary.system v2).
    const std::string commentary = detail::providerCommentary(ctx, titleOf(role), brief, out.provenance, role);
    if (!commentary.empty()) out.notes.push_back("commentary: " + commentary);
    // Native candidate (offline) for the window, else a deterministic regeneration of the window.
    RoleContext offline = ctx;
    offline.provider = nullptr;
    offline.tools.reset();
    std::string why;
    auto cand = nativeCandidate(role, s, a, offline, seed, why);
    if (cand) {
        if (!why.empty()) out.notes.push_back(std::move(why));
        cand->first.author = role;
        out.proposals.push_back(std::move(*cand));
        return out;
    }
    out.notes.push_back("no native candidate (" + why + "); proposing a regeneration of the window");
    const auto* pt = detail::planTrack(s.project.plan, a.track);
    const auto engine = pt ? detail::engineIn(*pt, a.section) : std::nullopt;
    if (!engine || engine->empty()) {
        out.notes.push_back("no regeneration: " + a.track + " has no engine in " + a.section);
        return out;
    }
    ChangeRequest req = requestOn(s, role, ChangeKind::Transaction);
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::RegeneratePhrase;
    op.track = a.track;
    op.section = a.section;
    op.seed = seed;
    req.transaction.baseRevision = s.contentRevision;
    req.transaction.ops.push_back(op);
    req.rationale = titleOf(role) + ": regenerate " + a.track + " in " + a.section + " with seed " + std::to_string(seed);
    out.proposals.push_back({std::move(req), "regenerate " + a.track + " in " + a.section + " (seed " + std::to_string(seed) + ")"});
    return out;
}

}  // namespace mg::orch
