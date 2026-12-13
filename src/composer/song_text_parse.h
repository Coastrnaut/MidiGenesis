#pragma once
// MG-3545: the lines of a song text, read into patterns and sections. Internal to the song text reader.
// The steps follow `build_song.py` one by one, so that the same text gives the same notes.
#include <array>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/composer/song_text.h"

namespace mg::songtext {

inline constexpr int kStep = 120;  // ticks of one sixteenth
inline constexpr int kPpq = 480;

// One of the 26 fixed tracks.
struct Lane {
    const char* code;
    const char* name;
    int program;  // preview sound; for drum lanes the number of the kit
    int volume;
    int pan;
    int loose;  // ticks a note may move
    TrackRole role;
};
inline constexpr int kLanes = 26;
const std::array<Lane, kLanes>& lanes();
int laneIndex(std::string_view code);  // -1: no such lane
bool isDrumLane(int lane);             // the first six lanes
// The lanes of a part name: KIT and ANVIL cover several, a lane only itself.
std::vector<int> lanesOf(std::string_view part);
bool isPart(std::string_view name);
int drumLaneOfPitch(int pitch);

// A mistake in a line. `stopsLine` is false where the rest of the line can still be read.
struct Mistake {
    enum class Kind { Rule, Value, Division };
    Kind kind;
    std::string what;
};
// The text asks for more than the limits allow; the whole file is refused.
struct TooMuch {
    std::string what;
};

// Counts the simple steps of reading one text and refuses it when they are far more than any real song needs: a few short
// lines can ask for billions of them.
struct Work {
    static constexpr long long kMost = 300'000'000;  // a second or two
    long long done = 0;
    void add(std::size_t steps) {
        done += static_cast<long long>(steps);
        if (done > kMost) throw TooMuch{"the text repeats and replaces too much to be worked out"};
    }
};

using Metre = std::pair<int, int>;
int stepsIn(Metre m);

struct PatternNote {
    int bar = 0;
    double step = 0;
    double length = 0;
    std::vector<int> pitches;
    int loudness = 0;
    std::string voice;  // "main", "mute", "open"; for factory hits "large", "small", "far"
    std::string marks;
};
struct PatternControl {
    int bar = 0;
    double step = 0;
    std::string kind;  // BEND, DIP, SWELL, CC
    std::vector<double> values;
};
struct Pattern {
    std::string name, part, kind;
    Metre metre{4, 4};
    double unit = 1.0;
    int vel = 0;
    double length = 0.8;
    std::vector<PatternNote> notes;
    std::vector<PatternControl> controls;
    int bar = 0, bars = 1;
    std::optional<int> pump;
    bool used = false;
    int line = 0;
    int size() const { return stepsIn(metre); }
};

struct Place {
    int first = 0, last = 0;         // bars, from 0
    double fromStep = 0, toStep = 0;  // steps, from 0
};
struct Derived {
    int to = 0, from = 0;
    std::map<std::string, double> options;
};
struct Use {
    Place place;
    std::size_t pattern = 0;
    bool over = false, loop = false, once = false;
    int up = 0, vel = 0, start = 0;
    double fadeFrom = 100, fadeTo = 100;
    std::set<int> skip;  // bars, from 0
    int line = 0;
};
struct TempoLine {
    int first = 0, last = 0;
    std::vector<double> speeds;  // one, or from and to
};
struct DerivedLine {
    int first = 0, last = 0;
    Derived derived;
    int line = 0;
};
struct Mute {
    Place place;
    std::vector<std::string> who;
};
struct SectionText {
    std::string name;
    int bars = 0;
    std::vector<Metre> metres;
    std::vector<TempoLine> tempo;
    std::vector<Use> uses;
    std::vector<DerivedLine> derived;
    std::vector<Mute> mutes;
};
struct Layer {
    Derived derived;
    bool everywhere = false;
    std::vector<std::string> sections;
    int line = 0;
};

struct Sheet {
    std::string title = "Untitled";
    double tempo = 120.0;
    Metre metre{4, 4};
    std::uint64_t seed = 1;
    std::vector<int> scale;  // pitch classes, ascending; empty: no KEY line
    int tonic = -1;
    int keyLine = 0;
    std::map<int, std::map<std::string, int>> sounds;  // lane -> program, vol, pan
    std::vector<Pattern> patterns;
    std::vector<SectionText> sections;
    std::vector<Layer> layers;
    std::vector<std::string> lines;
    std::vector<LineNote> notes;
    int statements = 0;  // lines that were read
    Work work;           // of reading and playing together

    void say(int line, bool leftOut, std::string what);
};

// Throws TooMuch.
Sheet parseSheet(std::string_view text, const Limits& limits);

// What the song plays, before it becomes a score.
struct LaneMusic {
    std::vector<Note> notes;  // by pitch, then by start
    std::vector<ControlEvent> controls;  // in the order they were written
};
struct Performance {
    std::vector<LaneMusic> lanes;
    std::map<Tick, std::uint32_t> tempos;  // microseconds of a quarter note
    std::vector<Metre> metres;             // of every bar
    struct Part {
        std::string name;
        int startBar = 0, bars = 0;
    };
    std::vector<Part> sections;
};
// Adds remarks to the sheet. Throws TooMuch.
Performance perform(Sheet& sheet, const Limits& limits);

}  // namespace mg::songtext
