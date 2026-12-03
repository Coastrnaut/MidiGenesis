// MG-294 Qt-free check (core-only preset): the sampled backend renders through a mock entry-point table, the
// preview builder keeps the instrument identity, and SoundFont approval binds to the fingerprint. No FluidSynth.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>

#include "fluid_mock.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;

MG_TEST_MAIN(fluidsynth_core_check) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:2";
    r.seed = 5;
    auto c = gen::composeSong(r);
    CHECK(c.ok());
    FluidSynthConfig cfg;
    cfg.libraryPath = "C:/x/libfluidsynth-3.dll";
    cfg.soundFontPath = "C:/x/gm.sf2";
    FluidSynthBackend b(mgtest::mockApi(), cfg, std::string(64, 'f'));
    CHECK(b.available());
    auto buf = b.render(c.value(), {});
    CHECK(buf.ok());
    double peak = 0;
    for (float v : buf.value().samples) peak = std::fmax(peak, std::fabs(double(v)));
    CHECK(peak > 0.001);
    CHECK(mgtest::mockState().noteOns == mgtest::mockState().noteOffs);
    for (const auto& t : c.value().tracks) {
        PreviewRequest pr;
        pr.trackId = t.id;
        auto p = makeInstrumentPreview(c.value(), pr);
        CHECK(p.ok());
        CHECK(instrumentIdentity(b, p.value().tracks[0]) == instrumentIdentity(b, t));
    }
    CHECK(!FluidSynthBackend(mgtest::mockApi("fluid_version_str"), cfg, std::string(64, 'f')).available());
    std::vector<SoundFontEntry> m = {{"gm", "gm.sf2", "MIT", std::string(64, 'f'), true, "owner"}};
    CHECK(findApproval(m, std::string(64, 'F')) != nullptr);
    CHECK(findApproval(m, std::string(64, 'e')) == nullptr);
    std::printf("fluidsynth_check: OK\n");
    return 0;
}
