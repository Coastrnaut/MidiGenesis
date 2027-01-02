#pragma once
// MG-1645: the options of `midigenesis generate` that state a field of a composer brief (composer/brief.h). Contract:
// specs/1645-mg-1645-studio-song-cli-musician-create-part-2/contracts. The offline engines use --preset, --tempo, --meter,
// --duration, --instruments and --lyrics (MG-1613); --mood, --constraints, --layers and --tuning change no note and are said to.
// An item of --instruments is exactly one of the known words (a plural s is fine); a prompt keeps its looser rule.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/semantic.h"

namespace mg::cli {

struct BriefOptions {
    bool given = false;            // one of --duration, --mood, --instruments, --constraints, --layers, --tuning, --lyrics was given
    composer::SongBrief brief;     // every brief field that was given, checked by the rules of a brief
    std::vector<TrackRole> parts;  // the parts named by --instruments
    std::vector<std::string> unused;  // the options given that change no note ("--mood")
    int exitCode = 0;              // not 0: refused with `message`
    std::string message;
};

// `options` are the options of the command without "--". Nothing is read or checked unless `given` becomes true.
BriefOptions readBriefOptions(const std::map<std::string, std::string>& options);

// MG-1396, MG-1959: the genre a brief asks for, as a preset id when it names one (by id or name, any letter case). The
// file is a composer brief or a brief file with hints. nullopt: the brief states no genre. Used by `analyze --brief`
// and `mgl validate --brief`.
Result<std::optional<std::string>> briefGenre(const std::string& path);

// MG-1966: the genre (as briefGenre), key, tempo and metre a brief states, for `mgl validate --brief`. A brief file with
// hints gives hints.genre and hints.key; a composer brief gives its genre, tempo and meter fields and the first key its
// prompt states (ai::statedKeysInPrompt).
Result<mgl::BriefValues> briefValues(const std::string& path);
// MG-1978: the length in seconds a composer brief states (duration_seconds); nullopt for a brief without one and for a
// brief file with hints. Used by `mgl validate --brief`.
Result<std::optional<double>> briefDurationSeconds(const std::string& path);
// MG-2269: the chords a composer brief asks for (roman numerals, one for each bar from bar 1); empty for a brief without them
// and for a brief file with hints. Used by `mgl validate --brief`.
Result<std::vector<std::string>> briefProgression(const std::string& path);

}  // namespace mg::cli
