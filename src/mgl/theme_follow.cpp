// MGL harmony-aware themes (MG-620). Contract: specs/620-mg-620-harmony-aware-themes/contracts/theme-follow.md.
#include "midigenesis/mgl/theme_follow.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/theory/theory.h"
#include "scale_steps.h"

namespace mg::mgl {
namespace {

std::string ratText(const Rational& r) { return r.den == 1 ? std::to_string(r.num) : std::to_string(r.num) + "/" + std::to_string(r.den); }

int foldMidi(int p) {
    while (p > 127) p -= 12;
    while (p < 0) p += 12;
    return p;
}

const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const auto& c : chords)
        if (c.start <= t && t < c.start + c.duration) cur = &c;  // last match, as docs/lab/songs/fit.py
    return cur;
}

bool isChordTone(const ChordEvent& c, int pitch) {
    return std::find(c.pitchClasses.begin(), c.pitchClasses.end(), ((pitch % 12) + 12) % 12) != c.pitchClasses.end();
}

// Nearest chord tone; ties: nearer the previous realized pitch, then lower.
int snap(int pitch, const ChordEvent& c, const std::optional<int>& prev) {
    for (int d = 1; d <= 11; ++d) {
        const int lo = pitch - d, hi = pitch + d;
        const bool okLo = lo >= 0 && isChordTone(c, lo);
        const bool okHi = hi <= 127 && isChordTone(c, hi);
        if (okLo && okHi) {
            if (prev && std::abs(hi - *prev) < std::abs(lo - *prev)) return hi;
            return lo;
        }
        if (okLo) return lo;
        if (okHi) return hi;
    }
    return pitch;
}

int transpose(int pitch, const ChordEvent& c, const KeySignature& key, const std::vector<int>* iv) {
    const int rel = ((c.root - key.tonic) % 12 + 12) % 12;
    if (iv && !iv->empty()) {
        const auto it = std::find(iv->begin(), iv->end(), rel);
        if (it != iv->end()) {
            const int n = static_cast<int>(iv->size());
            const int d = static_cast<int>(it - iv->begin());
            const int steps = (d < n - d) ? d : -(n - d);  // smallest move, ties down
            // the pitch's diatonic degree relative to the tonic in the pitch's own octave layout
            const int tonicBase = ((key.tonic % 12) + 12) % 12;
            return foldMidi(moveBySteps(pitch, steps, tonicBase, *iv));
        }
    }
    const int shift = rel >= 6 ? rel - 12 : rel;  // -6..+5
    return foldMidi(pitch + shift);
}

// MG-2592: the chord's own pitch class for a role (0 root, 1 third, 2 fifth, 3 seventh) as an interval above its root;
// none when the chord has no such tone (a seventh role over a triad lands on the root an octave up).
std::optional<int> roleInterval(const ChordEvent& c, int role) {
    if (role == 0) return 0;
    static const int lo[] = {0, 3, 6, 9}, hi[] = {0, 4, 8, 11};
    for (int iv = lo[role]; iv <= hi[role]; ++iv)
        for (int pc : c.pitchClasses)
            if ((((pc - c.root) % 12) + 12) % 12 == iv) return iv;
    return std::nullopt;
}

int nearestWithPc(int pc, int around) {  // the pitch of class pc nearest `around`; ties lower
    const int base = around - ((((around - pc) % 12) + 12) % 12);  // at or below
    return (around - base) <= (base + 12 - around) ? base : base + 12;
}

void followRelative(std::vector<Note>& notes, const std::vector<ChordEvent>& chords, const KeySignature& key, const std::vector<int>* iv) {
    const int tonic = ((key.tonic % 12) + 12) % 12;
    static const std::vector<int> kMajor{0, 2, 4, 5, 7, 9, 11};
    const std::vector<int>& sc = iv && iv->size() >= 7 ? *iv : kMajor;
    const int roles[] = {0, sc[2], sc[4], sc[6]};
    std::optional<int> prevOrig, prevReal;  // the preceding role note, as written and as realised
    for (auto& n : notes) {
        const ChordEvent* c = chordAt(chords, n.start);
        if (!c || c->pitchClasses.empty()) continue;
        const int d = (((n.pitch - tonic) % 12) + 12) % 12;
        int role = -1;
        for (int r = 0; r < 4; ++r)
            if (roles[r] == d) role = r;
        if (role >= 0) {
            const int refRoot = n.pitch - roles[role];
            const int root = nearestWithPc(((c->root % 12) + 12) % 12, refRoot);
            const auto rv = roleInterval(*c, role);
            const int out = foldMidi(root + (rv ? *rv : 12));
            prevOrig = n.pitch;
            prevReal = out;
            n.pitch = out;
            continue;
        }
        if (!prevOrig) {  // before any role: measured from the reference root below the note
            prevOrig = n.pitch - d;
            prevReal = nearestWithPc(((c->root % 12) + 12) % 12, *prevOrig);
        }
        if (std::find(sc.begin(), sc.end(), d) != sc.end()) {
            const int k = absoluteDegree(n.pitch, tonic, sc) - absoluteDegree(*prevOrig, tonic, sc);
            n.pitch = foldMidi(moveBySteps(*prevReal, k, tonic, sc));
        } else {
            n.pitch = foldMidi(*prevReal + (n.pitch - *prevOrig));
        }
    }
}

}  // namespace

bool themeFitsLoop(const Rational& theme, const Rational& loop) {
    if (theme.num <= 0 || loop.num <= 0 || theme.den <= 0 || loop.den <= 0) return true;
    const Rational a = loop / theme;  // whole number of themes per loop?
    const Rational b = theme / loop;  // whole number of loops per theme?
    return a.den == 1 || b.den == 1;
}

bool isStrongBeat(const MusicalTimeline& tl, Tick tick) {
    auto bp = tl.tickToPosition(tick);
    if (!bp.ok()) return false;
    const auto& b = bp.value();
    if (b.beat == Rational(1, 1)) return true;
    int num = 4;
    for (const auto& s : tl.segments())
        if (s.startBar <= b.bar) num = s.numerator;
    return num == 4 && b.beat == Rational(3, 1);
}

bool followsHarmony(const TrackStmt& t) {
    if (t.engine || !t.follow || t.follow->kind != FollowKind::Harmony) return false;
    // a THEME on the track or (MG-617) in a section override
    return t.theme || std::any_of(t.overrides.begin(), t.overrides.end(), [](const SectionOverride& o) { return o.theme.has_value(); });
}

void followHarmony(std::vector<Note>& notes, const std::vector<ChordEvent>& chords, const MusicalTimeline& tl, const KeySignature& key, FollowMode mode) {
    std::optional<int> prev;
    const auto scale = theory::findScale(key.scale);
    const std::vector<int>* iv = scale.ok() ? &scale.value().intervals : nullptr;
    if (mode == FollowMode::Relative) {
        followRelative(notes, chords, key, iv);
        return;
    }
    for (auto& n : notes) {
        const ChordEvent* c = chordAt(chords, n.start);
        if (c && !c->pitchClasses.empty()) {
            if (mode == FollowMode::Transpose) n.pitch = transpose(n.pitch, *c, key, iv);
            else if (!isChordTone(*c, n.pitch) && isStrongBeat(tl, n.start)) n.pitch = snap(n.pitch, *c, prev);
        }
        prev = n.pitch;
    }
}

std::optional<ThemeLoop> themeLoopOf(const Document& doc, const ArrangementSection& sec, const std::string& theme, const std::vector<MotifNote>& notes,
                                     const MusicalTimeline& tl) {
    const std::string name = sec.harmony.value_or("main");
    const auto h = std::find_if(doc.harmonies.begin(), doc.harmonies.end(), [&](const HarmonyStmt& x) { return x.name == name; });
    if (h == doc.harmonies.end()) return std::nullopt;
    const auto loopBars = static_cast<std::int64_t>(expandHarmonyBars(*h).size());
    const auto perBar = tl.ticksPerBar(sec.startBar);
    if (loopBars <= 0 || !perBar.ok()) return std::nullopt;
    ThemeLoop out;
    out.loop = tl.ticksToWholeNotes(perBar.value() * loopBars);
    out.theme = placedThemeLength(doc, theme, totalLength(notes), tl.ticksToWholeNotes(perBar.value()));
    out.fits = themeFitsLoop(out.theme, out.loop);
    return out;
}

bool repeatsLoopBlindly(const Document& doc, const TrackStmt& track, const ArrangementTrack& arranged, const ArrangementSection& sec,
                        const std::string& theme, const std::vector<MotifNote>& notes, const MusicalTimeline& tl) {
    if (followsHarmony(track) || arranged.role == TrackRole::Drums || arranged.role == TrackRole::Percussion ||
        arranged.channel == kPercussionChannel + 1)
        return false;
    const auto loop = themeLoopOf(doc, sec, theme, notes, tl);
    return loop && !loop->fits;
}

std::vector<std::size_t> repeatsFollowHarmony(std::vector<Note>& notes, std::size_t repeatsFrom, const std::vector<ChordEvent>& chords,
                                              const MusicalTimeline& tl, const KeySignature& key) {
    std::vector<std::size_t> changed;
    if (repeatsFrom >= notes.size()) return changed;
    std::vector<Note> repeats(notes.begin() + static_cast<std::ptrdiff_t>(repeatsFrom), notes.end());
    followHarmony(repeats, chords, tl, key, FollowMode::Snap);
    for (std::size_t i = 0; i < repeats.size(); ++i)
        if (repeats[i].pitch != notes[repeatsFrom + i].pitch) {
            notes[repeatsFrom + i].pitch = repeats[i].pitch;
            changed.push_back(repeatsFrom + i);
        }
    return changed;
}

std::vector<Diagnostic> themeLoopDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl) {
    std::vector<Diagnostic> out;
    std::map<std::string, std::pair<std::size_t, std::set<Tick>>> seen;  // MG-4024: the message, and every section start it holds for
    for (const auto& cell : a.cells) {
        if (cell.muted || !cell.engine.empty() || cell.track >= doc.tracks.size() || cell.section >= a.sections.size()) continue;
        const auto& t = doc.tracks[cell.track];
        if (t.engine || cell.theme.empty()) continue;  // MG-617: the cell's theme (section override THEME, else track THEME)
        const std::string* theme = &cell.theme;
        const std::vector<MotifNote>* notes = nullptr;
        std::string path;
        SourceLocation loc;
        if (auto m = motifs.motifs.find(*theme); m != motifs.motifs.end()) notes = &m->second.notes;
        else if (auto p = motifs.phrases.find(*theme); p != motifs.phrases.end()) notes = &p->second.notes;
        if (!notes || notes->empty()) continue;
        if (std::none_of(notes->begin(), notes->end(), [](const MotifNote& n) { return n.pitch.has_value(); })) continue;
        for (std::size_t i = 0; i < doc.themes.size(); ++i)
            if (doc.themes[i].name == *theme) { loc = doc.themes[i].loc; path = "/themes/" + std::to_string(i); }
        for (std::size_t i = 0; i < doc.phrases.size(); ++i)
            if (doc.phrases[i].name == *theme) { loc = doc.phrases[i].loc; path = "/phrases/" + std::to_string(i); }
        const auto& sec = a.sections[cell.section];
        const std::string hname = sec.harmony.value_or("main");
        const auto lengths = themeLoopOf(doc, sec, *theme, *notes, tl);
        if (!lengths) continue;
        const Rational loop = lengths->loop, themeLen = lengths->theme;
        if (lengths->fits) continue;
        const auto [known, first] = seen.try_emplace(*theme + "|" + hname, out.size(), std::set<Tick>{});
        known->second.second.insert(sec.startTick);
        if (!first) {
            out[known->second.first].place->places = known->second.second.size();
            continue;
        }
        Diagnostic d;
        d.severity = Severity::Warning;
        d.code = "mgl.compile.theme_loop";
        d.message = "THEME " + *theme + " lasts " + ratText(themeLen) + " whole notes but harmony " + hname + " loops every " + ratText(loop) +
                    " whole notes, so the melody starts each cycle over a different chord (track '" + t.name + "')";
        d.hint = "make the theme " + ratText(loop) + " whole notes long (or a whole fraction or multiple of it), change the harmony loop" +
                 std::string(followsHarmony(t) ? "" : ", or add FOLLOW HARMONY to track " + t.name + " so its strong beats land on chord tones");
        d.path = path;
        d.location = loc;
        d.place = WarningPlace{};  // MG-4024
        d.place->lane = t.name;
        d.place->tick = sec.startTick;
        d.place->places = 1;
        out.push_back(std::move(d));
    }
    return out;
}

int keyChangeShift(const std::vector<ChordSpan>& spans, int songTonic, Tick tick) {
    const ChordSpan* inForce = nullptr;
    for (const auto& sp : spans) {
        if (sp.start > tick) break;
        inForce = &sp;
    }
    if (!inForce || inForce->key.tonic.empty()) return 0;
    auto pc = theory::pitchClassFromName(inForce->key.tonic);
    if (!pc.ok()) return 0;
    int d = ((pc.value() - songTonic) % 12 + 12) % 12;
    if (d >= 6) d -= 12;
    return d;
}

void followKeyChanges(std::vector<Note>& notes, const std::vector<ChordSpan>& spans, int songTonic) {
    for (auto& n : notes) {
        const int d = keyChangeShift(spans, songTonic, n.start);
        if (d == 0) continue;
        int p = n.pitch + d;
        while (p > 127) p -= 12;
        while (p < 0) p += 12;
        n.pitch = p;
    }
}

}  // namespace mg::mgl
