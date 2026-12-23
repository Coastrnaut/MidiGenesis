// MG-294 run-time FluidSynth loader and backend resolution (service layer). No network, no downloads.
#include "midigenesis/qt/fluidsynth_loader.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QMutex>
#include <QStandardPaths>

#include <algorithm>
#include <atomic>
#include <cstdint>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include "midigenesis/qt/native_library.h"
#endif

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::qt {

namespace {
using LogFn = void (*)(int, const char*, void*);
using SetLogFn = LogFn (*)(int, LogFn, void*);
}  // namespace

#ifdef _WIN32
namespace {

// Validates the PE image before any LoadLibrary call so a wrong file yields a typed error and never a system
// "Bad Image" dialog: "MZ" DOS header, e_lfanew in range, "PE\0\0" signature and an AMD64 machine field.
bool isX64PeImage(const QString& path, QString* why) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) { *why = "the file cannot be read"; return false; }
    QByteArray dos = f.read(64);
    if (dos.size() < 64 || dos[0] != 'M' || dos[1] != 'Z') { *why = "not a Windows library (no MZ header)"; return false; }
    const quint32 off = quint32(quint8(dos[60])) | quint32(quint8(dos[61])) << 8 | quint32(quint8(dos[62])) << 16 | quint32(quint8(dos[63])) << 24;
    if (off < 64 || off > 4096 || !f.seek(off)) { *why = "not a Windows library (bad PE offset)"; return false; }
    QByteArray pe = f.read(6);
    if (pe.size() < 6 || pe.left(4) != QByteArray("PE\0\0", 4)) { *why = "not a Windows library (no PE signature)"; return false; }
    const int machine = quint8(pe[4]) | quint8(pe[5]) << 8;
    if (machine != 0x8664) { *why = "not an x64 library"; return false; }
    return true;
}

QString lastErrorText() {
    DWORD e = GetLastError();
    return QString("Windows error %1").arg(e);
}
}  // namespace

Result<std::shared_ptr<FluidSynthLibrary>> FluidSynthLibrary::load(const QString& path) {
    using R = Result<std::shared_ptr<FluidSynthLibrary>>;
    if (path.trimmed().isEmpty()) return R::fail("fluidsynth.not_configured", "no FluidSynth library configured");
    QFileInfo fi(path);
    if (fi.isRelative()) return R::fail("fluidsynth.library_missing", "the FluidSynth library path must be absolute");
    if (!fi.exists() || !fi.isFile() || fi.suffix().compare("dll", Qt::CaseInsensitive) != 0)
        return R::fail("fluidsynth.library_missing", "FluidSynth library not found (expected an existing .dll file)");
    const QString native = QDir::toNativeSeparators(fi.absoluteFilePath());
    if (QString why; !isX64PeImage(fi.absoluteFilePath(), &why))
        return R::fail("fluidsynth.load_failed", ("the FluidSynth library could not be loaded: " + why).toStdString());

    // No error dialogs for missing dependencies; dependencies resolve from the library's own directory and the
    // system directories only (not the current directory or PATH).
    DWORD oldMode = 0;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &oldMode);
    HMODULE h = LoadLibraryExW(reinterpret_cast<LPCWSTR>(native.utf16()), nullptr,
                               LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    const QString err = h ? QString() : lastErrorText();
    SetThreadErrorMode(oldMode, nullptr);
    if (!h) return R::fail("fluidsynth.load_failed", ("the FluidSynth library could not be loaded (" + err + ")").toStdString());

    std::shared_ptr<FluidSynthLibrary> lib(new FluidSynthLibrary());
    lib->self_ = lib;
    lib->module_ = h;
    lib->path_ = fi.absoluteFilePath();
    exporter::bindFluidApi(lib->api_, [h](const char* name) { return reinterpret_cast<void*>(GetProcAddress(h, name)); });
    auto missing = lib->api_.missing();
    if (!missing.empty()) {
        std::string list;
        for (const auto& m : missing) list += (list.empty() ? "" : ", ") + m;
        return R::fail("fluidsynth.entry_points_missing", "the library does not export the FluidSynth entry points: " + list);
    }
    const char* v = lib->api_.versionStr();
    lib->version_ = v ? QString::fromUtf8(v) : QString();
    if (exporter::fluidMajorVersion(lib->version_.toStdString()) < exporter::kMinFluidMajor)
        return R::fail("fluidsynth.version_unsupported", ("FluidSynth " + lib->version_ + " is not supported (2.0 or newer required)").toStdString());
    // Keep FluidSynth's own log output off stdout/stderr (it is optional in the table).
    if (auto setLog = reinterpret_cast<SetLogFn>(reinterpret_cast<void*>(GetProcAddress(h, "fluid_set_log_function"))))
        for (int level = 0; level <= 4; ++level) setLog(level, nullptr, nullptr);
    return lib;
}

FluidSynthLibrary::~FluidSynthLibrary() {
    if (module_) FreeLibrary(static_cast<HMODULE>(module_));
}
#else
// MG-990: Linux. The same checks in the same order: absolute existing file with a library name, image header for this
// platform, then dlopen with every dependency resolved at load time. Nothing is searched for or downloaded.
Result<std::shared_ptr<FluidSynthLibrary>> FluidSynthLibrary::load(const QString& path) {
    using R = Result<std::shared_ptr<FluidSynthLibrary>>;
    namespace nl = native;
    if (path.trimmed().isEmpty()) return R::fail("fluidsynth.not_configured", "no FluidSynth library configured");
    QFileInfo fi(path);
    if (fi.isRelative()) return R::fail("fluidsynth.library_missing", "the FluidSynth library path must be absolute");
    if (!fi.exists() || !fi.isFile() || !nl::hasLibraryFileName(fi.fileName(), nl::kHostLibraryFormat))
        return R::fail("fluidsynth.library_missing", "FluidSynth library not found (expected an existing .so file)");
    QFile f(fi.absoluteFilePath());
    if (!f.open(QIODevice::ReadOnly))
        return R::fail("fluidsynth.load_failed", "the FluidSynth library could not be loaded: the file cannot be read");
    if (const QString why = nl::libraryImageProblem(f.read(4096), nl::kHostLibraryFormat); !why.isEmpty())
        return R::fail("fluidsynth.load_failed", ("the FluidSynth library could not be loaded: " + why).toStdString());
    f.close();
    QString err;
    void* h = nl::openLibrary(fi.absoluteFilePath(), &err);
    if (!h) return R::fail("fluidsynth.load_failed", ("the FluidSynth library could not be loaded (" + err + ")").toStdString());

    std::shared_ptr<FluidSynthLibrary> lib(new FluidSynthLibrary());
    lib->self_ = lib;
    lib->module_ = h;
    lib->path_ = fi.absoluteFilePath();
    exporter::bindFluidApi(lib->api_, [h](const char* name) { return nl::librarySymbol(h, name); });
    auto missing = lib->api_.missing();
    if (!missing.empty()) {
        std::string list;
        for (const auto& m : missing) list += (list.empty() ? "" : ", ") + m;
        return R::fail("fluidsynth.entry_points_missing", "the library does not export the FluidSynth entry points: " + list);
    }
    const char* v = lib->api_.versionStr();
    lib->version_ = v ? QString::fromUtf8(v) : QString();
    if (exporter::fluidMajorVersion(lib->version_.toStdString()) < exporter::kMinFluidMajor)
        return R::fail("fluidsynth.version_unsupported", ("FluidSynth " + lib->version_ + " is not supported (2.0 or newer required)").toStdString());
    if (auto setLog = reinterpret_cast<SetLogFn>(nl::librarySymbol(h, "fluid_set_log_function")))
        for (int level = 0; level <= 4; ++level) setLog(level, nullptr, nullptr);
    return lib;
}

FluidSynthLibrary::~FluidSynthLibrary() { native::closeLibrary(module_); }
#endif

std::shared_ptr<const exporter::FluidApi> FluidSynthLibrary::api() const {
    auto self = self_.lock();
    return self ? std::shared_ptr<const exporter::FluidApi>(self, &api_) : nullptr;
}

// ---------------- settings ----------------
AudioBackendSettings AudioBackendSettings::load(QSettings& s) {
    AudioBackendSettings a;
    a.library = s.value("audio/fluidsynthLibrary").toString();
    a.soundFont = s.value("audio/soundFont").toString();
    a.gain = std::clamp(s.value("audio/fluidsynthGain", 0.6).toDouble(), 0.05, 2.0);
    auto src = exporter::instrumentSourceFromName(s.value("audio/instrumentSource", "automatic").toString().toStdString());
    a.source = src ? src.value() : exporter::InstrumentSource::Automatic;  // unknown values read as automatic
    return a;
}

void AudioBackendSettings::save(QSettings& s) const {
    s.setValue("audio/fluidsynthLibrary", library);
    s.setValue("audio/soundFont", soundFont);
    s.setValue("audio/fluidsynthGain", std::clamp(gain, 0.05, 2.0));
    s.setValue("audio/instrumentSource", QString::fromLatin1(exporter::instrumentSourceName(source)));
    s.sync();
}

QString defaultUserSoundFontManifest() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/soundfonts.json";
}

Status recordSoundFontApproval(const QString& manifestPath, const exporter::SoundFontInfo& info, const QString& license,
                               const QString& approver) {
    const QString lic = license.trimmed(), who = approver.trimmed();
    if (lic.isEmpty() || lic.compare("unknown", Qt::CaseInsensitive) == 0 || who.isEmpty())
        return Status::fail("soundfont.bad_entry", "an approval needs the reviewed license and the approver");
    if (info.sha256.size() != 64) return Status::fail("soundfont.bad_entry", "missing SoundFont fingerprint");
    Json root = Json::object();
    if (QFile::exists(manifestPath)) {
        auto text = readText(manifestPath.toStdString());
        if (!text) return text.error();
        auto parsed = Json::parse(text.value());
        if (!parsed || !parsed.value().isObject()) return Status::fail("soundfont.bad_manifest", "the approval manifest is not a JSON object");
        root = parsed.value();
    }
    auto existing = exporter::parseSoundFontManifest(root.dump());
    if (existing && exporter::findApproval(existing.value(), info.sha256)) return okStatus();
    const std::string file = QFileInfo(QString::fromStdString(info.path)).fileName().toStdString();
    Json e = Json::object();
    e["name"] = file;
    e["file"] = file;
    e["license"] = lic.toStdString();
    e["sha256"] = info.sha256;
    e["bytes"] = static_cast<std::int64_t>(info.bytes);
    e["approved"] = true;
    e["approver"] = who.toStdString();
    e["approved_on"] = QDate::currentDate().toString(Qt::ISODate).toStdString();
    Json arr = Json::array();
    for (const auto& old : root["soundfonts"].asArray()) arr.push(old);
    arr.push(e);
    root["schema"] = "midigenesis.soundfont-manifest";
    root["note"] = "User-local SoundFont approvals (MG-294). SoundFonts are user-installed and never bundled.";
    root["soundfonts"] = arr;
    if (auto check = exporter::parseSoundFontManifest(root.dump()); !check) return check.error();
    QDir().mkpath(QFileInfo(manifestPath).absolutePath());
    const std::string out = root.dump(2) + "\n";
    return midi::writeFileAtomic(manifestPath.toStdString(), std::vector<std::uint8_t>(out.begin(), out.end()));
}

// ---------------- resolution ----------------
namespace {
// MG-1347: a remembered fingerprint is reused only when the file still looks exactly as it did (size, modification,
// creation and metadata-change times) and the fingerprint was taken at least kRacyWindowMs after the last
// modification. A rewrite inside that window (one timestamp tick on coarse file systems) could keep every stamp, so
// such an entry is never trusted and the file is read again: an approval always follows the content.
constexpr qint64 kRacyWindowMs = 2000;
struct FileStamp {
    qint64 size = -1, modified = 0, created = 0, metaChanged = 0;
    bool operator==(const FileStamp&) const = default;
};
struct RememberedFingerprint {
    FileStamp stamp;
    qint64 takenAt = 0;
    exporter::SoundFontInfo info;
};
std::atomic<std::int64_t> gFingerprintReads{0};

qint64 msOrZero(const QDateTime& t) { return t.isValid() ? t.toMSecsSinceEpoch() : 0; }
FileStamp stampOf(const QFileInfo& fi) {
    return {fi.size(), msOrZero(fi.lastModified()), msOrZero(fi.birthTime()), msOrZero(fi.metadataChangeTime())};
}

Result<exporter::SoundFontInfo> fingerprint(const QString& path) {
    static QMutex mutex;
    static QHash<QString, RememberedFingerprint> cache;
    QFileInfo fi(path);
    const QString key = fi.absoluteFilePath();
    const FileStamp before = stampOf(fi);
    {
        QMutexLocker lock(&mutex);
        if (fi.exists())
            if (auto it = cache.constFind(key); it != cache.constEnd() && it->stamp == before && it->takenAt >= before.modified + kRacyWindowMs)
                return it->info;
    }
    const qint64 takenAt = QDateTime::currentMSecsSinceEpoch();
    ++gFingerprintReads;
    auto info = exporter::inspectSoundFont(path.toStdString());
    QFileInfo after(path);
    QMutexLocker lock(&mutex);
    // Remembered only when the file did not change while it was read; otherwise the next resolution reads it again.
    if (info && stampOf(after) == before) cache.insert(key, {before, takenAt, info.value()});
    else cache.remove(key);
    return info;
}

BackendResolution fallback(const QString& code, const QString& reason) {
    BackendResolution r;
    r.backend = std::make_shared<exporter::OscillatorBackend>();
    r.code = code;
    r.cause = reason;
    r.reason = reason + " - using the original oscillator instruments";
    return r;
}

std::vector<exporter::SoundFontEntry> manifestEntries(const QStringList& manifestFiles) {
    std::vector<exporter::SoundFontEntry> entries;
    for (const auto& mf : manifestFiles) {
        if (!QFile::exists(mf)) continue;
        auto text = readText(mf.toStdString());
        if (!text) continue;
        auto parsed = exporter::parseSoundFontManifest(text.value());
        if (parsed) entries.insert(entries.end(), parsed.value().begin(), parsed.value().end());
    }
    return entries;
}

// The MG-294 resolution (FluidSynth when configured, loadable, present, approved and loadable; else the oscillator).
BackendResolution resolveFluid(const AudioBackendSettings& s, const QStringList& manifestFiles) {
    if (s.library.trimmed().isEmpty())
        return fallback("fluidsynth.not_configured", "FluidSynth is not configured");
    auto lib = FluidSynthLibrary::load(s.library);
    if (!lib) return fallback(QString::fromStdString(lib.error().code), QString::fromStdString(lib.error().message));
    if (s.soundFont.trimmed().isEmpty()) return fallback("soundfont.missing", "no SoundFont configured");
    if (QFileInfo(s.soundFont).isRelative()) return fallback("soundfont.missing", "the SoundFont path must be absolute");
    auto info = fingerprint(s.soundFont);
    if (!info) return fallback(QString::fromStdString(info.error().code), QString::fromStdString(info.error().message));

    const std::vector<exporter::SoundFontEntry> entries = manifestEntries(manifestFiles);
    const QString sha = QString::fromStdString(info.value().sha256);
    const auto* approval = exporter::findApproval(entries, info.value().sha256);
    if (!approval)
        return fallback("soundfont.unapproved", QString("SoundFont %1 (SHA-256 %2...) is not approved; review its license and record the approval")
                                                     .arg(QFileInfo(s.soundFont).fileName(), sha.left(12)));
    auto api = lib.value()->api();
    // MG-1429: the first lossless spelling of the path that the library loads; the renderer gets that same spelling.
    auto spelling = chooseSoundFontSpelling(*api, s.soundFont, soundFontPathSpellings(s.soundFont));
    if (!spelling) return fallback(QString::fromStdString(spelling.error().code), QString::fromStdString(spelling.error().message));

    exporter::FluidSynthConfig cfg;
    cfg.libraryPath = lib.value()->path().toStdString();
    cfg.soundFontPath = spelling.value().bytes;
    cfg.gain = s.gain;
    cfg.soundFontLicence = approval->license;  // MG-3522: recorded beside sound files made with it
    BackendResolution r;
    r.backend = std::make_shared<exporter::FluidSynthBackend>(api, cfg, info.value().sha256);
    r.usingFluidSynth = true;
    r.code = "fluidsynth.ok";
    r.fluidVersion = lib.value()->version();
    r.soundFontSha256 = sha;
    r.soundFontLicense = QString::fromStdString(approval->license);
    r.soundFontApprover = QString::fromStdString(approval->approver);
    r.reason = QString("FluidSynth %1 with %2 (approved by %3, license %4)")
                   .arg(r.fluidVersion, QFileInfo(s.soundFont).fileName(), QString::fromStdString(approval->approver),
                        QString::fromStdString(approval->license));
    if (spelling.value().label != QLatin1String("as given")) r.reason += QString(", loaded through the %1").arg(spelling.value().label);
    return r;
}
}  // namespace

BackendResolution resolveBackend(const AudioBackendSettings& s, const QStringList& manifestFiles) {
    BackendResolution r;
    if (s.source == exporter::InstrumentSource::Oscillator) {
        // MG-514: nothing external is loaded or read when the musician chose the built-in oscillator.
        r.backend = std::make_shared<exporter::OscillatorBackend>();
        r.code = "instrument.oscillator_selected";
        r.reason = "the original oscillator instruments are selected (FluidSynth is not used)";
    } else {
        r = resolveFluid(s, manifestFiles);
    }
    exporter::FluidAvailability f;
    f.configured = s.configured();
    f.usable = r.usingFluidSynth;
    f.code = r.code.toStdString();
    f.reason = (r.cause.isEmpty() ? r.reason : r.cause).toStdString();
    const auto d = exporter::decideInstrumentSource(s.source, f);
    r.requested = s.source;
    r.fellBack = d.fellBack;
    r.banner = QString::fromStdString(d.banner);
    return r;
}

std::vector<exporter::SoundFontRights> approvedSoundFonts(const QStringList& manifestFiles) {
    return exporter::approvedSoundFonts(manifestEntries(manifestFiles));
}

std::int64_t soundFontFingerprintReads() { return gFingerprintReads.load(); }

Result<exporter::SoundFontInfo> soundFontFingerprint(const QString& path) { return fingerprint(path); }

// ---------------- MG-1429 path spellings ----------------
#ifdef _WIN32  // only the Windows short-path spelling needs it
namespace {
bool isAscii(const QString& s) {
    for (QChar ch : s)
        if (ch.unicode() > 127) return false;
    return true;
}
}  // namespace
#endif

std::vector<SoundFontSpelling> soundFontPathSpellings(const QString& path) {
    std::vector<SoundFontSpelling> out;
    const QString native = QDir::toNativeSeparators(path);
    auto add = [&out](const QString& label, std::string bytes) {
        if (bytes.empty()) return;
        for (const auto& o : out)
            if (o.bytes == bytes) return;
        out.push_back({label, std::move(bytes)});
    };
    add(QStringLiteral("as given"), native.toStdString());
#ifdef _WIN32
    if (!isAscii(native)) {
        const auto* wide = reinterpret_cast<LPCWSTR>(native.utf16());
        if (const DWORD n = GetShortPathNameW(wide, nullptr, 0); n > 0) {
            std::wstring buf(n, L'\0');
            const DWORD got = GetShortPathNameW(wide, buf.data(), n);
            if (got > 0 && got < n) {
                const QString shortPath = QString::fromWCharArray(buf.c_str(), int(got));
                if (isAscii(shortPath)) add(QStringLiteral("short path"), shortPath.toStdString());
            }
        }
        BOOL usedDefault = FALSE;
        const int len = int(native.size());
        if (const int bytes = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, wide, len, nullptr, 0, nullptr, &usedDefault);
            bytes > 0 && !usedDefault) {
            std::string ansi(std::size_t(bytes), '\0');
            WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, wide, len, ansi.data(), bytes, nullptr, &usedDefault);
            const int back = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, ansi.data(), bytes, nullptr, 0);
            std::wstring round(std::size_t(back > 0 ? back : 0), L'\0');
            if (back > 0) MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, ansi.data(), bytes, round.data(), back);
            if (!usedDefault && back > 0 && QString::fromWCharArray(round.c_str(), back) == native) add(QStringLiteral("system code page"), ansi);
        }
    }
#endif
    return out;
}

Result<SoundFontSpelling> chooseSoundFontSpelling(const exporter::FluidApi& api, const QString& path,
                                                  const std::vector<SoundFontSpelling>& spellings) {
    using R = Result<SoundFontSpelling>;
    Status last = Status::fail("soundfont.load_failed", "FluidSynth could not load the SoundFont");
    for (const auto& sp : spellings) {
        last = exporter::probeSoundFont(api, sp.bytes);
        if (last) return sp;
    }
    for (int i = 0; i < path.size(); ++i) {
        if (path[i].unicode() <= 127) continue;
        const QString ch = path.mid(i, path[i].isHighSurrogate() ? 2 : 1);
        return R::fail("soundfont.path_encoding",
                       QString("SoundFont %1 could not be loaded because its folder path contains the non-ASCII character '%2' that this "
                               "FluidSynth library cannot open; move it to a folder whose path uses plain letters")
                           .arg(QFileInfo(path).fileName(), ch)
                           .toStdString());
    }
    return last.error();
}

}  // namespace mg::qt
