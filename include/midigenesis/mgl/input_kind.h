// MG-2238 (specs/2238-mg-2238-mgl-plan-and-diagnostics-musician-create-part-1-of-2-continu): what a song input is, by its
// content, so a plan that a person gives where a song is read gets a plain refusal instead of a parse error of another
// format. Qt-free.
#pragma once

#include <string>
#include <string_view>

namespace mg::mgl {

enum class InputKind { Midi, SongText, MglText, MglJson, Unknown };

// In this order: "MThd" at the start -> Midi; after a UTF-8 BOM, blank lines and // comments, an "MGL <n>" header line
// whose text parses to a document -> MglText; JSON that loads as an MGL document (after migration) -> MglJson; a .txt
// path -> SongText; else Unknown.
InputKind classifyInput(std::string_view bytes, std::string_view path);
// The same for a file (read up to 8 MiB; Unknown when it cannot be read, so the caller's own error stays).
InputKind classifyFile(const std::string& path);
const char* inputKindName(InputKind k);  // midi | song_text | mgl_text | mgl_json | unknown

// The refusal for a plan given where a song is read.
inline constexpr const char* kInputMglPlanCode = "input.mgl_plan";
inline constexpr const char* kInputMglPlanMessage = "this is an MGL plan; compile it first: midigenesis mgl compile";

}  // namespace mg::mgl
