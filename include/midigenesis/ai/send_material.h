#pragma once
// MG-3449 / MG-4036: the material a request carries (see send_rights.h). Its own header so that the provider request
// (provider.h) can carry it without including the rule. Qt-free.
#include <string>

namespace mg::ai::sendrights {

// origin "" = the person's own (or no song); else the song's import source (smf-import, song-text-import, or any other
// non-empty `source` value: an unknown origin is imported material too). songKey names the song: "song:<workspace id>"
// when the way holds the song workspace, else "score:<scoreHash>" (MG-4036).
struct Material {
    std::string origin;
    std::string scoreHash;
    std::string songKey;
    bool imported() const { return !origin.empty(); }
};

}  // namespace mg::ai::sendrights
