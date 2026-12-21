#pragma once
// MG-3826: what an album slot can state about its song beside key, tempo and energy: brightness, metre, form template, length, album
// motif and its form. The rules for the values, and a report that compares each stated field with the song (pass, fail or not
// measured). A plan against a song, no judgement of quality. Contract: specs/3826-mg-3826-album-slot-fields/data-model.md.
// Part of mg_core: no Qt, no network, no file I/O.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::album {

// Brightness is the mean pitch of all pitched notes, each weighted by its length. A stand-in: notes have no sound colour.
// First default limits, not calibrated on songs.
inline constexpr double kDarkBelowPitch = 52.0;    // E3
inline constexpr double kBrightFromPitch = 62.0;  // D4

std::optional<double> meanPitch(const Composition& song);  // nullopt without a pitched note

// The values a track states. Errors: ws.album.slot_field, naming the track and the field.
Status checkSlotValues(const Track& t, const Bible& b);

struct SlotFieldResult {
    std::string field;           // as in the album file
    std::string outcome;         // pass | fail | not_measured
    std::string wanted, found;   // found is empty when not measured
    std::string reason;          // empty unless not measured
};
struct SlotTrackReport {
    std::string track;
    std::vector<SlotFieldResult> fields;  // the stated fields only
};
struct SlotReport {
    std::string outcome;                  // fail | not_measured | pass
    std::vector<SlotTrackReport> tracks;  // only tracks that state a field; empty = no field is stated in the album
};
// `scores` parallel to a.tracks (nullptr = no song version). Errors: ws.album.metrics (sizes), ws.album.bible (a motif that
// does not resolve).
Result<SlotReport> checkSlotFields(const Album& a, const std::vector<const Composition*>& scores);
Json slotReportToJson(const SlotReport& r);

}  // namespace mg::album
