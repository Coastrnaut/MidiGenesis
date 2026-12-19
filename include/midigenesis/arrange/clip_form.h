#pragma once
// MG-1609 idea clips into a song form (contract: specs/1609-mg-1609-song-workspace-musician-create-part-1-of-2-part-2/
// contracts/clip-form.md). An idea clip is a bar range of a version the person kept in the song workspace (revision id,
// named version or branch head). A form is an ordered list of slots, each naming a clip and a section type: slot i
// becomes one named section ("Verse 1", "Chorus 2", or the slot's own name) right after slot i-1, holding the clip's
// notes and chords moved there. The song keeps the branch head's tempo, key, metre and track settings; its notes, chords
// and sections are replaced. The form is reported as letters by first use of each clip (e.g. "ABABCB") and the result
// is stored as one version by the person, prepared against the head the person saw. Refusals store nothing.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::arrange {

inline constexpr std::size_t kMaxClipIdBytes = 64;
inline constexpr int kMaxClipBars = 64;
inline constexpr std::size_t kMaxFormSlots = 64;
inline constexpr int kMaxFormBars = 1024;
inline constexpr std::size_t kMaxSectionTypeBytes = 32;
inline constexpr std::size_t kMaxSectionNameBytes = 64;

struct IdeaClip {
    std::string id;       // 1..64 bytes, unique
    std::string version;  // "rev_..." id, a named version or a branch (name or id)
    int startBar = 0;     // 0-based
    int bars = 1;         // 1..64
};

struct ClipSource {
    std::string id;
    Composition song;  // verified content of the clip's version
    int startBar = 0;
    int bars = 1;
};

struct FormSlot {
    std::string clip;  // an IdeaClip id
    std::string type;  // section type, 1..32 bytes (e.g. verse, chorus, bridge)
    std::string name;  // optional section name (<= 64 bytes); empty = "<Type> <n>"
};

struct ClipArrangement {
    Composition song;               // the arranged song
    std::string form;               // one letter per slot, by first use of each clip
    std::size_t shortened = 0;      // notes and chords cut at a clip end
    std::vector<std::string> clips; // distinct clip ids in order of first use (letter A, B, ...)
};

// Reads every clip's version; writes nothing. Errors: arrange.clip_unknown (empty or repeated id, unknown version),
// arrange.clip_range (startBar < 0, bars outside 1..64, or past the version's last bar), ws.blob.*, ws.envelope.*.
Result<std::vector<ClipSource>> resolveClips(ws::WorkspaceService& service, const std::vector<IdeaClip>& clips);

// Pure. Errors: arrange.form_empty, arrange.form_limit (> 64 slots, > 1,024 bars, type or name too long or type empty),
// arrange.clip_unknown (a slot names no clip), arrange.clip_meter (the head changes metre, or a clip bar's metre or
// resolution differs from the head's).
Result<ClipArrangement> arrangeClips(const Composition& head, const std::vector<ClipSource>& clips, const std::vector<FormSlot>& form);

// One manual_edit version by the person, prepared against `baseToken`, reason "arrange clips: form <letters>".
// Errors: ws.bridge.*, ws.service.* (stale, locked, read_only, ...), ws.envelope.*; nothing is stored on an error.
Result<ws::CommitResult> storeClipArrangement(ws::DocumentBridge& bridge, std::string_view baseToken, const ClipArrangement& a);

}  // namespace mg::arrange
