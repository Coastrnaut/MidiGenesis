// Qt-free instrument source check (MG-514): links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/export/instrument_source.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(instrument_source_core_check) {
    using namespace mg::exporter;
    FluidAvailability broken{true, false, "soundfont.unapproved", "SoundFont is not approved"};
    auto a = decideInstrumentSource(InstrumentSource::FluidSynth, broken);
    CHECK(!a.useFluidSynth && a.fellBack && a.code == "soundfont.unapproved");
    CHECK(a.banner.find("not approved") != std::string::npos && a.banner.find("original oscillator") != std::string::npos);
    auto b = decideInstrumentSource(InstrumentSource::Oscillator, FluidAvailability{true, true, "fluidsynth.ok", "ok"});
    CHECK(!b.useFluidSynth && !b.fellBack && b.code == "instrument.oscillator_selected");
    auto c = decideInstrumentSource(InstrumentSource::Automatic, FluidAvailability{});
    CHECK(!c.useFluidSynth && !c.fellBack && c.code == "fluidsynth.not_configured");
    CHECK(instrumentSourceFromName("oscillator").value() == InstrumentSource::Oscillator);
    CHECK(!instrumentSourceFromName("remote").ok());
    std::printf("instrument_source_check: OK\n");
    return 0;
}
