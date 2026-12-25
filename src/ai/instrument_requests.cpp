// MG-3321 (DRAFT-03e): instrument requests in a prompt and their realisation in the composed song.
#include "midigenesis/ai/instrument_requests.h"

#include <algorithm>
#include <cctype>
#include <string_view>

#include "midigenesis/export/production_midi.h"
#include "midigenesis/theory/theory.h"

namespace mg::ai {
namespace {

struct Name {
    const char* words;       // as matched (lower case, one space between two words)
    const char* instrument;  // catalogue name, "" when uncatalogued
    TrackRole own;
};

const std::vector<Name>& names() {
    using T = TrackRole;
    static const std::vector<Name> list = {
        // Catalogued (theory::instruments()); two-word names first so "electric bass" wins over a shorter match.
        {"electric piano", "electric_piano", T::Piano}, {"french horn", "french_horn", T::Brass},
        {"brass section", "brass_section", T::Brass},   {"nylon guitar", "nylon_guitar", T::Guitar},
        {"clean guitar", "clean_guitar", T::Guitar},    {"synth bass", "synth_bass", T::Bass},
        {"electric bass", "electric_bass", T::Bass},    {"synth lead", "synth_lead", T::Lead},
        {"square lead", "square_lead", T::Lead},        {"synth pad", "synth_pad", T::Pad},
        {"choir", "choir", T::Pad},                     {"violin", "violin", T::Strings},
        {"cello", "cello", T::Strings},                 {"clarinet", "clarinet", T::Winds},
        // Known names without a catalogued program.
        {"sitar", "", T::Guitar}, {"banjo", "", T::Guitar}, {"harp", "", T::Guitar}, {"mandolin", "", T::Guitar},
        {"ukulele", "", T::Guitar}, {"organ", "", T::Piano}, {"accordion", "", T::Piano}, {"saxophone", "", T::Winds},
        {"sax", "", T::Winds}, {"oboe", "", T::Winds}, {"bassoon", "", T::Winds}, {"harmonica", "", T::Winds},
        {"bagpipes", "", T::Winds}, {"marimba", "", T::Lead}, {"xylophone", "", T::Lead}, {"tuba", "", T::Brass},
        {"trombone", "", T::Brass}};
    return list;
}

// Names that are no request of their own, but whose last word is a part word: "without acoustic piano" must not ask for a
// piano. Read only after a refusal.
const std::vector<Name>& refusedOnlyNames() {
    using T = TrackRole;
    static const std::vector<Name> list = {
        {"acoustic piano", "", T::Piano},  {"grand piano", "", T::Piano},      {"acoustic guitar", "", T::Guitar},
        {"electric guitar", "", T::Guitar}, {"distorted guitar", "", T::Guitar}, {"acoustic bass", "", T::Bass},
        {"upright bass", "", T::Bass}};
    return list;
}

const std::vector<std::pair<const char*, TrackRole>>& partWords() {
    using T = TrackRole;
    static const std::vector<std::pair<const char*, TrackRole>> list = {
        {"chords", T::Chords}, {"bass", T::Bass},     {"lead", T::Lead},       {"pad", T::Pad},          {"strings", T::Strings},
        {"piano", T::Piano},   {"keys", T::Piano},    {"guitar", T::Guitar},   {"brass", T::Brass},      {"arpeggio", T::Arpeggio},
        {"arp", T::Arpeggio},  {"drum", T::Drums},    {"drums", T::Drums},     {"percussion", T::Drums}, {"flute", T::Winds},
        {"woodwind", T::Winds}, {"trumpet", T::Brass}, {"horn", T::Brass}};
    return list;
}

bool letter(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || static_cast<unsigned char>(c) >= 0x80; }
char low(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }

// The prompt in lower case with every run of spaces kept (offsets unchanged).
std::string lowered(const std::string& s) {
    std::string out(s);
    for (auto& c : out) c = low(c);
    return out;
}

// "electric piano" matches "electric piano" and "electric-piano" (one space or hyphen between the words).
std::size_t matchAt(const std::string& text, std::size_t i, std::string_view words) {
    std::size_t j = i;
    for (const char w : words) {
        if (j >= text.size()) return 0;
        if (w == ' ') {
            if (text[j] != ' ' && text[j] != '-') return 0;
        } else if (text[j] != w) {
            return 0;
        }
        ++j;
    }
    if (j < text.size() && letter(text[j])) return 0;
    return j - i;
}

std::string partLabel(TrackRole r) { return roleName(r); }

bool blank(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

// The word that ends before `at`, with nothing between but blanks (one line break at most) or one hyphen: its start and
// end, or two equal numbers.
std::pair<std::size_t, std::size_t> wordBefore(const std::string& s, std::size_t at) {
    std::size_t end = at;
    int lines = 0;
    while (end > 0 && blank(s[end - 1])) lines += s[--end] == '\n' ? 1 : 0;
    if (end == at && end > 0 && s[end - 1] == '-') --end;
    if (end == at || lines > 1) return {at, at};
    std::size_t from = end;
    while (from > 0 && letter(s[from - 1])) --from;
    return {from, end};
}

// `refused` null: every name is a request (the earlier readings).
std::vector<InstrumentRequest> readRequests(const std::string& prompt, std::vector<RefusedInstrument>* refused) {
    const std::string s = lowered(prompt);
    std::vector<InstrumentRequest> out;
    std::vector<std::string> seen, refusedNames;  // the names asked for; the refused ones, as `refused`
    for (std::size_t i = 0; i < s.size() && (refused || out.size() < 8); ++i) {
        if (i > 0 && letter(s[i - 1])) continue;
        if (refused)
            for (const auto& n : refusedOnlyNames())
                if (const std::size_t len = matchAt(s, i, n.words))
                    if (const std::string refusal = refusalBefore(s, i); !refusal.empty()) {
                        refused->push_back({refusal + " " + s.substr(i, len), i, i + len, false});
                        refusedNames.push_back(n.words);
                    }
        for (const auto& n : names()) {
            const std::size_t len = matchAt(s, i, n.words);
            if (len == 0) continue;
            if (const std::string refusal = refused ? refusalBefore(s, i) : std::string(); !refusal.empty()) {
                std::size_t to = i + len;  // "without a violin lead" refuses the lead too
                if (to < s.size() && (s[to] == ' ' || s[to] == '-'))
                    for (const auto& [word, role] : partWords())
                        if (const std::size_t part = matchAt(s, to + 1, word)) {
                            to += 1 + part;
                            break;
                        }
                refused->push_back({refusal + " " + s.substr(i, to - i), i, to, false});
                refusedNames.push_back(n.words);
                i = to - 1;
                break;
            }
            if (out.size() < 8 && std::find(seen.begin(), seen.end(), n.words) == seen.end()) {
                seen.push_back(n.words);
                InstrumentRequest r{prompt.substr(i, len), i, n.own, n.instrument, {}};
                const std::size_t after = i + len;
                if (after < s.size() && (s[after] == ' ' || s[after] == '-'))
                    for (const auto& [word, role] : partWords())
                        if (matchAt(s, after + 1, word)) {
                            r.role = role;
                            break;
                        }
                for (const auto& earlier : out)
                    if (earlier.role == r.role && earlier.takenBy.empty()) {
                        r.takenBy = earlier.instrument.empty() ? lowered(earlier.word) : earlier.instrument;
                        break;
                    }
                out.push_back(r);
            }
            i += len - 1;
            break;
        }
    }
    for (std::size_t k = 0; k < refusedNames.size(); ++k)
        (*refused)[k].askedElsewhere = std::find(seen.begin(), seen.end(), refusedNames[k]) != seen.end();
    return out;
}

}  // namespace

std::string refusalBefore(const std::string& s, std::size_t at) {
    static const std::vector<std::string> refusals = {"without", "no", "minus", "except"}, articles = {"a", "an", "the", "any"};
    const auto oneOf = [](const std::vector<std::string>& list, const std::string& w) { return std::find(list.begin(), list.end(), w) != list.end(); };
    const auto [from, end] = wordBefore(s, at);
    const std::string word = s.substr(from, end - from);
    if (oneOf(refusals, word)) return word;
    if (!oneOf(articles, word)) return "";
    const auto [from2, end2] = wordBefore(s, from);
    const std::string before = s.substr(from2, end2 - from2);
    return oneOf(refusals, before) ? before + " " + word : "";
}

std::string refusedPart(const std::string& phrase) {
    std::size_t at = phrase.find(' ') + 1;  // after the refusal word
    for (const char* article : {"a ", "an ", "the ", "any "})
        if (phrase.compare(at, std::char_traits<char>::length(article), article) == 0) {
            at += std::char_traits<char>::length(article);
            break;
        }
    return phrase.substr(at);
}

std::vector<InstrumentRequest> instrumentRequestsInPrompt(const std::string& prompt) { return readRequests(prompt, nullptr); }
std::vector<InstrumentRequest> instrumentRequestsInPrompt(const std::string& prompt, std::vector<RefusedInstrument>& refused) {
    return readRequests(prompt, &refused);
}

std::vector<InstrumentEntry> instrumentReport(const std::vector<InstrumentRequest>& requests, const Composition& song) {
    std::vector<InstrumentEntry> out;
    for (const auto& r : requests) {
        InstrumentEntry e;
        e.request = r;
        if (!r.instrument.empty())
            if (const auto inst = theory::findInstrument(r.instrument)) e.programWanted = inst.value().program;
        if (const Track* t = song.findTrackByRole(r.role)) e.programUsed = t->program;
        const std::string part = partLabel(r.role);
        if (e.programUsed < 0) e.reason = "no " + part + " track in the song";
        else if (!r.takenBy.empty()) {
            std::string by = r.takenBy;
            std::replace(by.begin(), by.end(), '_', ' ');
            e.reason = "the " + part + " part already plays " + by;
        } else if (e.programWanted < 0) e.reason = "no catalogued program for \"" + lowered(r.word) + "\"";
        else if (e.programUsed != e.programWanted) e.reason = "the " + part + " track plays program " + std::to_string(e.programUsed + 1) + " instead";
        e.realised = e.reason.empty();
        out.push_back(e);
    }
    return out;
}

std::string instrumentEntryLine(const InstrumentEntry& e) {
    std::string line = "prompt instrument: " + lowered(e.request.word) + " for " + partLabel(e.request.role) + ": ";
    const auto program = [](int p) { return "program " + std::to_string(p + 1) + " " + exporter::gmProgramName(p); };
    if (e.realised) return line + "realised (" + program(e.programUsed) + ")";
    if (e.programUsed < 0) return line + "fallback, " + e.reason;
    return line + "fallback to " + program(e.programUsed) + ": " + e.reason;
}

}  // namespace mg::ai
