#pragma once
// MG-1412: the bar numbers and durations that are valid at a place of an MGL plan text, for the editor's completion.
// Works on incomplete text: it reads the tokens, not a parsed plan. Part of mg_core: no Qt, no I/O, deterministic.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mg::mgl {

struct PlanValues {
    bool bars = false;               // bar numbers, else durations
    std::size_t from = 0;            // byte offset where the word before the caret starts ("1/8." is one word)
    std::vector<std::string> items;  // bars ascending; durations from long to short (1/2. before 1/1t)
};

// nullopt when neither a bar number nor a duration belongs at `offset`.
//  - After BAR, BARS and `BARS a..`: in a SECTION block and in a track's IN block the bars of that section, in a PATCH its
//    region, in a HARMONY block its bars, at the top level the song's bars. A bar that already has a level (SECTION), a
//    MODULATE (HARMONY), a METER or a TEMPO is left out.
//  - After REST, RHYTHM, PICKUP and LENGTH: plain, dotted and triplet values from 1/1 to 1/32 that are whole ticks at the
//    plan's PPQ; a pickup is shorter than its bar and no triplet; a LENGTH ends inside the patch region or section.
std::optional<PlanValues> planValuesAt(std::string_view text, std::size_t offset);

}  // namespace mg::mgl
