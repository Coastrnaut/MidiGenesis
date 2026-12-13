#include "midigenesis/ai/beat_unit.h"

#include <cctype>
#include <string>

namespace mg::ai {
namespace {

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isWordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

// Reads one phrase from left to right.
struct Reader {
    std::string_view text;
    std::size_t at;

    void spaces() {
        while (at < text.size() && (text[at] == ' ' || text[at] == '\t')) ++at;
    }
    bool sign(std::string_view s) {
        if (text.substr(at, s.size()) != s) return false;
        at += s.size();
        return true;
    }
    // A whole word, whatever the letter case.
    bool word(std::string_view w) {
        if (at + w.size() > text.size()) return false;
        for (std::size_t k = 0; k < w.size(); ++k)
            if (std::tolower(static_cast<unsigned char>(text[at + k])) != w[k]) return false;
        if (at + w.size() < text.size() && isWordChar(text[at + w.size()])) return false;
        at += w.size();
        return true;
    }
    // Two or three digits, with or without decimals.
    std::optional<double> number() {
        std::size_t j = at;
        while (j < text.size() && isDigit(text[j])) ++j;
        if (j - at < 2 || j - at > 3) return std::nullopt;
        if (j + 1 < text.size() && text[j] == '.' && isDigit(text[j + 1]))
            for (++j; j < text.size() && isDigit(text[j]);) ++j;
        const double value = std::stod(std::string(text.substr(at, j - at)));
        at = j;
        return value;
    }
};

struct NoteValue {
    const char* name;
    const char* britishName;
    double quarters;
};
constexpr NoteValue kNoteValues[] = {
    {"whole", "semibreve", 4}, {"half", "minim", 2}, {"quarter", "crotchet", 1}, {"eighth", "quaver", 0.5}, {"sixteenth", "semiquaver", 0.25}};

// The note value; `oneBeat` is set when the words can only mean one beat ("a dotted quarter", "half note").
std::optional<double> noteValue(Reader& r, bool& oneBeat) {
    double quarters = 0;
    if (r.sign("\xE2\x99\xA9")) quarters = 1;         // quarter note sign
    else if (r.sign("\xE2\x99\xAA")) quarters = 0.5;  // eighth note sign
    if (quarters > 0) {
        oneBeat = true;
        return r.sign(".") ? quarters * 1.5 : quarters;
    }
    const bool dotted = r.word("dotted");
    const auto joined = [&r] {  // "dotted-quarter", "half-note"
        if (!r.sign("-")) r.spaces();
    };
    if (dotted) joined();
    for (const NoteValue& v : kNoteValues)
        if (r.word(v.name) || r.word(v.britishName)) {
            quarters = v.quarters;
            break;
        }
    if (quarters == 0) return std::nullopt;
    Reader after = r;
    if (!after.sign("-")) after.spaces();
    const bool several = after.word("notes");
    const bool one = !several && after.word("note");
    if (several || one) r = after;
    oneBeat = one || (dotted && !several);
    return dotted ? quarters * 1.5 : quarters;
}

// "bpm", "beats per minute", "beats a minute" after the number; `bpmWord` is set for the first.
bool unit(Reader& r, bool& bpmWord) {
    Reader u = r;
    u.spaces();
    if (u.sign("-")) u.spaces();
    if (u.word("bpm")) {
        bpmWord = true;
        r = u;
        return true;
    }
    if (!u.word("beats")) return false;
    u.spaces();
    if (!u.word("per") && !u.word("a")) return false;
    u.spaces();
    if (!u.word("minute")) return false;
    r = u;
    return true;
}

// The number counts something else: "16 bars", "50%", "3/4".
bool countsOtherThings(Reader r) {
    if (r.at < r.text.size() && (isWordChar(r.text[r.at]) || r.text[r.at] == '/' || r.text[r.at] == '%')) return true;
    r.spaces();
    if (r.sign("%")) return true;
    for (const char* w : {"bar", "bars", "beat", "beats", "measure", "measures", "note", "notes", "step", "steps", "second", "seconds", "minute",
                          "minutes", "percent"})
        if (Reader x = r; x.word(w)) return true;
    return false;
}

}  // namespace

std::optional<BeatUnitTempo> beatUnitTempoAt(std::string_view text, std::size_t i) {
    if (i >= text.size() || (i > 0 && isWordChar(text[i - 1]))) return std::nullopt;
    Reader r{text, i};
    bool oneBeat = false;
    const auto quarters = noteValue(r, oneBeat);
    if (!quarters) return std::nullopt;
    r.spaces();
    const bool equals = r.sign("=");
    if (!equals && !(oneBeat && r.word("at"))) return std::nullopt;
    r.spaces();
    const auto low = r.number();
    if (!low) return std::nullopt;
    BeatUnitTempo out;
    double stated = *low;
    Reader second = r;  // a range: "60-66", "60 to 66"
    second.spaces();
    if (second.sign("-") || second.sign("\xE2\x80\x93") || second.word("to")) {
        second.spaces();
        if (const auto high = second.number(); high && *low >= 20 && *low < *high && *high <= 2 * *low) {
            stated = (*low + *high) / 2;
            out.range = true;
            r = second;
        }
    }
    if (!unit(r, out.bpmWord) && (!equals || countsOtherThings(r))) return std::nullopt;
    out.quartersPerBeat = *quarters;
    out.bpm = stated * *quarters;
    out.end = r.at;
    return out;
}

}  // namespace mg::ai
