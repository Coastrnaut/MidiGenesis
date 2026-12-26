// MG-3653: the factory brief, the brief pool and the pool check (see include/midigenesis/orchestration/factory_brief.h).
// Every table below was written for the product (owner decision 195); nothing is taken from the earlier harness.
#include "midigenesis/orchestration/factory_brief.h"

#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/ai/brief.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"

namespace mg::factory {

namespace {

// ---------------- the seeded generator (splitmix64: the same numbers on every platform) ----------------

struct Rng {
    std::uint64_t s;
    explicit Rng(std::uint64_t seed) : s(seed) {}
    std::uint64_t next() {
        std::uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    int below(int n) { return n <= 1 ? 0 : static_cast<int>(next() % static_cast<std::uint64_t>(n)); }
    int range(int lo, int hi) { return lo + below(hi - lo + 1); }
    bool chance(int percent) { return below(100) < percent; }
    template <class T>
    const T& pick(const std::vector<T>& v) { return v[static_cast<std::size_t>(below(static_cast<int>(v.size())))]; }
};

// ---------------- per-profile tables ----------------

struct Family {
    std::string name;
    std::vector<std::string> front;  // preferred front lanes, in order of preference
    std::vector<std::string> leads;  // preferred hook lanes (pitched)
};

struct Table {
    std::string id;
    int tempoLow = 76, tempoHigh = 130;
    std::vector<std::string> metres;  // weighted by repetition
    std::vector<Family> families;
    std::vector<std::string> adjectives, nouns;
    std::vector<std::string> surprises, endings;  // "%L" is a lane code, "%N" a bar count
};

const std::vector<Table>& tables() {
    static const std::vector<Table> t = {
        {"funk", 76, 130,
         {"4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "3/4", "5/4", "6/8", "7/8",
          "12/8", "12/8"},
         {{"deep pocket", {"KICK", "BASS", "SNARE", "EP", "CLAV"}, {"EP", "CLAV", "SOLO", "GTS", "VIBES"}},
          {"disco drive", {"BASS", "HATS", "STRINGS", "GTR", "TPT"}, {"STRINGS", "TPT", "LEAD", "EP"}},
          {"clav and guitar interlock", {"CLAV", "GTR", "BASS", "SNARE"}, {"CLAV", "GTR", "TPT", "GTS"}},
          {"synth boogie", {"SYNB", "LEAD", "KICK", "EP"}, {"LEAD", "EP", "VIBES"}},
          {"horn stabs", {"TPT", "SAX", "BONE", "BASS"}, {"TPT", "SAX", "SOLO", "BONE"}},
          {"odd-metre pocket", {"BASS", "CONGA", "EP", "TPT"}, {"EP", "TPT", "SOLO", "VIBES"}}},
         {"Copper", "Slow", "Velvet", "Crooked", "Sunday", "Loose", "Gravel", "Paper", "Late", "Bright", "Hollow", "Second",
          "Rolling", "Quiet", "Brass", "Lemon", "Sideways", "Warm", "Little", "Open"},
         {"Stairwell", "Pocket", "Engine", "Ladder", "Corner", "Lantern", "Hinge", "Shuffle", "Window", "Ferry", "Kettle",
          "Alley", "Signal", "Doorway", "Porch", "Compass", "Ribbon", "Harbor", "Switch", "Orchard"},
         {"In the bridge the band drops to %L alone for %N bars, then everyone returns on the one",
          "The last refrain moves up a whole step without a pickup",
          "Halfway through, %L plays the hook an octave lower and twice as slow",
          "One section answers every phrase of %L with a two-beat silence",
          "The groove turns around for %N bars: the backbeat moves to beats one and three"},
         {"The song stops dead on the one after a %N-bar build",
          "%L plays the hook once more alone and lets the last note ring",
          "The band fades over %N bars while %L keeps the pocket",
          "A held chord on every lane, cut off together on the last beat",
          "The pocket thins out lane by lane until only %L is left"}},
        {"industrial_metal", 80, 180,
         {"4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "4/4", "3/4", "5/4", "6/8", "7/8",
          "12/8", "7/8"},
         {{"machine march", {"KICK", "MACH", "GTL", "SEQ"}, {"LEAD", "GTS", "ARP"}},
          {"stomp and grind", {"KICK", "GTL", "GTR", "BASS"}, {"GTS", "LEAD", "CHOIR"}},
          {"breakbeat assault", {"SNARE", "MACH", "SEQ", "GTL"}, {"LEAD", "ARP", "GTS"}},
          {"doom crawl", {"GTL", "SUB", "DRONE", "CHOIR"}, {"CHOIR", "PIANO", "GTS"}},
          {"synth-driven pulse", {"SEQ", "ARP", "KICK", "PAD"}, {"LEAD", "ARP", "PIANO"}},
          {"odd-metre machine", {"MACH", "GTL", "BASS", "TOMS"}, {"GTS", "LEAD", "STRINGS"}}},
         {"Iron", "Cold", "Rusted", "Hollow", "Static", "Broken", "Steel", "Grey", "Burning", "Silent", "Concrete", "Black",
          "Electric", "Frozen", "Heavy", "Final", "Shattered", "Distant", "Bitter", "Pale"},
         {"Furnace", "Signal", "Circuit", "Foundry", "Machine", "Tunnel", "Piston", "Anvil", "Wire", "Reactor", "Turbine",
          "Engine", "Archive", "Harbor", "Tower", "Gear", "Vault", "Relay", "Crane", "Grid"},
         {"For %N bars everything drops out except %L and the kick",
          "The last chorus moves down a half step and doubles the kick",
          "Halfway through, %L plays the riff at half time while the drums keep full time",
          "One section shifts the riff by one sixteenth against the kick",
          "A sudden %N-bar silence before the final section"},
         {"Everything stops on one hit after a %N-bar build",
          "%L holds the last note alone while the rest cut out",
          "The machine percussion keeps going for %N bars after the band stops",
          "The riff slows over %N bars to half speed and ends on a held chord",
          "Feedback from %L rings out over the final hit"}},
    };
    return t;
}

const Table* tableFor(std::string_view id) {
    for (const auto& t : tables())
        if (t.id == id) return &t;
    return nullptr;
}

// FR-015: the guard list (names@1). Names that point at artists, bands or records never appear in a brief's texts.
const std::vector<std::string>& bannedWords() {
    static const std::vector<std::string> w = {
        "james brown", "parliament", "funkadelic", "p-funk", "bootsy", "sly and the family stone", "prince",
        "stevie wonder", "chic", "nile rodgers", "tower of power", "the meters", "earth, wind", "kool and the gang",
        "ohio players", "zapp", "cameo", "herbie hancock", "headhunters", "vulfpeck", "jamiroquai", "bruno mars",
        "daft punk", "rick james", "isley brothers", "curtis mayfield", "marvin gaye", "motown", "stax", "maceo",
        "funky drummer", "superstition", "le freak", "cissy strut", "nine inch nails", "ministry", "rammstein",
        "skinny puppy", "fear factory", "front 242", "kmfdm", "godflesh", "front line assembly", "die krupps",
        "laibach", "einsturzende neubauten", "white zombie", "rob zombie", "marilyn manson", "static-x", "godsmack"};
    return w;
}

bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

// The first guard-list name in `text` as a whole word or phrase, or "".
std::string namedIn(const std::string& text) {
    std::string t;
    for (char c : text) t += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const auto& w : bannedWords()) {
        for (std::size_t at = t.find(w); at != std::string::npos; at = t.find(w, at + 1)) {
            const bool left = at == 0 || !wordChar(t[at - 1]);
            const bool right = at + w.size() >= t.size() || !wordChar(t[at + w.size()]);
            if (left && right) return w;
        }
    }
    return {};
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trim(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return std::string(s.substr(a, b - a));
}

std::vector<std::string> split(std::string_view s, char sep) {
    std::vector<std::string> out;
    std::size_t at = 0;
    while (true) {
        const auto k = s.find(sep, at);
        out.push_back(trim(s.substr(at, k == std::string_view::npos ? std::string_view::npos : k - at)));
        if (k == std::string_view::npos) break;
        at = k + 1;
    }
    return out;
}

// ---------------- notes and scales ----------------

std::optional<int> letterPc(char c) {
    static const int base[] = {9, 11, 0, 2, 4, 5, 7};  // A..G
    if (c < 'A' || c > 'G') return std::nullopt;
    return base[c - 'A'];
}

std::optional<int> tonicPc(std::string_view t) {
    if (t.empty() || t.size() > 2) return std::nullopt;
    auto pc = letterPc(t[0]);
    if (!pc) return std::nullopt;
    int v = *pc;
    if (t.size() == 2) {
        if (t[1] == '#') ++v;
        else if (t[1] == 'b') --v;
        else return std::nullopt;
    }
    return (v + 12) % 12;
}

// "C#4" -> MIDI pitch (C4 = 60); nullopt when malformed or the octave is outside 1-7.
std::optional<int> notePitch(std::string_view n) {
    if (n.size() < 2 || n.size() > 3) return std::nullopt;
    const auto pc = tonicPc(n.substr(0, n.size() - 1));
    const char o = n.back();
    if (!pc || o < '1' || o > '7') return std::nullopt;
    // The octave belongs to the letter (B#3 is C4, Cb4 is B3).
    const int letter = *letterPc(n[0]);
    const int acc = n.size() == 3 ? (n[1] == '#' ? 1 : -1) : 0;
    return (o - '0' + 1) * 12 + letter + acc;
}

// The spelled scale (one letter per degree), for derived hooks.
std::vector<std::string> spelledScale(const std::string& tonic, const std::vector<int>& steps) {
    std::vector<std::string> out;
    const auto at = tonicPc(tonic);
    if (!at) return out;
    const std::string letters = "CDEFGABCDEFGAB";
    const std::size_t i = letters.find(tonic[0]);
    for (std::size_t k = 0; k < steps.size() && k < 7; ++k) {
        const char l = letters[i + k];
        const int p = (*at + steps[k]) % 12;
        int d = ((p - *letterPc(l)) % 12 + 18) % 12 - 6;
        std::string name(1, l);
        if (d == 1) name += "#";
        else if (d == -1) name += "b";
        else if (d != 0) return {};
        out.push_back(name);
    }
    return out;
}

std::vector<int> modeSteps(const std::string& tonic, const std::string& mode) {
    const auto pcs = ai::brief::scaleOf(tonic, mode);
    const auto at = tonicPc(tonic);
    std::vector<int> steps;
    if (!at) return steps;
    for (int pc : pcs) steps.push_back((pc - *at + 12) % 12);
    std::stable_sort(steps.begin(), steps.end());
    return steps;
}

std::string noteName(const std::vector<std::string>& spelled, int degree, int tonicOctave) {
    const std::string& l = spelled[static_cast<std::size_t>(degree % 7)];
    // The octave moves up when the letter wraps past B (counted from the tonic letter).
    const std::string letters = "CDEFGAB";
    const int tonicIdx = static_cast<int>(letters.find(spelled[0][0]));
    const int idx = tonicIdx + degree;
    return l + std::to_string(tonicOctave + idx / 7);
}

// ---------------- metres and grids ----------------

const std::vector<std::string>& metres() {
    static const std::vector<std::string> m = {"4/4", "3/4", "5/4", "6/8", "7/8", "12/8"};
    return m;
}
int stepsOf(std::string_view metre) {
    const auto parts = split(metre, '/');
    if (parts.size() != 2) return 0;
    try {
        return std::stoi(parts[0]) * 16 / std::stoi(parts[1]);
    } catch (...) {
        return 0;
    }
}
bool compound(std::string_view metre) { return metre == "6/8" || metre == "12/8"; }
int beatSteps(std::string_view metre) { return compound(metre) ? 6 : metre == "7/8" ? 2 : 4; }

std::vector<std::string> gridBars(std::string_view grid) {
    std::vector<std::string> bars;
    for (auto& b : split(grid, '|')) {
        std::string s;
        for (char c : b)
            if (c != ' ') s += c;
        bars.push_back(s);
    }
    return bars;
}

std::string deriveGrid(Rng& r, const std::string& metre) {
    const int n = stepsOf(metre);
    const int bars = n <= 16 ? 2 : 1;
    const int beat = beatSteps(metre);
    std::vector<std::string> out;
    for (int k = 0; k < bars; ++k) {
        std::string g(static_cast<std::size_t>(n), '.');
        std::set<int> hits;
        const int strong = r.range(2, 4), loose = r.range(1, 3);
        for (int i = 0; i < strong; ++i) hits.insert(2 * r.below((n + 1) / 2));
        for (int i = 0; i < loose; ++i) hits.insert(r.below(n));
        if (k == 0) hits.insert(0);
        for (int i : hits) {
            g[static_cast<std::size_t>(i)] = i == 0 || r.chance(30) ? 'X' : "xxo"[r.below(3)];
            if (i > 0 && g[static_cast<std::size_t>(i - 1)] == '.' && r.chance(50)) g[static_cast<std::size_t>(i - 1)] = "gh"[r.below(2)];
            if (i + 1 < n && g[static_cast<std::size_t>(i + 1)] == '.' && r.chance(20)) g[static_cast<std::size_t>(i + 1)] = '-';
        }
        std::string spaced;
        for (int j = 0; j < n; j += beat) {
            if (j) spaced += ' ';
            spaced += g.substr(static_cast<std::size_t>(j), static_cast<std::size_t>(std::min(beat, n - j)));
        }
        out.push_back(spaced);
    }
    std::string s;
    for (std::size_t i = 0; i < out.size(); ++i) s += (i ? " | " : "") + out[i];
    return s;
}

std::set<int> hitSet(std::string_view grid, int& length) {
    std::string all;
    for (auto& b : gridBars(grid)) all += b;
    length = static_cast<int>(all.size());
    std::set<int> h;
    for (int i = 0; i < length; ++i)
        if (std::string_view("XxOo").find(all[static_cast<std::size_t>(i)]) != std::string_view::npos) h.insert(i);
    return h;
}

// ---------------- profile lookups ----------------

bool has(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }

bool pitchedRole(const std::string& role) { return role != "drums" && role != "percussion" && role != "machine percussion"; }

struct ProfileView {
    std::string idAtVersion, id;
    const Table* table = nullptr;
    std::vector<std::string> lanes, pitched, modes;
    std::map<std::string, std::string> roles;
};

Result<ProfileView> profileView(std::string_view name) {
    std::string full(name);
    if (full.find('@') == std::string::npos) full += "@1";
    auto p = ai::brief::findProfile(full);
    if (!p) return Result<ProfileView>::fail("factory.profile", "unknown profile '" + std::string(name) + "'");
    ProfileView v;
    v.idAtVersion = p.value().idAtVersion();
    v.id = p.value().id;
    v.table = tableFor(v.id);
    if (!v.table) return Result<ProfileView>::fail("factory.profile", "profile '" + v.id + "' has no factory table");
    for (const auto& l : chart::dialectInfo(p.value().dialect).lanes) v.lanes.push_back(l.code);  // 01..N, track order
    for (const auto& l : p.value().lanes) {
        if (!has(v.lanes, l.id)) v.lanes.push_back(l.id);
        v.roles[l.id] = l.role;
        if (pitchedRole(l.role)) v.pitched.push_back(l.id);
    }
    v.modes = p.value().modes;
    return v;
}

std::string fill(std::string t, const std::string& lane, int bars) {
    for (std::size_t k; (k = t.find("%L")) != std::string::npos;) t.replace(k, 2, lane);
    for (std::size_t k; (k = t.find("%N")) != std::string::npos;) t.replace(k, 2, std::to_string(bars));
    return t;
}

Form deriveForm(Rng& r) {
    static const std::vector<std::vector<std::string>> shapes = {
        {"intro", "verse", "refrain", "verse", "refrain", "bridge", "refrain", "outro"},
        {"intro", "vamp A", "lift", "vamp B", "drop", "vamp C", "outro"},
        {"intro", "A", "A", "B", "A", "solo", "B", "A", "tag"},
        {"intro", "groove", "breakdown", "rebuild", "peak", "outro"},
        {"intro", "part 1", "part 2", "part 3", "part 4", "coda"}};
    static const std::vector<std::string> dens = {"sparse", "medium", "medium", "large"};
    Form f;
    f.density = r.pick(dens);
    for (const auto& name : r.pick(shapes)) {
        static const std::vector<int> shortBars = {2, 4}, longBars = {8, 8, 12, 16};
        const bool small = name == "intro" || name == "outro" || name == "tag" || name == "coda" || name == "drop" ||
                           name == "lift" || name == "breakdown";
        f.sections.push_back({name, small ? r.pick(shortBars) : r.pick(longBars)});
    }
    return f;
}

Hook deriveHook(Rng& r, const ProfileView& pv, const Family& fam, const std::string& tonic, const std::string& mode,
                const std::string& metre) {
    Hook h;
    std::vector<std::string> leads;
    for (const auto& l : fam.leads)
        if (has(pv.pitched, l)) leads.push_back(l);
    if (leads.empty()) leads = pv.pitched;
    h.lane = r.pick(leads);
    const auto spelled = spelledScale(tonic, modeSteps(tonic, mode));
    const std::string role = pv.roles.count(h.lane) ? pv.roles.at(h.lane) : "";
    const bool low = role.find("bass") != std::string::npos;
    // The tonic's octave: its pitch lands in 57-68 (A3..G#4), or 33-44 for a bass lane.
    const int pc = *tonicPc(tonic);
    int oct = (pc >= 9 ? 3 : 4) - (low ? 2 : 0);
    // spelledScale letters already handle the wrap; noteName counts octaves from the tonic letter's C.
    std::vector<int> idx;
    const int count = r.range(3, 5);
    std::set<int> used;
    while (static_cast<int>(idx.size()) < count) {
        const int d = r.range(0, 8);
        if (used.insert(d).second) idx.push_back(d);
    }
    if (r.chance(60)) std::stable_sort(idx.begin(), idx.end());
    static const std::vector<int> simple = {1, 2, 2, 3, 4, 4, 6, 8}, comp = {3, 3, 6, 6, 9, 12};
    for (int d : idx) h.notes.push_back({noteName(spelled, d, oct), compound(metre) ? r.pick(comp) : r.pick(simple)});
    const int top = *std::max_element(idx.begin(), idx.end()) + r.range(1, 2);
    h.top = noteName(spelled, top, oct);
    return h;
}

Status fail(const std::string& field, const std::string& why) {
    return Status::fail("factory.brief_range", field + ": " + why);
}

}  // namespace

const std::vector<std::string>& fillOrder() {
    static const std::vector<std::string> f = {"metre",     "swing", "tempo", "scale", "family",   "front_lanes",
                                               "riff_grid", "hook",  "form",  "title", "surprise", "ending"};
    return f;
}

std::uint64_t poolBriefSeed(std::uint64_t poolSeed, int number) {
    Rng r(poolSeed ^ (static_cast<std::uint64_t>(number) * 0xD1B54A32D192ED03ull));
    return r.next();
}

// ---------------- ranges (FR-002) ----------------

std::vector<std::string> rangeProblems(const FactoryBrief& b) {
    std::vector<std::string> out;
    auto pv = profileView(b.profile);
    if (!pv) return {"profile: " + pv.error().message};
    const ProfileView& p = pv.value();
    const Table& t = *p.table;
    const bool imported = b.origin == "imported";
    auto text = [&](const std::string& field, const std::string& v) {
        if (v.empty() || v.size() > (imported ? 2000 : kMaxText))
            out.push_back(field + (imported ? ": must be 1-2000 characters" : ": must be 1-200 characters"));
    };
    text("title", b.title);
    if (b.tempo < t.tempoLow || b.tempo > t.tempoHigh)
        out.push_back("tempo: " + std::to_string(b.tempo) + " outside " + std::to_string(t.tempoLow) + "-" + std::to_string(t.tempoHigh));
    const bool metreOk = has(metres(), b.metre);
    if (!metreOk) out.push_back("metre: '" + b.metre + "' is not one of 4/4 3/4 5/4 6/8 7/8 12/8");
    if (!(b.swing == 50 || (b.swing >= 54 && b.swing <= 62))) out.push_back("swing: " + std::to_string(b.swing) + " is not 50 or 54-62");
    else if (compound(b.metre) && b.swing != 50) out.push_back("swing: " + b.metre + " keeps swing 50");
    if (b.tempoText != 1 && b.tempoText != 2) out.push_back("tempo_text: " + std::to_string(b.tempoText) + " is not a known tempo text");
    else if (b.tempoText == 2 && !isCompoundMetre(b.metre)) out.push_back("tempo_text: 2 is for a compound metre, not for " + b.metre);
    const auto tpc = tonicPc(b.tonic);
    if (!tpc) out.push_back("scale: tonic '" + b.tonic + "' is not a note name");
    if (!has(p.modes, b.mode)) out.push_back("scale: mode '" + b.mode + "' is not one the profile accepts");
    bool famOk = false;
    for (const auto& f : t.families) famOk = famOk || f.name == b.family;
    if (!famOk && !imported) out.push_back("family: '" + b.family + "' is not one of the profile's families");
    if (imported && b.family.empty()) out.push_back("family: empty");
    if (b.frontLanes.size() < 2 || b.frontLanes.size() > 4) out.push_back("front_lanes: 2-4 lanes needed");
    std::set<std::string> seen;
    for (const auto& l : b.frontLanes) {
        if (!has(p.lanes, l)) out.push_back("front_lanes: unknown lane '" + l + "'");
        if (!seen.insert(l).second) out.push_back("front_lanes: '" + l + "' twice");
    }
    const auto bars = gridBars(b.riffGrid);
    if (b.riffGrid.empty() || bars.size() > 2) out.push_back("riff_grid: 1 or 2 bars needed");
    else if (metreOk) {
        const int n = stepsOf(b.metre);
        for (std::size_t i = 0; i < bars.size(); ++i) {
            if (static_cast<int>(bars[i].size()) != n)
                out.push_back("riff_grid: bar " + std::to_string(i + 1) + " has " + std::to_string(bars[i].size()) + " steps, " +
                              b.metre + " wants " + std::to_string(n));
            if (bars[i].find_first_not_of("XxOogh-.") != std::string::npos)
                out.push_back("riff_grid: bar " + std::to_string(i + 1) + " has a character outside XxOogh-.");
        }
    }
    const auto scale = tpc ? ai::brief::scaleOf(b.tonic, b.mode) : std::vector<int>{};
    auto inScale = [&](const std::string& n, const std::string& what) {
        const auto pitch = notePitch(n);
        if (!pitch) out.push_back("hook: " + what + " '" + n + "' is not a note with octave 1-7");
        else if (!scale.empty() && !std::binary_search(scale.begin(), scale.end(), *pitch % 12))
            out.push_back("hook: " + what + " '" + n + "' is outside " + b.tonic + " " + b.mode);
    };
    if (imported) {  // FR-014: the hook as written; every note with an octave it names is in the scale
        text("hook", b.hook.text);
        int named = 0;
        for (std::size_t i = 0; i < b.hook.text.size(); ++i) {
            const char c = b.hook.text[i];
            if (c < 'A' || c > 'G' || (i > 0 && wordChar(b.hook.text[i - 1]))) continue;
            std::size_t j = i + 1;
            if (j < b.hook.text.size() && (b.hook.text[j] == '#' || b.hook.text[j] == 'b')) ++j;
            if (j < b.hook.text.size() && b.hook.text[j] >= '1' && b.hook.text[j] <= '7' &&
                (j + 1 >= b.hook.text.size() || !wordChar(b.hook.text[j + 1]))) {
                inScale(b.hook.text.substr(i, j + 1 - i), "note");
                ++named;
            }
        }
        if (named == 0) out.push_back("hook: names no note with an octave");
    } else {
        if (!has(p.pitched, b.hook.lane)) out.push_back("hook: lane '" + b.hook.lane + "' is not a pitched lane of the profile");
        if (b.hook.notes.size() < 3 || b.hook.notes.size() > 5) out.push_back("hook: 3-5 notes needed");
        for (const auto& n : b.hook.notes) {
            inScale(n.note, "note");
            if (n.steps < 1 || n.steps > 16) out.push_back("hook: length " + std::to_string(n.steps) + " outside 1-16 steps");
        }
        inScale(b.hook.top, "top note");
    }
    if (b.form.density != "sparse" && b.form.density != "medium" && b.form.density != "large")
        out.push_back("form: density '" + b.form.density + "' is not sparse, medium or large");
    if (imported) text("form", b.form.text);
    else {
        if (b.form.sections.size() < 3 || b.form.sections.size() > 12) out.push_back("form: 3-12 sections needed");
        for (const auto& s : b.form.sections) {
            if (s.name.empty() || s.name.size() > 40) out.push_back("form: a section name must be 1-40 characters");
            if (s.bars < 1 || s.bars > 32) out.push_back("form: section '" + s.name + "' has " + std::to_string(s.bars) + " bars, outside 1-32");
        }
    }
    text("surprise", b.surprise);
    text("ending", b.ending);
    return out;
}

std::vector<std::string> nameProblems(const FactoryBrief& b) {
    std::vector<std::string> out;
    const std::pair<const char*, const std::string*> fields[] = {{"title", &b.title},       {"family", &b.family},
                                                                 {"hook", &b.hook.text},     {"form", &b.form.text},
                                                                 {"surprise", &b.surprise}, {"ending", &b.ending}};
    for (const auto& [name, v] : fields)
        if (auto w = namedIn(*v); !w.empty()) out.push_back(std::string(name) + ": names an artist, band or record ('" + w + "', " + kNameGuardVersion + ")");
    return out;
}

// ---------------- build ----------------

Result<FactoryBrief> buildBrief(const BriefRequest& q) {
    using R = Result<FactoryBrief>;
    auto pv = profileView(q.profile);
    if (!pv) return pv.error();
    const ProfileView& p = pv.value();
    const Table& t = *p.table;
    Rng r(q.seed);
    FactoryBrief b;
    b.profile = p.idAtVersion;
    b.number = q.number;
    b.seed = q.seed;
    auto derived = [&](const char* f) { b.derived.push_back(f); };
    // metre, swing, tempo
    if (q.metre) b.metre = *q.metre;
    else b.metre = r.pick(t.metres), derived("metre");
    if (isCompoundMetre(b.metre)) b.tempoText = 2;  // MG-4204: a new brief names the TEMPO number to write
    if (q.swing) b.swing = *q.swing;
    else {
        static const std::vector<int> sw = {54, 55, 56, 56, 57, 57, 58, 60};
        b.swing = compound(b.metre) || r.chance(35) ? 50 : r.pick(sw);
        derived("swing");
    }
    if (q.tempo) b.tempo = *q.tempo;
    else b.tempo = r.range(t.tempoLow, t.tempoHigh), derived("tempo");
    // scale
    if (q.tonic && q.mode) b.tonic = *q.tonic, b.mode = *q.mode;
    else {
        static const std::vector<std::string> tonics = {"E", "A", "D", "G", "C", "F", "Bb", "Eb", "F#", "B", "C#", "Ab"};
        b.mode = q.mode ? *q.mode : r.pick(p.modes);
        if (q.tonic) b.tonic = *q.tonic;
        else {  // a tonic whose scale spells with single sharps or flats (Ab phrygian would need Bbb)
            const int start = r.below(static_cast<int>(tonics.size()));
            for (std::size_t k = 0; k < tonics.size(); ++k) {
                b.tonic = tonics[(static_cast<std::size_t>(start) + k) % tonics.size()];
                if (spelledScale(b.tonic, modeSteps(b.tonic, b.mode)).size() == 7) break;
            }
        }
        derived("scale");
    }
    // family, lanes
    const Family* fam = nullptr;
    if (q.family) {
        b.family = *q.family;
        for (const auto& f : t.families)
            if (f.name == b.family) fam = &f;
    } else {
        fam = &r.pick(t.families);
        b.family = fam->name;
        derived("family");
    }
    if (!fam) return fail("family", "'" + b.family + "' is not one of the profile's families").error();
    if (q.frontLanes) b.frontLanes = *q.frontLanes;
    else {
        std::vector<std::string> cand;
        for (const auto& l : fam->front)
            if (has(p.lanes, l)) cand.push_back(l);
        const int want = std::min<int>(r.range(2, 4), static_cast<int>(cand.size()));
        for (int i = 0; i < want; ++i) {
            const int k = r.below(static_cast<int>(cand.size()));
            b.frontLanes.push_back(cand[static_cast<std::size_t>(k)]);
            cand.erase(cand.begin() + k);
        }
        derived("front_lanes");
    }
    // the parts that depend on metre and scale: refuse a bad metre or scale first
    if (!has(metres(), b.metre)) return fail("metre", "'" + b.metre + "' is not one of 4/4 3/4 5/4 6/8 7/8 12/8").error();
    if (!tonicPc(b.tonic) || !has(p.modes, b.mode) || spelledScale(b.tonic, modeSteps(b.tonic, b.mode)).size() != 7)
        return fail("scale", "'" + b.tonic + " " + b.mode + "' is not a tonic and a mode the profile accepts, spelled with single sharps or flats").error();
    if (q.riffGrid) b.riffGrid = *q.riffGrid;
    else b.riffGrid = deriveGrid(r, b.metre), derived("riff_grid");
    if (q.hook) b.hook = *q.hook;
    else b.hook = deriveHook(r, p, *fam, b.tonic, b.mode, b.metre), derived("hook");
    if (q.form) b.form = *q.form;
    else b.form = deriveForm(r), derived("form");
    if (q.title) b.title = *q.title;
    else {  // three title shapes, so a 1000-brief pool has enough distinct titles
        const int shape = r.below(3);
        const std::string adj = r.pick(t.adjectives), noun = r.pick(t.nouns);
        std::string other = r.pick(t.nouns);
        if (other == noun) other = t.nouns[(static_cast<std::size_t>(r.below(static_cast<int>(t.nouns.size()) - 1)) +
                                            static_cast<std::size_t>(std::find(t.nouns.begin(), t.nouns.end(), noun) - t.nouns.begin()) + 1) %
                                           t.nouns.size()];
        b.title = shape == 0 ? adj + " " + noun : shape == 1 ? noun + " and " + other : adj + " " + noun + " in the " + other;
        derived("title");
    }
    const std::string lane = b.frontLanes.empty() ? b.hook.lane : r.pick(b.frontLanes);
    static const std::vector<int> barsChoice = {2, 4, 8};
    if (q.surprise) b.surprise = *q.surprise;
    else {  // draw order fixed (MSVC's: bars first) so every compiler gives the pinned briefs
        const int bars = r.pick(barsChoice);
        const std::string& text = r.pick(t.surprises);
        b.surprise = fill(text, lane, bars), derived("surprise");
    }
    if (q.ending) b.ending = *q.ending;
    else {
        const int bars = r.pick(barsChoice);
        const std::string& text = r.pick(t.endings);
        b.ending = fill(text, lane, bars), derived("ending");
    }
    auto problems = rangeProblems(b);
    for (auto& n : nameProblems(b)) problems.push_back(std::move(n));
    if (!problems.empty()) return R::fail("factory.brief_range", problems.front());
    b.sha256 = briefHash(b);
    return b;
}

// ---------------- JSON ----------------

Json briefToJson(const FactoryBrief& b, bool withHash) {
    Json j = Json::object();
    j["schema"] = kBriefSchema;
    j["profile"] = b.profile;
    j["origin"] = b.origin;
    j["number"] = b.number;
    j["seed"] = std::to_string(b.seed);
    j["title"] = b.title;
    j["tempo"] = b.tempo;
    if (b.tempoText != 1) j["tempo_text"] = b.tempoText;  // MG-4204: absent in every brief from before it
    j["metre"] = b.metre;
    j["swing"] = b.swing;
    Json sc = Json::object();
    sc["tonic"] = b.tonic;
    sc["mode"] = b.mode;
    j["scale"] = sc;
    j["family"] = b.family;
    Json fl = Json::array();
    for (const auto& l : b.frontLanes) fl.push(l);
    j["front_lanes"] = fl;
    j["riff_grid"] = b.riffGrid;
    Json h = Json::object(), notes = Json::array();
    h["lane"] = b.hook.lane;
    for (const auto& n : b.hook.notes) {
        Json x = Json::object();
        x["note"] = n.note;
        x["steps"] = n.steps;
        notes.push(x);
    }
    h["notes"] = notes;
    h["top"] = b.hook.top;
    if (!b.hook.text.empty()) h["text"] = b.hook.text;
    j["hook"] = h;
    Json f = Json::object(), secs = Json::array();
    f["density"] = b.form.density;
    for (const auto& s : b.form.sections) {
        Json x = Json::object();
        x["name"] = s.name;
        x["bars"] = s.bars;
        secs.push(x);
    }
    f["sections"] = secs;
    if (!b.form.text.empty()) f["text"] = b.form.text;
    j["form"] = f;
    j["surprise"] = b.surprise;
    j["ending"] = b.ending;
    Json d = Json::array();
    for (const auto& x : b.derived) d.push(x);
    j["derived"] = d;
    if (withHash) j["sha256"] = b.sha256;
    return j;
}

std::string briefHash(const FactoryBrief& b) { return sha256Hex(briefToJson(b, false).dump()); }

Result<FactoryBrief> briefFromJson(const Json& j) {
    using R = Result<FactoryBrief>;
    if (!j.isObject()) return R::fail("factory.pool_schema", "a brief is not a JSON object");
    if (j["schema"].asString() != kBriefSchema) return R::fail("factory.pool_schema", "schema is not mg.factory.brief/1");
    auto missingStr = [&](const Json& v) { return !v.isString() || v.asString().empty(); };
    for (const char* k : {"profile", "seed", "title", "metre", "family", "riff_grid", "surprise", "ending", "sha256"})
        if (missingStr(j[k])) return R::fail("factory.pool_missing", std::string(k) + " is absent or empty");
    for (const char* k : {"number", "tempo", "swing"})
        if (!j[k].isInt()) return R::fail("factory.pool_missing", std::string(k) + " is absent or not a whole number");
    if (!j["scale"].isObject() || missingStr(j["scale"]["tonic"]) || missingStr(j["scale"]["mode"]))
        return R::fail("factory.pool_missing", "scale is absent or empty");
    if (!j["front_lanes"].isArray() || j["front_lanes"].size() == 0) return R::fail("factory.pool_missing", "front_lanes is absent or empty");
    const bool imported = j["origin"].asString() == "imported";
    if (!j["origin"].isString() || (j["origin"].asString() != "request" && !imported))
        return R::fail("factory.pool_missing", "origin is absent or not request|imported");
    const Json& h = j["hook"];
    if (!h.isObject() || (imported ? missingStr(h["text"])
                                   : (missingStr(h["lane"]) || missingStr(h["top"]) || !h["notes"].isArray() || h["notes"].size() == 0)))
        return R::fail("factory.pool_missing", "hook is absent or empty");
    const Json& f = j["form"];
    if (!f.isObject() || missingStr(f["density"]) ||
        (imported ? missingStr(f["text"]) : (!f["sections"].isArray() || f["sections"].size() == 0)))
        return R::fail("factory.pool_missing", "form is absent or empty");
    if (!j["derived"].isArray()) return R::fail("factory.pool_missing", "derived is absent");
    FactoryBrief b;
    b.profile = j["profile"].asString();
    b.origin = j["origin"].asString();
    b.number = static_cast<int>(j["number"].asInt());
    try {
        std::size_t used = 0;
        const std::string s = j["seed"].asString();
        b.seed = std::stoull(s, &used);
        if (used != s.size() || s[0] == '-') throw std::invalid_argument("seed");
    } catch (...) {
        return R::fail("factory.pool_range", "seed is not an unsigned 64-bit number");
    }
    b.title = j["title"].asString();
    b.tempo = static_cast<int>(j["tempo"].asInt());
    b.metre = j["metre"].asString();
    if (j.contains("tempo_text")) {
        if (!j["tempo_text"].isInt() || j["tempo_text"].asInt() != 2)
            return R::fail("factory.pool_range", "tempo_text: only 2 is accepted; leave it out for the felt tempo alone");
        b.tempoText = 2;
    }
    b.swing = static_cast<int>(j["swing"].asInt());
    b.tonic = j["scale"]["tonic"].asString();
    b.mode = j["scale"]["mode"].asString();
    b.family = j["family"].asString();
    for (const auto& l : j["front_lanes"].asArray()) b.frontLanes.push_back(l.asString());
    b.riffGrid = j["riff_grid"].asString();
    b.hook.lane = h["lane"].asString();
    b.hook.top = h["top"].asString();
    b.hook.text = h["text"].asString();
    b.form.text = f["text"].asString();
    for (const auto& n : h["notes"].isArray() ? h["notes"].asArray() : JsonArray{}) {
        if (!n.isObject() || missingStr(n["note"]) || !n["steps"].isInt()) return R::fail("factory.pool_missing", "a hook note is absent or empty");
        b.hook.notes.push_back({n["note"].asString(), static_cast<int>(n["steps"].asInt())});
    }
    b.form.density = f["density"].asString();
    for (const auto& s : f["sections"].isArray() ? f["sections"].asArray() : JsonArray{}) {
        if (!s.isObject() || missingStr(s["name"]) || !s["bars"].isInt()) return R::fail("factory.pool_missing", "a form section is absent or empty");
        b.form.sections.push_back({s["name"].asString(), static_cast<int>(s["bars"].asInt())});
    }
    b.surprise = j["surprise"].asString();
    b.ending = j["ending"].asString();
    for (const auto& d : j["derived"].asArray()) b.derived.push_back(d.asString());
    b.sha256 = j["sha256"].asString();
    return b;
}

// ---------------- command-line forms ----------------

Result<Hook> parseHook(std::string_view text) {
    using R = Result<Hook>;
    const auto colon = text.find(':');
    const auto caret = text.find('^');
    if (colon == std::string_view::npos || caret == std::string_view::npos || caret < colon)
        return R::fail("factory.brief_range", "hook: write LANE:NOTE/STEPS,NOTE/STEPS,...^TOP");
    Hook h;
    h.lane = trim(text.substr(0, colon));
    h.top = trim(text.substr(caret + 1));
    for (const auto& item : split(text.substr(colon + 1, caret - colon - 1), ',')) {
        const auto slash = item.find('/');
        if (slash == std::string::npos) return R::fail("factory.brief_range", "hook: '" + item + "' needs NOTE/STEPS");
        try {
            std::size_t used = 0;
            const std::string n = item.substr(slash + 1);
            const int steps = std::stoi(n, &used);
            if (used != n.size()) throw std::invalid_argument("steps");
            h.notes.push_back({item.substr(0, slash), steps});
        } catch (...) {
            return R::fail("factory.brief_range", "hook: '" + item + "' has no whole number of steps");
        }
    }
    return h;
}

Result<Form> parseForm(std::string_view text) {
    using R = Result<Form>;
    const auto colon = text.find(':');
    if (colon == std::string_view::npos) return R::fail("factory.brief_range", "form: write DENSITY:NAME=BARS,NAME=BARS,...");
    Form f;
    f.density = trim(text.substr(0, colon));
    for (const auto& item : split(text.substr(colon + 1), ',')) {
        const auto eq = item.rfind('=');
        if (eq == std::string::npos) return R::fail("factory.brief_range", "form: '" + item + "' needs NAME=BARS");
        try {
            std::size_t used = 0;
            const std::string n = item.substr(eq + 1);
            const int bars = std::stoi(n, &used);
            if (used != n.size()) throw std::invalid_argument("bars");
            f.sections.push_back({trim(item.substr(0, eq)), bars});
        } catch (...) {
            return R::fail("factory.brief_range", "form: '" + item + "' has no whole number of bars");
        }
    }
    return f;
}

// ---------------- pool ----------------

namespace {
// A riff grid as a hit pattern: one flag per step, plus the hit count (for the cheap count test).
struct Pocket {
    std::vector<char> hit;
    int hits = 0;
};
Pocket pocketOf(std::string_view grid) {
    int len = 0;
    const auto h = hitSet(grid, len);
    Pocket p;
    p.hit.assign(static_cast<std::size_t>(len), 0);
    for (int i : h) p.hit[static_cast<std::size_t>(i)] = 1;
    p.hits = static_cast<int>(h.size());
    return p;
}
// Within one hit of each other under some rotation (symmetric). Same rule as before: equal lengths, at least
// three hits in the pattern being compared, at most one step differing.
bool nearPocket(const Pocket& a, const Pocket& b) {
    const std::size_t n = a.hit.size();
    if (n == 0 || n != b.hit.size() || std::max(a.hits, b.hits) < 3 || std::abs(a.hits - b.hits) > 1) return false;
    for (std::size_t s = 0; s < n; ++s) {
        int diff = 0;
        for (std::size_t i = 0; i < n && diff <= 1; ++i) diff += a.hit[(i + s) % n] != b.hit[i] ? 1 : 0;
        if (diff <= 1) return true;
    }
    return false;
}
}  // namespace

bool nearPockets(std::string_view a, std::string_view b) { return nearPocket(pocketOf(a), pocketOf(b)); }

Result<Pool> makePool(std::string_view profile, int count, std::uint64_t seed) {
    using R = Result<Pool>;
    auto pv = profileView(profile);
    if (!pv) return pv.error();
    if (count < 1 || count > kMaxPoolCount) return R::fail("factory.pool_range", "count " + std::to_string(count) + " outside 1-1000");
    Pool p;
    p.profile = pv.value().idAtVersion;
    p.seed = seed;
    std::set<std::string> titles;
    std::vector<Pocket> pockets;
    for (int n = 1; n <= count; ++n) {
        bool placed = false;
        for (int attempt = 0; attempt < kRedraws && !placed; ++attempt) {
            BriefRequest q;
            q.profile = p.profile;
            q.number = n;
            q.seed = poolBriefSeed(seed ^ (static_cast<std::uint64_t>(attempt) << 48), n);
            auto b = buildBrief(q);
            if (!b) return b.error();
            if (titles.count(lower(b.value().title))) continue;
            const Pocket pk = pocketOf(b.value().riffGrid);
            bool near = false;
            for (const auto& o : pockets) near = near || nearPocket(pk, o);
            if (near) continue;
            pockets.push_back(pk);
            titles.insert(lower(b.value().title));
            p.briefs.push_back(b.value());
            placed = true;
        }
        if (!placed)
            return R::fail("factory.pool_exhausted", "brief " + std::to_string(n) + ": no unique title and pocket in " +
                                                         std::to_string(kRedraws) + " draws");
    }
    Json j = poolToJson(p);
    p.sha256 = j["sha256"].asString();
    return p;
}

Result<Pool> importPool(std::string_view tsv, std::string_view profile) {
    using R = Result<Pool>;
    auto pv = profileView(profile);
    if (!pv) return pv.error();
    static const std::vector<std::string> cols = {"number", "title",       "tempo",     "metre", "tuning", "scale",   "family",
                                                  "front_lanes", "riff_grid", "hook", "form",   "surprise", "ending"};
    std::vector<std::string> lines;
    for (auto& l : split(tsv, '\n')) {
        std::string x = l;
        if (!x.empty() && x.back() == '\r') x.pop_back();
        lines.push_back(x);
    }
    while (!lines.empty() && trim(lines.back()).empty()) lines.pop_back();
    auto bad = [](std::size_t line, const std::string& why) {
        return R::fail("factory.import", "line " + std::to_string(line) + ": " + why);
    };
    auto cells = [](const std::string& line) {
        std::vector<std::string> c;
        std::size_t at = 0;
        while (true) {
            const auto k = line.find('\t', at);
            c.push_back(line.substr(at, k == std::string::npos ? std::string::npos : k - at));
            if (k == std::string::npos) break;
            at = k + 1;
        }
        return c;
    };
    if (lines.empty()) return bad(1, "no header");
    std::string head = lines[0];
    if (head.rfind("\xEF\xBB\xBF", 0) == 0) head = head.substr(3);
    if (cells(head) != cols) return bad(1, "the header is not the 13 columns number..ending");
    if (lines.size() - 1 > static_cast<std::size_t>(kMaxPoolCount)) return bad(lines.size(), "more than 1000 rows");
    Pool p;
    p.profile = pv.value().idAtVersion;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        const auto c = cells(lines[i]);
        if (c.size() != cols.size()) return bad(i + 1, std::to_string(c.size()) + " columns, 13 needed");
        FactoryBrief b;
        b.profile = p.profile;
        b.origin = "imported";
        b.number = static_cast<int>(i);
        b.title = trim(c[1]);
        try {
            std::size_t used = 0;
            const std::string t = trim(c[2]);
            b.tempo = std::stoi(t, &used);
            if (used != t.size()) throw std::invalid_argument("tempo");
        } catch (...) {
            return bad(i + 1, "tempo '" + c[2] + "' is not a whole number");
        }
        b.metre = trim(c[3]);
        if (isCompoundMetre(b.metre)) b.tempoText = 2;
        b.swing = 50;
        if (const auto k = c[4].find("SWING "); k != std::string::npos) {
            const std::string digits = c[4].substr(k + 6, 2);
            if (digits.size() == 2 && std::isdigit(static_cast<unsigned char>(digits[0])) && std::isdigit(static_cast<unsigned char>(digits[1])))
                b.swing = std::stoi(digits);
        }
        const std::string scale = trim(c[5]);
        const auto sp = scale.find(' ');
        b.tonic = sp == std::string::npos ? scale : scale.substr(0, sp);
        b.mode = sp == std::string::npos ? "" : trim(scale.substr(sp + 1));
        b.family = trim(c[6]);
        for (const auto& n : split(c[7], '+')) {
            int k = 0;
            try {
                k = std::stoi(n);
            } catch (...) {
                return bad(i + 1, "front lane '" + n + "' is not a lane number");
            }
            if (k < 1 || k > static_cast<int>(pv.value().lanes.size())) return bad(i + 1, "front lane " + n + " is not a lane of the dialect");
            b.frontLanes.push_back(pv.value().lanes[static_cast<std::size_t>(k - 1)]);
        }
        b.riffGrid = trim(c[8]);
        b.hook.text = trim(c[9]);
        b.form.text = trim(c[10]);
        const std::string first = lower(split(b.form.text, ' ').front());
        b.form.density = first;
        b.surprise = trim(c[11]);
        b.ending = trim(c[12]);
        b.sha256 = briefHash(b);
        p.briefs.push_back(std::move(b));
    }
    if (p.briefs.empty()) return bad(2, "no rows");
    p.sha256 = poolToJson(p)["sha256"].asString();
    return p;
}

Json poolToJson(const Pool& p) {
    Json j = Json::object();
    j["schema"] = kPoolSchema;
    j["profile"] = p.profile;
    j["seed"] = std::to_string(p.seed);
    j["count"] = static_cast<int>(p.briefs.size());
    j["plan_version"] = 2;  // MG-4574 (ai::factory::kPlanVersionArgv): a plan over a new pool hashes its command lines too
    Json arr = Json::array();
    for (const auto& b : p.briefs) arr.push(briefToJson(b));
    j["briefs"] = arr;
    j["sha256"] = sha256Hex(j.dump());
    return j;
}

std::vector<Problem> checkPool(const Json& pool) {
    std::vector<Problem> out;
    auto add = [&](int n, const char* code, std::string d) { out.push_back({n, code, std::move(d)}); };
    if (!pool.isObject() || pool["schema"].asString() != kPoolSchema) {
        add(0, "factory.pool_schema", "schema is not mg.factory.pool/1");
        return out;
    }
    if (!pool["briefs"].isArray()) {
        add(0, "factory.pool_schema", "briefs is not a list");
        return out;
    }
    const auto& briefs = pool["briefs"].asArray();
    if (!pool["count"].isInt() || pool["count"].asInt() != static_cast<std::int64_t>(briefs.size()))
        add(0, "factory.pool_schema", "count does not equal the number of briefs (" + std::to_string(briefs.size()) + ")");
    if (briefs.empty() || briefs.size() > static_cast<std::size_t>(kMaxPoolCount))
        add(0, "factory.pool_range", "the pool holds " + std::to_string(briefs.size()) + " briefs, outside 1-1000");
    {
        Json copy = Json::parse(pool.dump()).value();  // a deep copy: Json copies share their object
        copy.mutObject().erase("sha256");
        if (pool["sha256"].asString() != sha256Hex(copy.dump())) add(0, "factory.pool_hash", "the pool sha256 does not match");
    }
    struct Seen {
        int pos;
        std::string title, sha;
        Pocket pocket;
    };
    std::vector<Seen> ok;
    for (std::size_t i = 0; i < briefs.size(); ++i) {
        const int pos = static_cast<int>(i) + 1;
        auto b = briefFromJson(briefs[i]);
        if (!b) {
            add(pos, b.error().code.c_str(), b.error().message);
            continue;
        }
        const FactoryBrief& x = b.value();
        if (x.number != pos) add(pos, "factory.pool_schema", "number is " + std::to_string(x.number) + ", expected " + std::to_string(pos));
        if (x.profile != pool["profile"].asString()) add(pos, "factory.pool_schema", "profile differs from the pool's");
        for (const auto& p : rangeProblems(x)) add(pos, "factory.pool_range", p);
        for (const auto& p : nameProblems(x)) add(pos, "factory.pool_names_artist", p);
        if (x.sha256 != briefHash(x)) add(pos, "factory.pool_hash", "the brief sha256 does not match");
        Seen me{pos, lower(x.title), x.sha256, pocketOf(x.riffGrid)};
        for (const auto& o : ok) {
            const std::string m = std::to_string(o.pos);
            if (o.title == me.title) add(pos, "factory.pool_duplicate", "title equals brief " + m + "'s");
            if (o.sha == me.sha) add(pos, "factory.pool_duplicate", "sha256 equals brief " + m + "'s");
            if (nearPocket(me.pocket, o.pocket)) add(pos, "factory.pool_duplicate", "pocket is within one hit of brief " + m + "'s");
        }
        ok.push_back(std::move(me));
    }
    return out;
}

std::vector<std::string> spelledScaleOf(const std::string& tonic, const std::string& mode) {
    const auto steps = modeSteps(tonic, mode);
    if (steps.size() != 7) return {};
    auto s = spelledScale(tonic, steps);
    return s.size() == 7 ? s : std::vector<std::string>{};
}
std::optional<int> notePitchOf(std::string_view note) { return notePitch(note); }
int stepsPerBar(std::string_view metre) { return stepsOf(metre); }

bool isCompoundMetre(std::string_view metre) {
    const auto slash = metre.find('/');
    if (slash == std::string_view::npos || metre.substr(slash + 1) != "8") return false;
    const std::string_view beats = metre.substr(0, slash);
    if (beats.empty() || beats.size() > 3 || beats.find_first_not_of("0123456789") != std::string_view::npos) return false;
    int n = 0;
    for (const char c : beats) n = n * 10 + (c - '0');
    return n >= 6 && n % 3 == 0;
}

int writtenTempo(int feltTempo) { return static_cast<int>(std::lround(feltTempo * 1.5)); }

int oldTempoTexts(const Json& pool) {
    int n = 0;
    if (!pool.isObject() || !pool["briefs"].isArray()) return n;
    for (const auto& b : pool["briefs"].asArray())
        if (b.isObject() && !b.contains("tempo_text") && isCompoundMetre(b["metre"].asString())) ++n;
    return n;
}

}  // namespace mg::factory
