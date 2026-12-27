#pragma once
// MG-3449 / MG-4036: the material a request carries (see send_rights.h). Its own header so that the provider request
// (provider.h) can carry it without including the rule. Qt-free.
#include <string>

namespace mg::ai::sendrights {

// origin "" = the person's own (or no song); else the song's import source (smf-import, song-text-import, any other `source`
// value, or "unknown" when it cannot be read: an unknown origin is imported material too). songKey names the song: "song:<workspace id>"
// when the way holds the song workspace, else "score:<scoreHash>" (MG-4036).
// importMark names the import itself: made fresh by every import in the studio window and kept in that process's
// memory only (ImportMarks, send_rights.h), never in the song, a request, an export or a file. A confirmation covers
// only the same import, so a second import into the same workspace asks again, while edits of the imported song keep
// the mark. With no mark the import cannot be told apart, and a confirmation then covers only the exact score it was
// given for.
struct Material {
    std::string origin;
    std::string scoreHash;
    std::string songKey;
    std::string importMark;
    bool imported() const { return !origin.empty(); }
};

}  // namespace mg::ai::sendrights
