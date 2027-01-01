// MG-3570: the MG Chart reader. A line-by-line port of the reading half of the pipeline builders (Builder.read and
// everything it calls) in both dialects; see include/midigenesis/mgl/chart.h and specs/3570-*/research.md. Comments
// name the builder function each part ports. Qt-free, no I/O.
#include <algorithm>
#include <cmath>

#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/theory/theory.h"

namespace mg::chart {

using py::bad;
using py::PyError;

// ---------------- dialect tables ----------------
namespace {

std::vector<LaneInfo> makeLanes(const std::vector<LaneInfo>& rows, const std::vector<std::string>& drumLanes) {
    std::vector<LaneInfo> out = rows;
    std::vector<int> other;
    for (int c = 0; c < 16; ++c)
        if (c != 9) other.push_back(c);
    for (std::size_t i = 0; i < out.size(); ++i) {
        const bool drum = std::find(drumLanes.begin(), drumLanes.end(), out[i].code) != drumLanes.end();
        out[i].channel = drum ? 9 : other[i % 15];
    }
    return out;
}

DialectInfo makeIndustrial() {
    DialectInfo d;
    d.dialect = Dialect::Industrial;
    d.drumLanes = {"KICK", "SNARE", "HATS", "CYM", "TOMS", "MACH"};
    d.guitars = {"GTL", "GTR", "GTW", "GTS"};
    // code, track name, looseness, spread (lanes.py LANES; spread 1 for SEQ ARP SUB)
    std::vector<LaneInfo> rows = {
        {"KICK", "01 Kick", 0, 3}, {"SNARE", "02 Snare", 1, 3}, {"HATS", "03 Hats", 2, 3}, {"CYM", "04 Cymbals", 2, 3},
        {"TOMS", "05 Toms", 2, 3}, {"MACH", "06 Machine percussion", 0, 3}, {"METAL", "07 Metal hits", 0, 3},
        {"IMPACT", "08 Big impacts", 0, 3}, {"BASS", "09 Picked bass", 3, 3}, {"SUB", "10 Sub bass", 0, 1},
        {"SEQ", "11 Sequenced synth bass", 0, 1}, {"GTL", "12 Guitar left chug", 3, 3}, {"GTR", "13 Guitar right chug", 3, 3},
        {"GTW", "14 Guitar wide chords", 3, 3}, {"GTS", "15 Guitar lead and squeals", 3, 3}, {"CLEAN", "16 Clean guitar", 3, 3},
        {"LEAD", "17 Lead synth", 2, 3}, {"LEAD2", "18 Lead double or harmony", 2, 3}, {"ARP", "19 Arpeggio", 0, 1},
        {"STAB", "20 Stabs", 0, 3}, {"PAD", "21 Dark pad", 0, 3}, {"CHOIR", "22 Choir", 0, 3}, {"STRINGS", "23 Strings", 2, 3},
        {"PIANO", "24 Piano and bells", 2, 3}, {"DRONE", "25 Drone", 0, 3}, {"RISE", "26 Risers and reverse effects", 0, 3}};
    d.lanes = makeLanes(rows, d.drumLanes);
    d.drums = {{"kick", 36}, {"kick2", 35}, {"snare", 38}, {"snare2", 40}, {"rim", 37}, {"clap", 39}, {"hat", 42}, {"pedal", 44},
               {"open", 46}, {"crash", 49}, {"crash2", 57}, {"china", 52}, {"ride", 51}, {"ridebell", 53}, {"splash", 55},
               {"tom1", 50}, {"tom2", 48}, {"tom3", 47}, {"tom4", 45}, {"tom5", 43}, {"tom6", 41}, {"cowbell", 56}, {"tri", 80},
               {"triopen", 81}, {"agogo", 67}, {"agogolow", 68}, {"block", 76}, {"blocklow", 77}, {"cabasa", 69}, {"shaker", 70},
               {"tamb", 54}, {"vibra", 58}};
    d.drumLoud = {{'X', 120}, {'x', 94}, {'o', 72}, {'g', 40}};
    d.noteLoud = {{'X', 112}, {'O', 104}, {'x', 90}, {'o', 72}, {'g', 46}};
    d.oldCodes = {{"KT", "KIT"}, {"MT", "ANVIL"}, {"BA", "BASS"}, {"SB", "SUB"}, {"SQ", "SEQ"}, {"GL", "GTL"}, {"GR", "GTR"},
                  {"GW", "GTW"}, {"GS", "GTS"}, {"GC", "CLEAN"}, {"LD", "LEAD"}, {"LH", "LEAD2"}, {"AR", "ARP"}, {"ST", "STAB"},
                  {"PD", "PAD"}, {"CH", "CHOIR"}, {"SR", "STRINGS"}, {"PB", "PIANO"}, {"DR", "DRONE"}, {"RI", "RISE"}};
    d.creditDate = "2026-12-12";
    return d;
}

DialectInfo makeFunk() {
    DialectInfo d;
    d.dialect = Dialect::Funk;
    d.drumLanes = {"KICK", "SNARE", "HATS", "CYM", "TOMS", "CONGA", "PERC"};
    // funk lanes.py LANES; spread 1 for SYNB and FX
    std::vector<LaneInfo> rows = {
        {"KICK", "01 Kick", 0, 3}, {"SNARE", "02 Snare and ghost notes", 2, 3}, {"HATS", "03 Hi-hat", 2, 3},
        {"CYM", "04 Cymbals", 2, 3}, {"TOMS", "05 Toms", 2, 3}, {"CONGA", "06 Hand drums, congas and bongos", 3, 3},
        {"PERC", "07 Shaker, tambourine, cowbell, claps", 3, 3}, {"BASS", "08 Electric bass, finger and slap", 3, 3},
        {"SYNB", "09 Synth bass", 0, 1}, {"GTL", "10 Scratch guitar", 3, 3}, {"GTR", "11 Chord chops guitar", 3, 3},
        {"GTS", "12 Lead guitar", 3, 3}, {"CLAV", "13 Clavinet", 2, 3}, {"EP", "14 Electric piano", 2, 3}, {"ORGAN", "15 Organ", 2, 3},
        {"PIANO", "16 Acoustic piano", 2, 3}, {"TPT", "17 Trumpet", 2, 3}, {"SAX", "18 Alto sax", 2, 3}, {"BONE", "19 Trombone", 2, 3},
        {"SOLO", "20 Tenor sax", 2, 3}, {"STRINGS", "21 Strings", 2, 3}, {"LEAD", "22 Mono synth lead", 1, 3},
        {"SYNPAD", "23 Brass pad", 0, 3}, {"VOX", "24 Vocal answer oohs", 2, 3}, {"TALK", "25 Talking synth", 1, 3},
        {"VIBES", "26 Vibes", 2, 3}, {"FX", "27 Percussion pickup", 0, 1}};
    d.lanes = makeLanes(rows, d.drumLanes);
    d.drums = {{"kick", 36}, {"kick2", 35}, {"snare", 38}, {"snare2", 40}, {"rim", 37}, {"clap", 39}, {"hat", 42}, {"pedal", 44},
               {"open", 46}, {"crash", 49}, {"crash2", 57}, {"china", 52}, {"ride", 51}, {"ridebell", 53}, {"splash", 55},
               {"tom1", 50}, {"tom2", 48}, {"tom3", 47}, {"tom4", 45}, {"tom5", 43}, {"tom6", 41}, {"cowbell", 56}, {"tri", 80},
               {"triopen", 81}, {"agogo", 67}, {"agogolow", 68}, {"block", 76}, {"blocklow", 77}, {"cabasa", 69}, {"shaker", 70},
               {"tamb", 54}, {"vibra", 58}, {"sidestick", 37}, {"conga", 63}, {"congamute", 62}, {"congalow", 64}, {"bongo", 60},
               {"bongolow", 61}, {"timbale", 65}, {"timbalelow", 66}, {"claves", 75}, {"guiro", 73}, {"guirolong", 74}, {"maracas", 70}};
    d.drumLoud = {{'X', 120}, {'O', 106}, {'x', 94}, {'o', 72}, {'g', 40}, {'h', 26}};
    d.noteLoud = {{'X', 112}, {'O', 104}, {'x', 90}, {'o', 72}, {'g', 44}, {'h', 28}};
    return d;
}

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }

}  // namespace

std::string creditText(const DialectInfo& info, const std::string& model, const std::string& buildDate) {
    // The model label as creditModel reads it back: letters, digits, '.', '_' and '-' (anything else becomes '-'), at most 64.
    std::string label = model.substr(0, 64);
    for (char& c : label)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_')) c = '-';
    return info.creditLead + ", " + (label.empty() ? std::string() : "model " + label + ", ") + (info.funk() ? buildDate : info.creditDate);
}

namespace {
// Where the credit's date starts in a delivered file, std::string::npos when there is no credit; model gets its model.
std::size_t creditDateAt(const std::string& bytes, std::string* model) {
    const std::string lead = "Composed by Claude, ";
    auto at = bytes.find(lead);
    if (at == std::string::npos) return at;
    at += lead.size();
    if (bytes.compare(at, 6, "model ") != 0) return at;
    const auto end = bytes.find(", ", at + 6);
    if (end == std::string::npos || end - (at + 6) > 64) return std::string::npos;
    const std::string m = bytes.substr(at + 6, end - (at + 6));
    for (char c : m)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_')) return std::string::npos;
    if (model) *model = m;
    return end + 2;
}
}  // namespace

std::string creditModel(const std::string& bytes) {
    std::string m;
    return creditDateAt(bytes, &m) == std::string::npos ? std::string() : m;
}

std::string creditDateOf(const std::string& bytes) {
    const auto at = creditDateAt(bytes, nullptr);
    if (at == std::string::npos || at + 10 > bytes.size()) return {};
    const std::string d = bytes.substr(at, 10);
    for (std::size_t i = 0; i < 10; ++i)
        if ((i == 4 || i == 7) ? d[i] != '-' : !(d[i] >= '0' && d[i] <= '9')) return {};
    return d;
}

const DialectInfo& dialectInfo(Dialect d) {
    static const DialectInfo ind = makeIndustrial();
    static const DialectInfo funk = makeFunk();
    return d == Dialect::Funk ? funk : ind;
}

std::optional<Dialect> dialectFromName(std::string_view name) {
    if (name == "industrial") return Dialect::Industrial;
    if (name == "funk") return Dialect::Funk;
    return std::nullopt;
}
const char* dialectName(Dialect d) { return d == Dialect::Funk ? "funk" : "industrial"; }

const LaneInfo* DialectInfo::lane(std::string_view code) const {
    for (const auto& l : lanes)
        if (l.code == code) return &l;
    return nullptr;
}
int DialectInfo::laneIndex(std::string_view code) const {
    for (std::size_t i = 0; i < lanes.size(); ++i)
        if (lanes[i].code == code) return static_cast<int>(i);
    return -1;
}
std::optional<int> DialectInfo::drum(std::string_view name) const {
    for (const auto& [n, p] : drums)
        if (n == name) return p;
    return std::nullopt;
}
std::string DialectInfo::kindOf(std::string_view part) const {
    if (part == "KIT") return "drums";
    if (part == "ANVIL") return funk() ? "" : "anvil";
    if (!lane(part)) return "";
    if (std::find(drumLanes.begin(), drumLanes.end(), part) != drumLanes.end()) return "drums";
    if (std::find(guitars.begin(), guitars.end(), part) != guitars.end()) return "guitar";
    return "notes";
}
std::vector<std::string> DialectInfo::covers(std::string_view part) const {
    if (part == "KIT") return drumLanes;
    if (part == "ANVIL") return {"METAL", "IMPACT"};
    return {std::string(part)};
}
std::string DialectInfo::drumLaneOfName(std::string_view name) const {
    struct Row {
        const char* lane;
        std::vector<const char*> who;
    };
    const std::vector<Row> ind = {{"KICK", {"kick"}}, {"SNARE", {"snare", "rim", "clap"}}, {"HATS", {"hat", "pedal", "open"}},
                                  {"CYM", {"crash", "china", "ride", "splash"}}, {"TOMS", {"tom"}}};
    const std::vector<Row> fk = {{"KICK", {"kick"}}, {"SNARE", {"snare", "rim", "sidestick"}}, {"HATS", {"hat", "pedal", "open"}},
                                 {"CYM", {"crash", "china", "ride", "splash"}}, {"TOMS", {"tom"}}, {"CONGA", {"conga", "bongo", "timbale"}}};
    for (const auto& r : funk() ? fk : ind)
        for (const char* w : r.who)
            if (startsWith(name, w)) return r.lane;
    return funk() ? "PERC" : "MACH";
}
std::string DialectInfo::drumLaneOfPitch(int pitch) const {
    for (const auto& [n, p] : drums)  // DRUM_OF.setdefault: the first name of a pitch decides
        if (p == pitch) return drumLaneOfName(n);
    return "";
}

int stepsIn(const Metre& m) { return static_cast<int>(py::floorDivInt(static_cast<std::int64_t>(m.num) * 16, m.den)); }

std::string Diagnostic::text() const {
    if (songLevel) return message;
    return "line " + std::to_string(span.line) + ": " + message + "   [" + excerpt + "]";
}

std::vector<std::string> filledRowWarnings(const ChartDocument& doc) {
    std::vector<std::string> out;
    for (const auto& p : doc.problems)
        if (p.code == "chart.count.bar_steps" && p.severity == Severity::Warning) out.push_back(p.code + ": " + p.text());
    return out;
}

bool DeclaredChord::tone(int pitch) const {
    const int pc = ((pitch % 12) + 12) % 12;
    return pc == bass || std::find(pitchClasses.begin(), pitchClasses.end(), pc) != pitchClasses.end();
}

const Pattern* ChartDocument::pattern(std::string_view name) const {
    for (const auto& p : patterns)
        if (p.name == name) return &p;
    return nullptr;
}
std::optional<std::string> ChartDocument::aliasOf(std::string_view name) const {
    for (const auto& [k, v] : alias)
        if (k == name) return v;
    return std::nullopt;
}

namespace {

constexpr int kBase[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isMarkChar(char c) { return c == '!' || c == '~' || c == '/' || c == '\\' || c == '\''; }
bool allMarks(std::string_view s) { return std::all_of(s.begin(), s.end(), isMarkChar); }

// re.fullmatch(r"[A-G][#b]?-?\d", x)
bool isNoteName(std::string_view x) {
    std::size_t i = 0;
    if (i >= x.size() || x[i] < 'A' || x[i] > 'G') return false;
    ++i;
    if (i < x.size() && (x[i] == '#' || x[i] == 'b')) ++i;
    if (i < x.size() && x[i] == '-') ++i;
    if (i >= x.size() || !isDigit(x[i])) return false;
    return i + 1 == x.size();
}
// kit.pitch
int pitchOf(std::string_view x) {
    int i = 1, acc = 0;
    if (x[1] == '#') acc = 1, ++i;
    else if (x[1] == 'b') acc = -1, ++i;
    const int oct = static_cast<int>(py::toInt(x.substr(static_cast<std::size_t>(i))));
    return 12 * (oct + 1) + kBase[x[0] - 'A'] + acc;
}
int onePitch(std::string_view x) {  // one_pitch
    if (!isNoteName(x)) bad("cannot read note '" + std::string(x) + "'");
    const int p = pitchOf(x);
    if (p < 0 || p > 127) bad("note out of range: " + std::string(x));
    return p;
}

const std::vector<std::pair<std::string, std::vector<int>>>& shapes() {
    static const std::vector<std::pair<std::string, std::vector<int>>> s = {
        {"++", {0, 7, 12}}, {"+", {0, 7}}, {"t", {0, 6}}, {"o", {0, 12}}, {"f", {0, 5}}, {"m", {0, 3, 7}}, {"M", {0, 4, 7}}, {"", {0}}};
    return s;
}

struct Named {
    std::vector<int> pitches;
    std::string marks;
};
using NameList = std::vector<std::optional<Named>>;

// names(): note names, [D3 A3 F4] and D2*4
NameList names(std::string_view text) {
    NameList out;
    for (const auto& whole : py::tokens(py::expandRepeats(text))) {
        const auto part = py::partition(whole, "*");
        const std::string& tok = part.head;
        std::optional<Named> one;
        if (tok == "." || tok == "r") {
            one = std::nullopt;
        } else if (!tok.empty() && tok[0] == '[') {
            const auto close = tok.find(']');
            if (close == std::string::npos || !allMarks(std::string_view(tok).substr(close + 1))) bad("cannot read " + tok);
            Named n;
            for (const auto& x : py::split(std::string_view(tok).substr(1, close - 1))) n.pitches.push_back(onePitch(x));
            n.marks = tok.substr(close + 1);
            one = n;
        } else {
            // ([A-G][#b]?-?\d)(\+\+|\+|[tofmM])?([!~/\\']*)
            bool matched = false;
            std::size_t i = 0;
            if (!tok.empty() && tok[0] >= 'A' && tok[0] <= 'G') {
                i = 1;
                if (i < tok.size() && (tok[i] == '#' || tok[i] == 'b')) ++i;
                if (i < tok.size() && tok[i] == '-') ++i;
                if (i < tok.size() && isDigit(tok[i])) {
                    ++i;
                    const std::string name = tok.substr(0, i);
                    for (const auto& [suffix, offs] : shapes()) {
                        if (std::string_view(tok).substr(i, suffix.size()) != suffix) continue;
                        const std::string_view rest = std::string_view(tok).substr(i + suffix.size());
                        if (!allMarks(rest)) continue;
                        Named n;
                        const int base = onePitch(name);
                        for (int o : offs) n.pitches.push_back(base + o);
                        n.marks = std::string(rest);
                        one = n;
                        matched = true;
                        break;
                    }
                }
            }
            if (!matched) bad("cannot read note '" + tok + "'");
        }
        const bool star = !part.sep.empty();
        const std::string& times = part.tail;
        if (star && (times.empty() || !std::all_of(times.begin(), times.end(), isDigit))) bad("cannot read " + tok + part.sep + times);
        std::int64_t count = star ? py::toInt(times) : 1;
        if (count > 100000) py::raise("Fatal", "a repeat count this large is beyond this reader: " + whole);
        for (std::int64_t k = 0; k < count; ++k) out.push_back(one);
    }
    return out;
}

// MG-3620 step 2: set while a CHART 3 document is read (one reader per thread at a time); a leading '+' is a number.
thread_local bool gPlusNumbers = false;

// MG-4869: a number without a range of its own lies in -1000000..1000000, so that no later sum wraps around.
constexpr double kLargestNumber = 1000000;
std::int64_t whole(std::string_view x) {
    const auto digits = std::count_if(x.begin(), x.end(), isDigit);
    const std::int64_t v = digits > 18 ? 0 : py::toInt(x);
    if (digits > 18 || v > static_cast<std::int64_t>(kLargestNumber) || v < -static_cast<std::int64_t>(kLargestNumber))
        bad("a number above 1000000 is too large for a chart: " + std::string(x));
    return v;
}

// number(): '3', '0.5' or '4/3' (CHART 3 also '+3')
double number(std::string_view x) {
    std::size_t i = 0;
    if (gPlusNumbers && i < x.size() && x[i] == '+') x.remove_prefix(1);
    if (i < x.size() && x[i] == '-') ++i;
    const std::size_t d0 = i;
    while (i < x.size() && isDigit(x[i])) ++i;
    bool okNum = i > d0;
    if (okNum && i < x.size() && x[i] == '.') {
        const std::size_t f0 = ++i;
        while (i < x.size() && isDigit(x[i])) ++i;
        okNum = i > f0;
    }
    std::size_t slash = std::string_view::npos;
    if (okNum && i < x.size() && x[i] == '/') {
        slash = i;
        const std::size_t s0 = ++i;
        while (i < x.size() && isDigit(x[i])) ++i;
        okNum = i > s0;
    }
    if (!okNum || i != x.size()) bad("not a number: " + std::string(x));
    const double a = py::toFloat(x.substr(0, slash == std::string_view::npos ? x.size() : slash));
    const double b = slash == std::string_view::npos ? 1.0 : py::toFloat(x.substr(slash + 1));
    if (b == 0) py::raise("ZeroDivisionError", "float division by zero");
    if (std::fabs(a / b) > kLargestNumber) bad("a number above 1000000 is too large for a chart: " + std::string(x));
    return a / b;
}

std::map<std::string, std::string> options(const std::vector<std::string>& words, const std::vector<std::string>& allowed) {
    std::map<std::string, std::string> out;
    for (const auto& w : words) {
        const auto p = py::partition(w, "=");
        if (p.sep.empty() || std::find(allowed.begin(), allowed.end(), p.head) == allowed.end()) {
            std::vector<std::string> sorted = allowed;
            std::sort(sorted.begin(), sorted.end());
            std::string known;
            for (const auto& a : sorted) known += (known.empty() ? "" : " ") + a;
            bad("unknown option '" + w + "' (known: " + known + ")");
        }
        out[p.head] = p.tail;
    }
    return out;
}

Metre metreOf(std::string_view x) {
    if (x.find('+') != std::string_view::npos) {  // 5/8+6/8 is one bar of 11/8
        std::vector<Metre> parts;
        for (const auto& y : py::splitOn(x, "+")) parts.push_back(metreOf(y));
        bool even = true;
        std::int64_t sum = 0;
        for (const auto& m : parts) {
            const std::int64_t s = py::floorDivInt(static_cast<std::int64_t>(m.num) * 16, m.den);
            sum += s;
            if (s % 2 != 0) even = false;
        }
        if (sum > 16 * static_cast<std::int64_t>(kLargestNumber)) bad("a number above 1000000 is too large for a chart: " + std::string(x));
        return Metre{static_cast<int>(py::floorDivInt(sum, even ? 2 : 1)), even ? 8 : 16};
    }
    const auto slash = x.find('/');
    bool okM = slash != std::string_view::npos && slash > 0;
    if (okM)
        for (std::size_t i = 0; i < slash; ++i) okM = okM && isDigit(x[i]);
    const std::string_view den = okM ? x.substr(slash + 1) : std::string_view();
    if (!okM || !(den == "2" || den == "4" || den == "8" || den == "16")) bad("metre should look like 7/8: " + std::string(x));
    return Metre{static_cast<int>(whole(x.substr(0, slash))), static_cast<int>(py::toInt(den))};
}

struct Place {
    int a, b, s;
    double end;
};
Place place(std::string_view text, int bars, double size) {
    // (\d+)(?:-(\d+))?(?::(\d+)(?:-(\d+))?)?
    std::size_t i = 0;
    const auto digits = [&]() {
        const std::size_t s0 = i;
        while (i < text.size() && isDigit(text[i])) ++i;
        return std::string(text.substr(s0, i - s0));
    };
    std::string m1 = digits(), m2, m3, m4;
    bool okP = !m1.empty();
    if (okP && i < text.size() && text[i] == '-') {
        ++i;
        m2 = digits();
        okP = !m2.empty();
    }
    if (okP && i < text.size() && text[i] == ':') {
        ++i;
        m3 = digits();
        okP = !m3.empty();
        if (okP && i < text.size() && text[i] == '-') {
            ++i;
            m4 = digits();
            okP = !m4.empty();
        }
    }
    if (!okP || i != text.size()) bad("cannot read the place '" + std::string(text) + "'");
    const std::int64_t a = py::toInt(m1), b = py::toInt(m2.empty() ? m1 : m2);
    if (!(1 <= a && a <= b && b <= bars)) bad("bars " + std::to_string(a) + "-" + std::to_string(b) + ", but there are only " + std::to_string(bars));
    const std::int64_t s = m3.empty() ? 1 : whole(m3);
    const double end = !m4.empty() ? number(m4) : (m3.empty() ? size : 999.0);
    return Place{static_cast<int>(a - 1), static_cast<int>(b - 1), static_cast<int>(s - 1), end};
}

class Reader {
public:
    Reader(ChartDocument& doc, const ReadOptions& options) : d_(doc), info_(dialectInfo(doc.dialect)), options_(options) {}
    void read();

private:
    ChartDocument& d_;
    const DialectInfo& info_;
    const ReadOptions options_;
    int pat_ = -1;
    int sec_ = -1;
    // MG-3620 step 2 (owner decision 126): CHART 3 reads one grammar for both dialects and keeps @ across M lines.
    int carryPat_ = -1;
    int carryVel_ = 100;
    bool v3() const { return d_.version >= 3; }
    bool funkGrammar() const { return info_.funk() || v3(); }
    // The dialect's loudness letters; CHART 3 adds the funk letters the dialect lacks (industrial O and h).
    int loud(const std::map<char, int>& own, const std::map<char, int>& funk, char c) const {
        if (auto it = own.find(c); it != own.end()) return it->second;
        if (v3()) {
            if (auto it = funk.find(c); it != funk.end()) return it->second;
        }
        return -1;
    }
    int drumLoud(char c) const { return loud(info_.drumLoud, dialectInfo(Dialect::Funk).drumLoud, c); }
    int noteLoud(char c) const { return loud(info_.noteLoud, dialectInfo(Dialect::Funk).noteLoud, c); }

    void say(int n, const std::string& what) {
        Diagnostic g;
        g.span = spanOf(n);
        g.message = what;
        g.excerpt = n ? py::firstChars(py::strip(d_.lines[static_cast<std::size_t>(n - 1)]), 90) : "";
        g.phase = Phase::Read;
        classifyDiagnostic(g);
        d_.problems.push_back(std::move(g));
    }
    // The bars a drum row of `steps` steps reaches: the missing steps of its last bar are rests. MG-4253: a row longer than
    // one bar that stops inside a bar is named in a warning; before, it was an error (ReadOptions::wholeDrumRows).
    int drumRowBars(int n, const Pattern& p, int steps) {
        constexpr double kSame = .01;  // of a sixteenth
        const double length = steps * p.unit;  // in sixteenths, as p.size()
        const bool whole = length <= p.size() || py::mod(length, p.size()) <= kSame;
        if (whole || options_.wholeDrumRows) {
            if (!whole) say(n, "drum row has " + std::to_string(steps) + " steps, not whole bars of " + py::formatG(p.size() / p.unit));
            const auto full = static_cast<std::int64_t>(std::trunc(length));
            return static_cast<int>(std::max<std::int64_t>(1, -py::floorDivInt(-full, p.size())));
        }
        d_.newDrumRule = true;
        FilledRow row;
        row.line = n;
        row.steps = steps;
        row.pattern = p.name;
        row.barSteps = p.size() / p.unit;
        if (std::abs(row.barSteps - std::round(row.barSteps)) <= .05) row.barSteps = std::round(row.barSteps);  // unit=1.3333, 0.333
        const int fullBars = static_cast<int>(steps / row.barSteps);
        const double over = steps - fullBars * row.barSteps;
        if (over * p.unit <= kSame) return fullBars;
        row.bars = fullBars + 1;
        if ((row.barSteps - over) * p.unit <= kSame) return row.bars;
        row.oneOver = std::abs(over - 1) * p.unit <= kSame;
        const double rests = row.bars * row.barSteps - steps;  // not whole when a bar has no whole number of steps
        const std::string count = rests != std::round(rests) ? "rests" : rests == 1 ? "1 rest" : py::formatG(rests) + " rests";
        say(n, "the drum row stops inside a bar: " + std::to_string(steps) + " steps, bars here have " + py::formatG(row.barSteps) +
                   (row.oneOver ? ", 1 step over (maybe a miscount)" : "") + "; filled with " + count + " to " + std::to_string(row.bars) +
                   " bars");
        d_.filledRows.push_back(row);
        return row.bars;
    }
    Span spanOf(int n) const { return statementSpan(d_, n); }
    bool isKind(std::string_view x) const { return !info_.kindOf(x).empty(); }
    bool isLane(std::string_view x) const { return info_.lane(x) != nullptr; }
    std::string oldCode(const std::string& x) const {
        for (const auto& [k, v] : info_.oldCodes)
            if (k == x) return v;
        return x;
    }
    // alias.get(x, OLD.get(x, x) if not alias else x)
    std::string laneName(const std::string& x) const {
        if (auto a = d_.aliasOf(x)) return *a;
        return d_.alias.empty() ? oldCode(x) : x;
    }
    Pattern& pat() { return d_.patterns[static_cast<std::size_t>(pat_)]; }
    Section& sec() { return d_.sections[static_cast<std::size_t>(sec_)]; }
    Pattern* findPattern(const std::string& name) {
        for (auto& p : d_.patterns)
            if (p.name == name) return &p;
        return nullptr;
    }

    void line(int n, const std::string& ln);
    double okTempo(const std::string& r) {
        const double v = number(r);
        if (!(20 <= v && v <= 400)) bad("tempo out of range");
        return v;
    }
    double okSwing(const std::string& r) {
        const double v = number(r);
        if (!(45 <= v && v <= 75)) bad("SWING is 45 to 75 (50 straight, 66 triplet feel)");
        return v;
    }
    void doKey(int n, const std::string& r);
    void importLine(int n, const std::string& word, const std::string& r);
    void doSound(int n, const std::string& r);
    void doPart(int n, const std::string& r);
    void doLayer(int n, const std::string& r);
    Derive derive(const std::string& text);
    void doPat(int n, const std::string& r);
    void doSection(int n, const std::string& r);
    void advance(int n, Pattern& p, double steps, const std::string& what);
    void put(Pattern& p, double pos, double length, std::vector<int> pitches, int vel, const std::string& voice, const std::string& marks, int n);
    void patternLine(int n, const std::string& word, const std::string& rest);
    void grid(int n, Pattern& p, const std::string& rest);
    void melody(int n, Pattern& p, const std::string& rest);
    void exact(int n, Pattern& p, const std::string& rest);
    void stream(int n, Pattern& p, const std::string& rest);
    void anvils(int n, Pattern& p, const std::string& rest);
    void sectionLine(int n, const std::string& word, const std::string& rest, int statement, int position);
    void doChart(const std::string& r);
    void chordsLine(int n, const std::string& r);
};

void Reader::read() {
    for (std::size_t i = 0; i < d_.lines.size(); ++i) {
        const int n = static_cast<int>(i) + 1;
        const std::string ln = py::strip(py::cutComment(d_.lines[i]));
        if (ln.empty() || startsWith(ln, "```") || ln[0] == '#') continue;
        std::string up = ln;
        for (auto& c : up)
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if (up == "END OF SONG") {
            d_.finished = true;
            break;
        }
        try {
            line(n, ln);
        } catch (const PyError& e) {
            if (e.kind == "Bad") say(n, e.message);
            else if (e.kind == "ValueError" || e.kind == "IndexError" || e.kind == "KeyError" || e.kind == "ZeroDivisionError")
                say(n, "cannot read this line (" + e.message + ")");
            else {
                d_.fatal = "line " + std::to_string(n) + ": " + e.kind + ": " + e.message;
                return;
            }
        }
    }
    if (!d_.finished) {
        Diagnostic g;
        g.songLevel = true;
        g.message = "no END OF SONG line: the text may be cut off";
        g.phase = Phase::Read;
        classifyDiagnostic(g);
        d_.problems.push_back(g);
    }
}

void Reader::line(int n, const std::string& ln) {
    const auto p = py::partition(ln, " ");
    const std::string& word = p.head;
    const std::string rest = py::strip(p.tail);
    const bool funk = info_.funk();
    // MG-3599: the version line counts only before the first PAT or SECTION; anywhere else it is read as before.
    if (word == "CHART" && d_.patterns.empty() && d_.sections.empty()) {
        doChart(rest);
        return;
    }
    // MG-3714: CHART 3 header lines LANE, PPQ and MAP, before the first PAT or SECTION (read errors in older versions
    // and anywhere else, as they always were).
    if (v3() && d_.patterns.empty() && d_.sections.empty() && (word == "LANE" || word == "PPQ" || word == "MAP")) {
        importLine(n, word, rest);
        return;
    }
    // MG-4221: of two drum hits that meet at one place the louder stays. A header line like CHART, in every version; an
    // unknown line anywhere else, as it always was.
    if (word == "HITS" && options_.hitsLine && d_.patterns.empty() && d_.sections.empty()) {
        if (rest != "louder") bad("unknown option '" + rest + "' on the HITS line (known: louder)");
        d_.hitsLouder = true;
        return;
    }
    static const std::vector<std::string> headInd = {"SONG", "TEMPO", "METRE", "SEED", "KEY", "PART", "SOUND", "LAYER", "PAT", "SECTION"};
    static const std::vector<std::string> headFunk = {"SONG", "TEMPO", "METRE", "SWING", "SEED", "KEY", "PART", "SOUND", "LAYER", "PAT", "SECTION"};
    const auto& head = funk || v3() ? headFunk : headInd;
    const bool sectionWord = word == "TEMPO" || word == "METRE" || ((funk || v3()) && word == "SWING");
    if (std::find(head.begin(), head.end(), word) != head.end() && !(sec_ >= 0 && sectionWord)) {
        if (word == "PAT" || word == "SECTION") pat_ = sec_ = -1;
        if (word == "SONG") d_.title = py::stripChars(rest, "\"");
        else if (word == "TEMPO") d_.tempo = okTempo(rest);
        else if (word == "METRE") d_.metre = metreOf(rest);
        else if (word == "SWING") d_.swing = okSwing(rest);
        else if (word == "SEED") d_.seed = py::toInt(rest);
        else if (word == "KEY") doKey(n, rest);
        else if (word == "PART") {
            if (funk) bad("PART lines are not used here; write PAT name LANE with the 27 lane names");
            doPart(n, rest);
        } else if (word == "SOUND") doSound(n, rest);
        else if (word == "LAYER") doLayer(n, rest);
        else if (word == "PAT") doPat(n, rest);
        else doSection(n, rest);
        return;
    }
    if (sec_ >= 0) {
        if (word == "TAKE") {
            auto w = py::split(rest);
            const bool preserve = w.size() > 1 && w[1] == "preserve";
            if (preserve) w.erase(w.begin() + 1);
            LaneTake take;
            if (w.size()>1 && w[1]=="order") {
                if (!preserve || w.size()<4) bad("TAKE order requires preserve and a key count");
                const auto count=py::toInt(w[2]);
                if (count<1 || count>128 || w.size()<3+static_cast<std::size_t>(count))
                    bad("Invalid TAKE order size");
                std::set<int> seen;
                for (std::size_t j=3;j<3+static_cast<std::size_t>(count);++j) {
                    const auto key=py::toInt(w[j]);
                    if (key<0 || key>127 || !seen.insert(static_cast<int>(key)).second)
                        bad("TAKE order requires distinct MIDI keys");
                    take.wireOrder.push_back(static_cast<int>(key));
                }
                w.erase(w.begin()+1,w.begin()+3+static_cast<std::ptrdiff_t>(count));
            }
            // MG-3673: an explicit empty take (silence or hook deletion). Older readers refuse the line, since it has
            // no note groups; this reader takes it only in CHART 3 or later, only in preserve mode, and alone.
            if (w.size()>1 && w[1]=="empty") {
                if (d_.version < 3) bad("TAKE ... empty needs CHART 3 or later");
                if (!preserve) bad("TAKE ... empty requires preserve");
                if (w.size()!=2 || !info_.lane(w.front())) bad("TAKE ... empty takes a lane and nothing after empty");
                if (sec().takes.count(w.front())) bad("duplicate TAKE for this lane");
                take.preserveEdges = true;
                take.empty = true;
                take.line = n;
                sec().takes.emplace(w.front(), std::move(take));
                return;
            }
            if (w.size() < 5 || w.size() > 16385 || (w.size() - 1) % 4 || !info_.lane(w.front()))
                bad("TAKE needs a lane and groups of start duration pitch velocity");
            if (sec().takes.count(w.front())) bad("duplicate TAKE for this lane");
            take.preserveEdges = preserve;
            take.line = n;
            std::map<int, int> ends;
            for (std::size_t i = 1; i < w.size(); i += 4) {
                const auto t = py::toInt(w[i]), d = py::toInt(w[i + 1]);
                const auto pch = py::toInt(w[i + 2]), vel = py::toInt(w[i + 3]);
                if (t < 0 || t > 100000000 || d < (v3() ? 0 : 1) || d > 100000000 || pch < 0 || pch > 127 || vel < 1 || vel > 127)
                    bad("TAKE value out of range");
                auto& end = ends[static_cast<int>(pch)];
                if (t < end) bad("TAKE same-pitch notes overlap or are out of order");
                end = static_cast<int>(t + d);
                take.notes.push_back({static_cast<int>(t), static_cast<int>(d), static_cast<int>(pch), static_cast<int>(vel)});
            }
            sec().takes.emplace(w.front(), std::move(take));
            return;  // no change to pattern placement numbering
        }
        if (d_.version >= 2 && word == "CHORDS") {  // MG-3599: takes no statement number, so occurrence IDs stay
            chordsLine(n, rest);
            return;
        }
        sectionLine(n, word, rest, ++sec().statements, 1);
        return;
    }
    if (pat_ >= 0) {
        patternLine(n, word, rest);
        return;
    }
    bad("line outside a PAT or SECTION");
}

// MG-3714 header lines:
//   LANE <code> channel=<1..16> [program=<0..127>]
//   PPQ <1..32767>                          (other than 480: no PAT or LAYER, sections hold only TAKE, METRE, CHORDS)
//   MAP exact | MAP TEMPO <tick> <us> | MAP METRE <tick> <num>/<den> <clocks> <32nds> | MAP KEY <tick> <sf> <mi>
// Any MAP line puts the song in exact-map mode: its tempo, time signature and key events are the MAP events only.
void Reader::importLine(int n, const std::string& word, const std::string& raw) {
    // MG-3729: LANE ... name="TEXT" is the last option; TEXT may hold spaces, never a double quote.
    std::string r = raw, laneName;
    bool named = false;
    if (word == "LANE") {
        const auto at = r.find("name=\"");
        if (at != std::string::npos) {
            if (at == 0 || (r[at - 1] != ' ' && r[at - 1] != '\t')) bad("LANE name= is a separate option, like name=\"08 Bass\"");
            const auto close = r.find('"', at + 6);
            if (close == std::string::npos) bad("LANE name= has no closing quote");
            laneName = r.substr(at + 6, close - at - 6);
            if (laneName.empty() || laneName.size() > 200) bad("LANE name= takes 1 to 200 bytes");
            if (laneName.find_first_of("\r\n") != std::string::npos) bad("LANE name= takes no line break");
            if (!py::strip(r.substr(close + 1)).empty()) bad("LANE name= is the last option");
            r = r.substr(0, at);
            named = true;
        }
    }
    const auto w = py::split(r);
    const auto integer = [&](const std::string& x, std::int64_t lo, std::int64_t hi, const char* what) {
        bool digits = !x.empty();
        for (std::size_t i = (x.size() > 1 && x[0] == '-') ? 1 : 0; i < x.size(); ++i) digits = digits && isDigit(x[i]);
        if (!digits || x.size() > 12) bad(std::string(what) + " is not a whole number: " + x);
        const std::int64_t v = py::toInt(x);
        if (v < lo || v > hi) bad(std::string(what) + " out of range: " + x);
        return v;
    };
    if (word == "LANE") {
        if (w.empty() || !isLane(w[0])) bad("LANE needs a lane, like LANE BASS channel=2 program=33");
        if (d_.laneMidi.count(w[0])) bad("a second LANE line for " + w[0]);
        LaneMidi m;
        m.line = n;
        bool channel = false;
        for (std::size_t i = 1; i < w.size(); ++i) {
            const auto p = py::partition(w[i], "=");
            if (p.sep.empty()) bad("LANE options look like channel=2 program=33");
            if (p.head == "channel" && !channel) m.channel = static_cast<int>(integer(p.tail, 1, 16, "channel")) - 1, channel = true;
            else if (p.head == "program" && !m.program) m.program = static_cast<int>(integer(p.tail, 0, 127, "program"));
            else bad("unknown or repeated LANE option " + p.head);
        }
        if (!channel) bad("LANE needs channel=1..16");
        if (named) m.name = laneName;
        d_.laneMidi.emplace(w[0], m);
    } else if (word == "PPQ") {
        if (w.size() != 1) bad("PPQ takes one number");
        if (d_.ppqLine) bad("a second PPQ line");
        d_.ppq = static_cast<int>(integer(w[0], 1, 32767, "PPQ"));
        d_.ppqLine = n;
    } else {
        d_.exactMap = true;
        if (w.size() == 1 && w[0] == "exact") return;
        MapEvent e;
        e.line = n;
        if (w.size() == 3 && w[0] == "TEMPO") {
            e.tick = static_cast<int>(integer(w[1], 0, 1000000000, "tick"));
            const auto us = integer(w[2], 0, 16777215, "microseconds");
            e.kind = 0x51;
            e.data = {static_cast<std::uint8_t>(us >> 16), static_cast<std::uint8_t>(us >> 8), static_cast<std::uint8_t>(us)};
        } else if (w.size() == 5 && w[0] == "METRE") {
            e.tick = static_cast<int>(integer(w[1], 0, 1000000000, "tick"));
            const auto p = py::partition(w[2], "/");
            const auto num = integer(p.head, 0, 255, "numerator");
            const auto den = integer(p.tail, 1, 1 << 30, "denominator");
            int exp = 0;
            while ((std::int64_t{1} << exp) < den) ++exp;
            if ((std::int64_t{1} << exp) != den) bad("the denominator is not a power of two: " + p.tail);
            e.kind = 0x58;
            e.data = {static_cast<std::uint8_t>(num), static_cast<std::uint8_t>(exp),
                      static_cast<std::uint8_t>(integer(w[3], 0, 255, "clocks")), static_cast<std::uint8_t>(integer(w[4], 0, 255, "32nds"))};
        } else if (w.size() == 4 && w[0] == "KEY") {
            e.tick = static_cast<int>(integer(w[1], 0, 1000000000, "tick"));
            const auto sf = integer(w[2], -128, 127, "sharps or flats");
            e.kind = 0x59;
            e.data = {static_cast<std::uint8_t>(sf & 0xFF), static_cast<std::uint8_t>(integer(w[3], 0, 255, "mode"))};
        } else {
            bad("MAP lines: MAP exact, MAP TEMPO tick microseconds, MAP METRE tick n/d clocks 32nds, MAP KEY tick sf mi");
        }
        if (!d_.map.empty() && d_.map.back().tick > e.tick) bad("MAP events go in time order");
        d_.map.push_back(std::move(e));
    }
}

void Reader::doChart(const std::string& r) {
    if (r != "2" && r != "3") bad("CHART: unknown version '" + r + "'; this build reads CHART 2 and CHART 3 (no CHART line is version 1)");
    d_.version = r == "3" ? 3 : 2;
    gPlusNumbers = d_.version >= 3;
}

// CHORDS 1-4 Em: whole bars of the section, one chord name the product's chord reader accepts.
void Reader::chordsLine(int n, const std::string& r) {
    Section& s = sec();
    const auto p = py::partition(r, " ");
    if (p.head.empty() || p.head.find(':') != std::string::npos) bad("CHORDS: give whole bars and one chord, like CHORDS 1-4 Em");
    Place pl{};
    try {
        pl = place(p.head, s.bars, 16);
    } catch (const PyError& e) {
        if (e.kind != "Bad") throw;
        bad("CHORDS: " + e.message);
    }
    const std::string symbol = py::strip(p.tail);
    auto chord = py::split(symbol).size() == 1 ? theory::parseChordSymbol(symbol)
                                               : Result<theory::Chord>::fail("theory.bad_chord", "one chord name");
    if (!chord.ok()) bad("CHORDS: cannot read the chord '" + symbol + "'");
    for (const auto& c : s.chords)
        if (pl.a <= c.b && c.a <= pl.b) bad("CHORDS: two chords on bar " + std::to_string(std::max(pl.a, c.a) + 1));
    DeclaredChord dc;
    dc.a = pl.a;
    dc.b = pl.b;
    dc.symbol = symbol;
    dc.root = chord.value().root;
    dc.bass = chord.value().bass;
    dc.pitchClasses = chord.value().pitchClasses();
    dc.line = n;
    s.chords.push_back(std::move(dc));
}

void Reader::doKey(int n, const std::string& r) {
    static const std::vector<std::pair<std::string, int>> noteNames = {
        {"C", 0}, {"B#", 0}, {"C#", 1}, {"Db", 1}, {"D", 2}, {"D#", 3}, {"Eb", 3}, {"E", 4}, {"Fb", 4}, {"F", 5}, {"E#", 5},
        {"F#", 6}, {"Gb", 6}, {"G", 7}, {"G#", 8}, {"Ab", 8}, {"A", 9}, {"A#", 10}, {"Bb", 10}, {"B", 11}, {"Cb", 11}};
    const auto ns = py::split(r);
    std::set<int> pcs;
    int tonic = -1;
    bool okK = ns.size() >= 5;
    for (const auto& x : ns) {
        auto it = std::find_if(noteNames.begin(), noteNames.end(), [&](const auto& e) { return e.first == x; });
        if (it == noteNames.end()) okK = false;
        else {
            if (tonic < 0) tonic = it->second;
            pcs.insert(it->second);
        }
    }
    if (!okK) {
        say(n, "note: KEY needs the notes of the scale, for example KEY D Eb F G A Bb C");
        return;
    }
    d_.scale = std::vector<int>(pcs.begin(), pcs.end());
    // Keep the absolute sorted ladder for steps=, but identify the mode relative to
    // the written tonic. Major/minor precede their ionian/aeolian aliases.
    d_.declaredKey.reset();
    for (const auto& scale : theory::builtinScales()) {
        if (scale.intervals.size() == pcs.size() &&
            std::all_of(scale.intervals.begin(), scale.intervals.end(), [&](int i) { return pcs.count((tonic + i) % 12); })) {
            d_.declaredKey = KeySignature{tonic, scale.name};
            break;
        }
    }
}

void Reader::doSound(int n, const std::string& r) {  // preview sounds only: checked, not kept
    const auto w = py::split(r);
    if (w.empty()) py::raise("IndexError", "list index out of range");
    if (!isLane(w[0]) && w[0] != "KIT") bad("unknown lane " + w[0]);
    std::vector<std::int64_t> values;
    bool program = false;
    if (w.size() > 1 && w[1].find('=') == std::string::npos) values.push_back(whole(w[1])), program = true;
    const std::vector<std::string> rest(w.begin() + (program ? 2 : 1), w.end());
    for (const auto& [k, v] : options(rest, {"vol", "pan", "rev", "cho"})) values.push_back(whole(v));
    for (auto v : values)
        if (v < 0 || v > 127) bad("values go from 0 to 127");
    if (program) d_.soundPrograms[w[0]] = {static_cast<int>(values.front()), n};  // MG-3747
    // MG-3695: a clean SOUND line writes nothing into the MIDI; CHART 3 says so (earlier versions unchanged).
    // MG-4283: a program number is written by an export with --sound-programs; volume, pan and the sends never are.
    if (v3())
        say(n, program ? "warning: SOUND writes nothing into the MIDI unless you export with --sound-programs (a LANE program still comes first)"
                       : "warning: SOUND writes nothing into the MIDI (a preview setting only)");
}

void Reader::doPart(int n, const std::string& r) {
    const auto w = py::split(r);
    if (w.size() < 2) py::raise("IndexError", "list index out of range");
    const std::string kind = w[1];
    std::map<std::string, std::string> o;
    for (std::size_t i = 2; i < w.size(); ++i)
        if (w[i].find('=') != std::string::npos) {
            const auto p = py::partition(w[i], "=");
            o[p.head] = p.tail;
        }
    const auto get = [&](const char* k) -> std::optional<std::string> {
        auto it = o.find(k);
        return it == o.end() ? std::nullopt : std::optional<std::string>(it->second);
    };
    const std::int64_t g = get("program") ? whole(*get("program")) : get("open") ? whole(*get("open")) : 81;
    const std::int64_t pan = get("pan") ? whole(*get("pan")) : 64;  // the builder's dict literal evaluates it for every kind
    std::vector<std::string> want;
    if (kind == "drums") want = {"KIT"};
    else if (kind == "anvil") want = {"ANVIL"};
    else if (kind == "guitar") {
        want = pan > 70 ? std::vector<std::string>{"GTR", "GTW", "GTS", "GTL"} : std::vector<std::string>{"GTL", "GTW", "GTS", "GTR"};
    } else {
        struct Row {
            std::vector<int> programs;
            const char* lanes;
        };
        const auto range = [](int a, int b) {
            std::vector<int> v;
            for (int i = a; i < b; ++i) v.push_back(i);
            return v;
        };
        const std::vector<Row> table = {{range(24, 29), "CLEAN GTS"}, {range(29, 32), "GTS GTW CLEAN"}, {range(32, 38), "BASS SUB"},
                                        {range(38, 40), "SEQ SUB"}, {range(80, 88), "LEAD LEAD2 STAB ARP"}, {{52, 53, 54, 91}, "CHOIR PAD STRINGS"},
                                        {range(48, 52), "STRINGS PAD"}, {range(40, 46), "STRINGS LEAD2"}, {range(88, 96), "PAD DRONE ARP"},
                                        {range(96, 104), "ARP DRONE PIANO"}, {range(0, 24), "PIANO ARP CLEAN"}, {range(55, 64), "STAB LEAD2 LEAD"},
                                        {{119, 120, 121, 122}, "RISE DRONE"}, {range(112, 119), "METAL IMPACT"}};
        want = {"LEAD2", "STAB", "ARP"};
        for (const auto& row : table)
            if (std::find(row.programs.begin(), row.programs.end(), g) != row.programs.end()) {
                want = py::split(row.lanes);
                break;
            }
        for (const auto& l : info_.lanes)
            if (info_.kindOf(l.code) == "notes") want.push_back(l.code);
    }
    std::set<std::string> taken;
    bool anvil = false;
    for (const auto& [k, v] : d_.alias) taken.insert(v), anvil = anvil || v == "ANVIL";
    if (anvil) taken.insert("METAL"), taken.insert("IMPACT");
    std::optional<std::string> lane;
    for (const auto& [k, v] : info_.oldCodes)
        if (k == w[0]) lane = v;
    if (auto a = d_.aliasOf(w[0])) lane = *a;
    if (!lane) {
        for (const auto& x : want)
            if (!taken.count(x)) {
                lane = x;
                break;
            }
        if (!lane) py::raise("Fatal", "StopIteration: no free lane for own part " + w[0]);
        say(n, "note: own part " + w[0] + " goes to lane " + *lane);
    }
    bool found = false;
    for (auto& [k, v] : d_.alias)
        if (k == w[0]) v = *lane, found = true;
    if (!found) d_.alias.emplace_back(w[0], *lane);
    d_.aliasKind[w[0]] = kind;
    if (kind == "anvil") return;
    // the preview sound values (not kept); their int() calls can still refuse the line after the lane is taken
    if (kind == "drums") (void)(get("kit") ? whole(*get("kit")) : 16);
    else if (kind == "guitar") (void)(get("open") ? whole(*get("open")) : 30);
}

void Reader::doLayer(int n, const std::string& r) {
    if (d_.ppq != 480) bad("with PPQ other than 480 a chart holds no PAT or LAYER, only TAKE lines in sections");
    const auto p = py::partition(r, " in ");
    // re.findall(r'"([^"]*)"|(\S+)', where)
    std::vector<std::string> secs;
    const std::string& s = p.tail;
    std::size_t i = 0;
    while (i < s.size()) {
        if (const std::size_t sp = py::spaceAt(s, i)) {
            i += sp;
            continue;
        }
        if (s[i] == '"') {
            const auto close = s.find('"', i + 1);
            if (close != std::string::npos) {
                secs.push_back(s.substr(i + 1, close - i - 1));
                i = close + 1;
                continue;
            }
        }
        std::size_t e = i;
        while (e < s.size() && !py::spaceAt(s, e)) ++e;
        secs.push_back(s.substr(i, e - i));
        i = e;
    }
    Layer l;
    l.line = n;
    l.derive = derive(p.head);
    if (!secs.empty() && !(secs.size() == 1 && secs[0] == "all")) l.sections = secs;
    d_.layers.push_back(std::move(l));
}

Derive Reader::derive(const std::string& text) {
    const auto w = py::split(text);
    if (w.size() < 3 || w[1] != "from" || !isLane(w[0]) || !isLane(w[2])) bad("a derived lane looks like: SUB from BASS up=-12 min=2");
    const auto o = options(std::vector<std::string>(w.begin() + 3, w.end()), {"up", "steps", "min", "max", "vel", "later", "len", "top"});
    if (o.count("steps") && !d_.scale) bad("steps= needs a KEY line with the scale");
    Derive dv;
    dv.to = w[0];
    dv.from = w[2];
    for (const auto& [k, v] : o) dv.options[k] = number(v);
    return dv;
}

void Reader::doPat(int n, const std::string& r) {
    if (d_.ppq != 480) bad("with PPQ other than 480 a chart holds no PAT or LAYER, only TAKE lines in sections");
    const auto parts = py::partition(r, " = ");
    auto w = py::split(parts.head);
    const bool eq = !parts.sep.empty();
    std::string kind;
    if (!eq && w.size() > 1) {
        auto it = d_.aliasKind.find(w[1]);
        if (it != d_.aliasKind.end()) kind = it->second;
        w[1] = laneName(w[1]);
    }
    if (w.empty()) py::raise("IndexError", "list index out of range");
    if (findPattern(w[0])) bad("pattern " + w[0] + " exists already");
    Pattern p;
    if (eq) {
        const auto baseWords = py::split(parts.tail);
        if (baseWords.empty()) py::raise("IndexError", "list index out of range");
        const Pattern* b = findPattern(baseWords[0]);
        if (!b) bad("no pattern called " + parts.tail);
        p = *b;
        p.name = w[0];
        p.bar = 0;
        p.line = n;
        p.copiedFrom = b->name;
        if (w.size() > 1 && w[1].find('=') == std::string::npos) {  // "PAT hookEnd LEAD = hook" names the lane again
            const std::string lane = laneName(w[1]);
            if (info_.kindOf(lane) != info_.kindOf(b->part)) bad(w[1] + " is not a lane for a copy of " + parts.tail);
            p.part = lane;
            w.erase(w.begin() + 1);
        }
        std::vector<std::string> nw = {w[0], b->part};
        nw.insert(nw.end(), w.begin() + 1, w.end());
        nw.insert(nw.end(), baseWords.begin() + 1, baseWords.end());
        w = nw;
    } else {
        if (w.size() < 2 || !isKind(w[1])) bad("PAT needs a name and a known lane");
        p.name = w[0];
        p.part = w[1];
        p.kind = kind.empty() ? info_.kindOf(w[1]) : kind;
        p.metre = d_.metre;
        p.line = n;
    }
    const std::vector<std::string> rest(w.begin() + 2, w.end());
    const auto o = funkGrammar() ? options(rest, {"metre", "unit", "vel", "len", "swing", "late"}) : options(rest, {"metre", "unit", "vel", "len"});
    if (funkGrammar()) {
        if (o.count("swing")) p.swing = okSwing(o.at("swing"));
        if (o.count("late")) {
            p.late = number(o.at("late"));
            if (!(-50 <= p.late && p.late <= 50)) bad("late= is -50 to 50 (percent of a sixteenth; minus = ahead)");
        }
    }
    if (o.count("metre")) p.metre = metreOf(o.at("metre"));
    if (o.count("unit")) p.unit = number(o.at("unit"));
    if (o.count("vel")) p.vel = static_cast<int>(whole(o.at("vel")));
    if (o.count("len")) p.length = number(o.at("len"));
    if (p.unit <= 0 || p.length <= 0) bad("unit and len must be above 0");
    p.span = spanOf(n);
    d_.patterns.push_back(std::move(p));
    pat_ = static_cast<int>(d_.patterns.size()) - 1;
}

void Reader::advance(int n, Pattern& p, double steps, const std::string& what) {
    const int size = p.size();
    const double used = steps * p.unit;
    if (std::fabs(used) > kLargestNumber || p.bar > kLargestNumber) bad("more than 1000000 steps in one line");  // MG-4869
    const auto r = static_cast<std::int64_t>(std::nearbyint(used * 1000));
    const std::int64_t bars = std::max<std::int64_t>(1, -py::floorDivInt(-r, static_cast<std::int64_t>(size) * 1000));
    if (std::fabs(used - static_cast<double>(bars * size)) > 0.01)
        say(n, what + " is " + py::formatG(steps) + " steps long, bars here have " + py::formatG(size / p.unit));
    p.bar += static_cast<int>(bars);
    p.bars = std::max(p.bars, p.bar);
}

void Reader::put(Pattern& p, double pos, double length, std::vector<int> pitches, int vel, const std::string& voice, const std::string& marks, int n) {
    pos = pos * p.unit;
    if (std::fabs(pos) > kLargestNumber || std::fabs(length * p.unit) > kLargestNumber) bad("more than 1000000 steps in one line");  // MG-4869
    const int size = p.size();
    const int bar = p.bar + static_cast<int>(std::trunc(py::floorDiv(pos, size) + 1e-9));
    WrittenEvent e;
    e.bar = bar;
    e.step = pos - static_cast<double>((bar - p.bar) * size);
    e.length = length * p.unit;
    e.pitches = std::move(pitches);
    e.vel = std::max(1, std::min(127, vel + p.vel));
    e.voice = voice;
    e.marks = marks;
    e.line = n;
    p.events.push_back(std::move(e));
    p.bars = std::max(p.bars, bar + 1);
}

void Reader::patternLine(int n, const std::string& word, const std::string& rest) {
    Pattern& p = pat();
    if (word == "BAR") {
        p.bar = static_cast<int>(whole(rest) - 1);
        if (!(0 <= p.bar && p.bar < 64)) bad("bar out of range");
        p.bars = std::max(p.bars, p.bar + 1);
    } else if (word == "BARS") {
        p.bars = static_cast<int>(whole(rest));
        if (!(1 <= p.bars && p.bars <= 64)) bad("BARS out of range");
        std::erase_if(p.events, [&](const WrittenEvent& e) { return !(e.bar < p.bars); });
    } else if (word == "CLEAR") {
        const Place pl = place(rest, p.bars, p.size() / p.unit);
        std::erase_if(p.events, [&](const WrittenEvent& e) {
            return pl.a <= e.bar && e.bar <= pl.b && pl.s * p.unit <= e.step + .001 && e.step + .001 < pl.end * p.unit;
        });
    } else if (word == "DROP") {
        for (const auto& name : py::split(rest)) {
            const auto dp = info_.drum(name);
            if (!dp) bad("unknown drum " + name);
            std::erase_if(p.events, [&](const WrittenEvent& e) { return e.voice == "main" && e.pitches == std::vector<int>{*dp}; });
        }
    } else if (word == "G") grid(n, p, rest);
    else if (word == "M") melody(n, p, rest);
    else if (word == "S") stream(n, p, rest);
    else if (word == "A") anvils(n, p, rest);
    else if (word == "N") exact(n, p, rest);
    else if (word == "BEND" || word == "DIP" || word == "SWELL" || word == "CC") {
        std::vector<double> v;
        int at = p.bar;
        auto words = py::split(py::replaceAll(rest, ">", " "));
        const std::size_t placeAt = word == "CC" ? 1 : 0;  // CHART 3: the place may be bar:step inside the pattern
        if (v3() && words.size() > placeAt && words[placeAt].find(':') != std::string::npos) {
            const auto bs = py::partition(words[placeAt], ":");
            at = static_cast<int>(whole(bs.head) - 1);
            if (!(0 <= at && at < 64)) bad("bar out of range");
            words[placeAt] = bs.tail;
        }
        for (const auto& x : words) v.push_back(number(x));
        const std::size_t need = word == "BEND" ? 4 : word == "DIP" ? 3 : word == "SWELL" ? 4 : 5;
        if (v.size() != need) bad(word + " needs " + std::to_string(need) + " numbers");
        if (word == "CC") std::swap(v[0], v[1]);  // step first
        Control c;
        c.bar = at;
        c.step = (v[0] - 1) * p.unit;
        c.kind = word;
        for (std::size_t i = 1; i < v.size(); ++i) c.values.push_back(i - 1 == v.size() - 2 ? v[i] * p.unit : v[i]);
        c.line = n;
        p.controls.push_back(std::move(c));
    } else if (word == "PROGRAM") {
        say(n, "note: sound changes are not used in the album files");
        if (v3()) say(n, "warning: PROGRAM writes nothing into the MIDI (no program change)");  // MG-3695
    } else if (word == "PUMP") {
        p.pump = static_cast<int>(whole(rest));
        if (!(0 <= *p.pump && *p.pump <= 127)) bad("PUMP is 0 to 127");
    } else if (p.kind == "drums") {
        const auto dp = info_.drum(word);
        if (!dp) {
            std::string known;
            for (const auto& [nm, pitch] : info_.drums) known += (known.empty() ? "" : " ") + nm;
            bad("unknown drum '" + word + "' (known: " + known + ")");
        }
        const std::string g = py::replaceAll(py::replaceAll(py::expandRepeats(rest), " ", ""), "|", "");
        const std::string allowed = funkGrammar() ? "XOxogh.-" : "Xxog.-";
        for (char c : g)
            if (allowed.find(c) == std::string::npos) bad(funkGrammar() ? "drum grids use only X O x o g h ." : "drum grids use only X x o g .");
        const double len = static_cast<double>(g.size());
        if (len * p.unit > p.size() * 64.0) bad("too long");
        for (std::size_t i = 0; i < g.size(); ++i) {
            const int v = drumLoud(g[i]);
            if (v >= 0) put(p, static_cast<double>(i), 0.5, {*dp}, v, "main", "", n);
        }
        p.bars = std::max(p.bars, p.bar + drumRowBars(n, p, static_cast<int>(g.size())));
    } else {
        bad("unknown pattern line '" + word + "'");
    }
}

void Reader::grid(int n, Pattern& p, const std::string& rest) {
    if (p.kind != "guitar" && p.kind != "notes") bad("G lines are for guitar and notes parts");
    const auto parts = py::partition(rest, ":");
    if (parts.sep.empty()) bad("G needs 'grid : notes'");
    const std::string g = py::replaceAll(py::replaceAll(py::expandGridOnce(parts.head), " ", ""), "|", "");
    const std::string allowed = p.kind == "guitar" ? "XxO-." : (funkGrammar() ? "XxOogh-." : "XxOog-.");
    for (char c : g)
        if (allowed.find(c) == std::string::npos) {
            std::string joined;
            for (char a : allowed) joined += (joined.empty() ? "" : " ") + std::string(1, a);
            bad("this grid uses only " + joined);
        }
    NameList ns = names(py::replaceAll(parts.tail, "|", " "));
    std::vector<std::size_t> hits;
    for (std::size_t i = 0; i < g.size(); ++i)
        if (g[i] != '-' && g[i] != '.') hits.push_back(i);
    for (const auto& x : ns)
        if (!x) bad("no rests in the note list of a grid");
    if (!hits.empty() && ns.empty()) bad("no notes given");
    if (ns.size() == 1) ns = NameList(hits.size(), ns[0]);
    if (ns.size() != hits.size())
        say(n, std::to_string(hits.size()) + " hits but " + std::to_string(ns.size()) + " notes; hits without a note are left out");
    for (std::size_t k = 0; k < std::min(hits.size(), ns.size()); ++k) {
        const std::size_t i = hits[k];
        const char c = g[i];
        std::size_t ring = 0;
        while (i + 1 + ring < g.size() && g[i + 1 + ring] == '-') ++ring;
        const auto& [ps, marks] = *ns[k];
        const int extra = 10 * static_cast<int>(std::count(marks.begin(), marks.end(), '!'));
        const bool shortMark = v3() && marks.find('\'') != std::string::npos;  // CHART 3: ' sounds (r+1) x 0.4 steps
        if (p.kind == "guitar" && (c == 'X' || c == 'x')) {
            const int v = c == 'X' ? 112 : 86;
            const double size = c == 'X' ? .55 : .44;
            put(p, static_cast<double>(i), p.unit > 1 ? size / p.unit : size, ps, v + extra, "mute", "", n);
        } else if (p.kind == "guitar") {
            put(p, static_cast<double>(i), shortMark ? (static_cast<double>(ring) + 1) * .4 : static_cast<double>(ring) + 0.85, ps, 108 + extra, "open", marks, n);
        } else {
            const double len = shortMark ? (static_cast<double>(ring) + 1) * .4 : static_cast<double>(ring) + (ring == 0 ? p.length : 0.85);
            const int loudness = noteLoud(c);
            if (loudness < 0) py::raise("KeyError", std::string(1, c));
            put(p, static_cast<double>(i), len, ps, loudness + extra, "main", marks, n);
        }
    }
    advance(n, p, static_cast<double>(g.size()), "the grid");
}

void Reader::melody(int n, Pattern& p, const std::string& rest) {
    if (p.kind != "guitar" && p.kind != "notes") bad("M lines are for guitar and notes parts");
    if (carryPat_ != pat_) carryPat_ = pat_, carryVel_ = 100;
    int vel = v3() ? carryVel_ : 100;  // CHART 3: @ lasts until the next @ of the pattern
    double at = 0.0;
    const auto w = py::tokens(py::expandRepeats(py::replaceAll(rest, "|", " ")));
    std::size_t k = 0;
    while (k < w.size()) {
        if (w[k][0] == '@') {
            vel = static_cast<int>(whole(w[k].substr(1)));
            if (v3()) carryVel_ = vel;
            k += 1;
            continue;
        }
        if (k + 1 >= w.size()) bad("the last note has no length");
        std::string noteTok = w[k], lenTok = w[k + 1];
        if (funkGrammar()) {  // A4 4\ : a mark written after the length counts for the note (DECISIONS 12)
            std::size_t t = lenTok.size();
            while (t > 0 && isMarkChar(lenTok[t - 1])) --t;
            const std::string tail = lenTok.substr(t);
            if (!tail.empty() && noteTok[0] != '[') noteTok += tail;
            lenTok = lenTok.substr(0, t);
        }
        const NameList one = names(noteTok);
        if (one.empty()) py::raise("IndexError", "list index out of range");
        const double length = number(lenTok);
        if (length <= 0) bad("length must be above 0");
        if (one[0]) {
            const auto& [ps, marks] = *one[0];
            const double len = marks.find('\'') != std::string::npos ? length * .4 : std::max(length * .6, length - .15);
            put(p, at, len, ps, vel + 10 * static_cast<int>(std::count(marks.begin(), marks.end(), '!')), p.kind == "guitar" ? "open" : "main", marks, n);
        }
        at = at + length;
        k += 2;
    }
    advance(n, p, at, "the melody");
}

void Reader::exact(int n, Pattern& p, const std::string& restIn) {
    std::string rest = restIn;
    if (funkGrammar()) {  // N 11:0.4:[E3 A3 C#4]:56 is read as E3,A3,C#4 (DECISIONS 12)
        std::string out;
        std::size_t i = 0;
        while (i < rest.size()) {
            const auto close = rest[i] == '[' ? rest.find(']', i + 1) : std::string::npos;
            if (close == std::string::npos) {
                out += rest[i++];
                continue;
            }
            std::string joined;
            for (const auto& x : py::split(std::string_view(rest).substr(i + 1, close - i - 1))) joined += (joined.empty() ? "" : ",") + x;
            out += joined;
            i = close + 1;
        }
        rest = out;
    }
    for (const auto& x : py::split(py::expandRepeats(rest))) {
        try {
            const auto f = py::splitOn(x, ":");
            if (f.size() != 4) py::raise("ValueError", "wrong number of fields");
            const double at = number(f[0]) - 1;
            const double length = number(f[1]);
            if (at < 0 || length <= 0) bad("step or length");
            std::vector<int> ps;
            std::string marks;
            if (p.kind == "drums") {
                for (const auto& y : py::splitOn(f[2], ",")) {
                    const auto dp = info_.drum(y);
                    ps.push_back(dp ? *dp : onePitch(y));
                }
            } else {
                bool first = true;
                for (const auto& y : py::splitOn(f[2], ",")) {
                    const NameList got = names(y);
                    if (got.empty()) py::raise("IndexError", "list index out of range");
                    if (!got[0]) py::raise("TypeError", "'NoneType' object is not subscriptable");
                    ps.insert(ps.end(), got[0]->pitches.begin(), got[0]->pitches.end());
                    if (first) marks = got[0]->marks, first = false;
                }
            }
            const int vel = static_cast<int>(whole(f[3]));
            const std::string voice = p.kind != "guitar" ? "main" : length * p.unit < 0.9 ? "mute" : "open";
            put(p, at, length, ps, vel, voice, p.kind != "drums" ? marks : "", n);
        } catch (const PyError& e) {
            if (e.kind == "Fatal") throw;
            say(n, "cannot read the note " + x);
        }
    }
}

void Reader::stream(int n, Pattern& p, const std::string& rest) {
    if (p.kind != "notes") bad("S lines are for notes parts");
    const NameList ns = names(py::replaceAll(rest, "|", " "));
    for (std::size_t i = 0; i < ns.size(); ++i) {
        if (!ns[i]) continue;
        const auto& [ps, marks] = *ns[i];
        const int accent = py::mod(static_cast<double>(i) * p.unit, 4.0) == 0 ? 16 : 0;
        const double len = v3() && marks.find('\'') != std::string::npos ? .4 : p.length;  // CHART 3: ' is short on S lines
        put(p, static_cast<double>(i), len, ps, 84 + accent + 10 * static_cast<int>(std::count(marks.begin(), marks.end(), '!')), "main", marks, n);
    }
    advance(n, p, static_cast<double>(ns.size()), "the stream");
}

void Reader::anvils(int n, Pattern& p, const std::string& rest) {
    if (p.kind != "anvil") bad("A lines are for an anvil part");
    const std::string g = py::replaceAll(py::replaceAll(py::expandRepeats(rest), " ", ""), "|", "");
    for (char c : g)
        if (std::string("Aaf.-").find(c) == std::string::npos) bad("anvil grids use only A a f .");
    for (std::size_t i = 0; i < g.size(); ++i) {
        const char c = g[i];
        if (c == 'A' || c == 'a' || c == 'f') put(p, static_cast<double>(i), 1, {}, 100, c == 'A' ? "large" : c == 'a' ? "small" : "far", "", n);
    }
    advance(n, p, static_cast<double>(g.size()), "the anvil grid");
}

void Reader::doSection(int n, const std::string& r) {
    // ("[^"]*"|\S+)\s+(.*)
    std::string name, rest;
    bool okS = false;
    const auto afterName = [&](std::size_t e) {
        std::size_t k = e;
        while (k < r.size() && py::spaceAt(r, k)) k += py::spaceAt(r, k);
        if (k == e) return false;
        name = r.substr(0, e);
        rest = r.substr(k);
        return true;
    };
    if (!r.empty() && r[0] == '"') {
        const auto close = r.find('"', 1);
        if (close != std::string::npos) okS = afterName(close + 1);
    }
    if (!okS) {
        std::size_t e = 0;
        while (e < r.size() && !py::spaceAt(r, e)) ++e;
        okS = e > 0 && afterName(e);
    }
    if (!okS) bad("SECTION needs \"name\" bars=8");
    const auto o = options(py::split(rest), {"bars", "metre"});
    if (!o.count("bars")) py::raise("KeyError", "'bars'");
    const std::int64_t bars = py::toInt(o.at("bars"));
    if (!(1 <= bars && bars <= 200)) bad("bars out of range");
    Section s;
    s.name = py::stripChars(name, "\"");
    s.bars = static_cast<int>(bars);
    s.metres.assign(static_cast<std::size_t>(bars), o.count("metre") ? metreOf(o.at("metre")) : d_.metre);
    s.line = n;
    d_.sections.push_back(std::move(s));
    sec_ = static_cast<int>(d_.sections.size()) - 1;
}

void Reader::sectionLine(int n, const std::string& word, const std::string& rest, int statement, int position) {
    Section& s = sec();
    if (d_.ppq != 480 && word != "METRE") bad("with PPQ other than 480 a section holds only TAKE, METRE and CHORDS lines");
    if (d_.exactMap && word == "TEMPO") bad("a chart with MAP lines gives its tempo only on MAP lines");
    if (funkGrammar() && word == "SWING") {
        s.swing = okSwing(rest);
    } else if (word == "TEMPO") {
        const auto p = py::partition(rest, " ");
        const Place pl = place(p.head, s.bars, 16);
        std::vector<double> v;
        for (const auto& x : py::split(py::replaceAll(p.tail, ">", " "))) v.push_back(okTempo(x));
        if (v.size() != 1 && v.size() != 2) bad("TEMPO bar speed, or TEMPO 3-4 148 > 74");
        s.tempo.push_back(TempoChange{pl.a, pl.b, v});
    } else if (word == "METRE") {
        const auto p = py::partition(rest, " ");
        const Place pl = place(p.head, s.bars, 16);
        for (int i = pl.a; i <= pl.b; ++i) s.metres[static_cast<std::size_t>(i)] = metreOf(py::strip(p.tail));
    } else {
        const Place pl = place(word, s.bars, 999);
        const auto w = py::split(rest);
        if (w.empty()) bad("nothing to play");
        if (w[0] == "mute") {
            Mute m{pl.a, pl.b, pl.s, pl.end, {}, n};
            for (std::size_t i = 1; i < w.size(); ++i) m.who.push_back(d_.aliasOf(w[i]).value_or(w[i]));  // alias.get(x, x)
            for (const auto& x : m.who)
                if (!isKind(x) && x != "ALL" && x != "ring") bad("unknown lane " + x);
            s.mutes.push_back(std::move(m));
            return;
        }
        // re.split(r",\s*(?=[A-Za-z_])", rest): not the comma in skip=4,8
        std::vector<std::string> several;
        std::size_t start = 0;
        for (std::size_t i = 0; i < rest.size(); ++i) {
            if (rest[i] != ',') continue;
            std::size_t k = i + 1;
            while (k < rest.size() && py::spaceAt(rest, k)) k += py::spaceAt(rest, k);
            const char c = k < rest.size() ? rest[k] : '\0';
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') {
                several.push_back(rest.substr(start, i - start));
                start = k;
                i = k - 1;
            }
        }
        several.push_back(rest.substr(start));
        if (several.size() > 1) {
            int pos = 0;
            for (const auto& one : several) {
                ++pos;
                try {
                    sectionLine(n, word, py::strip(one), statement, pos);
                } catch (const PyError& e) {
                    if (e.kind != "Bad") throw;
                    say(n, e.message);
                }
            }
            return;
        }
        if (w.size() > 1 && w[1] == "from") {
            s.derived.push_back(DerivedUse{pl.a, pl.b, derive(rest)});
            return;
        }
        const Pattern* pt = findPattern(w[0]);
        if (!pt) bad("no pattern called '" + w[0] + "'");
        std::set<std::string> flags;
        std::vector<std::string> opts;
        for (std::size_t i = 1; i < w.size(); ++i) {
            if (w[i].find('=') == std::string::npos) flags.insert(w[i]);
            else opts.push_back(w[i]);
        }
        std::string unknown;
        for (const auto& f : flags)
            if (f != "over" && f != "loop" && f != "once") unknown += (unknown.empty() ? "" : " ") + f;
        if (!unknown.empty()) bad("unknown word: " + unknown);
        const auto o = options(opts, {"up", "vel", "fade", "from", "skip"});
        Use u;
        u.fade0 = 100;
        u.fade1 = 100;
        if (o.count("fade")) {
            std::vector<double> f;
            for (const auto& x : py::splitOn(o.at("fade"), ">")) f.push_back(number(x));
            if (f.size() != 2) bad("fade should look like fade=50>110");
            u.fade0 = f[0];
            u.fade1 = f[1];
        }
        if (o.count("skip"))
            for (const auto& x : py::splitOn(o.at("skip"), ",")) {
                if (x.empty()) continue;
                const Place sp = place(x, s.bars, 16);
                for (int i = sp.a; i <= sp.b; ++i) u.skip.insert(i);
            }
        u.a = pl.a;
        u.b = pl.b;
        u.st = pl.s;
        u.en = pl.end;
        u.pattern = pt->name;
        u.over = flags.count("over") != 0;
        u.loop = flags.count("loop") != 0;
        u.once = flags.count("once") != 0;
        u.up = o.count("up") ? static_cast<int>(whole(o.at("up"))) : 0;
        u.vel = o.count("vel") ? static_cast<int>(whole(o.at("vel"))) : 0;
        u.start = (o.count("from") ? static_cast<int>(whole(o.at("from"))) : 1) - 1;
        u.line = n;
        u.id = "s" + std::to_string(sec_ + 1) + ".l" + std::to_string(statement) + ".p" + std::to_string(position);
        s.uses.push_back(std::move(u));
    }
}

}  // namespace

Span statementSpan(const ChartDocument& doc, int line) {
    Span s;
    s.line = line;
    if (line <= 0 || static_cast<std::size_t>(line) > doc.lines.size()) return s;
    const std::string& raw = doc.lines[static_cast<std::size_t>(line - 1)];
    const std::string code = py::strip(py::cutComment(raw));
    const auto at = code.empty() ? std::string::npos : raw.find(code);
    s.col = at == std::string::npos ? 1 : static_cast<int>(at) + 1;
    s.endCol = s.col + static_cast<int>(code.size());
    return s;
}

ChartDocument readChart(std::string_view text, Dialect dialect, const ReadOptions& options) {
    ChartDocument doc;
    doc.dialect = dialect;
    doc.lines = py::splitlines(py::decodeText(text));
    gPlusNumbers = false;
    Reader(doc, options).read();
    gPlusNumbers = false;
    for (auto& p : doc.patterns)
        for (std::size_t i = 0; i < p.events.size(); ++i) p.events[i].id = p.name + "#" + std::to_string(i + 1);
    return doc;
}

}  // namespace mg::chart
