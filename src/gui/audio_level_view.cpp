// MG-1658: audio level per bar beside the Energy curve (offline FluidSynth render on request).
#include "audio_level_view.h"

#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#include "document.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::gui {

// The per-bar levels as a polyline from the floor (-96 dBFS, bottom) to 0 dBFS (top).
class AudioLevelCurve : public QWidget {
public:
    explicit AudioLevelCurve(QWidget* parent) : QWidget(parent) {
        setObjectName(QStringLiteral("audioLevelCurve"));
        setAccessibleName(tr("Audio level curve"));
        setAccessibleDescription(tr("Audio level per bar in dBFS; the same values are listed below"));
        setMinimumSize(160, 80);
    }
    void setLevels(std::vector<mg::exporter::BarAudioLevel> levels, bool dim) {
        levels_ = std::move(levels);
        dim_ = dim;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), palette().base());
        if (levels_.empty()) return;
        const double floor = mg::exporter::kAudioLevelFloorDbfs;
        const QRectF r = QRectF(rect()).adjusted(4, 4, -4, -4);
        QPolygonF line;
        for (std::size_t i = 0; i < levels_.size(); ++i) {
            const double x = r.left() + r.width() * (levels_.size() == 1 ? 0.5 : double(i) / double(levels_.size() - 1));
            const double y = r.bottom() - r.height() * (levels_[i].dbfs - floor) / -floor;
            line << QPointF(x, y);
        }
        QPen pen(palette().color(dim_ ? QPalette::Disabled : QPalette::Active, QPalette::Text), 2, dim_ ? Qt::DashLine : Qt::SolidLine);
        p.setPen(pen);
        p.drawPolyline(line);
    }

private:
    std::vector<mg::exporter::BarAudioLevel> levels_;
    bool dim_ = false;
};

AudioLevelView::AudioLevelView(StudioDocument* doc, BackendProvider provider, QWidget* parent)
    : QWidget(parent), doc_(doc), provider_(std::move(provider)) {
    setObjectName(QStringLiteral("audioLevelView"));
    setAccessibleName(tr("Audio level"));
    auto* root = new QVBoxLayout(this);
    caption_ = new QLabel(QString::fromUtf8(mg::exporter::kAudioLevelCaption), this);
    caption_->setObjectName(QStringLiteral("audioLevelCaption"));
    caption_->setWordWrap(true);
    measure_ = new QPushButton(tr("Measure audio level"), this);
    measure_->setObjectName(QStringLiteral("audioLevelMeasure"));
    measure_->setAccessibleName(tr("Measure audio level"));
    measure_->setAccessibleDescription(tr("Renders the song offline with the FluidSynth SoundFont and measures the level of each bar"));
    measure_->setToolTip(measure_->accessibleDescription());
    settings_ = new QLabel(this);
    settings_->setObjectName(QStringLiteral("audioLevelSettings"));
    settings_->setWordWrap(true);
    status_ = new QLabel(tr("Not measured. Rendering happens only when you press Measure audio level."), this);
    status_->setObjectName(QStringLiteral("audioLevelStatus"));
    status_->setWordWrap(true);
    curve_ = new AudioLevelCurve(this);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("audioLevelList"));
    list_->setAccessibleName(tr("Audio level per bar"));
    root->addWidget(caption_);
    root->addWidget(measure_);
    root->addWidget(settings_);
    root->addWidget(status_);
    root->addWidget(curve_, 1);
    root->addWidget(list_, 1);
    connect(measure_, &QPushButton::clicked, this, [this] { measure(); });
    if (doc_) connect(doc_, &StudioDocument::changed, this, [this] { songChanged(); });
}

bool AudioLevelView::measure() {
    const auto backend = provider_ ? provider_() : nullptr;
    if (!backend) {
        measurement_.reset();
        status_->setText(tr("Audio level needs the FluidSynth render with an approved SoundFont: no instrument backend is set up"));
        showLevels();
        return false;
    }
    status_->setText(tr("Rendering..."));
    const Composition song = doc_->comp();
    auto m = mg::exporter::measureAudioLevel(song, *backend);
    if (!m) {
        measurement_.reset();
        status_->setText(QString::fromStdString(m.error().message));
        showLevels();
        return false;
    }
    measurement_ = std::move(m.value());
    fingerprint_ = mg::tl::songFingerprint(song);
    outOfDate_ = false;
    status_->setText(tr("Measured %n bar(s).", nullptr, int(measurement_->bars.size())));
    showLevels();
    return true;
}

void AudioLevelView::songChanged() {
    if (!measurement_ || outOfDate_) return;
    if (mg::tl::songFingerprint(doc_->comp()) == fingerprint_) return;
    outOfDate_ = true;
    status_->setText(tr("Out of date: the song changed since this render; measure again."));
    showLevels();
}

QString AudioLevelView::statusText() const { return status_->text(); }
QString AudioLevelView::settingsText() const { return settings_->text(); }

void AudioLevelView::showLevels() {
    list_->clear();
    if (!measurement_) {
        settings_->clear();
        curve_->setLevels({}, false);
        return;
    }
    settings_->setText(QString::fromStdString(measurement_->settingsText()));
    for (const auto& l : measurement_->bars)
        list_->addItem(l.silent ? tr("bar %1: silent").arg(l.bar + 1) : tr("bar %1: %2 dBFS").arg(l.bar + 1).arg(l.dbfs, 0, 'f', 1));
    curve_->setLevels(measurement_->bars, outOfDate_);
}

}  // namespace mg::gui
