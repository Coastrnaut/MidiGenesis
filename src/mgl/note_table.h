#pragma once
// The neutral note table both import readers fill (MG-1600). It holds values as they were read; whether they are valid
// is decided later by the MGL plan loader and compiler. Private to src/mgl.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

// Most voices of one import; both readers refuse more.
inline constexpr std::size_t kMaxImportVoices = 64;

struct SourcePlace {
    std::string label;      // "line 5, column 3" or "/voices/0/notes/2"
    SourceLocation at;      // ABC only
};

struct TableNote {
    std::int64_t start = 0;   // ticks
    std::int64_t length = 0;  // ticks
    std::int64_t pitch = 0;   // MIDI
    std::optional<std::int64_t> velocity;
    SourcePlace place;
};

struct TableVoice {
    std::string name;
    std::optional<std::string> role;
    std::optional<std::int64_t> program, channel;
    std::vector<TableNote> notes;
    SourcePlace place;
};

struct NoteTable {
    std::string title;
    std::int64_t ppq = 480;
    std::int64_t meterNumerator = 4, meterDenominator = 4;
    std::optional<double> quartersPerMinute;
    std::optional<std::pair<std::string, std::string>> key;  // tonic name, scale name
    std::int64_t pickup = 0;  // ticks of a short first bar
    std::vector<TableVoice> voices;
    // MG-4064: where each header value stands, so a refusal of the plan's header checks names it. ABC: the M:, Q:, K:
    // field (ppqPlace stays empty, the ppq is chosen by the reader); note list: "/meter", "/tempo", "/key", "/ppq".
    SourcePlace meterPlace, tempoPlace, keyPlace, ppqPlace;
};

// Readers: false when an error was reported.
bool readNoteList(std::string_view text, NoteTable& table, DiagnosticSink& sink);
bool readAbc(std::string_view text, NoteTable& table, DiagnosticSink& sink);

}  // namespace mg::mgl
