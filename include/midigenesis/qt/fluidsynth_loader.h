#pragma once
// MG-294 run-time loading of a user-installed FluidSynth library and selection of the synth backend with a reason.
// The library is loaded only from the absolute path the user configured (its own directory and system directories
// are searched for its dependencies; the current directory and PATH are not). Nothing is downloaded or bundled and
// no network is used. Without a configured, loadable library AND an approved SoundFont the original oscillator is
// used (MG-098 fallback) and the reason says why.
#include <QSettings>
#include <QString>
#include <QStringList>
#include <memory>

#include "midigenesis/core/result.h"
#include "midigenesis/export/fluidsynth.h"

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
    bool configured() const { return !library.isEmpty() || !soundFont.isEmpty(); }
    static AudioBackendSettings load(QSettings& s);
    void save(QSettings& s) const;
};

// Per-user approval manifest (same schema as models/manifests/soundfonts.json).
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
};
// Manifests that do not exist are skipped; unparsable manifests are treated as having no approvals.
BackendResolution resolveBackend(const AudioBackendSettings& s, const QStringList& manifestFiles);

}  // namespace mg::qt
