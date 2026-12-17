#pragma once
// MG-3663 (owner decision 200, parity gap G-1): per-song listening notes, rendered only from the MG-3659 record
// (record.json and events.jsonl) as notes.txt (mg.factory.notes/1). Qt-free and deterministic: no clock reads.
// "Listening: not listened to yet." until a person's `listen` event exists; tool-written text never carries a
// quality phrase. Contract: specs/3663-mg-3663-factory-notes/contracts/notes.md and data-model.md.
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"

namespace mg::factory {

inline constexpr const char* kNotesFile = "notes.txt";
inline constexpr const char* kNotesSchema = "mg.factory.notes/1";

// The notes text, or factory.notes_record / factory.notes_state / factory.notes_quality.
Result<std::string> renderNotes(const std::string& dir);
// Renders and writes DIR/notes.txt atomically; returns its sha256.
Result<std::string> writeNotes(const std::string& dir);
// Regenerates and compares with DIR/notes.txt: factory.notes_missing or factory.notes_stale, or the render errors.
Status checkNotes(const std::string& dir);
// The first quality phrase in the text (case-insensitive, whole words), or "" when none.
std::string qualityPhrase(std::string_view text);

}  // namespace mg::factory
