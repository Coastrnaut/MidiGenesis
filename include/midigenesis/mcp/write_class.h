#pragma once
// MG-3577: what each MCP tool produces and what it can keep, two labels read from its declared side effect and name, and
// one check over a registry: no generate-class tool can keep the song or a file (engines work on copies and store
// candidates; only an approved change reaches the active take), and no host control (merge, promote, any project
// mutation) is admissible for an AI role's tool loop. Toolservice layer: no Qt, no sockets, no processes.
// Contract: specs/3577-mg-3577-generate-tools-stage-proposals/contracts/write-class.md.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/mcp/tool_registry.h"

namespace mg::mcp {

enum class Produces { Evidence, DryRun, MusicalMaterial, StoredCandidate, HostAction, OutputFile };
enum class Keeps { Nothing, CandidateOnly, SongWithApproval, File };
const char* producesName(Produces p);  // evidence | dry_run | musical_material | stored_candidate | host_action | output_file
const char* keepsName(Keeps k);        // nothing | candidate_only | song_with_approval | file

struct WriteClass {
    std::string name;
    Produces produces = Produces::Evidence;
    Keeps keeps = Keeps::Nothing;
    bool generateClass = false;
    bool hostControl = false;
};

// The generate-class tools of the STEER inventory (generate on copies, preview ideas, candidate storage), named apply
// tools included, sorted by name.
const std::vector<std::string>& generateClassTools();
bool isGenerateClass(std::string_view name);
// Tools that change the song or the project for the person: song.merge and song.promote (MG-3579 F1 narrowed the list;
// writeClassOf also counts every tool declared as a project mutation). Session tools, candidate housekeeping and exports
// are not host controls.
bool isHostControl(std::string_view name);

WriteClass writeClassOf(const ToolSpec& spec);

struct WriteClassReport {
    std::vector<std::string> generateThatKeepSong;  // generate-class tools that keep the song or a file
    std::vector<std::string> hostAdmissible;        // host controls the AI role admission rule would admit
    std::vector<std::string> missing;               // listed generate-class tools not registered (reported only)
    bool ok() const { return generateThatKeepSong.empty() && hostAdmissible.empty(); }
};

WriteClassReport checkWriteClasses(const ToolRegistry& registry);
// One line per finding: "generate tool can change the song: <name>", "host control open to AI roles: <name>",
// "not registered: <name>"; "write classes: ok" when there is nothing to report.
std::string writeClassReportText(const WriteClassReport& r);

}  // namespace mg::mcp
