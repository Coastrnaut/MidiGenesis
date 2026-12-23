// MG-723 (R6-158): rule-based critique statement splitter. See include/midigenesis/orchestration/critique_check.h.
#include "midigenesis/orchestration/critique_check.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <regex>
#include <set>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"

namespace mg::orch {

namespace {

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

bool isWordChar(char c) {
    const auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_';
}

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// Abbreviations whose final period does not end a sentence (plan D1).
bool endsWithAbbreviation(const std::string& text, std::size_t dot) {
    static const char* kAbbr[] = {"e.g", "i.e", "vs", "approx", "cf", "ca", "no"};
    const std::string head = lower(text.substr(0, dot));
    for (const char* a : kAbbr) {
        const std::string ab(a);
        if (head.size() >= ab.size() && head.compare(head.size() - ab.size(), ab.size(), ab) == 0) {
            const std::size_t start = head.size() - ab.size();
            if (start == 0 || !isWordChar(head[start - 1])) return true;
        }
    }
    return false;
}

struct Span {
    std::size_t begin;
    std::size_t end;
};

// Sentences: cut after . ! ? followed by white space or the end, and at newlines (plan D1).
std::vector<Span> sentences(const std::string& text) {
    std::vector<Span> out;
    std::size_t start = 0;
    auto push = [&](std::size_t b, std::size_t e) {
        while (b < e && isSpace(text[b])) ++b;
        while (e > b && isSpace(text[e - 1])) --e;
        if (e > b) out.push_back({b, e});
    };
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\n') {
            push(start, i);
            start = i + 1;
        } else if (c == '.' || c == '!' || c == '?') {
            const bool atEnd = i + 1 >= text.size() || isSpace(text[i + 1]);
            if (!atEnd) continue;
            if (c == '.' && endsWithAbbreviation(text, i)) continue;
            push(start, i + 1);
            start = i + 1;
        }
    }
    push(start, text.size());
    return out;
}

const std::vector<std::string>& registryIds() {
    static const std::vector<std::string> ids = [] {
        std::vector<std::string> v;
        for (const auto& s : analysis::metricRegistry()) v.push_back(s.id);
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
        return v;
    }();
    return ids;
}

struct Found {
    std::size_t pos = std::string::npos;
    std::size_t len = 0;
};

// Whole-word occurrence; ids may end a sentence ("x.y." ends with the terminator).
Found findWord(const std::string& hay, const std::string& needle, std::size_t from = 0) {
    for (std::size_t p = hay.find(needle, from); p != std::string::npos; p = hay.find(needle, p + 1)) {
        const bool leftOk = p == 0 || (!isWordChar(hay[p - 1]) && hay[p - 1] != '.' && hay[p - 1] != '-');
        const std::size_t e = p + needle.size();
        const bool rightOk = e >= hay.size() || !isWordChar(hay[e]) ||
                             false;
        const bool dotId = e < hay.size() && hay[e] == '.' && e + 1 < hay.size() && isWordChar(hay[e + 1]);
        if (leftOk && rightOk && !dotId) return {p, needle.size()};
    }
    return {};
}

// The first registry id (case sensitive) or alias (case insensitive) in the text by position, the longest at the
// same position (plan D3); the other metrics named in the text, outside that span, go to `others` (spec Edge Cases).
std::string recogniseMetric(const std::string& text, Found& where, std::vector<std::string>* others = nullptr) {
    const std::string low = lower(text);
    struct Hit {
        Found at;
        std::string id;
    };
    std::vector<Hit> hits;
    for (const auto& id : registryIds()) {
        const Found f = findWord(text, id);
        if (f.pos != std::string::npos) hits.push_back({f, id});
    }
    for (const auto& [id, alias] : critiqueMetricAliases()) {
        const Found f = findWord(low, lower(alias));
        if (f.pos != std::string::npos) hits.push_back({f, id});
    }
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) {
        return a.at.pos != b.at.pos ? a.at.pos < b.at.pos : a.at.len > b.at.len;
    });
    std::string best;
    std::vector<Span> taken;
    for (const auto& h : hits) {
        const std::size_t e = h.at.pos + h.at.len;
        const bool overlaps = std::any_of(taken.begin(), taken.end(),
                                          [&](const Span& t) { return h.at.pos < t.end && t.begin < e; });
        if (overlaps) continue;
        taken.push_back({h.at.pos, e});
        if (best.empty()) {
            where = h.at;
            best = h.id;
        } else if (others && h.id != best &&
                   std::find(others->begin(), others->end(), h.id) == others->end()) {
            others->push_back(h.id);
        }
    }
    return best;
}

bool isDigitAt(const std::string& s, std::size_t i) { return i < s.size() && std::isdigit(static_cast<unsigned char>(s[i])) != 0; }

// The dashes a range of bars is written with become "-". Each has three bytes in UTF-8 and leaves two spaces, so every position stays.
std::string plainDashes(std::string s) {
    for (std::size_t i = 0; i + 2 < s.size(); ++i) {
        const std::string c = s.substr(i, 3);
        const bool dash = c == "\xE2\x80\x90" || c == "\xE2\x80\x91" || c == "\xE2\x80\x92" || c == "\xE2\x80\x93" || c == "\xE2\x88\x92";
        // The longest dash (U+2014) usually separates two parts of a sentence: a range only directly between two digits.
        const bool longest = c == "\xE2\x80\x94" && i > 0 && isDigitAt(s, i - 1) && isDigitAt(s, i + 3);
        if (dash || longest) s.replace(i, 3, "-  ");
    }
    return s;
}

struct BarRange {
    Span at;  // where it stands in the text
    int first;
    int last;
};

// The bars a text names: "bar 5", "bars 5-8" with any dash, "5 to 8", "5 through 8", and "bars 5 and 6" when the second bar follows the
// first (MG-4291). A number with decimals or a percent sign is a value, never the end of a range.
std::vector<BarRange> barRanges(const std::string& text) {
    static const std::regex re(R"(\b(bars?)\s+(\d+)(?:(\s+and\s+|\s*(?:-|to|through)\s*)(\d+)(?!\d|\.\d|\s*%))?)", std::regex::icase);
    const std::string plain = plainDashes(text);
    std::vector<BarRange> out;
    for (std::sregex_iterator it(plain.begin(), plain.end(), re), end; it != end; ++it) {
        const std::smatch& m = *it;
        const auto begin = static_cast<std::size_t>(m.position());
        BarRange r{{begin, begin + static_cast<std::size_t>(m.length())}, std::atoi(m[2].str().c_str()), 0};
        r.last = m[4].matched ? std::atoi(m[4].str().c_str()) : r.first;
        const bool joinedByAnd = m[4].matched && lower(m[3].str()).find("and") != std::string::npos;
        if (joinedByAnd && (m[1].length() < 4 || r.last != r.first + 1)) {  // "bars 5 and 9" are two single bars
            r.last = r.first;
            r.at.end = static_cast<std::size_t>(m.position(2) + m.length(2));
        }
        out.push_back(r);
    }
    return out;
}

// Numbers (plan D2): decimals and percents that are not part of an id, a song name, a bar span or a section name.
void parseNumber(const std::string& text, const Found& metric, CritiqueStatement& st) {
    std::vector<Span> excluded;
    for (const BarRange& r : barRanges(text)) excluded.push_back(r.at);
    if (metric.pos != std::string::npos) excluded.push_back({metric.pos, metric.pos + metric.len});
    static const std::regex num(R"((\d+(?:\.\d+)?)(%?))");
    for (std::sregex_iterator it(text.begin(), text.end(), num), end; it != end; ++it) {
        const auto b = static_cast<std::size_t>(it->position());
        const auto e = b + static_cast<std::size_t>(it->length());
        if (b > 0) {
            const char l = text[b - 1];
            if (std::isalpha(static_cast<unsigned char>(l)) || l == '_' || l == '-' || l == '.' ||
                std::isdigit(static_cast<unsigned char>(l)))
                continue;
        }
        if (e < text.size()) {
            const char r = text[e];
            if (isWordChar(r)) continue;
            if (r == '-' && e + 1 < text.size() && std::isdigit(static_cast<unsigned char>(text[e + 1]))) continue;
        }
        bool skip = false;
        for (const auto& x : excluded)
            if (b < x.end && e > x.begin) skip = true;
        if (skip) continue;
        const std::string digits = (*it)[1].str();
        const bool pct = (*it)[2].length() > 0;
        const auto dot = digits.find('.');
        const int decimals = dot == std::string::npos ? 0 : static_cast<int>(digits.size() - dot - 1);
        double value = std::strtod(digits.c_str(), nullptr);
        double precision = 5.0 / std::pow(10.0, decimals + 1);
        if (pct) {
            value /= 100.0;
            precision /= 100.0;
        }
        st.number = value;
        st.precision = precision;
        st.percent = pct;
        st.numberText = it->str();
        return;
    }
}

const std::vector<std::string>& builtinSectionWords() {
    static const std::vector<std::string> w = {
        "intro", "outro", "verse", "prechorus", "chorus", "bridge", "coda", "hook", "refrain", "break", "solo", "head",
        "riff", "groove", "episode", "return", "opening", "exposition", "bloom", "build", "drift", "drop", "fade",
        "swell", "interlude", "development", "recapitulation"};
    return w;
}

int ordinalNumber(const std::string& w) {
    static const char* kOrd[] = {"first", "second", "third", "fourth", "fifth", "sixth"};
    for (int i = 0; i < 6; ++i)
        if (w == kOrd[i]) return i + 1;
    return 0;
}

// Locators (plan D4).
void parseLocator(const std::string& text, const CritiqueSplitOptions& options, CritiqueStatement& st) {
    std::smatch m;
    if (const auto ranges = barRanges(text); !ranges.empty()) st.locator.bars = std::make_pair(ranges.front().first, ranges.front().last);
    std::set<std::string> words(builtinSectionWords().begin(), builtinSectionWords().end());
    for (const auto& n : options.extraSectionNames) {
        std::string w = lower(n);
        const auto us = w.rfind('_');
        if (us != std::string::npos && us + 1 < w.size() &&
            std::all_of(w.begin() + static_cast<std::ptrdiff_t>(us) + 1, w.end(),
                        [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }))
            w = w.substr(0, us);
        if (!w.empty()) words.insert(w);
    }
    static const std::regex ordRe(R"(\bin\s+the\s+(first|second|third|fourth|fifth|sixth)\s+([a-z]+)\b)",
                                  std::regex::icase);
    static const std::regex theRe(R"(\bin\s+the\s+([a-z]+)\b)", std::regex::icase);
    static const std::regex capsRe(R"(\bin\s+([A-Z][A-Z0-9]*(?:_[0-9]+)?)\b)", std::regex::icase);
    for (std::sregex_iterator it(text.begin(), text.end(), ordRe), end; it != end; ++it) {
        const std::string w = lower((*it)[2].str());
        if (!words.count(w)) continue;
        st.locator.section = upper(w) + "_" + std::to_string(ordinalNumber(lower((*it)[1].str())));
        st.locator.ordinalSection = st.locator.section;
        break;
    }
    if (st.locator.section.empty())
        for (std::sregex_iterator it(text.begin(), text.end(), theRe), end; it != end; ++it) {
            const std::string w = lower((*it)[1].str());
            if (words.count(w)) {
                st.locator.section = upper(w);
                break;
            }
        }
    if (st.locator.section.empty())
        for (std::sregex_iterator it(text.begin(), text.end(), capsRe), end; it != end; ++it) {
            const std::string tok = (*it)[1].str();
            if (tok.size() < 2 || tok != upper(tok)) continue;  // upper-case section names only
            if (!std::isalpha(static_cast<unsigned char>(tok[1])) && tok[1] != '_') continue;
            st.locator.section = tok;
            break;
        }
    static const std::regex trackRe(R"(\btrack\s+([A-Za-z0-9_\-]+))", std::regex::icase);
    if (std::regex_search(text, m, trackRe)) st.locator.track = m[1].str();
    static const std::regex noteRe(R"(\b(n\d+)\b)");
    if (std::regex_search(text, m, noteRe)) st.locator.note = m[1].str();
}

// Directions (plan D5).
void parseDirection(const std::string& low, CritiqueStatement& st) {
    std::smatch m;
    static const std::regex inverted(R"(\bmedian\s+is\s+(?:[a-z ,]+?\s+)?(above|below)\b)");
    static const std::regex plain(R"(\b(above|below)\s+(?:the\s+)?(?:set\s+)?median\b)");
    static const std::regex highLow(R"(\b(too high|higher than|too low|lower than)\b)");
    static const std::regex moves(R"(\b(rises|rise|climbs|increases|grows|falls|fall|drops|declines|decreases)\b(\s+(?:in|at|within|during)\b)?)");
    if (std::regex_search(low, m, inverted)) {
        st.direction = m[1].str() == "above" ? "below" : "above";
    } else if (std::regex_search(low, m, plain)) {
        st.direction = m[1].str();
    } else if (std::regex_search(low, m, highLow)) {
        const std::string w = m[1].str();
        st.direction = (w == "too high" || w == "higher than") ? "above" : "below";
    } else if (std::regex_search(low, m, moves) && !m[2].matched) {
        const std::string w = m[1].str();
        st.direction = (w == "rises" || w == "rise" || w == "climbs" || w == "increases" || w == "grows") ? "rises"
                                                                                                       : "falls";
    }
}

bool containsWord(const std::string& low, const std::vector<std::string>& words) {
    for (const auto& w : words)
        if (findWord(low, w).pos != std::string::npos) return true;
    return false;
}

// Not-checkable lists (plan D6), tried in this order.
const std::vector<std::pair<std::string, std::vector<std::string>>>& notCheckableLists() {
    static const std::vector<std::pair<std::string, std::vector<std::string>>> l = {
        {"taste", {"feels", "feel", "love", "loved", "heartfelt", "polite", "exciting", "beautiful", "boring", "harder",
                   "brighter", "warmer", "pretty", "lovely", "dull"}},
        {"advice", {"try", "consider", "could", "would", "should", "add", "adding", "maybe", "perhaps"}},
        {"listening", {"hear", "heard", "listen", "listening", "sounds", "sound"}},
    };
    return l;
}

std::string trimPhrase(std::string s) {
    while (!s.empty() && (isSpace(s.back()) || s.back() == '.' || s.back() == ',')) s.pop_back();
    std::size_t b = 0;
    while (b < s.size() && isSpace(s[b])) ++b;
    return s.substr(b);
}

// The unrecognised metric phrase (plan D3 patterns), only when no id or alias matched.
std::string metricPhrase(const std::string& text, const CritiqueStatement& st) {
    const std::string low = lower(text);
    std::smatch m;
    static const std::regex theX(R"(\bthe\s+([a-z][a-z \-]*?)\s+(?:is|of|figure|peak|extreme|measures)\b)");
    static const std::regex onX(R"(\bon\s+([a-z][a-z \-]*?)\s*[.,]?$)");
    static const std::regex forX(R"(\bfor\s+([a-z][a-z \-]*?)\s*,)");
    if (std::regex_search(low, m, theX)) return trimPhrase(m[1].str());
    if (std::regex_search(low, m, onX)) return trimPhrase(m[1].str());
    if (st.number && !st.numberText.empty()) {
        const auto p = text.find(st.numberText);
        if (p != std::string::npos) {
            const std::string rest = low.substr(p + st.numberText.size());
            static const std::regex after(R"(^\s+([a-z][a-z \-]*?)(?:\s+in\b|\s+for\b|[.,]|$))");
            if (std::regex_search(rest, m, after)) return trimPhrase(m[1].str());
        }
    }
    if (std::regex_search(low, m, forX)) return trimPhrase(m[1].str());
    return {};
}

double nonAsciiLetterShare(const std::string& text) {
    std::size_t ascii = 0, other = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto u = static_cast<unsigned char>(text[i]);
        if (u < 0x80) {
            if (std::isalpha(u)) ++ascii;
        } else if ((u & 0xC0) != 0x80) {
            ++other;  // one per UTF-8 code point
        }
    }
    return ascii + other == 0 ? 0.0 : static_cast<double>(other) / static_cast<double>(ascii + other);
}

CritiqueStatement analyse(const std::string& input, Span span, const CritiqueSplitOptions& options) {
    CritiqueStatement st;
    st.begin = span.begin;
    st.end = span.end;
    st.text = input.substr(span.begin, span.end - span.begin);
    const std::string& text = st.text;
    const std::string low = lower(text);
    static const std::vector<std::string> hedges = {"about", "roughly", "it looks like", "if i read it right",
                                                    "approximately", "around", "apparently", "seems"};
    st.hedge = containsWord(low, hedges);
    static const std::regex factRe(R"(\bF(\d+)\b)");
    std::set<std::string> facts;
    for (std::sregex_iterator it(text.begin(), text.end(), factRe), end; it != end; ++it) facts.insert(it->str());
    st.factIds.assign(facts.begin(), facts.end());
    Found where;
    st.metric = recogniseMetric(text, where, &st.otherMetrics);
    parseNumber(text, where, st);
    parseLocator(text, options, st);
    parseDirection(low, st);
    if (nonAsciiLetterShare(text) > 0.30) {
        st.checkable = false;
        st.reason = "language";
        return st;
    }
    if (!st.number && st.metric.empty()) {
        for (const auto& [reason, words] : notCheckableLists())
            if (containsWord(low, words)) {
                st.checkable = false;
                st.reason = reason;
                return st;
            }
    }
    if (st.metric.empty()) st.metricPhrase = metricPhrase(text, st);
    const bool claim = st.number || !st.direction.empty() || (!st.metric.empty() && !st.locator.empty()) ||
                       !st.metricPhrase.empty();
    if (!claim) {
        st.checkable = false;
        st.reason = "no_claim";
    }
    return st;
}

bool hasClaim(const std::string& part) {
    CritiqueStatement probe;
    probe.text = part;
    Found where;
    if (!recogniseMetric(part, where).empty()) return true;
    parseNumber(part, where, probe);
    if (probe.number) return true;
    parseDirection(lower(part), probe);
    return !probe.direction.empty();
}

// A complete claim: a recognised metric with its own number, direction or locator (the rule for a bare comma).
bool completeClaim(const std::string& part) {
    CritiqueStatement probe;
    probe.text = part;
    Found where;
    if (recogniseMetric(part, where).empty()) return false;
    parseNumber(part, where, probe);
    parseDirection(lower(part), probe);
    parseLocator(part, CritiqueSplitOptions{}, probe);
    return probe.number.has_value() || !probe.direction.empty() || !probe.locator.empty();
}

// Clauses: split at "; ", ", and " or " and " only when every part carries its own claim, and at the first ", "
// whose two sides are each a complete claim (plan D1, FR-002). The "and" of "bars 5 and 6" joins two bars, not two claims.
std::vector<Span> clauses(const std::string& text, Span s) {
    static const char* kJoins[] = {"; ", ", and ", " and "};
    for (const char* j : kJoins) {
        const std::string join(j);
        const std::string sub = text.substr(s.begin, s.end - s.begin);
        const auto ranges = barRanges(sub);
        const auto insideBars = [&ranges](std::size_t at) {
            return std::any_of(ranges.begin(), ranges.end(), [at](const BarRange& r) { return r.at.begin < at && at < r.at.end; });
        };
        auto p = sub.find(join);
        while (p != std::string::npos && insideBars(p)) p = sub.find(join, p + 1);
        if (p == std::string::npos) continue;
        const Span left{s.begin, s.begin + p};
        const Span right{s.begin + p + join.size(), s.end};
        if (hasClaim(text.substr(left.begin, left.end - left.begin)) &&
            hasClaim(text.substr(right.begin, right.end - right.begin))) {
            std::vector<Span> out = clauses(text, left);
            for (const auto& r : clauses(text, right)) out.push_back(r);
            return out;
        }
    }
    const std::string sub = text.substr(s.begin, s.end - s.begin);
    for (auto p = sub.find(", "); p != std::string::npos; p = sub.find(", ", p + 1)) {
        const Span left{s.begin, s.begin + p};
        const Span right{s.begin + p + 2, s.end};
        if (completeClaim(text.substr(left.begin, left.end - left.begin)) &&
            completeClaim(text.substr(right.begin, right.end - right.begin))) {
            std::vector<Span> out = clauses(text, left);
            for (const auto& r : clauses(text, right)) out.push_back(r);
            return out;
        }
    }
    return {s};
}

Json optionalNumber(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
Json optionalString(const std::string& s) { return s.empty() ? Json() : Json(s); }

}  // namespace

const std::vector<std::pair<std::string, std::string>>& critiqueMetricAliases() {
    static const std::vector<std::pair<std::string, std::string>> aliases = {
        {"arrangement.density_balance", "density balance across tracks"},
        {"arrangement.instrumentation_coverage", "instrumentation coverage"},
        {"form.motif_recurrence", "motif recurrence across bars"},
        {"form.repeated_block_coverage", "repeated-block coverage"},
        {"form.self_similarity_mean", "mean bar self-similarity"},
        {"harmony.chord_tone_ratio", "chord-tone ratio"},
        {"harmony.scale_alignment", "scale alignment"},
        {"harmony.progression_entropy", "progression entropy"},
        {"harmony.voice_leading_smoothness", "voice-leading smoothness"},
        {"harmony.cadence_strength", "cadence strength"},
        {"interval.leap_ratio", "share of leaps"},
        {"melody.stepwise_ratio", "share of stepwise motion"},
        {"melody.pitch_entropy", "melodic pitch entropy"},
        {"melody.range_usage", "melodic range usage"},
        {"melody.contour_variety", "contour variety"},
        {"rhythm.syncopation", "syncopation"},
        {"rhythm.groove_consistency", "groove consistency"},
        {"rhythm.pattern_similarity", "rhythmic pattern similarity"},
        {"rhythm.density_consistency", "onset-density consistency"},
        {"rhythm.meter_coherence", "metre coherence"},
        {"tension.key_distance", "distance from the tonic"},
        {"tension.pc_dispersion", "pitch-class dispersion"},
        {"texture.density_arc", "density arc"},
        {"texture.empty_beat_rate", "empty-beat rate"},
        {"song.energy_curve_fit", "energy-curve fit"},
        {"song.hook_distinctiveness", "hook distinctiveness"},
        {"song.hook_recurrence", "hook recurrence"},
        {"song.melody_chord_tone_time", "melody chord-tone time"},
        {"song.melody_fit_section_min", "weakest-section melody fit"},
        {"song.melody_in_scale_time", "melody in-scale time"},
        {"song.section_contrast", "section contrast"},
        {"longform.form_balance", "form balance"},
        {"longform.repetition_balance", "repetition balance"},
        {"development.novelty_ratio", "novelty ratio"},
        {"voice.parallel_perfect_rate", "rate of parallel perfect intervals"},
        {"groove.kick_bass_alignment", "kick-bass alignment"},
    };
    return aliases;
}

std::vector<CritiqueStatement> splitCritique(const std::string& text, const CritiqueSplitOptions& options) {
    std::vector<CritiqueStatement> out;
    for (const Span& s : sentences(text))
        for (const Span& c : clauses(text, s)) {
            CritiqueStatement st = analyse(text, c, options);
            st.index = out.size();
            out.push_back(std::move(st));
        }
    return out;
}

std::string critiqueStatementsJson(const std::vector<CritiqueStatement>& statements) {
    Json arr = Json::array();
    for (const auto& st : statements) {
        Json o = Json::object();
        o["schema"] = "mg.critique.statement/1";
        o["index"] = static_cast<std::int64_t>(st.index);
        o["text"] = st.text;
        o["begin"] = static_cast<std::int64_t>(st.begin);
        o["end"] = static_cast<std::int64_t>(st.end);
        o["number"] = optionalNumber(st.number);
        o["number_text"] = optionalString(st.numberText);
        o["precision"] = optionalNumber(st.precision);
        o["percent"] = st.percent;
        o["metric"] = optionalString(st.metric);
        o["metric_phrase"] = optionalString(st.metricPhrase);
        Json others = Json::array();
        for (const auto& m : st.otherMetrics) others.push(m);
        o["other_metrics"] = others;
        Json loc = Json::object();
        if (st.locator.bars) {
            Json bars = Json::array();
            bars.push(st.locator.bars->first);
            bars.push(st.locator.bars->second);
            loc["bars"] = bars;
        } else {
            loc["bars"] = Json();
        }
        loc["section"] = optionalString(st.locator.section);
        loc["ordinal_section"] = optionalString(st.locator.ordinalSection);
        loc["track"] = optionalString(st.locator.track);
        loc["note"] = optionalString(st.locator.note);
        o["locator"] = loc;
        o["direction"] = optionalString(st.direction);
        o["hedge"] = st.hedge;
        Json facts = Json::array();
        for (const auto& f : st.factIds) facts.push(f);
        o["fact_ids"] = facts;
        o["checkable"] = st.checkable;
        o["reason"] = optionalString(st.reason);
        arr.push(o);
    }
    return arr.dump(1) + "\n";
}

}  // namespace mg::orch
