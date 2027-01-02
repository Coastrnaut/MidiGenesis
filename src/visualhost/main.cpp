// midigenesis_visualhost (MG-296): optional host that loads a user-installed libprojectM 4.x at runtime from an
// absolute path and renders a MidiGenesis visual feed offscreen. It never downloads anything and opens no network
// connection. Reports counts, timings and checksums only; it makes no statement about visual quality.
// Exit codes: 0 pass, 2 usage/path, 3 library load, 4 package, 5 graphics, 6 pass criteria not met.
#include <QGuiApplication>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QSurfaceFormat>
#include <QWindow>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/help_request.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/visual_feed.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/projectm_library.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
struct Args {
    std::string cmd;
    std::map<std::string, std::string> opts;
    std::vector<std::string> presets;
    bool bad = false;
    std::string get(const std::string& k, const std::string& d = {}) const { auto it = opts.find(k); return it == opts.end() ? d : it->second; }
};

Args parseArgs(int argc, char** argv) {
    Args a;
    if (argc < 2) { a.bad = true; return a; }
    a.cmd = argv[1];
    for (int i = 2; i < argc; ++i) {
        std::string k = argv[i];
        if (k.rfind("--", 0) != 0 || i + 1 >= argc) { a.bad = true; return a; }
        std::string v = argv[++i];
        if (k == "--preset") a.presets.push_back(v);
        else a.opts[k.substr(2)] = v;
    }
    return a;
}

int usage(std::ostream& os = std::cerr) {
    os << "usage:\n"
                 "  midigenesis_visualhost probe --projectm ABSOLUTE_PATH\n"
                 "  midigenesis_visualhost render --projectm ABSOLUTE_PATH --package AV_DIR --report FILE.json\n"
                 "      [--preset FILE.milk]... [--preset-dir DIR] [--frames N] [--width W] [--height H] [--sample-every K]\n";
    return 2;
}
int fail(int code, const std::string& msg) { std::cerr << "error: " << msg << "\n"; return code; }

bool parseCount(const std::string& s, std::size_t lo, std::size_t hi, std::size_t& out) {
    if (s.empty() || s.size() > 9 || s.find_first_not_of("0123456789") != std::string::npos) return false;
    out = static_cast<std::size_t>(std::stoull(s));
    return out >= lo && out <= hi;
}

Result<std::unique_ptr<qt::ProjectMLibrary>> loadLibrary(const std::string& path, int& exitCode) {
    if (path.empty() || !fs::path(pathFromUtf8(path)).is_absolute()) {
        exitCode = 2;
        return Error{"projectm.path_not_absolute", "--projectm must be an absolute path to the libprojectM library"};
    }
    exitCode = 3;
    return qt::ProjectMLibrary::load(path);
}

double percentile(std::vector<double> v, double p) {  // nearest rank
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    std::size_t rank = static_cast<std::size_t>(std::ceil(p * double(v.size())));
    return v[std::clamp<std::size_t>(rank, 1, v.size()) - 1];
}

int cmdProbe(const Args& a) {
    int code = 0;
    auto lib = loadLibrary(a.get("projectm"), code);
    if (!lib) return fail(code, "[" + lib.error().code + "] " + lib.error().message);
    std::cout << "probe ok version=" << lib.value()->version() << " sha256=" << lib.value()->sha256() << "\n";
    return 0;
}

int cmdRender(const Args& a, int argc, char** argv) {
    const std::string pkg = a.get("package"), reportPath = a.get("report");
    if (pkg.empty() || reportPath.empty()) return usage();
    std::size_t frames = 240, width = 640, height = 360, every = 30;
    if (!parseCount(a.get("frames", "240"), 1, 100000, frames) || !parseCount(a.get("width", "640"), 16, 8192, width) ||
        !parseCount(a.get("height", "360"), 16, 8192, height) || !parseCount(a.get("sample-every", "30"), 1, 100000, every))
        return fail(2, "numeric option out of range");
    int code = 0;
    if (a.get("projectm").empty() || !fs::path(pathFromUtf8(a.get("projectm"))).is_absolute())
        return fail(2, "--projectm must be an absolute path to the libprojectM library");

    // Package: feed must validate and match the files it names.
    const fs::path dir = pathFromUtf8(pkg);
    auto feedText = readText(pathToUtf8(dir / exporter::kVisualFeedFile));
    if (!feedText) return fail(4, "cannot read " + pathToUtf8(dir / exporter::kVisualFeedFile) + ": " + feedText.error().message);
    auto feed = Json::parse(feedText.value());
    if (!feed) return fail(4, "feed is not JSON: " + feed.error().message);
    auto sum = exporter::validateVisualFeed(feed.value());
    if (!sum) return fail(4, "[" + sum.error().code + "] " + sum.error().message);
    if (auto st = exporter::verifyVisualFeedFiles(feed.value(), pkg); !st) return fail(4, "[" + st.error().code + "] " + st.error().message);
    auto wav = midi::readFileBytes(pathToUtf8(dir / pathFromUtf8(feed.value()["audio"]["file"].asString())));
    if (!wav) return fail(4, wav.error().message);
    auto pcm = exporter::decodeWav16(wav.value());
    if (!pcm) return fail(4, "[" + pcm.error().code + "] " + pcm.error().message);

    std::vector<std::string> presets = a.presets;
    if (!a.get("preset-dir").empty()) {
        std::error_code ec;
        std::vector<std::string> found;
        for (const auto& e : fs::directory_iterator(pathFromUtf8(a.get("preset-dir")), ec))
            if (e.is_regular_file() && e.path().extension() == ".milk") found.push_back(pathToUtf8(e.path()));
        if (ec) return fail(2, "cannot list --preset-dir: " + ec.message());
        std::sort(found.begin(), found.end());
        presets.insert(presets.end(), found.begin(), found.end());
    }

    auto lib = loadLibrary(a.get("projectm"), code);
    if (!lib) return fail(code, "[" + lib.error().code + "] " + lib.error().message);
    const qt::ProjectMLibrary& pm = *lib.value();

    // Offscreen OpenGL 3.3 core context on a never-shown window; libprojectM renders into its default framebuffer.
    QGuiApplication app(argc, argv);
    QSurfaceFormat fmt;
    fmt.setRenderableType(QSurfaceFormat::OpenGL);
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setRedBufferSize(8);
    fmt.setGreenBufferSize(8);
    fmt.setBlueBufferSize(8);
    fmt.setAlphaBufferSize(8);
    QWindow window;
    window.setSurfaceType(QSurface::OpenGLSurface);
    window.setFormat(fmt);
    window.setFlags(Qt::Tool | Qt::FramelessWindowHint);
    window.resize(static_cast<int>(width), static_cast<int>(height));
    window.create();  // never shown
    QOpenGLContext ctx;
    ctx.setFormat(fmt);
    if (!ctx.create()) return fail(5, "cannot create an OpenGL context");
    if (!ctx.makeCurrent(&window)) return fail(5, "cannot make the OpenGL context current");
    const auto got = ctx.format();
    QOpenGLExtraFunctions* gl = ctx.extraFunctions();
    auto glString = [&](GLenum e) { const GLubyte* s = gl->glGetString(e); return s ? std::string(reinterpret_cast<const char*>(s)) : std::string(); };
    if (got.majorVersion() * 10 + got.minorVersion() < 33)
        return fail(5, "OpenGL 3.3 core is not available (got " + std::to_string(got.majorVersion()) + "." + std::to_string(got.minorVersion()) +
                           ", renderer '" + glString(GL_RENDERER) + "', vendor '" + glString(GL_VENDOR) + "', version '" + glString(GL_VERSION) + "')");
    const std::string glVersion = glString(GL_VERSION), glRenderer = glString(GL_RENDERER), glVendor = glString(GL_VENDOR);
    auto glew = pm.initGlew();
    if (!glew) return fail(5, "[" + glew.error().code + "] " + glew.error().message);

    struct Sample { std::size_t frame; std::string sha; std::size_t nonBlank; };
    std::vector<Sample> samples;
    std::vector<double> frameMs;
    const std::size_t lastFrame = std::min<std::size_t>(frames, sum.value().frames) - 1;
    std::vector<std::uint8_t> pixels(width * height * 4);
    auto t0 = std::chrono::steady_clock::now();
    auto tPrev = t0;
    exporter::DriveOptions opt;
    opt.maxFrames = frames;
    opt.width = width;
    opt.height = height;
    opt.presets = presets;
    opt.afterFrame = [&](std::size_t f) -> Status {
        gl->glFinish();
        auto now = std::chrono::steady_clock::now();
        frameMs.push_back(std::chrono::duration<double, std::milli>(now - tPrev).count());
        if (f % every == 0 || f == lastFrame) {
            GLint readFb = 0;
            gl->glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFb);
            gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
            gl->glReadBuffer(GL_BACK);
            gl->glPixelStorei(GL_PACK_ALIGNMENT, 1);
            gl->glReadPixels(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height), GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            gl->glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(readFb));
            if (GLenum err = gl->glGetError(); err != GL_NO_ERROR) return Status::fail("gl.read", "glReadPixels failed: " + std::to_string(err));
            std::size_t nonBlank = 0;
            for (std::size_t i = 4; i < pixels.size(); i += 4)
                if (pixels[i] != pixels[0] || pixels[i + 1] != pixels[1] || pixels[i + 2] != pixels[2]) ++nonBlank;
            samples.push_back({f, sha256Hex(pixels), nonBlank});
        }
        tPrev = std::chrono::steady_clock::now();
        return okStatus();
    };
    auto rep = exporter::driveProjectM(pm.api(), feed.value(), pcm.value().samples, opt);
    const double totalMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    if (!rep) return fail(5, "[" + rep.error().code + "] " + rep.error().message);
    ctx.doneCurrent();

    std::set<std::string> distinct;
    std::size_t nonBlankSamples = 0;
    for (const auto& s : samples) { distinct.insert(s.sha); if (s.nonBlank > 0) ++nonBlankSamples; }
    const std::size_t expected = std::min<std::size_t>(frames, sum.value().frames);
    const bool pass = rep.value().framesRendered == expected && nonBlankSamples >= 1 && distinct.size() >= 2;

    Json r = Json::object();
    r["schema"] = "midigenesis.projectm-run";
    r["version"] = 1;
    Json libj = Json::object();
    libj["path"] = pm.path();
    libj["sha256"] = pm.sha256();
    libj["version"] = rep.value().version;
    r["library"] = std::move(libj);
    Json glewj = Json::object();
    glewj["result"] = glew.value();
    r["glew"] = std::move(glewj);
    Json glj = Json::object();
    glj["version"] = glVersion;
    glj["renderer"] = glRenderer;
    glj["vendor"] = glVendor;
    glj["profile"] = got.profile() == QSurfaceFormat::CoreProfile ? "core" : "compatibility";
    glj["surface"] = "hidden QWindow default framebuffer (back buffer, never shown)";
    r["gl"] = std::move(glj);
    Json pk = Json::object();
    pk["dir"] = pkg;
    pk["feedSha256"] = sha256Hex(feedText.value());
    pk["audioSha256"] = feed.value()["audio"]["sha256"].asString();
    pk["feedFrames"] = static_cast<std::int64_t>(sum.value().frames);
    pk["sampleRate"] = sum.value().sampleRate;
    r["package"] = std::move(pk);
    r["fps"] = sum.value().fps;
    r["width"] = static_cast<std::int64_t>(width);
    r["height"] = static_cast<std::int64_t>(height);
    r["framesRequested"] = static_cast<std::int64_t>(frames);
    r["framesRendered"] = static_cast<std::int64_t>(rep.value().framesRendered);
    r["samplesSubmitted"] = static_cast<std::int64_t>(rep.value().samplesSubmitted);
    Json ms = Json::object();
    ms["min"] = frameMs.empty() ? 0.0 : *std::min_element(frameMs.begin(), frameMs.end());
    ms["median"] = percentile(frameMs, 0.5);
    ms["p95"] = percentile(frameMs, 0.95);
    ms["max"] = frameMs.empty() ? 0.0 : *std::max_element(frameMs.begin(), frameMs.end());
    ms["definition"] = "wall time per frame: PCM submission + render + glFinish (+ readback on sampled frames); nearest-rank percentiles";
    r["frameMs"] = std::move(ms);
    r["totalMs"] = totalMs;
    Json sj = Json::array();
    for (const auto& s : samples) {
        Json e = Json::object();
        e["frame"] = static_cast<std::int64_t>(s.frame);
        e["sha256"] = s.sha;
        e["nonBlankPixels"] = static_cast<std::int64_t>(s.nonBlank);
        sj.push(std::move(e));
    }
    r["samples"] = std::move(sj);
    r["sampleRule"] = "RGBA8 readback of every Kth frame and the last; nonBlankPixels = pixels whose RGB differs from pixel (0,0)";
    r["distinctSampleHashes"] = static_cast<std::int64_t>(distinct.size());
    r["nonBlankSamples"] = static_cast<std::int64_t>(nonBlankSamples);
    Json pl = Json::array();
    for (const auto& p : rep.value().presetLoads) {
        Json e = Json::object();
        e["frame"] = static_cast<std::int64_t>(p.frame);
        e["section"] = static_cast<std::int64_t>(p.section);
        e["preset"] = fs::path(pathFromUtf8(p.preset)).filename().string();
        pl.push(std::move(e));
    }
    r["presetLoads"] = std::move(pl);
    r["presetsAvailable"] = static_cast<std::int64_t>(presets.size());
    r["pass"] = pass;
    r["passRule"] = "all requested frames rendered, at least one non-blank sampled frame, at least two distinct sampled-frame hashes";
    r["note"] = "Observed integration facts only (counts, timings, checksums); no statement about visual quality.";
    if (auto st = writeTextAtomic(reportPath, r.dump(2) + "\n", false); !st) return fail(4, "cannot write report: " + st.error().message);

    std::cout << (pass ? "render ok: " : "render FAILED: ") << "frames=" << rep.value().framesRendered << " nonblank_samples=" << nonBlankSamples
              << " distinct=" << distinct.size() << " version=" << rep.value().version << " median_ms=" << percentile(frameMs, 0.5)
              << " report=" << reportPath << "\n";
    return pass ? 0 : 6;
}
}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> words(argv + 1, argv + argc);
    if (takeHelp(words, 0)) {  // MG-4144: before a library or a package is opened
        usage(std::cout);
        return 0;
    }
    Args a = parseArgs(argc, argv);
    if (a.bad) return usage();
    try {
        if (a.cmd == "probe") return a.opts.count("projectm") ? cmdProbe(a) : usage();
        if (a.cmd == "render") return cmdRender(a, argc, argv);
    } catch (const std::exception& e) {
        return fail(2, std::string("invalid argument: ") + e.what());
    }
    return usage();
}
