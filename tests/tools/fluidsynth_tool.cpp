// MG-294 / MG-098 evidence tool (developer tool, not shipped). Renders generated pieces through a run-time loaded
// FluidSynth library and an approved SoundFont, and records measured facts only: versions, SHA-256 of the library,
// SoundFont and every WAV, durations, peak/RMS dBFS, non-silence, instrument identities and a determinism re-render.
// It never claims audibility or quality: listening and the local speaker check are human-only.
//   fluidsynth_tool selftest --library <substitute dll>
//   fluidsynth_tool render --library <dll> --soundfont <sf2> --manifest <json> --out <dir> [--pieces 1..3]
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <cmath>
#include <cstdio>
#include <map>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/fluidsynth_loader.h"

using namespace mg;
using namespace mg::exporter;

namespace {
std::map<std::string, std::string> parseArgs(int argc, char** argv) {
    std::map<std::string, std::string> a;
    for (int i = 2; i + 1 < argc; i += 2) a[argv[i]] = argv[i + 1];
    return a;
}
std::string fileSha(const std::string& path) {
    auto b = midi::readFileBytes(path, std::size_t(1) << 30);
    return b ? sha256Hex(b.value()) : std::string();
}
struct PieceSpec { const char* preset; const char* form; std::uint64_t seed; };
const PieceSpec kPieces[] = {{"synthwave", "intro:4,verse:8,outro:4", 21},
                             {"jazz", "a:8,b:8", 7},
                             {"cinematic", "intro:4,theme:8", 3}};

Composition compose(const PieceSpec& p) {
    gen::ComposeRequest r;
    r.preset = p.preset;
    r.form = p.form;
    r.seed = p.seed;
    r.title = std::string("MG-294 evidence ") + p.preset;
    return gen::composeSong(r).value();
}
[[maybe_unused]] double dbfs(double v) { return v > 0 ? 20.0 * std::log10(v) : -120.0; }

struct Rendered { Json j; bool nonSilent = false; std::string sha; };
Rendered renderOne(const Composition& c, const SynthBackend& b, const std::string& path) {
    Rendered out;
    auto buf = b.render(c, {});
    if (!buf) { out.j = Json::object(); out.j["error"] = (buf.error().code + ": " + buf.error().message); return out; }
    auto d = audio::describe(buf.value());
    auto bytes = audio::encodeWav16(buf.value());
    (void)midi::writeFileAtomic(path, bytes);
    out.sha = sha256Hex(bytes);
    double expected = c.timeMap.tickToSeconds(c.endTick()) + audio::RenderOptions{}.tailSeconds;
    out.nonSilent = d.peakDbfs > -60.0;
    Json j = Json::object();
    j["file"] = (QFileInfo(QString::fromStdString(path)).fileName().toStdString());
    j["wav_sha256"] = (out.sha);
    j["wav_bytes"] = (static_cast<double>(bytes.size()));
    j["sample_rate"] = (buf.value().sampleRate);
    j["channels"] = (buf.value().channels);
    j["seconds"] = (buf.value().seconds());
    j["expected_seconds"] = (expected);
    j["duration_error_ms"] = (std::abs(buf.value().seconds() - expected) * 1000.0);
    j["peak_dbfs"] = (d.peakDbfs);
    j["rms_dbfs"] = (d.rmsDbfs);
    j["clipped_samples"] = (static_cast<double>(d.clippedSamples));
    j["non_silent"] = (out.nonSilent);
    j["instrument_set"] = (b.name());
    out.j = j;
    return out;
}

int selftest(const std::map<std::string, std::string>& a) {
    auto it = a.find("--library");
    if (it == a.end()) { std::fprintf(stderr, "usage: selftest --library <dll>\n"); return 2; }
    QTemporaryDir d;
    QByteArray sf("RIFF\x0b\x00\x00\x00sfbkpayload", 19);
    QFile f(d.filePath("selftest.sf2"));
    if (!f.open(QIODevice::WriteOnly)) return 1;
    f.write(sf);
    f.close();
    auto info = inspectSoundFont(d.filePath("selftest.sf2").toStdString());
    if (!info) { std::fprintf(stderr, "inspect: %s\n", info.error().message.c_str()); return 1; }
    const QString manifest = d.filePath("soundfonts.json");
    if (!qt::recordSoundFontApproval(manifest, info.value(), "test-only", "selftest")) return 1;
    qt::AudioBackendSettings s;
    s.library = QString::fromStdString(it->second);
    s.soundFont = d.filePath("selftest.sf2");
    auto r = qt::resolveBackend(s, {manifest});
    if (!r.usingFluidSynth) { std::fprintf(stderr, "resolve: %s\n", r.reason.toStdString().c_str()); return 1; }
    auto c = compose(kPieces[0]);
    auto one = renderOne(c, *r.backend, d.filePath("selftest.wav").toStdString());
    if (!one.nonSilent) { std::fprintf(stderr, "silent render\n"); return 1; }
    for (const auto& t : c.tracks) {
        PreviewRequest pr;
        pr.trackId = t.id;
        auto p = makeInstrumentPreview(c, pr);
        if (!p || !(instrumentIdentity(*r.backend, p.value().tracks[0]) == instrumentIdentity(*r.backend, t))) return 1;
    }
    std::printf("fluidsynth_tool: selftest OK (%s)\n", r.fluidVersion.toStdString().c_str());
    return 0;
}

int render(const std::map<std::string, std::string>& a) {
    for (const char* k : {"--library", "--soundfont", "--manifest", "--out"})
        if (!a.count(k)) { std::fprintf(stderr, "usage: render --library <dll> --soundfont <sf2> --manifest <json> --out <dir> [--pieces N]\n"); return 2; }
    int pieces = a.count("--pieces") ? std::atoi(a.at("--pieces").c_str()) : 3;
    if (pieces < 1 || pieces > 3) { std::fprintf(stderr, "--pieces must be 1..3\n"); return 2; }
    qt::AudioBackendSettings s;
    s.library = QString::fromStdString(a.at("--library"));
    s.soundFont = QString::fromStdString(a.at("--soundfont"));
    auto r = qt::resolveBackend(s, {QString::fromStdString(a.at("--manifest"))});
    std::printf("backend: %s (%s)\n", r.code.toStdString().c_str(), r.reason.toStdString().c_str());
    if (!r.usingFluidSynth) return 1;
    QDir().mkpath(QString::fromStdString(a.at("--out")));
    const std::string out = a.at("--out");

    Json report = Json::object();
    report["schema"] = ("midigenesis.real-fluidsynth-render");
    report["version"] = (1);
    report["created_utc"] = (QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString());
    report["midigenesis_version"] = (MIDIGENESIS_VERSION);
    Json lib = Json::object();
    lib["file"] = (QFileInfo(s.library).fileName().toStdString());
    lib["version"] = (r.fluidVersion.toStdString());
    lib["sha256"] = (fileSha(s.library.toStdString()));
    report["fluidsynth"] = (lib);
    Json sfj = Json::object();
    sfj["file"] = (QFileInfo(s.soundFont).fileName().toStdString());
    sfj["bytes"] = (static_cast<double>(QFileInfo(s.soundFont).size()));
    sfj["sha256"] = (r.soundFontSha256.toStdString());
    report["soundfont"] = (sfj);
    report["render_options"] = ("44100 Hz, 16-bit stereo WAV, tail 1.0 s, soft limiter, reverb/chorus off, 1 CPU core");
    report["non_silent_threshold_peak_dbfs"] = (-60.0);

    Json items = Json::array();
    int nonSilent = 0, identityMismatches = 0;
    std::string firstSha;
    Composition first;
    for (int i = 0; i < pieces; ++i) {
        auto c = compose(kPieces[i]);
        if (i == 0) first = c;
        std::string wav = out + "/piece-" + std::to_string(i + 1) + ".wav";
        auto one = renderOne(c, *r.backend, wav);
        if (i == 0) firstSha = one.sha;
        nonSilent += one.nonSilent;
        Json pj = one.j;
        pj["preset"] = (kPieces[i].preset);
        pj["form"] = (kPieces[i].form);
        pj["seed"] = (static_cast<double>(kPieces[i].seed));
        pj["midi_sha256"] = (sha256Hex(midi::writeSmf(midi::compositionToSmf(c))));
        pj["tracks"] = (static_cast<double>(c.tracks.size()));
        Json conflicts = Json::array();
        for (const auto& cf : channelProgramConflicts(c)) conflicts.push(Json(cf.channel));
        pj["channel_program_conflicts"] = conflicts;  // channels shared by tracks with different programs
        // Instrument preview of one melodic and (if present) the drum track, with the same backend.
        Json previews = Json::array();
        const Track* melodic = nullptr;
        const Track* drums = nullptr;
        for (const auto& t : c.tracks) {
            if (t.channel == 9 && !drums) drums = &t;
            if (t.channel != 9 && !t.notes.empty() && !melodic) melodic = &t;
        }
        int k = 0;
        for (const Track* t : {melodic, drums}) {
            if (!t) continue;
            PreviewRequest pr;
            pr.trackId = t->id;
            auto pc = makeInstrumentPreview(c, pr);
            if (!pc) continue;
            auto pw = renderOne(pc.value(), *r.backend, out + "/preview-" + std::to_string(i + 1) + "-" + std::to_string(++k) + ".wav");
            auto idFull = instrumentIdentity(*r.backend, *t);
            auto idPrev = instrumentIdentity(*r.backend, pc.value().tracks[0]);
            bool same = idFull == idPrev;
            identityMismatches += !same;
            Json pv = pw.j;
            pv["track"] = (t->name);
            pv["identity_full_render"] = (idFull.str());
            pv["identity_preview"] = (idPrev.str());
            pv["same_instrument"] = (same);
            previews.push(pv);
            std::printf("  preview %d-%d %s non_silent=%s same_instrument=%s\n", i + 1, k, t->name.c_str(),
                        pw.nonSilent ? "yes" : "no", same ? "yes" : "no");
        }
        pj["previews"] = (previews);
        items.push(pj);
        std::printf("piece %d %s: %.3f s peak %.2f dBFS rms %.2f dBFS non_silent=%s wav_sha256=%s\n", i + 1, kPieces[i].preset,
                    pj["seconds"].asDouble(), pj["peak_dbfs"].asDouble(), pj["rms_dbfs"].asDouble(), one.nonSilent ? "yes" : "no", one.sha.c_str());
    }
    report["pieces"] = (items);
    // Determinism: re-render piece 1 with a fresh synth and compare the WAV bytes.
    auto again = renderOne(first, *r.backend, out + "/piece-1-rerender.wav");
    report["rerender_identical"] = (again.sha == firstSha);
    report["identity_mismatches"] = (identityMismatches);
    report["human_validation"] = ("PENDING: audibility, sound quality and the local speaker check are human-only and not claimed here");
    auto text = report.dump(2) + "\n";
    (void)midi::writeFileAtomic(out + "/report.json", std::vector<std::uint8_t>(text.begin(), text.end()));
    std::printf("rerender_identical=%s identity_mismatches=%d\n", again.sha == firstSha ? "yes" : "no", identityMismatches);
    std::printf("fluidsynth_tool: %s pieces=%d nonsilent=%d\n", (nonSilent == pieces && identityMismatches == 0) ? "OK" : "FAIL", pieces, nonSilent);
    return (nonSilent == pieces && identityMismatches == 0) ? 0 : 1;
}
}  // namespace

MG_TEST_MAIN_ARGS(fluidsynth_tool, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) { std::fprintf(stderr, "usage: fluidsynth_tool selftest|render ...\n"); return 2; }
    auto args = parseArgs(argc, argv);
    std::string cmd = argv[1];
    if (cmd == "selftest") return selftest(args);
    if (cmd == "render") return render(args);
    std::fprintf(stderr, "unknown command %s\n", cmd.c_str());
    return 2;
}
