// MG-023 roman numerals, MG-024 harmonic grammar, MG-026 substitutions, MG-027 modulation, MG-028 tension.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/theory/theory.h"

namespace mg::theory {

namespace {
const std::vector<int> kMajor = {0, 2, 4, 5, 7, 9, 11};
const std::vector<int> kNatMinor = {0, 2, 3, 5, 7, 8, 10};

bool isMinorKey(const std::string& s) {
    return s == "minor" || s == "aeolian" || s == "harmonic_minor" || s == "melodic_minor";
}

// Parse a roman numeral at position p (greedy longest). Returns degree 1..7 and whether upper-case.
bool parseNumeral(const std::string& t, std::size_t& p, int& degree, bool& upper) {
    static const char* up[] = {"VII", "VI", "V", "IV", "III", "II", "I"};
    static const char* lo[] = {"vii", "vi", "v", "iv", "iii", "ii", "i"};
    static const int deg[] = {7, 6, 5, 4, 3, 2, 1};
    for (int i = 0; i < 7; ++i) {
        std::string u = up[i], l = lo[i];
        if (t.compare(p, u.size(), u) == 0) { degree = deg[i]; upper = true; p += u.size(); return true; }
        if (t.compare(p, l.size(), l) == 0) { degree = deg[i]; upper = false; p += l.size(); return true; }
    }
    return false;
}

Result<std::string> qualityFromSuffix(const std::string& suf, bool upper) {
    static const std::string deg = "\xC2\xB0", half = "\xC3\xB8";
    if (suf.empty()) return std::string(upper ? "" : "m");
    if (suf == "7") return std::string(upper ? "7" : "m7");
    if (suf == "maj7") return std::string(upper ? "maj7" : "m(maj7)");
    if (suf == "9") return std::string(upper ? "9" : "m9");
    if (suf == "6") return std::string(upper ? "6" : "m6");
    if (suf == deg || suf == "o") return std::string("dim");
    if (suf == deg + "7" || suf == "o7") return std::string("dim7");
    if (suf == half || suf == half + "7") return std::string("m7b5");
    if (suf == "+") return std::string("aug");
    if (suf == "+7") return std::string("aug7");
    if (suf == "sus4" || suf == "sus2" || suf == "7sus4") return suf;
    return Result<std::string>::fail("theory.bad_roman", "unknown roman numeral suffix '" + suf + "'");
}
}  // namespace

Result<RomanChord> parseRoman(const std::string& text) {
    using R = Result<RomanChord>;
    RomanChord r;
    r.text = text;
    std::size_t p = 0;
    if (p < text.size() && (text[p] == 'b' || text[p] == '#')) { r.accidental = text[p] == 'b' ? -1 : 1; ++p; }
    bool upper = true;
    if (!parseNumeral(text, p, r.degree, upper)) return R::fail("theory.bad_roman", "no roman numeral in '" + text + "'");
    std::size_t slash = text.find('/', p);
    std::string suffix = text.substr(p, slash == std::string::npos ? std::string::npos : slash - p);
    auto q = qualityFromSuffix(suffix, upper);
    if (!q) return q.error();
    r.quality = q.value();
    if (slash != std::string::npos) {
        std::size_t tp = slash + 1;
        int tdeg = 0;
        bool tup = true;
        if (tp >= text.size() || !parseNumeral(text, tp, tdeg, tup) || tp != text.size())
            return R::fail("theory.bad_roman", "invalid secondary target in '" + text + "'");
        r.secondaryOf = tdeg;
    }
    return r;
}

namespace {
// The seven degrees numerals count from: natural minor for every minor key, the mode's own scale for a mode, else major.
std::vector<int> numeralDegrees(const KeySignature& key) {
    if (isMinorKey(key.scale)) return kNatMinor;
    if (key.scale != "major" && key.scale != "ionian") {
        auto s = findScale(key.scale);
        if (s && s.value().heptatonic()) return s.value().intervals;
    }
    return kMajor;
}
}  // namespace

Result<Chord> romanToChord(const RomanChord& r, const KeySignature& key) {
    bool minor = isMinorKey(key.scale);
    const std::vector<int> scale = numeralDegrees(key);
    int root;
    if (r.secondaryOf) {
        int targetRoot = key.tonic + scale[static_cast<std::size_t>(r.secondaryOf - 1)];
        root = targetRoot + kMajor[static_cast<std::size_t>(r.degree - 1)] + r.accidental;
    } else {
        root = key.tonic + scale[static_cast<std::size_t>(r.degree - 1)] + r.accidental;
        // Minor keys: leading-tone diminished chords use the raised seventh.
        if (minor && r.degree == 7 && r.accidental == 0 && (r.quality == "dim" || r.quality == "dim7" || r.quality == "m7b5")) root += 1;
    }
    return makeChord(root, r.quality);
}

Result<Chord> romanToChord(const std::string& text, const KeySignature& key) {
    auto r = parseRoman(text);
    if (!r) return r.error();
    return romanToChord(r.value(), key);
}

std::optional<LoweredTwice> loweredTwice(const std::string& numeral, const KeySignature& key) {
    static const char* const ordinal[] = {"first", "second", "third", "fourth", "fifth", "sixth", "seventh"};
    const auto r = parseRoman(numeral);
    if (!r || r.value().accidental != -1 || r.value().secondaryOf) return std::nullopt;
    const auto degree = static_cast<std::size_t>(r.value().degree - 1);
    const std::vector<int> scale = numeralDegrees(key);
    if (scale[degree] >= kMajor[degree]) return std::nullopt;
    LoweredTwice out;
    out.plain = numeral.substr(1);
    const auto written = romanToChord(r.value(), key), own = romanToChord(out.plain, key);
    // viio in minor stands on the raised leading tone, so it isn't what bviio means: nothing to advise.
    if (!written || !own || pc(own.value().root) != pc(key.tonic + scale[degree])) return std::nullopt;
    const bool flats = keyPrefersFlats(key.tonic, key.scale);
    std::string mode = key.scale;
    std::replace(mode.begin(), mode.end(), '_', ' ');
    const std::string sounds = written.value().symbol(flats), plainChord = own.value().symbol(flats);
    out.message = numeral + " in " + spellPitchClass(key.tonic, flats) + " " + mode + " is " + sounds + ": the key's own " + ordinal[degree] + " chord " +
                  out.plain + " is already " + plainChord + ", and the b lowers it once more";
    out.hint = "write " + out.plain + " for " + plainChord + ", or the chord name " + sounds + " if you mean that";
    return out;
}

Cadence classifyCadence(const std::string& pen, const std::string& fin) {
    auto a = parseRoman(pen), b = parseRoman(fin);
    if (!a || !b) return Cadence::None;
    return classifyCadence(a.value(), b.value());
}

Cadence classifyCadence(const RomanChord& x, const RomanChord& y) {
    bool xDominant = !x.secondaryOf && x.accidental == 0 && (x.degree == 5 || (x.degree == 7 && (x.quality == "dim" || x.quality == "dim7" || x.quality == "m7b5")));
    bool yTonic = !y.secondaryOf && y.accidental == 0 && y.degree == 1;
    if (xDominant && yTonic) return Cadence::Authentic;
    if (!x.secondaryOf && x.accidental == 0 && x.degree == 4 && yTonic) return Cadence::Plagal;
    if (xDominant && x.degree == 5 && !y.secondaryOf && y.accidental == 0 && y.degree == 6) return Cadence::Deceptive;
    if (!y.secondaryOf && y.accidental == 0 && y.degree == 5 && !(x.degree == 5 && !x.secondaryOf)) return Cadence::Half;
    return Cadence::None;
}

std::optional<RomanChord> romanOfChord(const Chord& chord, const KeySignature& key) {
    const bool minor = isMinorKey(key.scale);
    std::vector<int> scale = minor ? kNatMinor : kMajor;
    if (!minor && key.scale != "major" && key.scale != "ionian") {
        auto s = findScale(key.scale);
        if (s && s.value().heptatonic()) scale = s.value().intervals;
    }
    const int rel = ((chord.root - key.tonic) % 12 + 12) % 12;
    const std::string& q = chord.quality.symbol;
    RomanChord r;
    r.quality = q;
    if (minor && rel == 11 && (q == "dim" || q == "dim7" || q == "m7b5")) {
        r.degree = 7;
        return r;
    }
    for (std::size_t d = 0; d < scale.size(); ++d)
        if (scale[d] == rel) {
            r.degree = static_cast<int>(d) + 1;
            return r;
        }
    return std::nullopt;
}

std::string cadenceName(Cadence c) {
    switch (c) {
        case Cadence::Authentic: return "authentic";
        case Cadence::Plagal: return "plagal";
        case Cadence::Half: return "half";
        case Cadence::Deceptive: return "deceptive";
        default: return "none";
    }
}

HarmonicFunction functionOf(const std::string& roman) {
    auto r = parseRoman(roman);
    if (!r) return HarmonicFunction::Tonic;
    if (r.value().secondaryOf) return HarmonicFunction::Dominant;
    if (r.value().accidental != 0) return HarmonicFunction::Predominant;
    switch (r.value().degree) {
        case 1: case 3: case 6: return HarmonicFunction::Tonic;
        case 2: case 4: return HarmonicFunction::Predominant;
        default: return HarmonicFunction::Dominant;
    }
}

// ---------------- MG-024 grammar ----------------
namespace {
HarmonicGrammar build(std::string name, bool minor, std::string start, std::string fin,
                      std::vector<std::tuple<std::string, std::string, double>> rules) {
    HarmonicGrammar g;
    g.name = std::move(name);
    g.minorKey = minor;
    g.start = std::move(start);
    g.final = std::move(fin);
    std::set<std::string> vocab;
    for (auto& [a, b, w] : rules) {
        g.rules.push_back({a, b, w});
        vocab.insert(a);
        vocab.insert(b);
    }
    g.vocabulary.assign(vocab.begin(), vocab.end());
    return g;
}
}  // namespace

HarmonicGrammar grammarFor(const std::string& genre, bool minor) {
    if (genre == "jazz") {
        if (minor)
            return build("jazz-minor", true, "i7", "i7",
                         {{"i7", "iv7", 3}, {"i7", "VImaj7", 2}, {"i7", "ii\xC3\xB8" "7", 2}, {"iv7", "V7", 2}, {"iv7", "ii\xC3\xB8" "7", 2}, {"iv7", "i7", 1},
                          {"VImaj7", "ii\xC3\xB8" "7", 3}, {"VImaj7", "iv7", 1}, {"ii\xC3\xB8" "7", "V7", 5}, {"V7", "i7", 4}, {"V7", "VImaj7", 1}});
        return build("jazz-major", false, "Imaj7", "Imaj7",
                     {{"Imaj7", "vi7", 3}, {"Imaj7", "ii7", 2}, {"Imaj7", "IVmaj7", 2}, {"Imaj7", "iii7", 1}, {"Imaj7", "V7/ii", 1},
                      {"vi7", "ii7", 4}, {"vi7", "V7/ii", 1}, {"V7/ii", "ii7", 5}, {"ii7", "V7", 5}, {"V7", "Imaj7", 4}, {"V7", "vi7", 1},
                      {"iii7", "vi7", 3}, {"iii7", "V7/ii", 1}, {"IVmaj7", "iii7", 2}, {"IVmaj7", "V7", 2}, {"IVmaj7", "Imaj7", 1}});
    }
    if (genre == "classical") {
        if (minor)
            return build("classical-minor", true, "i", "i",
                         {{"i", "iv", 3}, {"i", "ii\xC2\xB0", 2}, {"i", "VI", 2}, {"i", "V", 2}, {"i", "III", 1}, {"iv", "V", 3}, {"iv", "V7", 2}, {"iv", "i", 1},
                          {"ii\xC2\xB0", "V", 4}, {"ii\xC2\xB0", "V7", 2}, {"VI", "iv", 2}, {"VI", "ii\xC2\xB0", 2}, {"VI", "V", 1}, {"III", "VI", 2}, {"III", "iv", 1},
                          {"V", "i", 4}, {"V", "VI", 1}, {"V7", "i", 4}, {"V7", "VI", 1}, {"vii\xC2\xB0", "i", 3}, {"i", "vii\xC2\xB0", 1}});
        return build("classical-major", false, "I", "I",
                     {{"I", "IV", 3}, {"I", "ii", 2}, {"I", "vi", 2}, {"I", "V", 2}, {"I", "iii", 1}, {"I", "vii\xC2\xB0", 1}, {"ii", "V", 4}, {"ii", "V7", 2},
                      {"ii", "vii\xC2\xB0", 1}, {"iii", "vi", 3}, {"iii", "IV", 1}, {"IV", "V", 3}, {"IV", "V7", 2}, {"IV", "ii", 1}, {"IV", "I", 1},
                      {"V", "I", 4}, {"V", "vi", 1}, {"V7", "I", 4}, {"V7", "vi", 1}, {"vi", "ii", 3}, {"vi", "IV", 2}, {"vii\xC2\xB0", "I", 3}});
    }
    if (genre == "trance") {
        if (minor)
            return build("trance-minor", true, "i", "i",
                         {{"i", "VI", 4}, {"i", "VII", 2}, {"i", "iv", 2}, {"i", "III", 1}, {"VI", "III", 2}, {"VI", "VII", 4}, {"VI", "iv", 1}, {"VI", "i", 1},
                          {"VII", "i", 3}, {"VII", "III", 2}, {"VII", "VI", 1}, {"III", "VII", 2}, {"III", "VI", 2}, {"III", "iv", 1},
                          {"iv", "VI", 2}, {"iv", "VII", 1}, {"iv", "i", 1}, {"iv", "V", 1}, {"VI", "V", 1}, {"V", "i", 2}});
        return build("trance-major", false, "I", "I",
                     {{"I", "V", 3}, {"I", "vi", 3}, {"I", "IV", 2}, {"V", "vi", 3}, {"V", "I", 2}, {"vi", "IV", 4}, {"vi", "iii", 1}, {"vi", "V", 1},
                      {"IV", "I", 2}, {"IV", "V", 2}, {"IV", "vi", 1}, {"iii", "IV", 2}, {"iii", "vi", 1}});
    }
    if (genre == "ambient") {
        if (minor)
            return build("ambient-minor", true, "i", "i",
                         {{"i", "VI", 3}, {"i", "III", 2}, {"i", "iv", 2}, {"i", "VII", 1}, {"VI", "III", 2}, {"VI", "i", 2}, {"VI", "iv", 1}, {"VI", "V", 1},
                          {"III", "VII", 2}, {"III", "VI", 2}, {"VII", "i", 2}, {"VII", "VI", 1}, {"iv", "i", 2}, {"iv", "VI", 1}, {"iv", "V", 1}, {"V", "i", 2}});
        return build("ambient-major", false, "I", "I",
                     {{"I", "IV", 3}, {"I", "vi", 2}, {"I", "iii", 2}, {"I", "ii", 1}, {"IV", "I", 3}, {"IV", "vi", 2}, {"IV", "ii", 1}, {"IV", "V", 1},
                      {"vi", "IV", 3}, {"vi", "I", 1}, {"vi", "iii", 1}, {"vi", "V", 1}, {"iii", "vi", 2}, {"iii", "IV", 2}, {"ii", "IV", 1}, {"ii", "V", 2}, {"ii", "I", 1},
                      {"V", "I", 2}, {"V", "vi", 1}});
    }
    if (genre == "modal") {
        if (minor)  // dorian colour: major IV in a minor key
            return build("modal-dorian", true, "i", "i",
                         {{"i", "IV", 4}, {"i", "ii", 1}, {"i", "VII", 2}, {"i", "III", 1}, {"IV", "i", 3}, {"IV", "VII", 2}, {"IV", "V", 1},
                          {"VII", "i", 3}, {"VII", "IV", 2}, {"III", "IV", 2}, {"III", "VII", 1}, {"ii", "V", 2}, {"ii", "i", 1}, {"V", "i", 1}});
        return build("modal-mixolydian", false, "I", "I",
                     {{"I", "bVII", 4}, {"I", "IV", 3}, {"I", "v", 1}, {"I", "ii", 1}, {"bVII", "IV", 3}, {"bVII", "I", 3}, {"IV", "I", 3}, {"IV", "bVII", 2},
                      {"IV", "V", 1}, {"v", "IV", 2}, {"v", "bVII", 1}, {"ii", "bVII", 1}, {"ii", "V", 2}, {"ii", "IV", 1}, {"V", "I", 1}});
    }
    // pop (default)
    if (minor)
        return build("pop-minor", true, "i", "i",
                     {{"i", "iv", 3}, {"i", "VI", 3}, {"i", "VII", 2}, {"i", "III", 2}, {"i", "V", 1}, {"iv", "V", 3}, {"iv", "i", 2}, {"iv", "VII", 2}, {"iv", "VI", 1},
                      {"VI", "VII", 3}, {"VI", "iv", 2}, {"VI", "III", 2}, {"VI", "i", 1}, {"VI", "V", 1}, {"VII", "i", 3}, {"VII", "III", 3}, {"VII", "VI", 1},
                      {"III", "VI", 3}, {"III", "iv", 2}, {"III", "VII", 2}, {"V", "i", 4}, {"V", "VI", 2}, {"ii\xC2\xB0", "V", 4}, {"i", "ii\xC2\xB0", 1}});
    return build("pop-major", false, "I", "I",
                 {{"I", "IV", 3}, {"I", "V", 2}, {"I", "vi", 3}, {"I", "ii", 2}, {"I", "iii", 1}, {"ii", "V", 4}, {"ii", "IV", 1}, {"iii", "vi", 3}, {"iii", "IV", 2},
                  {"IV", "V", 3}, {"IV", "I", 2}, {"IV", "ii", 1}, {"IV", "vi", 1}, {"V", "I", 4}, {"V", "vi", 2}, {"V", "IV", 1},
                  {"vi", "IV", 3}, {"vi", "ii", 3}, {"vi", "V", 2}, {"vi", "iii", 1}});
}

bool transitionAllowed(const HarmonicGrammar& g, const std::string& from, const std::string& to) {
    return std::any_of(g.rules.begin(), g.rules.end(), [&](const GrammarRule& r) { return r.from == from && r.to == to; });
}

Result<std::vector<ProgressionStep>> generateProgression(const HarmonicGrammar& g, const ProgressionRequest& req, RandomStream& rng) {
    using R = Result<std::vector<ProgressionStep>>;
    if (req.bars <= 0 || req.barsPerChord <= 0) return R::fail("grammar.bad_request", "bars and barsPerChord must be positive");
    if (req.bars % req.barsPerChord != 0) return R::fail("grammar.duration", "bars must be divisible by barsPerChord");
    int n = req.bars / req.barsPerChord;
    const auto& V = g.vocabulary;
    auto idx = [&](const std::string& s) { return static_cast<int>(std::find(V.begin(), V.end(), s) - V.begin()); };
    int K = static_cast<int>(V.size());
    std::vector<std::vector<double>> w(static_cast<std::size_t>(K), std::vector<double>(static_cast<std::size_t>(K), 0.0));
    for (const auto& r : g.rules) w[static_cast<std::size_t>(idx(r.from))][static_cast<std::size_t>(idx(r.to))] += r.weight;

    // Cadence target pairs (penultimate, final).
    std::vector<std::pair<int, int>> pairs;
    if (req.endCadence != Cadence::None) {
        for (const auto& r : g.rules) {
            if (classifyCadence(r.from, r.to) != req.endCadence) continue;
            if ((req.endCadence == Cadence::Authentic || req.endCadence == Cadence::Plagal) && r.to != g.final) continue;
            pairs.push_back({idx(r.from), idx(r.to)});
        }
        if (pairs.empty()) return R::fail("grammar.no_cadence", "grammar '" + g.name + "' cannot produce a " + cadenceName(req.endCadence) + " cadence");
        if (n < 2) return R::fail("grammar.duration", "a cadence needs at least two chords");
    }
    // reach[k][c] = can reach target set in exactly k allowed transitions.
    int last = req.endCadence == Cadence::None ? n - 1 : n - 2;  // index of the constrained position (penultimate)
    auto reachTo = [&](const std::vector<char>& target, int steps) {
        std::vector<std::vector<char>> reach(static_cast<std::size_t>(steps + 1), std::vector<char>(static_cast<std::size_t>(K), 0));
        reach[0] = target;
        for (int k = 1; k <= steps; ++k)
            for (int a = 0; a < K; ++a)
                for (int b = 0; b < K; ++b)
                    if (w[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)] > 0 && reach[static_cast<std::size_t>(k - 1)][static_cast<std::size_t>(b)]) { reach[static_cast<std::size_t>(k)][static_cast<std::size_t>(a)] = 1; break; }
        return reach;
    };
    int start = idx(g.start);
    std::vector<char> target(static_cast<std::size_t>(K), 1);
    int chosenPen = -1, chosenFinal = -1;
    if (req.endCadence != Cadence::None) {
        std::vector<double> pw;
        for (auto& [p, f] : pairs) {
            std::vector<char> t(static_cast<std::size_t>(K), 0);
            t[static_cast<std::size_t>(p)] = 1;
            auto rc = reachTo(t, last);
            bool ok = last == 0 ? true : rc[static_cast<std::size_t>(last)][static_cast<std::size_t>(start)] != 0;
            pw.push_back(ok ? w[static_cast<std::size_t>(p)][static_cast<std::size_t>(f)] : 0.0);
        }
        int pick = rng.weighted(pw);
        if (pick < 0) return R::fail("grammar.unreachable", "no path from start to cadence in " + std::to_string(n) + " chords");
        chosenPen = pairs[static_cast<std::size_t>(pick)].first;
        chosenFinal = pairs[static_cast<std::size_t>(pick)].second;
        std::fill(target.begin(), target.end(), char{0});
        target[static_cast<std::size_t>(chosenPen)] = 1;
    }
    auto reach = reachTo(target, std::max(last, 0));
    std::vector<ProgressionStep> out;
    int cur = (req.endCadence != Cadence::None && last == 0) ? chosenPen : start;
    out.push_back({V[static_cast<std::size_t>(cur)], req.barsPerChord, false, ""});
    for (int pos = 1; pos <= last; ++pos) {
        int remaining = last - pos;
        std::vector<double> cw(static_cast<std::size_t>(K), 0.0);
        for (int b = 0; b < K; ++b)
            if (w[static_cast<std::size_t>(cur)][static_cast<std::size_t>(b)] > 0 && reach[static_cast<std::size_t>(remaining)][static_cast<std::size_t>(b)])
                cw[static_cast<std::size_t>(b)] = w[static_cast<std::size_t>(cur)][static_cast<std::size_t>(b)];
        bool exception = false;
        if (req.exceptionRate > 0 && remaining > 0 && rng.chance(req.exceptionRate)) {
            std::vector<double> ew(static_cast<std::size_t>(K), 0.0);
            for (int b = 0; b < K; ++b)
                if (w[static_cast<std::size_t>(cur)][static_cast<std::size_t>(b)] <= 0 && b != cur && reach[static_cast<std::size_t>(remaining)][static_cast<std::size_t>(b)]) ew[static_cast<std::size_t>(b)] = 1.0;
            int e = rng.weighted(ew);
            if (e >= 0) { cur = e; exception = true; }
        }
        if (!exception) {
            int nxt = rng.weighted(cw);
            if (nxt < 0) return R::fail("grammar.unreachable", "dead end in grammar walk");
            cur = nxt;
        }
        out.push_back({V[static_cast<std::size_t>(cur)], req.barsPerChord, exception, exception ? "intentional out-of-grammar chord for colour" : ""});
    }
    if (req.endCadence != Cadence::None) out.push_back({V[static_cast<std::size_t>(chosenFinal)], req.barsPerChord, false, cadenceName(req.endCadence) + " cadence"});
    return out;
}

// ---------------- MG-026 substitutions ----------------
std::vector<SubstitutionRecord> substitute(std::vector<std::string>& romans, const std::vector<bool>& locked, bool minor,
                                           const SubstitutionOptions& opt, RandomStream& rng) {
    static const std::map<std::string, std::vector<std::string>> diaMajor = {{"I", {"vi", "iii"}}, {"IV", {"ii"}}, {"ii", {"IV"}}, {"vi", {"I", "IV"}}, {"iii", {"I"}}};
    static const std::map<std::string, std::vector<std::string>> diaMinor = {{"i", {"III"}}, {"iv", {"ii\xC2\xB0"}}, {"VI", {"iv"}}, {"III", {"i"}}};
    static const std::map<std::string, std::vector<std::string>> borMajor = {{"IV", {"iv"}}, {"vi", {"bVI"}}, {"ii", {"ii\xC3\xB8" "7"}}, {"V", {"bVII"}}};
    static const std::map<std::string, std::vector<std::string>> borMinor = {{"iv", {"IV"}}, {"v", {"V"}}, {"VII", {"vii\xC2\xB0"}}};
    std::vector<SubstitutionRecord> rec;
    for (std::size_t i = 0; i < romans.size(); ++i) {
        if (i < locked.size() && locked[i]) continue;
        std::vector<std::pair<std::string, std::string>> options;  // (to, rule)
        auto add = [&](const std::map<std::string, std::vector<std::string>>& m, const char* rule) {
            auto it = m.find(romans[i]);
            if (it != m.end()) for (const auto& t : it->second) options.push_back({t, rule});
        };
        if (opt.diatonic) add(minor ? diaMinor : diaMajor, "diatonic");
        if (opt.borrowed) add(minor ? borMinor : borMajor, "borrowed");
        if (opt.tritone && romans[i] == "V7") options.push_back({"bII7", "tritone"});
        if (options.empty() || !rng.chance(opt.probability)) continue;
        const auto& o = options[static_cast<std::size_t>(rng.below(options.size()))];
        rec.push_back({i, romans[i], o.first, o.second});
        romans[i] = o.first;
    }
    return rec;
}

// ---------------- MG-027 modulation ----------------
namespace {
std::vector<std::string> diatonicTriads(bool minor) {
    if (minor) return {"i", "ii\xC2\xB0", "III", "iv", "v", "VI", "VII"};
    return {"I", "ii", "iii", "IV", "V", "vi", "vii\xC2\xB0"};
}
std::set<int> pcSet(const Chord& c) { auto v = c.pitchClasses(); return {v.begin(), v.end()}; }
}  // namespace

Result<ModulationPlan> planModulation(const KeySignature& from, const KeySignature& to) {
    bool fm = isMinorKey(from.scale), tm = isMinorKey(to.scale);
    ModulationPlan plan;
    std::string tonicTo = tm ? "i" : "I";
    std::string bestFrom, bestTo;
    int bestScore = -1;
    for (const auto& a : diatonicTriads(fm)) {
        auto ca = romanToChord(a, from);
        if (!ca) continue;
        for (const auto& b : diatonicTriads(tm)) {
            auto cb = romanToChord(b, to);
            if (!cb || pcSet(ca.value()) != pcSet(cb.value())) continue;
            HarmonicFunction f = functionOf(b);
            int score = f == HarmonicFunction::Predominant ? 3 : f == HarmonicFunction::Tonic ? 1 : 0;
            if (b == tonicTo) score = 0;  // pivot equal to the new tonic gives no preparation
            if (score > bestScore) { bestScore = score; bestFrom = a; bestTo = b; }
        }
    }
    std::string tonicFrom = fm ? "i" : "I";
    if (bestScore >= 0 && !bestFrom.empty()) {
        plan.method = "pivot";
        plan.pivot = romanToChord(bestFrom, from).value().symbol(keyPrefersFlats(from.tonic, from.scale));
        plan.fromKeyRomans = {tonicFrom, bestFrom};
        plan.toKeyRomans = {bestTo, "V7", tonicTo};
    } else {
        plan.method = "direct";
        plan.fromKeyRomans = {tonicFrom};
        plan.toKeyRomans = {"V7", tonicTo};
    }
    return plan;
}

Status applyModulation(Composition& c, int bar, const KeySignature& to, int chordBars) {
    if (bar < 0 || chordBars <= 0) return Status::fail("theory.bad_modulation", "modulation bar must be >= 0 and chordBars > 0");
    KeySignature from = c.key;
    for (const auto& kc : c.keyChanges)
        if (kc.bar <= bar) from = kc.key;
    auto plan = planModulation(from, to);
    if (!plan) return plan.error();
    int startBar = std::max(0, bar - static_cast<int>(plan.value().fromKeyRomans.size()) * chordBars);
    int endBar = bar + static_cast<int>(plan.value().toKeyRomans.size()) * chordBars;
    Tick t0 = c.timeMap.barToTick(startBar), t1 = c.timeMap.barToTick(endBar);
    for (const auto& ch : c.chords)
        if (ch.locked && ch.start < t1 && ch.start + ch.duration > t0)
            return Status::fail("theory.locked_harmony", "modulation region overlaps locked chords");
    c.chords.erase(std::remove_if(c.chords.begin(), c.chords.end(), [&](const ChordEvent& ch) { return ch.start < t1 && ch.start + ch.duration > t0; }), c.chords.end());
    auto emit = [&](const std::string& roman, const KeySignature& key, int b) -> Status {
        auto chord = romanToChord(roman, key);
        if (!chord) return chord.error();
        ChordEvent e;
        e.start = c.timeMap.barToTick(b);
        e.duration = c.timeMap.barToTick(b + chordBars) - e.start;
        e.symbol = chord.value().symbol(keyPrefersFlats(key.tonic, key.scale));
        e.roman = roman;
        e.root = chord.value().root;
        e.pitchClasses = chord.value().pitchClasses();
        c.chords.push_back(e);
        return okStatus();
    };
    int b = bar - static_cast<int>(plan.value().fromKeyRomans.size()) * chordBars;
    for (const auto& r : plan.value().fromKeyRomans) {
        if (b >= 0) if (auto s = emit(r, from, b); !s) return s;
        b += chordBars;
    }
    for (const auto& r : plan.value().toKeyRomans) {
        if (auto s = emit(r, to, b); !s) return s;
        b += chordBars;
    }
    std::stable_sort(c.chords.begin(), c.chords.end(), [](const ChordEvent& x, const ChordEvent& y) { return x.start < y.start; });
    c.keyChanges.erase(std::remove_if(c.keyChanges.begin(), c.keyChanges.end(), [&](const KeyChange& k) { return k.bar == bar; }), c.keyChanges.end());
    c.keyChanges.push_back({bar, to});
    std::stable_sort(c.keyChanges.begin(), c.keyChanges.end(), [](const KeyChange& x, const KeyChange& y) { return x.bar < y.bar; });
    return okStatus();
}

// ---------------- MG-028 tension ----------------
double chordTension(const Chord& chord, const KeySignature& key) {
    bool minor = isMinorKey(key.scale);
    int rel = pc(chord.root - key.tonic);
    double t;
    switch (rel) {
        case 0: t = 0.1; break;
        case 3: t = minor ? 0.25 : 0.5; break;
        case 4: t = minor ? 0.5 : 0.25; break;
        case 8: t = minor ? 0.3 : 0.5; break;
        case 9: t = minor ? 0.5 : 0.25; break;
        case 2: case 5: t = 0.4; break;
        case 7: t = 0.6; break;
        case 10: t = minor ? 0.45 : 0.5; break;
        case 11: t = 0.7; break;
        default: t = 0.5; break;
    }
    const std::string& q = chord.quality.symbol;
    if (q == "7" || q == "9" || q == "13" || q == "7b9" || q == "7#9" || q == "7#11" || q == "7b5" || q == "7sus4") t += 0.15;
    if (q == "dim" || q == "m7b5" || q == "aug" || q == "aug7") t += 0.2;
    if (q == "dim7") t += 0.25;
    if (q == "sus2" || q == "sus4") t += 0.1;
    std::vector<int> sc = minor ? kNatMinor : kMajor;
    for (int p : chord.pitchClasses()) {
        bool diatonic = std::find(sc.begin(), sc.end(), pc(p - key.tonic)) != sc.end();
        if (minor && pc(p - key.tonic) == 11) diatonic = true;  // raised leading tone
        if (!diatonic) t += 0.08;
    }
    return std::clamp(t, 0.0, 1.0);
}

ResolutionReport analyzeResolution(const std::vector<Chord>& chords, const KeySignature& key, bool intentionalOpenEnding) {
    if (chords.empty()) return {false, 0.0, "empty"};
    double ft = chordTension(chords.back(), key);
    bool resolved = pc(chords.back().root - key.tonic) == 0 && ft <= 0.2;
    std::string label = resolved ? "resolved" : (intentionalOpenEnding ? "intentional-open" : "unresolved");
    return {resolved, ft, label};
}

}  // namespace mg::theory
