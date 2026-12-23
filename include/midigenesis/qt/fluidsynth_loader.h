#pragma once
// MG-294 run-time loading of a user-installed FluidSynth library and selection of the synth backend with a reason.
// The library is loaded only from the absolute path the user configured (its own directory and system directories
// are searched for its dependencies; the current directory and PATH are not). Nothing is downloaded or bundled and
// no network is used. Without a configured, loadable library AND an approved SoundFont the original oscillator is
// used (MG-098 fallback) and the reason says why.
#include <QSettings>
#include <QString>
#include <QStringList>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/instrument_source.h"

namespace mg::qt {

class FluidSynthLibrary {
public:
    // Errors: fluidsynth.not_configured (empty), fluidsynth.library_missing (relative, absent, not a .dll file),
    // fluidsynth.load_failed, fluidsynth.entry_points_missing, fluidsynth.version_unsupported (major < 2).
    static Result<std::shared_ptr<FluidSynthLibrary>> load(const QString& absolutePath);
    ~FluidSynthLibrary();
    FluidSynthLibrary(const FluidSynthLibrary&) = delete;
    FluidSynthLibrary& operator=(const FluidSynthLibrary&) = delete;
    // The entry-point table; the returned pointer keeps the library loaded while it is referenced.
    std::shared_ptr<const exporter::FluidApi> api() const;
    QString path() const { return path_; }
    QString version() const { return version_; }

private:
    FluidSynthLibrary() = default;
    void* module_ = nullptr;
    QString path_, version_;
    exporter::FluidApi api_;
    std::weak_ptr<FluidSynthLibrary> self_;
};

struct AudioBackendSettings {
    QString library;    // audio/fluidsynthLibrary
    QString soundFont;  // audio/soundFont
    double gain = 0.6;  // audio/fluidsynthGain, 0.05..2.0
    // MG-514 audio/instrumentSource: automatic (default, the MG-294 behaviour), oscillator or fluidsynth.
    exporter::InstrumentSource source = exporter::InstrumentSource::Automatic;
    bool configured() const { return !library.isEmpty() || !soundFont.isEmpty(); }
    static AudioBackendSettings load(QSettings& s);
    void save(QSettings& s) const;
};

// Per-user approval manifest (schema midigenesis.soundfont-manifest; no SoundFont manifest is shipped).
QString defaultUserSoundFontManifest();
// Adds (or keeps) an approved entry for the SoundFont fingerprint. License and approver are required
// (soundfont.bad_entry otherwise). Only ever called on an explicit user action.
Status recordSoundFontApproval(const QString& manifestPath, const exporter::SoundFontInfo& info, const QString& license,
                               const QString& approver);

struct BackendResolution {
    std::shared_ptr<const exporter::SynthBackend> backend;  // never null
    bool usingFluidSynth = false;
    QString code;    // fluidsynth.ok or the fallback cause
    QString reason;  // human-readable
    QString fluidVersion;
    QString soundFontSha256;
    // MG-514 explicit source choice and visible fallback.
    exporter::InstrumentSource requested = exporter::InstrumentSource::Automatic;
    bool fellBack = false;   // the requested FluidSynth (explicit, or a configured automatic) could not be used
    QString banner;          // always set: what plays and, on fallback, why
    QString cause;           // the FluidSynth cause without the "using the oscillator" suffix
    QString soundFontLicense, soundFontApprover;  // from the recorded approval, when FluidSynth is used
};
// Manifests that do not exist are skipped; unparsable manifests are treated as having no approvals. With
// source=oscillator nothing external is loaded or read (instrument.oscillator_selected).
BackendResolution resolveBackend(const AudioBackendSettings& s, const QStringList& manifestFiles);
// MG-514: the approved SoundFonts of the given manifests (rights as recorded by the musician; missing or unparsable
// manifests contribute nothing), deduplicated by SHA-256.
std::vector<exporter::SoundFontRights> approvedSoundFonts(const QStringList& manifestFiles);
// MG-1347: the number of full SoundFont reads made for fingerprints in this process (read-only, for checks). A
// remembered fingerprint is reused only when the file's size, modification, creation and metadata-change times all
// match and it was taken at least 2 s after the modification time; otherwise the file is read again, so an approval
// always follows the content.
std::int64_t soundFontFingerprintReads();
// MG-4052: the SoundFont's fingerprint under that same rule (one look at size and times for a settled file, a full read
// otherwise); the studio compares it with the one of its last resolution before every use. Errors as inspectSoundFont
// (soundfont.missing, ...).
Result<exporter::SoundFontInfo> soundFontFingerprint(const QString& path);

// MG-1429: the lossless ways of naming one SoundFont file to a FluidSynth library. The first entry is always the path
// as given (UTF-8, native separators). On Windows, for a path with a character above code 127, older FluidSynth builds
// open the bytes with the ANSI code page, so two more spellings may follow: "short path" (the 8.3 name, only when it
// exists and is pure ASCII) and "system code page" (only when converting it back gives exactly the original path, so
// no best-fit substitute can name another file). Duplicates are dropped. Linux and macOS: the path as given only.
struct SoundFontSpelling {
    QString label;      // "as given", "short path" or "system code page"
    std::string bytes;  // what the library receives
};
std::vector<SoundFontSpelling> soundFontPathSpellings(const QString& path);
// Probes each spelling in order and returns the first the library loads. When none loads: soundfont.path_encoding for a
// path with a non-ASCII character (the message names the file and the first such character and suggests a folder with
// plain letters), else the probe's own error (soundfont.load_failed). Call only for an existing, approved SoundFont.
Result<SoundFontSpelling> chooseSoundFontSpelling(const exporter::FluidApi& api, const QString& path,
                                                  const std::vector<SoundFontSpelling>& spellings);

}  // namespace mg::qt
