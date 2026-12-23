#pragma once
// MG-3031 (provenance audit: take history): a read-only list of a factory song folder's attempts (the attempt-N folders
// that `factory post` writes), in order, each with exactly one of a take link (attempt-N/song.mid and its sha256, equal
// to the post record's outputs.midi) or one no-output reason. It reads the attempt folders only; the song's event log is
// checked by `factory state`. Nothing is written. Qt-free. Spec: specs/3031-mg-3031-cap-provenance-audit-take-history-eng/.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch::factory {

inline constexpr const char* kTakesSchema = "mg.factory.takes/1";

// No-output reasons. Not clean: missing, differs, unreadable.
inline constexpr const char* kTakeNotPosted = "factory.take.not_posted";    // the attempt folder has no post.json
inline constexpr const char* kTakeNotBuilt = "factory.take.not_built";      // post.json: built false (details: its reasons)
inline constexpr const char* kTakeMissing = "factory.take.missing";         // built, but song.mid is absent
inline constexpr const char* kTakeDiffers = "factory.take.differs";         // song.mid bytes differ from outputs.midi
inline constexpr const char* kTakeUnreadable = "factory.take.unreadable";   // post.json cannot be read as a record

struct TakeEntry {
    int attempt = 0;
    std::string kind, state;             // from post.json; empty when not posted
    std::optional<std::string> path;     // the take, relative to the song folder (with sha256)
    std::optional<std::string> sha256;
    std::optional<std::string> reason;   // exactly one of path / reason is set
    std::vector<std::string> details;    // not_built: the post reasons; a held take: its held reasons
};

struct TakeHistory {
    std::vector<TakeEntry> attempts;
    bool clean = true;
    // {schema, song, clean, scope, attempts: [{attempt, kind, state, take {path, sha256} | null, reason | null, details}]}
    Json toJson(const std::string& song) const;
};

// Errors: factory.io (the path is not a folder).
Result<TakeHistory> takeHistory(const std::string& songDir);

}  // namespace mg::orch::factory
