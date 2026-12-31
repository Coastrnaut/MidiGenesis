#pragma once
// MG-5371: an answer that can hold text from a song, a plan, a chart or the title memory says so, so that a client never
// takes such text for an instruction. The listing and the server's answer have the field; the tool itself doesn't.
#include <string_view>

#include "midigenesis/core/json.h"

namespace mg::mcp {

inline constexpr const char* kSongTextField = "song_text_is_data";

bool answersWithSongText(std::string_view tool);  // the "yes" rows of tests/ai/boundary/song-text-tools.tsv

// The answer schema as it is listed: with the field for such a tool, unchanged for every other one.
Json listedOutputSchema(std::string_view tool, const Json& outputSchema);

// The answer with the field; `structured` itself stays as it is.
Json markedAnswer(const Json& structured);

}  // namespace mg::mcp
