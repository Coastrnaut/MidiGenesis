// MG-3577: tool write classes and the write-rule check (see write_class.h).
#include "midigenesis/mcp/write_class.h"

#include <algorithm>

#include "midigenesis/mcp/role_tools.h"

namespace mg::mcp {
namespace {

bool startsWith(std::string_view s, std::string_view prefix) { return s.substr(0, prefix.size()) == prefix; }
bool endsWith(std::string_view s, std::string_view suffix) {
    return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}

}  // namespace

const char* producesName(Produces p) {
    switch (p) {
        case Produces::Evidence: return "evidence";
        case Produces::DryRun: return "dry_run";
        case Produces::MusicalMaterial: return "musical_material";
        case Produces::StoredCandidate: return "stored_candidate";
        case Produces::HostAction: return "host_action";
        case Produces::OutputFile: return "output_file";
    }
    return "evidence";
}

const char* keepsName(Keeps k) {
    switch (k) {
        case Keeps::Nothing: return "nothing";
        case Keeps::CandidateOnly: return "candidate_only";
        case Keeps::SongWithApproval: return "song_with_approval";
        case Keeps::File: return "file";
    }
    return "nothing";
}

const std::vector<std::string>& generateClassTools() {
    static const std::vector<std::string> names = [] {
        std::vector<std::string> v = {
            "arrangement.apply", "arrangement.orchestrate", "arrangement.sections", "arrangement.transition",
            "candidate.create", "edit.apply", "evolve.mutate", "evolve.recombine", "evolve.refine", "evolve.refine_keep",
            "evolve.search", "generator.apply", "generator.arpeggio", "generator.bass", "generator.chords",
            "generator.drums", "generator.melody", "generator.run", "harmony.apply", "harmony.cadence",
            "harmony.modulation", "harmony.progression", "harmony.substitute", "harmony.voicing", "melody.apply_motif",
            "melody.constrained", "melody.counterpoint", "melody.harmonize", "melody.motif", "melody.phrase", "melody.vary",
            "mgl.compile_candidate", "mgl.registers", "rhythm.accent", "rhythm.apply", "rhythm.drums", "rhythm.fill",
            "rhythm.groove", "rhythm.polyrhythm", "song.compose_draft", "song.propose"};
        std::sort(v.begin(), v.end());
        return v;
    }();
    return names;
}

bool isGenerateClass(std::string_view name) {
    const auto& v = generateClassTools();
    return std::binary_search(v.begin(), v.end(), name, [](const auto& a, const auto& b) { return std::string_view(a) < std::string_view(b); });
}

// MG-3579 (second read F1): only tools that change the song or the project are host controls. Session and reading tools
// (workspace.*), candidate housekeeping (edit.undo, candidate.discard) and exports (granted separately) stay open.
bool isHostControl(std::string_view name) { return name == "song.merge" || name == "song.promote"; }

WriteClass writeClassOf(const ToolSpec& spec) {
    WriteClass w;
    w.name = spec.name;
    w.generateClass = isGenerateClass(spec.name);
    w.hostControl = isHostControl(spec.name) || spec.sideEffect == SideEffect::ProjectMutation;
    switch (spec.sideEffect) {
        case SideEffect::ReadOnly:
            w.keeps = Keeps::Nothing;
            if (w.generateClass) w.produces = Produces::MusicalMaterial;
            else if (endsWith(spec.name, ".preview") || endsWith(spec.name, ".compare") || startsWith(spec.name, "evaluate."))
                w.produces = Produces::DryRun;
            else w.produces = Produces::Evidence;
            break;
        case SideEffect::CandidateWrite:
            w.keeps = Keeps::CandidateOnly;
            w.produces = w.generateClass ? Produces::StoredCandidate : Produces::MusicalMaterial;
            break;
        case SideEffect::ProjectMutation:
            w.keeps = Keeps::SongWithApproval;
            w.produces = Produces::HostAction;
            break;
        case SideEffect::Export:
            w.keeps = Keeps::File;
            w.produces = Produces::OutputFile;
            break;
    }
    return w;
}

WriteClassReport checkWriteClasses(const ToolRegistry& registry) {
    WriteClassReport r;
    for (const ToolSpec* spec : registry.tools()) {  // sorted by name
        const WriteClass w = writeClassOf(*spec);
        if (w.generateClass && w.keeps != Keeps::Nothing && w.keeps != Keeps::CandidateOnly) r.generateThatKeepSong.push_back(w.name);
        if (w.hostControl && classifyTool(*spec) != ToolAdmission::Inadmissible) r.hostAdmissible.push_back(w.name);
    }
    for (const auto& name : generateClassTools())
        if (!registry.find(name)) r.missing.push_back(name);
    return r;
}

std::string writeClassReportText(const WriteClassReport& r) {
    std::string out;
    for (const auto& n : r.generateThatKeepSong) out += "generate tool can change the song: " + n + "\n";
    for (const auto& n : r.hostAdmissible) out += "host control open to AI roles: " + n + "\n";
    for (const auto& n : r.missing) out += "not registered: " + n + "\n";
    return out.empty() ? std::string("write classes: ok\n") : out;
}

}  // namespace mg::mcp
