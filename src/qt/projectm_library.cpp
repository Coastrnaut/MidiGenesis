// Runtime loader for a user-installed libprojectM 4.x (MG-296). No link-time dependency; nothing is downloaded.
#include "midigenesis/qt/projectm_library.h"

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <filesystem>
#include <system_error>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <QByteArray>
#include <QFile>
#include <QString>

#include "midigenesis/qt/native_library.h"
#endif

namespace mg::qt {

namespace {
namespace fs = std::filesystem;
// MZ header whose e_lfanew points at a "PE\0\0" signature inside the file.
[[maybe_unused]] bool isPeImage(const std::vector<std::uint8_t>& b) {
    if (b.size() < 0x40 || b[0] != 'M' || b[1] != 'Z') return false;
    const std::uint32_t off = static_cast<std::uint32_t>(b[0x3c]) | (static_cast<std::uint32_t>(b[0x3d]) << 8) |
                              (static_cast<std::uint32_t>(b[0x3e]) << 16) | (static_cast<std::uint32_t>(b[0x3f]) << 24);
    return off <= b.size() - 4 && b[off] == 'P' && b[off + 1] == 'E' && b[off + 2] == 0 && b[off + 3] == 0;
}
#ifdef _WIN32
template <class F>
void resolve(HMODULE m, const char* name, F& out) {
    out = reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name)));
}
#else
template <class F>
void resolve(void* m, const char* name, F& out) {
    out = reinterpret_cast<F>(native::librarySymbol(m, name));
}
#endif
}  // namespace

Result<std::unique_ptr<ProjectMLibrary>> ProjectMLibrary::load(const std::string& absolutePath) {
    using R = Result<std::unique_ptr<ProjectMLibrary>>;
    // Preferred separators: LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR needs a fully qualified backslash path.
    const fs::path p = pathFromUtf8(absolutePath).lexically_normal().make_preferred();
    if (absolutePath.empty() || !p.is_absolute()) return R::fail("projectm.path_not_absolute", "the libprojectM path must be absolute");
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return R::fail("projectm.not_found", "no library file at " + absolutePath);
#ifdef _WIN32
    auto bytes = midi::readFileBytes(absolutePath, 512u * 1024u * 1024u);
    if (!bytes) return R::fail("projectm.not_found", "cannot read " + absolutePath + ": " + bytes.error().message);
    // Validate before the loader sees the file: a non-library would otherwise make Windows show a modal
    // "Bad Image" dialog. Requires a .dll name and a PE image (MZ header with a PE\0\0 signature).
    std::wstring ext = p.extension().wstring();
    for (auto& ch : ext) ch = static_cast<wchar_t>(towlower(ch));
    if (!isPeImage(bytes.value()) || ext != L".dll")
        return R::fail("projectm.not_a_library", absolutePath + " is not a Windows DLL (PE image with a .dll name)");
    // Dependencies (e.g. the GLEW runtime) resolve from the library's own directory and System32 only.
    // System error dialogs are suppressed for this thread while loading; failures come back as typed errors.
    DWORD oldMode = 0;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &oldMode);
    HMODULE m = LoadLibraryExW(p.wstring().c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    const DWORD loadError = m ? 0 : GetLastError();
    SetThreadErrorMode(oldMode, nullptr);
    if (!m) return R::fail("projectm.load_failed", "cannot load " + absolutePath + " (Windows error " + std::to_string(loadError) + ")");
    std::unique_ptr<ProjectMLibrary> lib(new ProjectMLibrary());
    lib->module_ = m;
    lib->path_ = absolutePath;
    lib->sha256_ = sha256Hex(bytes.value());
    auto& a = lib->api_;
    resolve(m, "projectm_create", a.create);
    resolve(m, "projectm_destroy", a.destroy);
    resolve(m, "projectm_set_window_size", a.setWindowSize);
    resolve(m, "projectm_pcm_add_float", a.pcmAddFloat);
    resolve(m, "projectm_load_preset_file", a.loadPresetFile);
    resolve(m, "projectm_set_preset_locked", a.setPresetLocked);
    resolve(m, "projectm_opengl_render_frame", a.renderFrame);
    resolve(m, "projectm_get_version_components", a.getVersionComponents);
    resolve(m, "projectm_pcm_get_max_samples", a.pcmGetMaxSamples);
    if (auto miss = exporter::missingProjectMEntryPoints(a); !miss.empty()) {
        std::string names;
        for (const auto& n : miss) names += (names.empty() ? "" : ", ") + n;
        return R::fail("projectm.missing_entry_point", "library lacks entry points: " + names);  // lib dtor unloads
    }
    return lib;
#else
    // MG-990: Linux (macOS: the same path with the Mach-O arm64 .dylib format of kHostLibraryFormat). Library name and
    // image checked before dlopen (RTLD_NOW | RTLD_LOCAL).
    namespace nl = native;
    auto bytes = midi::readFileBytes(absolutePath, 512u * 1024u * 1024u);
    if (!bytes) return R::fail("projectm.not_found", "cannot read " + absolutePath + ": " + bytes.error().message);
    const auto& b = bytes.value();
    const QByteArray head(reinterpret_cast<const char*>(b.data()), static_cast<qsizetype>(std::min<std::size_t>(b.size(), 4096)));
    const QString fileName = QString::fromStdString(pathToUtf8(p.filename()));
    if (!nl::hasLibraryFileName(fileName, nl::kHostLibraryFormat) || !nl::libraryImageProblem(head, nl::kHostLibraryFormat).isEmpty())
#ifdef __APPLE__
        return R::fail("projectm.not_a_library", absolutePath + " is not a macOS dynamic library (Mach-O arm64 image with a .dylib name)");
#else
        return R::fail("projectm.not_a_library", absolutePath + " is not a Linux shared library (ELF x86-64 image with a .so name)");
#endif
    QString err;
    void* m = nl::openLibrary(QString::fromStdString(absolutePath), &err);
    if (!m) return R::fail("projectm.load_failed", "cannot load " + absolutePath + " (" + err.toStdString() + ")");
    std::unique_ptr<ProjectMLibrary> lib(new ProjectMLibrary());
    lib->module_ = m;
    lib->path_ = absolutePath;
    lib->sha256_ = sha256Hex(b);
    auto& a = lib->api_;
    resolve(m, "projectm_create", a.create);
    resolve(m, "projectm_destroy", a.destroy);
    resolve(m, "projectm_set_window_size", a.setWindowSize);
    resolve(m, "projectm_pcm_add_float", a.pcmAddFloat);
    resolve(m, "projectm_load_preset_file", a.loadPresetFile);
    resolve(m, "projectm_set_preset_locked", a.setPresetLocked);
    resolve(m, "projectm_opengl_render_frame", a.renderFrame);
    resolve(m, "projectm_get_version_components", a.getVersionComponents);
    resolve(m, "projectm_pcm_get_max_samples", a.pcmGetMaxSamples);
    if (auto miss = exporter::missingProjectMEntryPoints(a); !miss.empty()) {
        std::string names;
        for (const auto& n : miss) names += (names.empty() ? "" : ", ") + n;
        return R::fail("projectm.missing_entry_point", "library lacks entry points: " + names);  // lib dtor unloads
    }
    return lib;
#endif
}

ProjectMLibrary::~ProjectMLibrary() {
#ifdef _WIN32
    if (module_) FreeLibrary(static_cast<HMODULE>(module_));
#else
    native::closeLibrary(module_);
#endif
}

std::string ProjectMLibrary::version() const {
    int a = 0, b = 0, c = 0;
    if (api_.getVersionComponents) api_.getVersionComponents(&a, &b, &c);
    return std::to_string(a) + "." + std::to_string(b) + "." + std::to_string(c);
}

Result<std::string> ProjectMLibrary::initGlew() const {
#ifdef _WIN32
    HMODULE g = GetModuleHandleW(L"glew32.dll");
    if (!g) return std::string("not_loaded");
    using InitFn = unsigned int (*)();
    InitFn init = nullptr;
    resolve(g, "glewInit", init);
    auto* experimental = reinterpret_cast<unsigned char*>(GetProcAddress(g, "glewExperimental"));
    if (!init) return Result<std::string>::fail("projectm.glew", "glew32.dll has no glewInit");
    if (experimental) *experimental = 1;  // core profile: load entry points regardless of the extension string
    const unsigned int rc = init();
    if (rc != 0) return Result<std::string>::fail("projectm.glew", "glewInit failed with code " + std::to_string(rc));
    return std::string("ok");
#else
    return std::string("not_loaded");
#endif
}

}  // namespace mg::qt
