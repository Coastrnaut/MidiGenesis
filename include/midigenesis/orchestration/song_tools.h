#pragma once
// Song tools (MG-611). Contract: specs/611-mg-611-role-tool-sets-and-tool-use-prompting/contracts/role-tool-use.md.
// Qt-free strict client tools a role's model uses on the version it works on (an immutable composer-session snapshot,
// or the head of an MCP song workspace): read views (summary, sections, notes, harmony, motifs, plan), symbolic
// measurement (metrics of one family), the draft check (the same MGL dry run and lock check the session review applies,
// or the role's answer schema) and, in a composer session only, the propose tool that hands a checked change to the
// session as a proposal for the person's approval. MG-3601 (design v2): chart.read (a chart song's section as chart
// text with a per-lane readback) and lane.info (each lane's code, kind, voices and used range). Every schema is strict (all properties required, no additional
// properties). Nothing here changes a song, opens a file or contacts a network. Errors are tool error results with
// orch.songtool.* codes, never exceptions. Part of mg_core.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/footprint.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr std::size_t kSongToolMaxNotes = 200;
inline constexpr std::size_t kSongToolMaxIssues = 20;
inline constexpr std::size_t kSongToolMaxPlanBytes = 12000;
inline constexpr std::size_t kSongToolMaxChartBytes = 24000;  // MG-3601: chart.read excerpt limit

struct SongToolSpec {
    std::string name;  // MCP-style name, e.g. "song.notes"; provider name replaces '.' by '_'
    ToolClass cls = ToolClass::Read;
    ToolAvailability availability = ToolAvailability::Both;
    std::string description;
    Json inputSchema;  // strict
};
const std::vector<SongToolSpec>& songToolSpecs();
const SongToolSpec* findSongTool(std::string_view name);
// "song.notes" -> "song_notes"
std::string songToolProviderName(std::string_view name);

// A checked change handed to the propose sink: the request (author = role, base = the snapshot) and its footprint.
struct ProposedChange {
    ChangeRequest request;
    std::string reason;
    Footprint footprint;
};
// Returns the receipt shown to the model, or an error (shown as an error result).
using ProposalSink = std::function<Result<Json>(const ProposedChange&)>;

struct SongToolTarget {
    SnapshotPtr snapshot;              // the version the role works on (required)
    std::string role;                  // author of proposed changes
    std::optional<Json> answerSchema;  // the role's answer schema for check_draft kind "answer"
    ProposalSink propose;              // null: song.propose_change refuses (not offered in that binding)
    // MG-1227: StatisticsOnly refuses the note tools and checks drafts and proposals on songWithoutNotes(), so no answer
    // depends on a note of the song.
    ContentScope scope = ContentScope::LiteralNotes;
    // MG-4315: true when the provider withholds track names. A track whose name a text would change (line break, tab, letters that
    // are not UTF-8, over 64 bytes) or that has one or two letters is then named by its alias ("lead 1") in every answer.
    bool namesWithheld = false;
};

// MG-4315: the names under which the song tools speak of the tracks, as SentTrackNames gives them, or the alias (see namesWithheld).
class ToolTrackNames {
public:
    ToolTrackNames(const Composition& song, bool withheld);
    const std::string& at(std::size_t track) const { return shown_.at(track); }
    bool sameAsSong() const { return own_ == shown_; }
    // The shown names of the tracks with this name in the song, each once; `songName` itself when there is none.
    std::vector<std::string> shownFor(const std::string& songName) const;
    void show(std::string& songName) const { songName = shownFor(songName).front(); }
    // The song's own name when `name` is a shown name or an alias of exactly one track whose name is its own; else unchanged.
    void restore(std::string& name) const;

private:
    std::vector<std::string> own_, shown_, sent_, alias_;
};
// MG-4315: a change's footprint as an answer to the model says it: at most 40 entries, one line each, tracks by their shown names.
Json footprintForModel(const Footprint& f, const ToolTrackNames& names);

// MG-1227: the song with every note removed, for checks whose answer must not depend on the notes: tracks keep their
// name, instrument and lock but have no notes or controller events; themes become one neutral placeholder each; phrase
// transforms, motif contents and PATCH statements are gone. Sections, chords, tempo, meter and their locks stay.
mgl::Project songWithoutNotes(const mgl::Project& song);

// MG-3601: MG-3551's rule for MG Chart text shown to a model. A chart may come from someone else's file, so its
// free text is treated like the names of a song: comments and comment-only lines (the builder's cut: //, ; and "# ")
// and code fences are dropped, each remaining line is one plain line with secrets and personal terms redacted, and the
// SONG title line is cut like a name. The music (every PAT, SECTION, note and control statement) stays.
std::string plainChartText(std::string_view text);
// A chart name (section, pattern, lane name) as a request carries it: one plain line, redacted, at most 200 bytes.
std::string plainChartName(std::string_view name);

// Runs one song tool on validated input (strict schema already enforced by the tool loop; handlers re-check ranges).
ai::ToolOutcome runSongTool(std::string_view name, const Json& input, const SongToolTarget& target);
// The strict client tool of a spec bound to `target` (captured by value).
ai::ClientTool songClientTool(const SongToolSpec& spec, SongToolTarget target);

// Parses a draft change as the propose tool and the check do: kind "transaction" (an MGL patch object; mgl_patch and
// base_revision are filled in) or "plan" (a complete MGL plan text). Errors: orch.songtool.change.
Result<ChangeRequest> parseDraftChange(const Snapshot& base, const std::string& role, std::string_view kind, const std::string& text);

}  // namespace mg::orch
