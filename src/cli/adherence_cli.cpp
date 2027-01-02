// midigenesis adherence (research mismatch item 11a, MG-084/MG-271 product route): checks a MIDI file or project
// against a brief (JSON midigenesis.brief/1 or an MGL plan) with the MG-084 prompt adherence and the MG-271 structure
// adherence, and prints one JSON document (midigenesis.adherence/1). Read-only and offline: a prompt text is compiled
// by the deterministic prompt compiler; nothing contacts a model.
// MG-1055: --findings adds "findings" (midigenesis.findings/1: the MG-1054 brief checks, then the inspector checks;
// hanging notes need the import report of a .mid input, else one not_estimable finding). Without it the output is
// unchanged.
// Exit codes: 0 ok (violations are reported in the JSON, not as a failure), 2 usage, 3 I/O, 4 parse, 5 validation.
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/shell/inspector.h"
#include "command_usage.h"

using namespace mg;

void writeAdherenceUsage(std::ostream& os) {
    os << "usage: midigenesis adherence FILE.mid|FILE.mgproj (--brief BRIEF.json|BRIEF.mgl | --prompt TEXT) [--findings]\n"
                 "  Compares the piece with the brief (MG-084 prompt items, MG-271 structure items) and prints\n"
                 "  midigenesis.adherence/1 JSON. Brief fields: docs/cli/README.md#adherence. Offline; never contacts a model.\n"
                 "  A brief's \"reading\" (2 to " << static_cast<int>(ai::kNewestRequestReading)
              << ") says how its prompt is read; without it the prompt is read as when the brief was stored (reading 1).\n"
                 "  --prompt TEXT is a text typed now and is read with the newest reading.\n"
                 "  --findings adds located findings (midigenesis.findings/1).\n";
}

namespace {

int adherenceUsage() {
    writeAdherenceUsage(std::cerr);
    return 2;
}

int adherenceFail(int code, const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    return code;
}

// `report` is set for a MIDI input (the import report), left empty for a project or a score.
Result<Composition> loadPiece(const std::string& path, std::optional<midi::ImportReport>& report) {
    if (path.size() > 7 && path.substr(path.size() - 7) == ".mgproj") return loadProject(path);
    if (exporter::isScorePath(path)) return exporter::loadScoreFile(path, std::cerr);  // MG-1603
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    auto smf = midi::readSmf(bytes.value());
    if (!smf) return smf.error();
    midi::ImportReport rep;
    auto c = midi::smfToComposition(smf.value(), rep);
    if (c) report = std::move(rep);
    return c;
}

}  // namespace

int runAdherenceCommand(int argc, char** argv) {
    std::string piece, briefPath, prompt;
    bool hasBrief = false, hasPrompt = false, findings = false;
    for (int i = 2; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--brief" && i + 1 < argc) {
            briefPath = argv[++i];
            hasBrief = true;
        } else if (s == "--findings") {
            if (findings) return adherenceUsage();  // repeated option
            findings = true;
        } else if (s == "--prompt" && i + 1 < argc) {
            prompt = argv[++i];
            hasPrompt = true;
        } else if (s.rfind("--", 0) == 0 || !piece.empty()) {
            return adherenceUsage();
        } else {
            piece = s;
        }
    }
    if (piece.empty() || hasBrief == hasPrompt) return adherenceUsage();
    Result<analysis::AdherenceBrief> brief = Error{};
    if (hasBrief) {
        auto text = readText(briefPath, analysis::kMaxBriefMglBytes + 1);
        if (!text) return adherenceFail(3, "cannot read the brief: " + text.error().message);
        brief = analysis::adherenceBriefFromText(text.value());
    } else {
        brief = analysis::adherenceBriefFromJson(analysis::typedBriefJson(prompt));  // MG-4254: a text typed now, the newest reading
    }
    if (!brief) return adherenceFail(brief.error().code == "adherence.brief.type" || brief.error().code == "adherence.brief.mgl" ? 4 : 5,
                                     "[" + brief.error().code + "] " + brief.error().message);
    std::optional<midi::ImportReport> report;
    auto c = loadPiece(piece, report);
    if (!c) return adherenceFail(c.error().code.rfind("io.", 0) == 0 ? 3 : 4, c.error().message);
    auto out = analysis::briefAdherenceJson(brief.value(), c.value());
    if (!out) return adherenceFail(5, "[" + out.error().code + "] " + out.error().message);
    if (findings) {
        std::vector<analysis::Finding> all = analysis::actualEventFindings(analysis::findingRequestFromBrief(brief.value()), c.value());
        for (auto& f : shell::inspectorFindings(c.value(), report ? &*report : nullptr)) all.push_back(std::move(f));
        out.value()["findings"] = analysis::findingsJson(all);
    }
    std::cout << out.value().dump(1) << "\n";
    return 0;
}
