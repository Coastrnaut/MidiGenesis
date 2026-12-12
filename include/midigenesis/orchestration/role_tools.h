#pragma once
// Per-role MCP tool sets (MG-361, owner amendment 2026-12-01; v2 by MG-611, owner amendment 2026-12-02). Contracts:
// specs/361-mg-361-role-context/contracts/role-context.md and specs/611-mg-611-role-tool-sets-and-tool-use-prompting/
// contracts/role-tool-use.md.
// A versioned data table naming, for each of the 20 role profiles, the small curated set of MidiGenesis musical tools
// (read, analyze, propose) that a Claude or local Qwen provider may be offered through the strict client tool loop -
// never the whole registry (definitions are sent and billed on every request and long lists lower selection accuracy:
// sources S580, S581, S584, S586). MG-611 groups the roles by kind: planning and generation roles get the generation
// or arrangement tools of their domain plus a propose tool (a staged proposal for the person's approval), analysis
// roles get measurement tools and never propose, offline roles get nothing; every provider role gets the draft check
// (song.check_draft) and at least one read tool. Entries come from two sources: the MCP registry (validated against it
// by include/midigenesis/mcp/role_tools.h) and the core song tools (orchestration/song_tools.h). Entries are offered in
// one of two bindings: the workspace binding (an MCP song workspace, mcp::buildRoleClientTools) and the session binding
// (a composer session snapshot, orchestration/role_tool_session.h). Part of mg_core: data only.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::orch {

inline constexpr int kRoleToolSetVersion = 2;  // MG-611: kinds, song tools, bindings
inline constexpr std::size_t kMaxRoleTools = 16;
inline constexpr const char* kRoleToolsSchema = "mg.role.tools/1";
inline constexpr const char* kDraftCheckTool = "song.check_draft";
inline constexpr const char* kSessionProposeTool = "song.propose_change";

enum class ToolClass { Read, Analyze, Propose };
std::string_view toolClassName(ToolClass c);  // read | analyze | propose
std::optional<ToolClass> toolClassFromName(std::string_view name);

// MG-611: what a role is for.
enum class RoleToolKind { Planning, Generation, Analysis, Offline };
std::string_view roleToolKindName(RoleToolKind k);  // planning | generation | analysis | offline
// Kind of a built-in role; nullopt for an unknown role.
std::optional<RoleToolKind> roleToolKind(std::string_view role);

enum class ToolSource { Registry, Song };
std::string_view toolSourceName(ToolSource s);  // registry | song
enum class ToolAvailability { Both, WorkspaceOnly, SessionOnly };
std::string_view toolAvailabilityName(ToolAvailability a);  // both | workspace | session
enum class ToolBinding { Workspace, Session };
bool availableIn(ToolAvailability a, ToolBinding b);

struct RoleToolEntry {
    std::string tool;                   // MCP-style name, e.g. "song.notes", "melody.motif"
    ToolClass cls = ToolClass::Read;    // declared class (checked against the registry or the song tool spec)
    std::vector<std::string> optional;  // registry tools: optional input parameters offered to the model
    ToolSource source = ToolSource::Registry;
    ToolAvailability availability = ToolAvailability::Both;
};

struct RoleToolSet {
    std::string role;
    std::vector<RoleToolEntry> tools;  // at most kMaxRoleTools
};

// MG-1227: the content scope of a tool-using role task. LiteralNotes (default) offers the role's whole set as before;
// StatisticsOnly offers only the tools on the kStatisticsOnlyTools list, without the optional parameters of the song tools,
// where the tool list is built (session and workspace binding). A tool added later is therefore withheld until someone
// has checked it and put it on the list. A model call
// to a tool that was not offered is refused by the strict tool loop (tool.unknown). The tools that stay never let a model
// work out a note by asking again with other input: the draft check and the propose tool look at a copy of the song
// without its notes (song_tools.h), and version reasons and content hashes are left out (mcp/role_tools.h). Contract:
// specs/1227-mg-1227-statistics-only-content-scope-for-remote-role-tools/contracts/content-scope.md.
enum class ContentScope { LiteralNotes, StatisticsOnly };
std::string_view contentScopeName(ContentScope s);  // literal_notes | statistics_only
// Accepts the names above and the CLI spellings literal-notes | statistics-only; nullopt otherwise.
std::optional<ContentScope> contentScopeFromName(std::string_view name);
// song.notes: the note events. song.plan: the MGL text, whose PATCH statements carry pitch, position, length and velocity
// and whose themes name pitches. song.motifs: a theme's scale degrees and durations, i.e. its melody.
inline constexpr const char* kNoteEventTools[] = {"song.notes", "song.plan", "song.motifs"};
bool isNoteEventTool(std::string_view tool);
// song.propose takes the complete changed score, which a model without the notes cannot write; its answer would also
// confirm a guessed score by its content hash.
inline constexpr const char* kFullScoreTools[] = {"song.propose"};
// The tools checked for statistics_only. The song.* ones give statistics, or look at the song without its notes. The others
// never see the song: they compute from their input or read a catalogue.
inline constexpr const char* kStatisticsOnlyTools[] = {
    "song.summary", "song.sections", "song.harmony", "song.metrics", "song.check_draft", "song.propose_change", "song.read", "song.history",
    "arrangement.sections", "arrangement.templates", "arrangement.transition", "engines.search", "generator.arpeggio", "generator.bass",
    "generator.chords", "generator.describe", "generator.drums", "generator.melody", "guide.read", "harmony.cadence", "harmony.modulation",
    "harmony.progression", "harmony.substitute", "harmony.voicing", "melody.constrained", "melody.counterpoint", "melody.motif",
    "melody.phrase", "melody.vary", "metrics.catalog", "mgl.format", "mgl.validate", "rhythm.accent", "rhythm.drums", "rhythm.fill",
    "rhythm.groove", "rhythm.polyrhythm"};
// True when statistics_only leaves the tool out: every name that is not on kStatisticsOnlyTools, known or not.
bool isWithheldTool(std::string_view tool);
// The role's tools that statistics_only leaves out in one binding (table order), so a screen can name them.
std::vector<std::string> withheldToolNames(std::string_view role, ToolBinding binding);
// The entry as offered under `scope`: nullopt when the tool is withheld; otherwise the entry with withheld optional
// parameters removed (LiteralNotes: the entry unchanged).
std::optional<RoleToolEntry> entryUnderScope(const RoleToolEntry& e, ContentScope scope);

// The tools of `sets` that are not on exactly one of the three lists above: nobody has decided about them. Must be empty.
std::vector<std::string> unclassifiedTools(const std::vector<RoleToolSet>& sets);

// The 20 sets in role-profile order.
const std::vector<RoleToolSet>& roleToolSets();
const RoleToolSet* roleToolSet(std::string_view role);  // null for an unknown role
std::vector<std::string> roleToolNames(std::string_view role);  // MCP names, table order; empty for unknown roles
// The entries of a role offered in one binding (table order).
std::vector<RoleToolEntry> roleToolEntries(std::string_view role, ToolBinding binding);
// Core rules (no registry): every built-in role exactly once and no unknown role, at most 16 tools, unique names per
// role, empty sets for roles that never consult a provider, propose entries exactly for planning and generation roles
// (which propose changes), every provider role has the draft check and a read tool, song entries name an existing song
// tool with its class. One message per problem; empty = valid.
std::vector<std::string> roleToolSetProblems(const std::vector<RoleToolSet>& sets);
// {"schema":"mg.role.tools/1","version":2,"roles":[{"role","kind","tools":[{"tool","class","source","availability",
// "optional":[...]}]}]}
Json roleToolSetsToJson();

}  // namespace mg::orch
