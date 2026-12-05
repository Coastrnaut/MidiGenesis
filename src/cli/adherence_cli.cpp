// midigenesis adherence (research mismatch item 11a, MG-084/MG-271 product route): checks a MIDI file or project
// against a brief (JSON midigenesis.brief/1 or an MGL plan) with the MG-084 prompt adherence and the MG-271 structure
// adherence, and prints one JSON document (midigenesis.adherence/1). Read-only and offline: a prompt text is compiled
// by the deterministic prompt compiler; nothing contacts a model.
// Exit codes: 0 ok (violations are reported in the JSON, not as a failure), 2 usage, 3 I/O, 4 parse, 5 validation.
#include <iostream>
#include <string>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

namespace {

int adherenceUsage() {
    std::cerr << "usage: midigenesis adherence FILE.mid|FILE.mgproj (--brief BRIEF.json|BRIEF.mgl | --prompt TEXT)\n"
                 "  Compares the piece with the brief (MG-084 prompt items, MG-271 structure items) and prints\n"
                 "  midigenesis.adherence/1 JSON. Brief fields: docs/cli/README.md#adherence. Offline; never contacts a model.\n";
    return 2;
}

int adherenceFail(int code, const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    return code;
}

Result<Composition> loadPiece(const std::string& path) {
    if (path.size() > 7 && path.substr(path.size() - 7) == ".mgproj") return loadProject(path);
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    auto smf = midi::readSmf(bytes.value());
    if (!smf) return smf.error();
    midi::ImportReport rep;
    return midi::smfToComposition(smf.value(), rep);
}

}  // namespace

int runAdherenceCommand(int argc, char** argv) {
    std::string piece, briefPath, prompt;
    bool hasBrief = false, hasPrompt = false;
    for (int i = 2; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--brief" && i + 1 < argc) {
            briefPath = argv[++i];
            hasBrief = true;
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
        Json j = Json::object();
        j["prompt"] = Json(prompt);
        brief = analysis::adherenceBriefFromJson(j);
    }
    if (!brief) return adherenceFail(brief.error().code == "adherence.brief.type" || brief.error().code == "adherence.brief.mgl" ? 4 : 5,
                                     "[" + brief.error().code + "] " + brief.error().message);
    auto c = loadPiece(piece);
    if (!c) return adherenceFail(c.error().code.rfind("io.", 0) == 0 ? 3 : 4, c.error().message);
    auto out = analysis::briefAdherenceJson(brief.value(), c.value());
    if (!out) return adherenceFail(5, "[" + out.error().code + "] " + out.error().message);
    std::cout << out.value().dump(1) << "\n";
    return 0;
}
