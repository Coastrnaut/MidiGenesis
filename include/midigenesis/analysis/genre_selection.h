#pragma once
// MG-3688 (owner decision 221): the weight profile, judge profile and kit keymap chosen from a song's genre. One pinned
// table, resources/factory/genre-selection.json (manifest id factory.genre.selection, mg.genre_selection/1, embedded in
// mg_core), read by the product and by accept.py. A genre without a pinned keymap is refused, never scored with another
// genre's map. Qt-free, network-free. Spec: specs/3688-mg-3688-genre-profile-keymap-selection/.
#include <string>
#include <string_view>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kGenreTableId = "factory.genre.selection";
inline constexpr const char* kGenreTableSchema = "mg.genre_selection/1";

// The selection record {genre, table_version, dialect, weights, weights_version, judge_profile, keymap, keymap_sha256};
// keymap_sha256 is the key map's fingerprint (analysis::sound::Keymap::sha256), as sound records name it.
// Errors: genre.unknown (no such genre; the message lists the known ones), genre.no_keymap ("genre G has no pinned kit
// keymap"), genre.table (the table is missing or malformed, names a keymap the build does not carry, or its
// weights_version disagrees with the product's profile version).
Result<Json> genreSelection(std::string_view genre);
// The keymap text (CR removed) of a selection record, for analysis::sound::readKeymap.
std::string selectionKeymapText(const Json& selection);

}  // namespace mg::analysis
