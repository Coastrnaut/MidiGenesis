#pragma once
// Song import through MGL (MG-1600). Contract: specs/1600-mg-1600-song-import-musician-create-cap-0220/contracts/import.md.
// An ABC tune or a JSON note list (mg.theory.notes/1) becomes an MGL plan of exact notes; the plan goes through the normal
// plan loader and compiler, and the song is what the compiler returns. Values the plan rejects are refused with the
// plan's own diagnostic, with the place in the input in front. Part of mg_core: no Qt, no I/O.
#include <optional>
#include <string_view>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

enum class ImportFormat { Abc, NoteList };

struct ImportResult {
    std::optional<Document> plan;        // plan and song are set together, iff no error diagnostics
    std::optional<Composition> song;     // compile(plan)
    std::vector<Diagnostic> diagnostics; // mgl.import.* and the diagnostics of the plan loader and compiler
    bool ok() const { return song.has_value(); }
};

ImportResult importSong(std::string_view text, ImportFormat format);

}  // namespace mg::mgl
