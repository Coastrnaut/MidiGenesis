#include "global_transport_bar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QTimer>
#include <QToolButton>

#include "accessible_naming.h"
#include "fit_label.h"
#include "semantic_icons.h"
#include "mainwindow.h"

namespace mg::gui {

using mg::shell::CommandSource;

namespace {
QToolButton* button(QWidget* parent, const QString& name, const QString& text, const QString& spoken, const QString& tip) {
    auto* b = new QToolButton(parent);
    b->setObjectName(name);
    b->setText(text);
    b->setAccessibleName(spoken);
    b->setToolTip(tip);
    b->setToolButtonStyle(Qt::ToolButtonTextOnly);
    b->setFocusPolicy(Qt::TabFocus);
    return b;
}
QLabel* readoutLabel(QWidget* parent, const QString& name, const QString& caption, bool elides = false) {
    // MG-402: secondary readouts elide in a narrow window (whole text kept as the spoken name); the position never does.
    QLabel* l = elides ? new FitLabel(parent) : new QLabel(parent);
    l->setObjectName(name);
    l->setAccessibleDescription(caption);
    l->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
    l->setFocusPolicy(Qt::NoFocus);
    return l;
}
}  // namespace

GlobalTransportBar::GlobalTransportBar(MainWindow* window, QWidget* parent) : QWidget(parent), w_(window) {
    setObjectName(QStringLiteral("globalTransport"));
    setAccessibleName(tr("Transport"));
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    start_ = button(this, QStringLiteral("transportToStart"), tr("To start"), tr("Return to start"), tr("Return to the start of the song"));
    play_ = button(this, QStringLiteral("transportPlay"), tr("Play"), tr("Play or pause"), tr("Play or pause the song (Space)"));
    stop_ = button(this, QStringLiteral("transportStop"), tr("Stop"), tr("Stop playback"), tr("Stop (period)"));
    loop_ = button(this, QStringLiteral("transportLoop"), tr("Loop"), tr("Loop"), tr("Loop the selected bars, or the whole song (Ctrl+L)"));
    loop_->setCheckable(true);
    // MG-403: the MG-312 icons beside the words (shape, word and colour together; never the icon alone).
    setSemanticIcon(play_, QStringLiteral("play"));
    setSemanticIcon(stop_, QStringLiteral("stop"));
    setSemanticIcon(loop_, QStringLiteral("loop"));
    seek_ = new QSlider(Qt::Horizontal, this);
    seek_->setObjectName(QStringLiteral("transportSeek"));
    seek_->setAccessibleName(tr("Playback position"));
    seek_->setRange(0, 1000);
    seek_->setMinimumWidth(80);  // MG-402: fits the 1280x720 header
    seek_->setFocusPolicy(Qt::TabFocus);
    position_ = readoutLabel(this, QStringLiteral("transportPosition"), tr("Position (bar.beat.tick)"));
    tempo_ = readoutLabel(this, QStringLiteral("transportTempo"), tr("Tempo at the playhead"), true);
    key_ = readoutLabel(this, QStringLiteral("transportKey"), tr("Key at the playhead"), true);
    meter_ = readoutLabel(this, QStringLiteral("transportMeter"), tr("Meter at the playhead"), true);
    state_ = readoutLabel(this, QStringLiteral("transportState"), tr("Transport state"), true);
    for (QWidget* x : std::initializer_list<QWidget*>{start_, play_, stop_, loop_, seek_, position_, tempo_, key_, meter_, state_}) row->addWidget(x);
    row->addStretch(1);

    connect(play_, &QToolButton::clicked, this, [this] { w_->presentation()->dispatch(QStringLiteral("actionPlay"), CommandSource::Button); refresh(); });
    connect(stop_, &QToolButton::clicked, this, [this] { w_->presentation()->dispatch(QStringLiteral("actionStop"), CommandSource::Button); refresh(); });
    connect(start_, &QToolButton::clicked, this, [this] { w_->presentation()->dispatch(QStringLiteral("actionTransportToStart"), CommandSource::Button); refresh(); });
    connect(loop_, &QToolButton::clicked, this, [this] { w_->presentation()->dispatch(QStringLiteral("actionTransportLoop"), CommandSource::Button); refresh(); });
    connect(seek_, &QSlider::sliderPressed, this, [this] { seeking_ = true; });
    connect(seek_, &QSlider::sliderReleased, this, [this] { seeking_ = false; });
    connect(seek_, &QSlider::actionTriggered, this, [this](int) {
        // user input only (keys, clicks, drags); programmatic setValue does not trigger actions
        QTimer::singleShot(0, this, [this] {
            auto snap = w_->transport()->snapshot();
            if (snap.owner == transport::TransportOwner::Song && snap.duration > 0)
                w_->transport()->seek(snap.duration * seek_->value() / 1000.0);
            refresh();
        });
    });
    tick_ = new QTimer(this);
    tick_->setInterval(100);
    connect(tick_, &QTimer::timeout, this, &GlobalTransportBar::refresh);
    connect(w_->transport(), &qt::TransportService::stateChanged, this, &GlobalTransportBar::refresh);
    connect(w_->transport(), &qt::TransportService::ownerChanged, this, &GlobalTransportBar::refresh);
    connect(w_->document(), &StudioDocument::changed, this, &GlobalTransportBar::refresh);
    refresh();
}

void GlobalTransportBar::refresh() {
    const auto snap = w_->transport()->snapshot();
    readout_ = mg::shell::transportReadout(w_->document()->comp(), snap);
    const bool playing = snap.state == transport::PlayState::Playing;
    play_->setText(playing ? tr("Pause") : tr("Play"));
    position_->setText(QString::fromStdString(readout_.position));
    tempo_->setText(QString::fromStdString(readout_.tempo));
    key_->setText(QString::fromStdString(readout_.key));
    meter_->setText(QString::fromStdString(readout_.meter));
    state_->setText(QString::fromStdString(readout_.state + (readout_.stale ? " (song changed)" : "")));
    loop_->setChecked(snap.owner == transport::TransportOwner::Song && snap.loopEnd > snap.loopStart);
    const bool songLoaded = snap.owner == transport::TransportOwner::Song && snap.duration > 0;
    seek_->setEnabled(songLoaded);
    if (!seeking_) {
        const QSignalBlocker b(seek_);
        seek_->setValue(songLoaded ? int(1000.0 * snap.position / snap.duration) : 0);
    }
    setAccessibleDescription(QString::fromStdString(readout_.text()));
    if (playing && !tick_->isActive()) tick_->start();
    if (!playing && tick_->isActive()) tick_->stop();
    emit playheadMoved(static_cast<qint64>(readout_.tick));
}

}  // namespace mg::gui
