// MG-3540 lane export: see export/lane_export.h.
#include "midigenesis/export/lane_export.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <optional>
#include <set>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace {

std::string lowered(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return s;
}
std::string partName(const Track& t) { return t.name.empty() ? roleName(t.role) : t.name; }
std::string quoted(const std::string& s) { return "\"" + s + "\""; }
bool isDrumPart(const Track& t) {
    return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || (t.channel & 0x0F) == kPercussionChannel;
}

// What a General MIDI program sounds like, as the layouts' phrases call it. Empty: it says too little about a lane.
std::string soundPhrase(int program) {
    struct Family { int last; const char* phrase; };
    static constexpr Family kFamilies[] = {
        {7, "piano"}, {15, "bells"}, {23, "organ"}, {25, "acoustic guitar"}, {27, "clean guitar"}, {31, ""}, {37, "bass"}, {39, "synth bass"},
        {47, "strings"}, {51, "strings"}, {54, "choir"}, {55, "stabs"}, {63, "brass"}, {79, "winds"}, {87, "lead"}, {95, "pad"}, {103, "effects"},
        {111, ""}, {112, "bells"}, {115, "percussion"}, {116, "impacts"}, {117, "toms"}, {118, "percussion"}, {119, "reverse"}, {127, "effects"}};
    for (const auto& f : kFamilies)
        if (program <= f.last) return f.phrase;
    return {};
}
// Program 0 is also what a part without any program has, so it is a hint for piano parts only.
bool soundFits(const Lane& lane, const Track& t) {
    const auto sound = nameWords(soundPhrase(t.program));
    if (sound.empty() || (t.program == 0 && t.role != TrackRole::Piano)) return false;
    return std::any_of(lane.words.begin(), lane.words.end(), [&](const std::string& phrase) {
        const auto words = nameWords(phrase);
        return std::equal(words.begin(), words.end(), sound.begin(), sound.end(), sameWord);
    });
}

// The notes that one part brings to one lane.
struct Share {
    std::size_t part = 0;  // index into Composition::tracks
    std::vector<Note> notes;
    bool split = false;    // only one drum group of the part
};
struct Target {
    LaneTrack lane;
    std::vector<Share> shares;
    std::set<std::string> phrases;  // the phrases that brought parts here
};

// ---------------- placing the parts ----------------
class Placement {
public:
    Placement(const Composition& c, const LaneLayout& layout) : c_(c), layout_(layout) {
        for (const auto& l : layout.lanes) {
            Target t;
            t.lane.number = l.number;
            t.lane.name = l.name;
            t.lane.color = l.color;
            t.lane.description = l.description;
            targets.push_back(std::move(t));
        }
        next_ = layout.lanes.back().number + 1;
        parts.resize(c.tracks.size());
    }

    std::vector<Target> targets;  // the layout's lanes, then the extra tracks
    std::vector<LanePart> parts;

    Target* target(int number) {
        for (auto& t : targets)
            if (t.lane.number == number) return &t;
        return nullptr;
    }
    void put(std::size_t part, Target& t, std::vector<Note> notes, const std::string& reason, bool split = false) {
        auto& p = parts[part];
        if (p.reason.empty()) p.reason = reason;
        p.lanes.emplace_back(t.lane.number, static_cast<int>(notes.size()));
        t.shares.push_back({part, std::move(notes), split});
    }
    void putOnOwnTrack(std::size_t part, std::vector<Note> notes, bool split) {
        Target t;
        t.lane.number = next_++;
        t.lane.name = partName(c_.tracks[part]);
        t.lane.extra = true;
        targets.push_back(std::move(t));
        put(part, targets.back(), std::move(notes), "none", split);
    }

    // The lane whose phrase has the most words of the part's name; of two equal ones the lane that fits the sound too. A
    // lane that another phrase has filled is taken: two different parts do not share an instrument by chance.
    bool byWords(std::size_t part) {
        const std::string name = partName(c_.tracks[part]);
        std::size_t best = 0;
        const Lane* lane = nullptr;
        std::string phrase;
        for (const auto& l : layout_.lanes)
            for (const auto& w : l.words)
                if (const std::size_t fit = 2 * nameWords(w).size() + (soundFits(l, c_.tracks[part]) ? 1 : 0); phraseFits(w, name) && fit > best) {
                    best = fit;
                    lane = &l;
                    phrase = w;
                }
        if (!lane) return false;
        Target& t = *target(lane->number);
        if (!t.shares.empty() && (!t.phrases.count(phrase) || mixes(t, part))) return false;  // the later rules may find a free lane
        put(part, t, c_.tracks[part].notes, "words");
        t.phrases.insert(phrase);
        return true;
    }
    // Drums and other parts need different channels and instruments, so no rule puts them on one lane.
    bool mixes(const Target& t, std::size_t part) const {
        return std::any_of(t.shares.begin(), t.shares.end(), [&](const Share& s) { return isDrumPart(c_.tracks[s.part]) != isDrumPart(c_.tracks[part]); });
    }
    // Every note of a drum part goes to the lane of its drum group; several drum parts share these lanes.
    void byDrumGroup(std::size_t part) {
        std::map<int, std::vector<Note>> perLane;
        std::vector<Note> rest;
        for (const auto& n : c_.tracks[part].notes) {
            const std::string group = drumGroup(n.pitch);
            const auto lane = std::find_if(layout_.lanes.begin(), layout_.lanes.end(), [&](const Lane& l) {
                return std::find(l.drums.begin(), l.drums.end(), group) != l.drums.end();
            });
            if (lane == layout_.lanes.end() || mixes(*target(lane->number), part)) rest.push_back(n);
            else perLane[lane->number].push_back(n);
        }
        for (auto& [number, notes] : perLane) put(part, *target(number), std::move(notes), "drum group", true);
        if (!rest.empty()) putOnOwnTrack(part, std::move(rest), !perLane.empty());
    }
    // A free lane whose phrases name the sound of the part's program.
    bool bySound(std::size_t part) {
        for (const auto& l : layout_.lanes) {
            Target& lane = *target(l.number);
            if (!lane.shares.empty() || !soundFits(l, c_.tracks[part])) continue;
            put(part, lane, c_.tracks[part].notes, "sound");
            return true;
        }
        return false;
    }
    void byRole(std::size_t part) {
        const Track& t = c_.tracks[part];
        for (const auto& l : layout_.lanes) {
            Target& lane = *target(l.number);
            if (!lane.shares.empty() || std::find(l.roles.begin(), l.roles.end(), t.role) == l.roles.end()) continue;
            put(part, lane, t.notes, "role");
            return;
        }
        putOnOwnTrack(part, t.notes, false);
    }

private:
    const Composition& c_;
    const LaneLayout& layout_;
    int next_ = 0;
};

// The part an assignment names: by name first, then by number. Several parts may have the same name.
std::vector<std::size_t> assignedParts(const Composition& c, const std::string& text) {
    std::vector<std::size_t> out;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (lowered(partName(c.tracks[i])) == lowered(text)) out.push_back(i);
    const bool number = !text.empty() && text.size() <= 4 && text.find_first_not_of("0123456789") == std::string::npos;
    if (out.empty() && number) {
        const auto n = static_cast<std::size_t>(std::stoi(text));
        if (n >= 1 && n <= c.tracks.size()) out.push_back(n - 1);
    }
    return out;
}

// ---------------- joining the parts of one lane ----------------
struct Joined {
    std::vector<Note> notes;
    std::vector<std::size_t> partOf;  // the part whose playing style each note has
    std::vector<bool> several;        // whether several parts play the note
    int cut = 0;                      // notes that end early because another part plays the key again
};
// Two parts that play the same key at the same moment (a layered guitar) give one note. It is as long as the longer one and
// has the loudness and the playing style of the louder one. Starts up to a 64th note apart count as the same moment. Notes of
// one part are never joined.
Joined joinNotes(const std::vector<Share>& shares, int ppq, int& doubled) {
    struct From { Note note; std::size_t part; };
    std::vector<From> all;
    for (const auto& s : shares)
        for (const auto& n : s.notes) all.push_back({n, s.part});
    std::stable_sort(all.begin(), all.end(), [](const From& a, const From& b) {
        return std::tie(a.note.start, a.note.pitch, a.part) < std::tie(b.note.start, b.note.pitch, b.part);
    });
    struct Kept { std::size_t at; std::set<std::size_t> parts; };
    std::map<int, Kept> last;  // key -> the last written note of that key
    Joined j;
    auto& out = j.notes;
    for (const auto& x : all) {
        const auto it = last.find(x.note.pitch);
        if (it != last.end() && x.note.start - out[it->second.at].start <= ppq / 16 && !it->second.parts.count(x.part)) {
            Note& kept = out[it->second.at];
            kept.duration = std::max(kept.end(), x.note.end()) - kept.start;
            if (x.note.velocity > kept.velocity) {
                kept.velocity = x.note.velocity;
                kept.articulation = x.note.articulation;
                j.partOf[it->second.at] = x.part;
            }
            j.several[it->second.at] = true;
            it->second.parts.insert(x.part);
            ++doubled;
            continue;
        }
        const bool otherPart = it != last.end() && it->second.parts != std::set<std::size_t>{x.part};
        j.cut += otherPart && out[it->second.at].end() > x.note.start ? 1 : 0;
        last[x.note.pitch] = {out.size(), {x.part}};
        out.push_back(x.note);
        j.partOf.push_back(x.part);
        j.several.push_back(false);
    }
    return j;
}

// Says which notes end early, and whose playing style the joined notes have: an open chord may have won over a muted one.
void reportJoined(const Composition& c, const LaneTrack& lane, const Joined& j, std::vector<std::string>& lines) {
    if (j.cut > 0)
        lines.push_back("lane " + std::to_string(lane.number) + " " + quoted(lane.name) + ": " + std::to_string(j.cut) +
                        " notes end early, because another part of the lane plays the same key again");
    std::map<std::size_t, int> kept;  // part -> joined notes with its style
    int several = 0;
    for (std::size_t i = 0; i < j.notes.size(); ++i)
        if (j.several[i]) {
            ++kept[j.partOf[i]];
            ++several;
        }
    if (several == 0) return;
    std::string line = "lane " + std::to_string(lane.number) + " " + quoted(lane.name) + ": " + std::to_string(several) +
                       " notes are played by several parts at once and written once, in the playing style of the louder part:";
    for (const auto& [part, n] : kept) line += (line.back() == ':' ? " " : ", ") + std::to_string(n) + " as " + quoted(partName(c.tracks[part]));
    lines.push_back(line);
}

// ---------------- the instrument of a lane (MG-3541) ----------------
// Moves keys as the lane's note map says. Two keys of one part that arrive on one key at the same moment (a layered kick) give
// one note, as in joinNotes, and it counts as doubled.
void mapKeys(const Composition& c, const Lane& lane, int ppq, std::vector<Share>& shares, LaneTrack& report) {
    if (lane.noteMap.empty()) return;
    report.mapped = 0;
    for (auto& s : shares) {
        std::map<int, int> to;  // an entry with a word of this part's name comes first, so it stays
        for (const auto& m : lane.noteMap)
            if (!m.word.empty() && phraseFits(m.word, partName(c.tracks[s.part]))) to.emplace(m.from, m.to);
        for (const auto& m : lane.noteMap)
            if (m.word.empty()) to.emplace(m.from, m.to);
        std::stable_sort(s.notes.begin(), s.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        struct Kept { std::size_t at; std::set<int> from; };
        std::map<int, Kept> last;  // new key -> the last note on it and the keys it stands for
        std::vector<Note> out;
        for (Note n : s.notes) {
            const int from = n.pitch;
            if (const auto it = to.find(from); it != to.end()) {
                n.pitch = it->second;
                ++*report.mapped;
            }
            if (const auto k = last.find(n.pitch); k != last.end() && n.start - out[k->second.at].start <= ppq / 16 && !k->second.from.count(from)) {
                Note& kept = out[k->second.at];
                kept.duration = std::max(kept.end(), n.end()) - kept.start;
                if (n.velocity > kept.velocity) {
                    kept.velocity = n.velocity;
                    kept.articulation = n.articulation;
                }
                k->second.from.insert(from);
                ++report.doubled;
                continue;
            }
            last[n.pitch] = {out.size(), {from}};
            out.push_back(n);
        }
        s.notes = std::move(out);
    }
}

void countRange(const Lane& lane, const std::vector<Note>& notes, LaneTrack& report) {
    if (!lane.range) return;
    report.range = lane.range;
    for (const auto& n : notes) {
        report.lowest = report.lowest < 0 ? n.pitch : std::min(report.lowest, n.pitch);
        report.highest = std::max(report.highest, n.pitch);
        report.outOfRange += n.pitch < lane.range->first || n.pitch > lane.range->second ? 1 : 0;
    }
}

// The switch for a note: a word in the part's name decides first, then the note's articulation.
const LaneKeySwitch* switchFor(const Lane& lane, const std::string& part, Articulation articulation) {
    for (const auto& k : lane.keySwitches)
        if (!k.word.empty() && phraseFits(k.word, part)) return &k;
    for (const auto& k : lane.keySwitches)
        if (k.articulation == articulation) return &k;
    return nullptr;
}

// A switch is played a 32nd note before the first note it stands for, but after the start of the note before that, and again
// when the way of playing changes. `notes` are in start order. Whatever may sound in another style than meant gets a line.
std::vector<Note> keySwitchNotes(const Composition& c, const Lane& lane, const std::vector<Note>& notes, const std::vector<std::size_t>& partOf,
                                 LaneTrack& report, std::vector<std::string>& lines) {
    std::vector<Note> out;
    if (lane.keySwitches.empty()) return out;
    const Tick length = std::max(1, c.timeMap.ppq() / 8);
    const auto wanted = [&](std::size_t i) { return switchFor(lane, partName(c.tracks[partOf[i]]), notes[i].articulation); };
    const LaneKeySwitch* now = nullptr;
    int without = 0, mixed = 0, late = 0, onSwitchKey = 0;
    for (std::size_t i = 0, next = 0; i < notes.size(); i = next) {
        const LaneKeySwitch* k = nullptr;  // of the notes that start together, the first one that has a switch decides
        int lowest = 127;
        for (next = i; next < notes.size() && notes[next].start == notes[i].start; ++next) {
            if (!k) k = wanted(next);
            lowest = std::min(lowest, notes[next].pitch);
        }
        if (!k) {
            without += now ? 1 : 0;
            continue;
        }
        for (std::size_t n = i; n < next; ++n) mixed += wanted(n) != k ? 1 : 0;
        if (k == now) continue;
        now = k;
        Note n;
        n.start = std::max(notes[i].start - length, i > 0 ? notes[i - 1].start + 1 : Tick{0});
        n.duration = n.start < notes[i].start ? notes[i].start - n.start : length;
        n.pitch = k->key;
        n.velocity = 100;
        late += n.start == notes[i].start && n.pitch >= lowest ? 1 : 0;  // a file holds notes that start together from low to high
        out.push_back(n);
    }
    for (const auto& n : notes)
        onSwitchKey += std::any_of(lane.keySwitches.begin(), lane.keySwitches.end(), [&](const LaneKeySwitch& k) { return k.key == n.pitch; }) ? 1 : 0;
    report.keySwitches = static_cast<int>(out.size());
    const std::string where = "lane " + std::to_string(lane.number) + " " + quoted(lane.name) + ": ";
    if (without > 0) lines.push_back(where + std::to_string(without) + " notes or chords have no key switch of their own and sound like the note before them");
    if (mixed > 0) lines.push_back(where + std::to_string(mixed) + " notes start together with a note of another playing style and sound like that one");
    if (late > 0)
        lines.push_back(where + std::to_string(late) + " key switches come after the note they are for, because there is no time before it (the start of the song, or the "
                                                       "note before it one tick earlier); that note may sound in the wrong style. A switch key below the notes avoids it");
    if (onSwitchKey > 0) lines.push_back(where + std::to_string(onSwitchKey) + " notes of the music lie on a key that is a key switch and change the playing style");
    return out;
}

constexpr const char* kSoundCourse = "bank select and program";  // a bank select counts only for the programs after it
// What a controller event moves. The pitch bend and the parameter numbers with their data form one course: a parameter
// number sets how far a bend goes.
std::string courseName(const ControlEvent& e) {
    switch (e.type) {
        case ControlType::PitchBend: return "pitch bend and parameter numbers";
        case ControlType::ChannelPressure: return "channel pressure";
        case ControlType::PolyPressure: return "key pressure";
        case ControlType::ProgramChange: return kSoundCourse;
        case ControlType::ControlChange: break;
    }
    if (e.a == 0 || e.a == 32) return kSoundCourse;
    if (e.a == 6 || e.a == 38 || (e.a >= 96 && e.a <= 101)) return "pitch bend and parameter numbers";
    if (e.a == 1) return "modulation";
    if (e.a == 7) return "volume";
    if (e.a == 10) return "pan";
    if (e.a == 11) return "expression";
    if (e.a == 64) return "sustain pedal";
    return "controller " + std::to_string(e.a);
}
bool isSound(const std::string& course) { return course == kSoundCourse; }
// A volume or pan that a part sets at the start and never moves belongs to the mixer, like the program: the DAW has its own.
// A part that moves it later needs its first value.
bool isStartMix(const Track& t, const ControlEvent& e) {
    return e.type == ControlType::ControlChange && e.tick == 0 && (e.a == 7 || e.a == 10) &&
           std::none_of(t.controls.begin(), t.controls.end(), [&](const ControlEvent& o) { return o.type == e.type && o.a == e.a && o.tick > 0; });
}

// A track holds one course of each controller, so the first part that moves one decides; the report names the others.
std::vector<ControlEvent> joinControls(const Composition& c, const Target& t, bool keepSounds, std::vector<std::string>& notes) {
    std::map<std::string, std::pair<std::size_t, std::vector<ControlEvent>>> courses;  // course -> part, events
    const std::string where = "lane " + std::to_string(t.lane.number) + " " + quoted(t.lane.name) + ": ";
    std::set<std::size_t> seen;
    std::map<std::string, std::size_t> alike;  // course -> parts that have exactly these events
    for (const auto& s : t.shares) {
        if (!seen.insert(s.part).second) continue;
        const std::string part = "part " + std::to_string(s.part + 1) + " " + quoted(partName(c.tracks[s.part]));
        std::map<std::string, std::vector<ControlEvent>> own;
        if (keepSounds && courses.empty()) own[kSoundCourse];  // the lane starts with the program of its first part, so that part decides the sound
        for (const auto& e : c.tracks[s.part].controls)
            if (keepSounds || !isStartMix(c.tracks[s.part], e)) own[courseName(e)].push_back(e);
        for (auto& [course, events] : own) {
            const auto [it, first] = courses.emplace(course, std::pair{s.part, events});
            if (first || it->second.second == events) ++alike[course];
            else if (keepSounds || !isSound(course))  // without the sounds one line for the whole song says it
                notes.push_back(where + "the " + course + " of " + part + " is not written (" + std::to_string(events.size()) +
                                " events), because part " + std::to_string(it->second.first + 1) + " decides it");
        }
    }
    std::map<std::size_t, std::string> actsOnAll;  // part -> what it moves for the other parts too
    for (const auto& [course, from] : courses)
        if (alike[course] < seen.size() && !from.second.empty() && (keepSounds || !isSound(course))) actsOnAll[from.first] += (actsOnAll.count(from.first) ? ", " : "") + course;
    for (const auto& [part, what] : actsOnAll) notes.push_back(where + "the " + what + " of part " + std::to_string(part + 1) + " now act on every part of the lane");
    std::vector<ControlEvent> out;
    for (const auto& [course, from] : courses) out.insert(out.end(), from.second.begin(), from.second.end());
    return out;
}

// A lane that plays exactly the notes of an earlier lane is a double, not a part of its own.
void nameDoubles(LaneSong& s) {
    const auto keys = [&s](const LaneTrack& l) {
        std::vector<std::tuple<Tick, Tick, int>> v;
        for (const auto& n : s.song.tracks[static_cast<std::size_t>(l.track)].notes) v.emplace_back(n.start, n.duration, n.pitch);
        std::sort(v.begin(), v.end());
        return v;
    };
    for (std::size_t i = 0; i < s.lanes.size(); ++i)
        for (std::size_t j = 0; j < i && s.lanes[i].notes > 0; ++j) {
            if (s.lanes[j].notes != s.lanes[i].notes || s.lanes[j].kind == LaneKind::Double || keys(s.lanes[j]) != keys(s.lanes[i])) continue;
            s.lanes[i].kind = LaneKind::Double;
            s.lanes[i].doubleOf = s.lanes[j].number;
            break;
        }
}

// Drum lanes use the percussion channel; the others take the remaining channels in turn. False: more than 15 of them.
bool giveChannels(std::vector<Track*>& melodic) {
    std::vector<int> free;
    for (int ch = 0; ch < 16; ++ch)
        if (ch != kPercussionChannel) free.push_back(ch);
    for (std::size_t i = 0; i < melodic.size(); ++i) melodic[i]->channel = free[i % free.size()];
    return melodic.size() <= free.size();
}

}  // namespace

std::string laneKindName(LaneKind k) {
    switch (k) {
        case LaneKind::Part: return "part";
        case LaneKind::DrumSplit: return "drum split";
        case LaneKind::Double: return "double";
        case LaneKind::Empty: break;
    }
    return "empty";
}

Result<LaneSong> buildLaneSong(const Composition& c, const LaneLayout& layout, const LaneOptions& opt) {
    using R = Result<LaneSong>;
    if (auto st = checkLayout(layout); !st.ok()) return st.error();
    Placement place(c, layout);

    std::vector<int> assigned(c.tracks.size(), 0);
    for (const auto& a : opt.assign) {
        const auto parts = assignedParts(c, a.part);
        if (parts.empty()) return R::fail("lanes.assign", "the song has no part " + quoted(a.part));
        if (!layout.find(a.lane)) return R::fail("lanes.assign", "the layout " + layout.name + " has no lane " + std::to_string(a.lane));
        for (const std::size_t p : parts) assigned[p] = a.lane;
    }

    LaneSong out;
    out.layout = layout.name;
    out.keepSounds = opt.keepSounds;
    std::vector<std::size_t> open;  // parts with music that are not placed yet
    int sounds = 0, startMix = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& t = c.tracks[i];
        auto& p = place.parts[i];
        p.number = i + 1;
        p.name = partName(t);
        p.muted = t.muted;
        p.notes = static_cast<int>(t.notes.size());
        for (const auto& e : t.controls) {
            sounds += isSound(courseName(e)) ? 1 : 0;
            startMix += isStartMix(t, e) ? 1 : 0;
        }
        if (!t.notes.empty() && !(opt.excludeMuted && t.muted)) {
            open.push_back(i);
            out.notesIn += p.notes;
            continue;
        }
        p.reason = "left out";
        out.notes.push_back("part " + std::to_string(i + 1) + " " + quoted(p.name) + " is left out: " +
                            (t.notes.empty() ? "it has no notes (" + std::to_string(t.controls.size()) + " controller events)" : "it is muted (" + std::to_string(p.notes) + " notes)"));
    }
    if (open.empty()) return R::fail("lanes.empty", "the song has no part with notes to export");

    // Assignments, then drum parts by name and by drum, so that a kit gets its lanes, then the other parts by name, sound and
    // role; the last two take free lanes only.
    std::erase_if(open, [&](std::size_t i) {
        if (assigned[i] == 0) return false;
        place.put(i, *place.target(assigned[i]), c.tracks[i].notes, "assigned");
        return true;
    });
    std::erase_if(open, [&](std::size_t i) { return isDrumPart(c.tracks[i]) && place.byWords(i); });
    std::erase_if(open, [&](std::size_t i) {
        if (!isDrumPart(c.tracks[i])) return false;
        place.byDrumGroup(i);
        return true;
    });
    std::erase_if(open, [&](std::size_t i) { return place.byWords(i); });
    std::erase_if(open, [&](std::size_t i) { return place.bySound(i); });
    for (const std::size_t i : open) place.byRole(i);

    out.song = c;
    out.song.tracks.clear();
    std::vector<std::size_t> drumTracks;
    std::map<std::size_t, std::vector<Note>> switches;  // track of the new song -> its key switches
    for (auto& t : place.targets) {
        LaneTrack lane = t.lane;
        if (t.shares.empty() && !opt.keepEmpty) {
            out.lanes.push_back(std::move(lane));
            continue;
        }
        Track track;
        track.id = out.song.allocateId();
        track.name = laneTrackName(lane.number, lane.name);
        track.role = TrackRole::Other;
        const Lane* from = lane.extra ? nullptr : layout.find(lane.number);
        bool drums = from && !from->drums.empty();
        if (!t.shares.empty()) {
            const Track& first = c.tracks[t.shares.front().part];
            track.role = first.role;
            track.program = first.program;
            drums = isDrumPart(first);
            if (std::any_of(t.shares.begin(), t.shares.end(), [&](const Share& s) { return isDrumPart(c.tracks[s.part]) != drums; }))
                out.notes.push_back("lane " + std::to_string(lane.number) + " " + quoted(lane.name) + ": drums and another part are on one lane, as assigned; all of it is on the " +
                                    (drums ? "drum channel" : "channel of the lane"));
            if (from) mapKeys(c, *from, c.timeMap.ppq(), t.shares, lane);
            Joined joined = joinNotes(t.shares, c.timeMap.ppq(), lane.doubled);
            reportJoined(c, lane, joined, out.notes);
            track.notes = std::move(joined.notes);
            if (from) {
                countRange(*from, track.notes, lane);
                switches[out.song.tracks.size()] = keySwitchNotes(c, *from, track.notes, joined.partOf, lane, out.notes);
            }
            track.controls = joinControls(c, t, opt.keepSounds, out.notes);
            lane.kind = std::all_of(t.shares.begin(), t.shares.end(), [](const Share& s) { return s.split; }) ? LaneKind::DrumSplit : LaneKind::Part;
            for (const auto& s : t.shares) {
                lane.parts.push_back(s.part + 1);
                if (opt.keepSounds && c.tracks[s.part].program != first.program)
                    out.notes.push_back("lane " + std::to_string(lane.number) + " " + quoted(lane.name) + ": program " + std::to_string(c.tracks[s.part].program) +
                                        " of part " + std::to_string(s.part + 1) + " is not written; the lane uses program " + std::to_string(first.program));
            }
        }
        track.sortEvents();
        lane.notes = static_cast<int>(track.notes.size());
        lane.track = static_cast<int>(out.song.tracks.size());
        out.notesOut += lane.notes;
        out.doubled += lane.doubled;
        if (drums) drumTracks.push_back(out.song.tracks.size());
        out.song.tracks.push_back(std::move(track));
        out.lanes.push_back(std::move(lane));
    }

    std::vector<Track*> melodic;
    for (std::size_t i = 0; i < out.song.tracks.size(); ++i) {
        if (std::find(drumTracks.begin(), drumTracks.end(), i) != drumTracks.end()) out.song.tracks[i].channel = kPercussionChannel;
        else melodic.push_back(&out.song.tracks[i]);
    }
    if (!giveChannels(melodic)) {
        if (opt.keepSounds)
            return R::fail("lanes.channels", std::to_string(melodic.size()) + " lanes need a channel of their own and one synthesizer has 15 besides the drum channel; "
                                             "export without the sounds, or without the empty lanes, for a DAW");
        out.notes.push_back("MIDI channels repeat, because there are more than 15 lanes besides the drums: the single file is for a DAW, where every track has "
                            "its own instrument; one synthesizer would mix lanes");
    }
    if (!opt.keepSounds)
        out.notes.push_back("program changes and bank selects are not written (one per part, and " + std::to_string(sounds) + " later ones)" +
                            (startMix > 0 ? ", nor are " + std::to_string(startMix) + " volumes and pans at the start of parts that never move them" : std::string()) + "; choose the sounds in the DAW");
    out.parts = std::move(place.parts);
    nameDoubles(out);  // compares the music, so the key switches come later
    for (auto& [track, notes] : switches) {
        Track& t = out.song.tracks[track];
        for (auto& n : notes) n.id = out.song.allocateId();
        t.notes.insert(t.notes.end(), notes.begin(), notes.end());
        t.sortEvents();
    }
    return out;
}

ProductionOptions laneProductionOptions(const LaneSong& s) {
    ProductionOptions o;
    o.programChanges = s.keepSounds;
    o.laneReport = laneReportJson(s);
    return o;
}

Json laneReportJson(const LaneSong& s) {
    Json j = Json::object();
    j["schema"] = Json("mg.lane_export");
    j["version"] = Json(1);
    j["layout"] = Json(s.layout);
    j["sounds_kept"] = Json(s.keepSounds);
    j["notes_in"] = Json(s.notesIn);
    j["notes_out"] = Json(s.notesOut);
    j["doubled"] = Json(s.doubled);
    Json parts = Json::array();
    for (const auto& p : s.parts) {
        Json e = Json::object();
        e["part"] = Json(static_cast<std::int64_t>(p.number));
        e["name"] = Json(p.name);
        e["muted"] = Json(p.muted);
        e["notes"] = Json(p.notes);
        e["reason"] = Json(p.reason);
        Json lanes = Json::array();
        for (const auto& [number, notes] : p.lanes) {
            Json l = Json::object();
            l["lane"] = Json(number);
            l["notes"] = Json(notes);
            lanes.push(std::move(l));
        }
        e["lanes"] = std::move(lanes);
        parts.push(std::move(e));
    }
    j["parts"] = std::move(parts);
    Json lanes = Json::array();
    for (const auto& l : s.lanes) {
        Json e = Json::object();
        e["lane"] = Json(l.number);
        e["name"] = Json(l.name);
        e["extra"] = Json(l.extra);
        e["kind"] = Json(laneKindName(l.kind));
        if (l.kind == LaneKind::Double) e["double_of"] = Json(l.doubleOf);
        e["track"] = l.track < 0 ? Json() : Json(l.track + 1);  // the stem's "index" in stems.json
        e["notes"] = Json(l.notes);
        e["doubled"] = Json(l.doubled);
        Json from = Json::array();
        for (const std::size_t p : l.parts) from.push(Json(static_cast<std::int64_t>(p)));
        e["parts"] = std::move(from);
        if (l.mapped) e["mapped"] = Json(*l.mapped);
        if (l.range) {
            e["allowed"] = Json(keyName(l.range->first, 4) + "-" + keyName(l.range->second, 4));
            e["out_of_range"] = Json(l.outOfRange);
            if (l.lowest >= 0) {
                e["lowest"] = Json(l.lowest);
                e["highest"] = Json(l.highest);
            }
        }
        if (l.keySwitches) e["key_switches"] = Json(*l.keySwitches);
        if (!l.color.empty()) e["color"] = Json(l.color);
        if (!l.description.empty()) e["description"] = Json(l.description);
        lanes.push(std::move(e));
    }
    j["lanes"] = std::move(lanes);
    Json notes = Json::array();
    for (const auto& n : s.notes) notes.push(Json(n));
    j["not_written"] = std::move(notes);
    return j;
}

std::vector<std::string> laneReportLines(const LaneSong& s, bool all) {
    std::vector<std::string> out;
    const auto nameOf = [&s](int number) {
        for (const auto& l : s.lanes)
            if (l.number == number) return l.name;
        return std::string();
    };
    const auto isExtra = [&s](int number) {
        return std::any_of(s.lanes.begin(), s.lanes.end(), [&](const LaneTrack& l) { return l.number == number && l.extra; });
    };
    for (const auto& p : s.parts) {
        if (!all && std::none_of(p.lanes.begin(), p.lanes.end(), [&](const auto& l) { return isExtra(l.first); })) continue;
        std::string line = "part " + std::to_string(p.number) + " " + quoted(p.name) + " -> ";
        for (std::size_t i = 0; i < p.lanes.size(); ++i)
            line += (i ? ", " : "") + std::to_string(p.lanes[i].first) + " " + quoted(nameOf(p.lanes[i].first)) + " notes=" + std::to_string(p.lanes[i].second);
        if (p.lanes.empty()) line += "left out";
        else line += " (" + (p.reason == "none" ? std::string("no lane takes it, so it has its own track") : p.reason) + ")";
        out.push_back(line + (p.muted ? " muted in the song" : ""));
    }
    for (const auto& l : s.lanes) {
        if (!all && l.outOfRange == 0) continue;
        std::string line = "lane " + std::to_string(l.number) + " " + quoted(l.name) + " ";
        line += l.kind == LaneKind::Double ? "double of lane " + std::to_string(l.doubleOf) : laneKindName(l.kind);
        if (l.kind == LaneKind::Empty) line += l.track < 0 ? " (no track)" : " (empty track)";
        else line += " notes=" + std::to_string(l.notes) + " parts=" + std::to_string(l.parts.size()) + " doubled=" + std::to_string(l.doubled);
        if (l.mapped) line += " mapped=" + std::to_string(*l.mapped);
        if (l.outOfRange > 0)
            line += " out_of_range=" + std::to_string(l.outOfRange) + " lowest=" + keyName(l.lowest, 4) + " highest=" + keyName(l.highest, 4) +
                    " allowed=" + keyName(l.range->first, 4) + "-" + keyName(l.range->second, 4);
        if (l.keySwitches) line += " key_switches=" + std::to_string(*l.keySwitches);
        out.push_back(line);
    }
    for (const auto& n : s.notes) out.push_back("note: " + n);
    return out;
}

Result<std::vector<LaneAlbumFile>> buildLaneAlbum(const std::vector<LaneAlbumSong>& songs, const LaneLayout& layout, LaneOptions opt) {
    using R = Result<std::vector<LaneAlbumFile>>;
    if (songs.empty() || songs.size() > 99) return R::fail("lanes.album", "an album export takes 1 to 99 songs");
    opt.keepEmpty = true;
    std::vector<LaneAlbumFile> out;
    for (std::size_t i = 0; i < songs.size(); ++i) {
        const std::string number = (i < 9 ? "0" : "") + std::to_string(i + 1);
        const auto refuse = [&](const Error& e) { return R::fail(e.code, "song " + number + " \"" + songs[i].title + "\": " + e.message); };
        if (!songs[i].song) return refuse(Error{"lanes.album", "there is no music yet"});
        auto lanes = buildLaneSong(*songs[i].song, layout, opt);
        if (!lanes.ok()) return refuse(lanes.error());
        auto built = buildProductionSmf(lanes.value().song, laneProductionOptions(lanes.value()));
        if (!built.ok()) return refuse(built.error());
        LaneAlbumFile f;
        f.name = number + " " + safeFileName(songs[i].title) + ".mid";
        f.bytes = midi::writeSmf(built.value().song);
        f.sha256 = sha256Hex(f.bytes);
        f.midiReport = built.value().midiReport;
        f.lanes = std::move(lanes.value());
        out.push_back(std::move(f));
    }
    return out;
}

Json laneAlbumReportJson(const LaneLayout& layout, const std::vector<LaneAlbumFile>& files) {
    Json j = Json::object();
    j["schema"] = Json("mg.lane_album");
    j["version"] = Json(1);
    j["layout"] = layoutToJson(layout);
    Json songs = Json::array();
    for (const auto& f : files) {
        Json e = Json::object();
        e["file"] = Json(f.name);
        e["sha256"] = Json(f.sha256);
        e["export"] = laneReportJson(f.lanes);
        songs.push(std::move(e));
    }
    j["songs"] = std::move(songs);
    return j;
}

}  // namespace mg::exporter
