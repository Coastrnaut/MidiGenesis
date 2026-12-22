// MG-2965 (rule-8 additions to MG-098): the render evidence report, proved with the in-process stand-in of the FluidSynth
// entry points (tests/core_standalone/fluid_mock.h; no FluidSynth library or SoundFont is used), a planted backend whose
// second render differs by one sample, the oscillator and an unavailable backend; and the manifest refusal of an approval
// without a licence. The proof table of the other AC-1 parts is specs/2965-mg-2965-additions-mg-098-eng/research.md R3.
#include "mg_test_main.h"
#include <QtTest>

#include <memory>
#include <string>

#include "../core_standalone/fluid_mock.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/render_evidence.h"

using namespace mg;
using namespace mg::exporter;

namespace {

Composition song() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:2";
    r.seed = 21;
    return gen::composeSong(r).value();
}

FluidSynthConfig cfg() {
    FluidSynthConfig c;
    c.libraryPath = "C:/fs/libfluidsynth-3.dll";
    c.soundFontPath = "C:/sf/test.sf2";
    c.soundFontLicence = "MIT";
    return c;
}
const std::string kSha(64, 'a');

// A real synthesizer starts at its first frame; the shared stand-in carries its frame counter over. This table starts
// every synthesizer fresh, as the library does.
void* freshNewSynth(void* settings) {
    mgtest::mockState().frame = 0;
    return mgtest::detail::newSynth(settings);
}
std::shared_ptr<const FluidApi> freshApi() {
    auto api = std::make_shared<FluidApi>(*mgtest::mockApi());
    api->newSynth = &freshNewSynth;
    return api;
}

// Planted: the second render differs from the first by one sample.
class DriftingBackend : public SynthBackend {
public:
    std::string name() const override { return "drifting-test-backend"; }
    bool available(std::string* = nullptr) const override { return true; }
    Result<audio::Buffer> render(const Composition& c, const audio::RenderOptions& opt) const override {
        auto b = audio::render(c, opt);
        if (b && ++calls_ == 2 && !b.value().samples.empty()) b.value().samples[b.value().samples.size() / 2] += 0.25f;
        return b;
    }
private:
    mutable int calls_ = 0;
};

std::string manifest(const std::string& licence) {
    return R"({"schema":"midigenesis.soundfont-manifest","soundfonts":[{"name":"test.sf2","file":"test.sf2","license":")" + licence +
           R"(","sha256":")" + kSha + R"(","approved":true,"approver":"owner"}]})";
}

}  // namespace

class TestRenderEvidence : public QObject {
    Q_OBJECT
private slots:
    void init() { mgtest::resetMock(); }

    // US1 scenario 1: a fresh synthesizer per render gives the same samples twice.
    void freshSynthIsReproducible() {
        FluidSynthBackend b(freshApi(), cfg(), kSha);
        const auto c = song();
        auto e = renderEvidence(b, c, {});
        QVERIFY2(e.ok(), e.ok() ? "" : e.error().message.c_str());
        QVERIFY(e.value().reproducible);
        QVERIFY(e.value().reason.empty());
        QCOMPARE(e.value().first.sha256, e.value().second.sha256);
        QCOMPARE(e.value().first.sha256.size(), std::size_t(64));
        QVERIFY(e.value().first.frames > 0);
        QCOMPARE(e.value().backend, b.nameFor(c, {}));
        QVERIFY(e.value().soundFont.has_value());
        QCOMPARE(e.value().soundFont->name, std::string("test.sf2"));
        QCOMPARE(e.value().soundFont->sha256, kSha);
        QCOMPARE(e.value().soundFont->licence, std::string("MIT"));
        QCOMPARE(mgtest::mockState().ints["synth.cpu-cores"], 1);  // single-threaded render (AC-1)
        const Json j = e.value().toJson();
        QCOMPARE(j["schema"].asString(), std::string("mg.render_evidence/1"));
        QCOMPARE(j["soundfont"]["licence"].asString(), std::string("MIT"));
        QCOMPARE(j["renders"].asArray().size(), std::size_t(2));
        QCOMPARE(j["renders"].asArray()[0]["sha256"].asString(), e.value().first.sha256);
        QVERIFY(j["reproducible"].asBool());
        QCOMPARE(renderEvidence(b, c, {}).value().first.sha256, e.value().first.sha256);  // and again
    }

    // US1 scenario 2 (planted): the shared stand-in keeps its phase from the first render, so the second one differs.
    void carriedOverSynthIsNotReproducible() {
        FluidSynthBackend b(mgtest::mockApi(), cfg(), kSha);
        auto e = renderEvidence(b, song(), {});
        QVERIFY(e.ok());
        QVERIFY(!e.value().reproducible);
        QVERIFY(e.value().first.sha256 != e.value().second.sha256);
        QCOMPARE(e.value().reason, std::string(kRenderNotReproducible));
        QVERIFY(!e.value().toJson()["reproducible"].asBool());
    }

    // US1 scenario 2 (planted): one changed sample changes the fingerprint.
    void plantedBackendIsNotReproducible() {
        DriftingBackend b;
        auto e = renderEvidence(b, song(), {});
        QVERIFY(e.ok());
        QVERIFY(!e.value().reproducible);
        QCOMPARE(e.value().first.frames, e.value().second.frames);
        QCOMPARE(e.value().reason, std::string(kRenderNotReproducible));
    }

    // US1 scenario 4: the oscillator is reproducible and names no SoundFont.
    void oscillatorHasNoSoundFont() {
        OscillatorBackend b;
        auto e = renderEvidence(b, song(), {});
        QVERIFY(e.ok());
        QVERIFY(e.value().reproducible);
        QVERIFY(!e.value().soundFont.has_value());
        QVERIFY(e.value().toJson()["soundfont"].isNull());
        QCOMPARE(e.value().backend, std::string(audio::kInstrumentSetId));
    }

    // Edge case: a song without notes renders the silent tail twice.
    void emptySongIsReproducible() {
        auto c = song();
        for (auto& t : c.tracks) t.notes.clear();
        OscillatorBackend b;
        auto e = renderEvidence(b, c, {});
        QVERIFY(e.ok());
        QVERIFY(e.value().reproducible);
    }

    // US1 scenario 3: a backend that cannot render gives its own error and no report.
    void renderErrorPassesThrough() {
        FluidSynthBackend b(mgtest::mockApi("fluid_synth_write_float"), cfg(), kSha);
        const auto c = song();
        auto direct = b.render(c, {});
        QVERIFY(!direct.ok());
        auto e = renderEvidence(b, c, {});
        QVERIFY(!e.ok());
        QCOMPARE(e.error().code, direct.error().code);
    }

    // US2 scenario 2: an approved entry without a licence is refused; with one it is read.
    void manifestRefusesApprovalWithoutLicence() {
        for (const char* missing : {"", "unknown"}) {
            auto m = parseSoundFontManifest(manifest(missing));
            QVERIFY(!m.ok());
            QCOMPARE(m.error().code, std::string("soundfont.bad_entry"));
        }
        auto ok = parseSoundFontManifest(manifest("MIT"));
        QVERIFY(ok.ok());
        QCOMPARE(ok.value().size(), std::size_t(1));
        QVERIFY(findApproval(ok.value(), kSha) != nullptr);
    }
};

MG_QTEST_GUILESS_MAIN(test_render_evidence, TestRenderEvidence)
#include "test_render_evidence.moc"
