#pragma once
// MG-1658 (CAP-0237 AC-1): audio level per bar, drawn beside (never replacing) the Energy curve panel's MIDI proxies.
// Renders only on "Measure audio level" with the studio's FluidSynth backend and approved SoundFont; a song change marks
// the result out of date and never starts a render.
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include <QWidget>

#include "midigenesis/export/audio_level.h"

class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

class StudioDocument;
class AudioLevelCurve;

class AudioLevelView : public QWidget {
    Q_OBJECT
public:
    using BackendProvider = std::function<std::shared_ptr<const mg::exporter::SynthBackend>()>;
    AudioLevelView(StudioDocument* doc, BackendProvider provider, QWidget* parent = nullptr);
    void setBackendProvider(BackendProvider provider) { provider_ = std::move(provider); }
    bool measure();  // the "Measure audio level" command; true when levels are shown
    const std::optional<mg::exporter::AudioLevelMeasurement>& measurement() const { return measurement_; }
    bool outOfDate() const { return outOfDate_; }
    QString statusText() const;
    QString settingsText() const;

private:
    void songChanged();
    void showLevels();
    StudioDocument* doc_;
    BackendProvider provider_;
    std::optional<mg::exporter::AudioLevelMeasurement> measurement_;
    std::string fingerprint_;
    bool outOfDate_ = false;
    QLabel* caption_ = nullptr;
    QPushButton* measure_ = nullptr;
    QLabel* settings_ = nullptr;
    QLabel* status_ = nullptr;
    AudioLevelCurve* curve_ = nullptr;
    QListWidget* list_ = nullptr;
};

}  // namespace mg::gui
