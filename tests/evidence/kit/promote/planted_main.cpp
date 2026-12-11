// MG-1046 test executable mg_evidence_kit_planted: mg_evidence with one extra, test-only operation row,
// planted_boundary/1 (research R4), registered before the CLI runs. It is built only from tests/evidence and never
// enters the shipped catalog (`mg_evidence kit operations` does not list it).
//
// planted_boundary/1 wraps the shipped baseline section_sketch/1 and plants two known defects per section:
//   (a) the last melody note of each section is extended by one beat, so it ends after the section's end
//       (boundary_crossing, one per section);
//   (b) the first drum onset of each section is moved later by PPQ/8 (60 ticks), off the sixteenth grid
//       (offgrid_at_boundary, one per section).
#include "cli.h"
#include "proc.h"
#include "kit/promote/promote.h"

#include <cstdio>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

namespace {

using namespace mgevidence::kit;

OpOutcome opPlantedBoundary(const OpContext& ctx) {
    OpOutcome o;
    prom::Sketch s;
    try {
        s = prom::sectionSketch(ctx);
    } catch (const mgevidence::EvidenceError& e) {
        o.status = "failed";
        o.code = e.code;
        o.message = e.what();
        return o;
    }
    const std::int64_t beat = 480 * 4 / s.den;
    for (const auto& [start, end] : s.sections) {
        prom::SketchNote* lastMelody = nullptr;
        prom::SketchNote* firstDrum = nullptr;
        for (auto& n : s.notes) {
            if (n.start < start || n.start >= end) continue;
            if (n.track == "melody" && (!lastMelody || n.start > lastMelody->start)) lastMelody = &n;
            if (n.track == "drums" && (!firstDrum || n.start < firstDrum->start)) firstDrum = &n;
        }
        if (lastMelody) lastMelody->duration += beat;
        if (firstDrum) firstDrum->start += 60;
    }
    o.artifact = prom::sketchSmf(s);
    o.artifactName = "song.mid";
    return o;
}

}  // namespace

int main(int argc, char** argv) {
#if defined(_WIN32)
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
#endif
    if (argc > 0) mgevidence::setProgramPath(argv[0]);
    Operation op;
    op.id = "planted_boundary";
    op.version = 1;
    op.mechanism = "none";
    op.route = "none";
    op.input = "the corpus brief (as section_sketch/1)";
    op.output = "song.mid with two planted defects per section (test only)";
    op.maxOutputBytes = 1024 * 1024;
    op.fn = &opPlantedBoundary;
    registerTestOperation(op);
    std::string out, err;
    const int rc = mgevidence::runCli(std::vector<std::string>(argv + 1, argv + argc), out, err);
    std::fwrite(out.data(), 1, out.size(), stdout);
    std::fwrite(err.data(), 1, err.size(), stderr);
    std::fflush(stdout);
    std::fflush(stderr);
    return rc;
}
