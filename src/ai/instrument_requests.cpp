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

}  // namespace

std::vector<InstrumentRequest> instrumentRequestsInPrompt(const std::string& prompt) {
    const std::string s = lowered(prompt);
    std::vector<InstrumentRequest> out;
    std::vector<std::string> seen;
    for (std::size_t i = 0; i < s.size() && out.size() < 8; ++i) {
        if (i > 0 && letter(s[i - 1])) continue;
        for (const auto& n : names()) {
            const std::size_t len = matchAt(s, i, n.words);
            if (len == 0) continue;
            if (std::find(seen.begin(), seen.end(), n.words) == seen.end()) {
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
    return out;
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
