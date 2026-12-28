#pragma once
// MG-3321 (DRAFT-03e): instrument names in a prompt, the part each is for, and whether the composed song plays it.
// Contract: specs/3321-mg-3321-full-review-group-draft-03e/contracts/instrument-lines.md. Qt-free, no provider.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::ai {

struct InstrumentRequest {
    std::string word;        // as written ("Choir", "french horn")
    std::size_t offset = 0;  // byte position in the prompt
    TrackRole role = TrackRole::Other;  // the part: the next part word, else the name's own part
    std::string instrument;  // catalogue name ("choir", "french_horn"); empty when the name has no catalogued program
    std::string takenBy;     // catalogue name or word of an earlier request for the same part (this one is not applied)
};

// Names of the catalogue (theory::instruments() written with spaces, except names that are already part words of the
// prompt reader: strings, flute, trumpet, ...) and known names without a catalogued program (sitar, banjo, harp, organ,
// accordion, saxophone, sax, oboe, bassoon, marimba, xylophone, ukulele, harmonica, mandolin, tuba, trombone, bagpipes).
// Whole words, any case, one request per name, at most 8, in prompt order. A name followed by a space or hyphen and a
// part word (chords, bass, lead, pad, strings, piano, keys, guitar, brass, arp, arpeggio, drum, percussion, flute,
// woodwind, trumpet, horn) is for that part; otherwise for its own part.
std::vector<InstrumentRequest> instrumentRequestsInPrompt(const std::string& prompt);

// MG-4134 (reading 3, contracts/reading3.md §3 of specs/4134-mg-4134-brief-text-read-right): the refusal directly before the
// word at `at` of the lower-cased text ("without", "no", "minus", "except", with "a", "an", "the" or "any" allowed between)
// as written, or "". Only blanks (one line break at most) or one hyphen may stand between the words, so "no, drums up front"
// refuses nothing.
std::string refusalBefore(const std::string& lowered, std::size_t at);
// The words after the refusal of such a phrase: "without an electric bass" gives "electric bass".
std::string refusedPart(const std::string& phrase);

struct RefusedInstrument {
    std::string phrase;               // "without electric bass", lower case
    std::size_t from = 0, to = 0;     // the bytes of the name (with a part word right after it) in the prompt
    bool askedElsewhere = false;      // the same name is also asked for ("no violin at first, violin later")
};
// As above, but a refused name is no request: it goes to `refused` instead.
std::vector<InstrumentRequest> instrumentRequestsInPrompt(const std::string& prompt, std::vector<RefusedInstrument>& refused);

struct InstrumentEntry {
    InstrumentRequest request;
    int programWanted = -1;  // 0-based GM program of the catalogue instrument; -1 when uncatalogued
    int programUsed = -1;    // program of the first track of the part in the song; -1 when the song has none
    bool realised = false;
    std::string reason;      // empty when realised
};
// One entry per request, from the notes' tracks (never from the plan label).
std::vector<InstrumentEntry> instrumentReport(const std::vector<InstrumentRequest>& requests, const Composition& song);
// "prompt instrument: choir for chords: realised (program 53 Choir Aahs)" or
// "prompt instrument: sitar for lead: fallback to program 82 Lead 2 (sawtooth): no catalogued program for "sitar"" or
// "prompt instrument: harp for guitar: fallback, no guitar track in the song".
std::string instrumentEntryLine(const InstrumentEntry& e);

}  // namespace mg::ai
