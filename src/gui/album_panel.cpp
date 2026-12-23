// MG-1414 album panel.
// The album and studio headers come first: they use the word "slots" (album arc slots), which Qt's headers define as
// a keyword macro.
#include "midigenesis/workspace/album_store.h"
#include "studio_core.h"

#include "album_panel.h"

#include "accessible_naming.h"
#include "midigenesis/qt/transport.h"

#include <QFocusEvent>
#include <QFormLayout>
#include <QKeyEvent>
#include <QMediaDevices>
#include <QAudioDevice>
#include <QTimer>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
std::string s(const QString& t) { return t.toStdString(); }
constexpr const char* kRangeLabel = "album-boundary";  // MG-3946: the candidate audition label of a boundary range

// MG-3946: Enter on the boundary list plays the selected row again.
class ReplayOnEnter : public QObject {
public:
    ReplayOnEnter(QObject* parent, std::function<void()> run) : QObject(parent), run_(std::move(run)) {}
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::KeyPress) {
            const int key = static_cast<QKeyEvent*>(e)->key();
            if (key == Qt::Key_Return || key == Qt::Key_Enter) {
                run_();
                return true;
            }
        }
        return QObject::eventFilter(o, e);
    }

private:
    std::function<void()> run_;
};

// MG-3946: a list where only the person chooses a row. Qt makes the first row the current one when a list without one gets
// the focus (QAbstractItemView::focusInEvent asks moveCursor for it); here a row chooses a track or plays a range, so the
// focus alone must not do that. The keys, a click and setCurrentRow work as in every list; End goes to the last row, also when
// no row was chosen yet.
class ChosenRowList : public QListWidget {
public:
    using QListWidget::QListWidget;

protected:
    void focusInEvent(QFocusEvent* e) override {
        focusArrives_ = true;
        QListWidget::focusInEvent(e);
        focusArrives_ = false;
    }
    QModelIndex moveCursor(CursorAction action, Qt::KeyboardModifiers modifiers) override {
        if (focusArrives_) return {};
        if (action == MoveEnd && !currentIndex().isValid()) return model()->index(count() - 1, 0);
        return QListWidget::moveCursor(action, modifiers);
    }

private:
    bool focusArrives_ = false;
};
}  // namespace

AlbumPanel::AlbumPanel(StudioDocument* doc, QString projectDir, QWidget* parent) : QWidget(parent), doc_(doc), dir_(std::move(projectDir)) {
    setObjectName("albumPanel");
    setAccessibleName(tr("Album"));
    auto* root = new QVBoxLayout(this);
    tracks_ = new ChosenRowList(this);
    tracks_->setObjectName("albumTrackList");
    tracks_->setAccessibleName(tr("Album tracks in order"));
    root->addWidget(tracks_, 1);
    // MG-3946: the boundaries of the selected track; selecting one plays its range.
    boundaries_ = new ChosenRowList(this);
    boundaries_->setObjectName("albumBoundaryList");
    boundaries_->setAccessibleName(tr("Section boundaries of the selected track"));
    root->addWidget(boundaries_, 1);
    rangeTimer_ = new QTimer(this);
    rangeTimer_->setInterval(25);
    connect(rangeTimer_, &QTimer::timeout, this, [this] { checkRangeEnd(); });
    deviceCheck_ = [this] { return transport_ && (!transport_->useDevice() || !QMediaDevices::defaultAudioOutput().isNull()); };
    connect(tracks_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (refilling_ || row < 0) return;
        const QStringList ids = trackIds();
        if (row < ids.size()) selectTrack(ids[row]);
    });
    connect(boundaries_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (!refilling_ && row >= 0 && boundaries_->item(row)->data(Qt::UserRole).toInt() > 0) playBoundary(boundaries_->item(row)->data(Qt::UserRole).toInt());
    });
    boundaries_->installEventFilter(new ReplayOnEnter(boundaries_, [this] {
        const int row = boundaries_->currentRow();
        if (row >= 0 && boundaries_->item(row)->data(Qt::UserRole).toInt() > 0) playBoundary(boundaries_->item(row)->data(Qt::UserRole).toInt());
    }));

    auto* form = new QFormLayout;
    // Object names are set with literals at each widget (the UX inventory reads them).
    auto edit = [&](const QString& label, const QString& placeholder) {
        auto* e = new QLineEdit(this);
        e->setAccessibleName(label);
        e->setPlaceholderText(placeholder);
        form->addRow(label, e);
        return e;
    };
    title_ = edit(tr("Album title"), tr("Demo"));
    title_->setObjectName("albumTitle");
    keys_ = edit(tr("Album keys"), tr("C_major,A_minor"));
    keys_->setObjectName("albumKeys");
    mgl_ = edit(tr("Track MGL plan"), tr("path to a .mgl plan"));
    mgl_->setObjectName("albumTrackMgl");
    id_ = edit(tr("Track id"), tr("t1"));
    id_->setObjectName("albumTrackId");
    out_ = edit(tr("Export folder"), tr("an existing empty folder"));
    out_->setObjectName("albumExportFolder");
    root->addLayout(form);

    auto* buttons = new QHBoxLayout;
    auto button = [&](const QString& text) {
        auto* b = new QPushButton(text, this);
        b->setAccessibleName(text);
        buttons->addWidget(b);
        return b;
    };
    auto* create = button(tr("Create"));
    create->setObjectName("albumCreate");
    auto* add = button(tr("Add track"));
    add->setObjectName("albumAddTrack");
    auto* orderButton = button(tr("Order"));
    orderButton->setObjectName("albumOrder");
    auto* checkButton = button(tr("Check"));
    checkButton->setObjectName("albumCheck");
    auto* exportButton = button(tr("Export"));
    exportButton->setObjectName("albumExport");
    connect(create, &QPushButton::clicked, this, [this] { createAlbum(title_->text(), keys_->text()); });
    connect(add, &QPushButton::clicked, this, [this] { addTrack(mgl_->text(), id_->text()); });
    connect(orderButton, &QPushButton::clicked, this, [this] { order(true); });
    connect(checkButton, &QPushButton::clicked, this, [this] { check(); });
    connect(exportButton, &QPushButton::clicked, this, [this] { exportTo(out_->text()); });
    root->addLayout(buttons);

    status_ = new QPlainTextEdit(this);
    status_->setObjectName("albumStatus");
    status_->setAccessibleName(tr("Album command result"));
    status_->setReadOnly(true);
    status_->setTabChangesFocus(true);
    status_->setMaximumHeight(90);
    root->addWidget(status_);
    connect(doc_, &StudioDocument::changed, this, &AlbumPanel::refresh);
    refresh();
    exposeLabelTextTree(this);
}

void AlbumPanel::refresh() {
    releaseRange();  // MG-3946: a loaded range is never resumed after a change
    refilling_ = true;
    tracks_->clear();
    refilling_ = false;
    fillBoundaries();
    auto* service = doc_->workspaceService();
    if (!service) {
        tracks_->addItem(tr("No song workspace: open or create a project to make an album"));
        return;
    }
    ws::AlbumService albums(*service);
    auto head = albums.head();
    if (!head.ok() || !head.value()) {
        tracks_->addItem(tr("No album yet"));
        return;
    }
    const auto& al = head.value()->album;
    // MG-4154 (reading b): the song's own values with the plan beside them when they differ; a plan is never shown as the
    // song's value.
    const auto entries = albums.planEntries(al);
    refilling_ = true;  // the rows are rebuilt; the chosen track stays chosen
    for (std::size_t i = 0; i < al.tracks.size(); ++i) {
        const auto& t = al.tracks[i];
        tracks_->addItem(tr("%1. %2 (%3): %4, %5%6")
                             .arg(static_cast<int>(i + 1))
                             .arg(q(t.title), q(t.id), q(album::trackValuesText(entries[i])), q(t.slot),
                                  t.branch ? QString() : tr(", no music yet")));
    }
    if (al.tracks.empty()) tracks_->addItem(tr("Album '%1' has no tracks yet").arg(q(al.title)));
    refilling_ = false;
}

QStringList AlbumPanel::trackIds() const {
    QStringList ids;
    auto* service = doc_->workspaceService();
    if (!service) return ids;
    ws::AlbumService albums(*service);
    auto head = albums.head();
    if (head.ok() && head.value())
        for (const auto& t : head.value()->album.tracks) ids << q(t.id);
    return ids;
}

bool AlbumPanel::runCommand(const char* command, Json params, const QString& done) {
    auto* service = doc_->workspaceService();
    if (!service) {
        status_->setPlainText(tr("No song workspace: the album commands need an open project"));
        return false;
    }
    Json request = Json::object();
    request["command"] = command;
    request["params"] = std::move(params);
    studio::RequestOptions options;
    options.projectDir = s(dir_.isEmpty() ? doc_->workspaceFolder() : dir_);  // docked: the open workspace folder
    options.registry = &studio::builtinRegistry();
    options.store = &service->store();
    const auto ex = studio::executeRequest(studio::builtinRegistry(), *service, request, options);
    last_ = ex.envelope;
    if (ex.exit != 0) {
        const Json& e = ex.envelope["error"];
        status_->setPlainText(tr("%1 refused (%2): %3")
                                  .arg(QString::fromUtf8(command), q(e["code"].isString() ? e["code"].asString() : std::string()),
                                       q(e["message"].isString() ? e["message"].asString() : std::string())));
    } else {
        status_->setPlainText(done);
    }
    refresh();
    return ex.exit == 0;
}

bool AlbumPanel::createAlbum(const QString& title, const QString& keys) {
    Json p = Json::object();
    p["title"] = s(title);
    p["keys"] = s(keys);
    return runCommand("album create", std::move(p), tr("Album created"));
}

bool AlbumPanel::addTrack(const QString& mglPath, const QString& id) {
    Json p = Json::object();
    p["mgl"] = s(mglPath);
    p["id"] = s(id);
    if (!runCommand("album add-track", std::move(p), tr("Track %1 added").arg(id))) return false;
    // MG-4154 (reading b): say what the song holds beside the plan and what differs.
    if (auto* service = doc_->workspaceService()) {
        ws::AlbumService albums(*service);
        auto head = albums.head();
        if (head.ok() && head.value())
            for (const auto& t : head.value()->album.tracks)
                if (q(t.id) == id) status_->setPlainText(tr("Track %1 added: %2").arg(id, q(album::planEntryLine(album::planEntry(t)))));
    }
    return true;
}

bool AlbumPanel::order(bool apply) {
    Json p = Json::object();
    if (apply) p["apply"] = true;
    return runCommand("album order", std::move(p), apply ? tr("Album order stored") : tr("Album order proposed"));
}

bool AlbumPanel::check() {
    const bool ok = runCommand("album check", Json::object(), tr("Album checked"));
    if (ok) {
        const Json& r = last_["result"];
        if (r.isObject() && r["outcome"].isString()) status_->setPlainText(tr("Album check: %1 (guards, not quality)").arg(q(r["outcome"].asString())));
    }
    return ok;
}

bool AlbumPanel::exportTo(const QString& outDir) {
    Json p = Json::object();
    p["out"] = s(outDir);
    return runCommand("album export", std::move(p), tr("Album exported to %1").arg(outDir));
}

QString AlbumPanel::message() const { return status_->toPlainText(); }

// MG-3946 -----------------------------------------------------------------------------------------------------------

QString AlbumPanel::boundaryRowText(const analysis::BoundaryEntry& e) {
    QString t = tr("%1. %2 boundary at bar %3").arg(e.index).arg(q(e.kind)).arg(e.bar);
    if (e.kind == "declared") t += tr(": %1 to %2").arg(q(e.sectionBefore), q(e.sectionAfter));
    t += e.novelty ? tr(", novelty %1").arg(*e.novelty, 0, 'f', 2) : tr(", no novelty reading");
    return t;
}

std::optional<AlbumPanel::TrackSong> AlbumPanel::trackSong(const QString& id, QString* why) const {
    auto* service = doc_->workspaceService();
    if (!service) {
        *why = tr("No song workspace: open or create a project to make an album");
        return std::nullopt;
    }
    ws::AlbumService albums(*service);
    auto head = albums.head();
    if (!head.ok() || !head.value()) {
        *why = tr("No album yet");
        return std::nullopt;
    }
    const auto& album = head.value()->album;
    std::size_t pos = album.tracks.size();
    for (std::size_t i = 0; i < album.tracks.size(); ++i)
        if (q(album.tracks[i].id) == id) pos = i;
    auto inputs = albums.exportInputs(album);
    if (pos == album.tracks.size() || !inputs.ok() || pos >= inputs->size() || !inputs.value()[pos].score) {
        *why = tr("Track %1 has no music yet").arg(id);
        return std::nullopt;
    }
    return TrackSong{*inputs.value()[pos].score, inputs.value()[pos].revision};
}

void AlbumPanel::fillBoundaries() {
    refilling_ = true;
    boundaries_->clear();
    auto line = [this](const QString& text) {
        auto* item = new QListWidgetItem(text, boundaries_);
        item->setData(Qt::UserRole, 0);  // not playable
    };
    if (track_.isEmpty()) {
        line(tr("Select an album track to list its boundaries."));
    } else {
        QString why;
        const auto song = trackSong(track_, &why);
        if (!song) {
            line(why);
        } else {
            const auto report = analysis::boundaryReport(song->song);
            for (const auto& e : report.boundaries) {
                auto* item = new QListWidgetItem(boundaryRowText(e), boundaries_);
                item->setData(Qt::UserRole, e.index);
            }
            if (report.boundaries.empty()) line(tr("No boundaries in track %1").arg(track_));
        }
    }
    refilling_ = false;
}

bool AlbumPanel::selectTrack(const QString& id) {
    if (!trackIds().contains(id)) return false;
    releaseRange();
    track_ = id;
    fillBoundaries();
    return true;
}

QStringList AlbumPanel::boundaryRows() const {
    QStringList rows;
    for (int i = 0; i < boundaries_->count(); ++i) rows << boundaries_->item(i)->text();
    return rows;
}

void AlbumPanel::releaseRange() {
    rangeTimer_->stop();
    if (transport_ && transport_->isOwner(transport::TransportOwner::CandidateAudition) &&
        transport_->snapshot().label == kRangeLabel)
        transport_->release(transport::TransportOwner::CandidateAudition);
    played_.reset();
    rangeLength_ = 0.0;
}

bool AlbumPanel::playBoundary(int k) {
    const QString refused =
        tr("Not played: no audio output device is available. Connect or turn on an audio output, then select the boundary again.");
    // The check runs before the transport is claimed: a refusal never replaces what another part of the studio holds.
    if (!transport_ || !deviceCheck_ || !deviceCheck_()) {
        status_->setPlainText(refused);
        return false;
    }
    QString why;
    const auto song = trackSong(track_, &why);
    if (!song) {
        status_->setPlainText(why);
        return false;
    }
    const auto report = analysis::boundaryReport(song->song);
    auto range = analysis::boundaryPlayRange(song->song, report, k);
    if (!range.ok()) {
        status_->setPlainText(tr("Not played: %1").arg(q(range.error().message)));
        return false;
    }
    releaseRange();
    const QString key = QString("album-boundary:%1:%2:%3").arg(track_).arg(k).arg(q(song->revision));
    auto loaded = transport_->claimAndLoad(transport::TransportOwner::CandidateAudition, kRangeLabel, key,
                                           analysis::boundaryExcerpt(song->song, range.value()));
    if (!loaded.ok()) {
        status_->setPlainText(tr("Not played: %1").arg(q(loaded.error().message)));
        return false;
    }
    transport_->seek(0.0);
    auto started = transport_->play();
    if (!started.ok()) {
        transport_->release(transport::TransportOwner::CandidateAudition);
        status_->setPlainText(started.error().code == "playback.no_device" ? refused : tr("Not played: %1").arg(q(started.error().message)));
        return false;
    }
    const auto& g = range.value().region;
    played_ = range.value();
    rangeLength_ = g.contextEndSeconds - g.contextStartSeconds;
    status_->setPlainText(tr("Playing boundary %1: bars %2 to %3 of track %4.%5")
                              .arg(k)
                              .arg(g.contextFromBar)
                              .arg(g.contextToBar)
                              .arg(track_, range.value().clamped ? tr(" (clamped at the song's edge)") : QString()));
    rangeTimer_->start();
    return true;
}

bool AlbumPanel::checkRangeEnd() {
    if (!played_ || !transport_) {
        rangeTimer_->stop();
        return false;
    }
    if (!transport_->isOwner(transport::TransportOwner::CandidateAudition) || transport_->snapshot().label != kRangeLabel) {
        rangeTimer_->stop();
        played_.reset();
        status_->setPlainText(tr("Stopped: another part of the studio is using the player."));
        return false;
    }
    const auto snap = transport_->snapshot();
    if (snap.position + 1e-9 < rangeLength_ && snap.state != transport::PlayState::Stopped) return false;
    transport_->stop();
    rangeTimer_->stop();
    return true;
}

}  // namespace mg::gui
