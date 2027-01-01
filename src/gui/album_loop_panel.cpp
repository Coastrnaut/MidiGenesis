// MG-1596: the album loop panel. See album_loop_panel.h.
// The composer headers come before every Qt header: album.h has a member named `slots` (a Qt keyword macro).
#include "midigenesis/composer/album_loop_view.h"
#include "midigenesis/composer/autonomous_album.h"
#include "midigenesis/orchestration/autonomy_log.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/album_record.h"

#include "album_loop_panel.h"

#include <QFile>
#include <algorithm>
#include <exception>
#include <memory>
#include <utility>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }

// MG-4262: a warning "code: sentence" with the sentence first and the code behind it, as in the decision log.
QString warningText(const QString& warning) {
    const qsizetype at = warning.indexOf(QStringLiteral(": "));
    if (at <= 0 || warning.left(at).contains(QLatin1Char(' '))) return warning;
    return warning.mid(at + 2) + QStringLiteral(" [") + warning.left(at) + QLatin1Char(']');
}
}  // namespace

AlbumLoopPanel::AlbumLoopPanel(ws::WorkspaceService* song, StoreFactory workerStore, QWidget* parent)
    : QWidget(parent), song_(song), workerStore_(std::move(workerStore)) {
    setObjectName(QStringLiteral("albumLoopPanel"));
    auto* lay = new QVBoxLayout(this);
    brief_ = new QLineEdit(this);
    brief_->setObjectName(QStringLiteral("albumLoopBrief"));
    brief_->setAccessibleName(tr("Album brief file"));
    brief_->setPlaceholderText(tr("Album brief (mg.auto.album_brief/1) file"));
    runButton_ = new QPushButton(tr("Run album loop"), this);
    runButton_->setObjectName(QStringLiteral("albumLoopRun"));
    runButton_->setAccessibleName(tr("Run album loop"));
    curve_ = new QListWidget(this);
    curve_->setObjectName(QStringLiteral("albumLoopCurve"));
    curve_->setAccessibleName(tr("Anytime curve"));
    decisions_ = new QListWidget(this);
    decisions_->setObjectName(QStringLiteral("albumLoopDecisions"));
    decisions_->setAccessibleName(tr("Decision log"));
    faults_ = new QListWidget(this);
    faults_->setObjectName(QStringLiteral("albumLoopFaults"));
    faults_->setAccessibleName(tr("Fault counts"));
    notesTitle_ = new QLabel(tr("Missing songs and warnings"), this);
    notes_ = new QListWidget(this);
    notes_->setObjectName(QStringLiteral("albumLoopNotes"));
    notes_->setAccessibleName(tr("Missing songs and warnings"));
    notes_->setWordWrap(true);
    notesTitle_->hide();
    notes_->hide();
    status_ = new QLabel(tr("No album run yet."), this);
    status_->setObjectName(QStringLiteral("albumLoopStatus"));
    status_->setAccessibleName(tr("Album loop status"));
    status_->setWordWrap(true);
    lay->addWidget(brief_);
    lay->addWidget(runButton_);
    lay->addWidget(new QLabel(tr("Anytime curve (one point per album check)"), this));
    lay->addWidget(curve_);
    lay->addWidget(new QLabel(tr("Decision log"), this));
    lay->addWidget(decisions_);
    lay->addWidget(new QLabel(tr("Fault counts"), this));
    lay->addWidget(faults_);
    lay->addWidget(notesTitle_);
    lay->addWidget(notes_);
    lay->addWidget(status_);
    timer_ = new QTimer(this);
    timer_->setInterval(250);
    connect(timer_, &QTimer::timeout, this, &AlbumLoopPanel::refresh);
    connect(runButton_, &QPushButton::clicked, this, [this] { start(); });
}

AlbumLoopPanel::~AlbumLoopPanel() {
    if (thread_) thread_->wait();
}

void AlbumLoopPanel::setBriefPath(const QString& path) { brief_->setText(path); }
void AlbumLoopPanel::setRefreshIntervalMs(int ms) { timer_->setInterval(ms < 0 ? 0 : ms); }
QString AlbumLoopPanel::statusText() const { return status_->text(); }
QString AlbumLoopPanel::outcomeText(const QString& outcome) {
    return outcome == QStringLiteral("tracks_missing") ? tr("not every track has a song") : outcome;
}

int AlbumLoopPanel::highestAlbumRun() {
    if (!song_) return 0;
    auto s = ws::WorkspaceService::open(song_->store());
    if (!s.ok()) return 0;
    auto b = s.value().branches();
    if (!b.ok()) return 0;
    const std::string prefix = composer::kAlbumBranchPrefix;
    int last = 0;
    for (const auto& r : b.value()) {
        if (r.name.rfind(prefix, 0) != 0) continue;
        const std::string tail = r.name.substr(prefix.size());
        std::size_t k = 0;
        while (k < tail.size() && k < 6 && tail[k] >= '0' && tail[k] <= '9') ++k;
        if (k > 0 && (k == tail.size() || tail[k] == '/')) last = std::max(last, std::stoi(tail.substr(0, k)));
    }
    return last;
}

bool AlbumLoopPanel::start() {
    auto refuse = [this](const QString& why) {
        status_->setText(tr("Not started: %1. Nothing was written.").arg(why));
        return false;
    };
    if (thread_) return refuse(tr("an album run is already going"));
    if (!song_ || !workerStore_) return refuse(tr("no writable song workspace is open"));
    QFile f(brief_->text());
    if (brief_->text().isEmpty() || !f.open(QIODevice::ReadOnly)) return refuse(tr("the album brief file cannot be read"));
    auto j = Json::parse(f.readAll().toStdString());
    if (!j.ok()) return refuse(tr("the album brief is not JSON (%1)").arg(q(j.error().message)));
    auto o = composer::albumRunOptionsFromBrief(j.value());
    if (!o.ok()) return refuse(tr("the album brief is refused (%1: %2)").arg(q(o.error().code), q(o.error().message)));
    composer::AlbumRunOptions opts = o.value();
    opts.provider = "offline";        // offline only: nothing is sent
    opts.stop.maxIterations = 2;      // song-loop iterations per track (spec clarification)
    opts.guardPadBass = !padBassGuard_ || padBassGuard_();  // MG-1544
    opts.keyRecheck = orch::KeyRecheckRule::ScaleShareV2;  // MG-4237: the studio window names the new key rule
    if (auto v = composer::validateAlbumRunOptions(opts); !v.ok())
        return refuse(tr("the album brief is refused (%1: %2)").arg(q(v.error().code), q(v.error().message)));

    baseRun_ = highestAlbumRun();
    run_ = 0;
    refreshes_ = 0;
    outcome_.clear();
    view_ = Json();
    curve_->clear();
    decisions_->clear();
    faults_->clear();
    notes_->clear();
    notes_->hide();
    notesTitle_->hide();
    runButton_->setEnabled(false);
    status_->setText(tr("Running the album loop offline on draft branches..."));
    StoreFactory factory = workerStore_;
    const auto given = std::make_shared<const composer::AlbumRunOptions>(std::move(opts));
    runOptions_ = given;
    thread_ = QThread::create([this, factory, given, notes = song_->storedHereNotes()] {  // MG-1835: saves of this window
        bool ok = false;
        int run = 0;
        QString outcome, error;
        try {
            auto st = factory();
            if (!st.ok()) {
                error = q(st.error().code + ": " + st.error().message);
            } else {
                auto r = composer::runAlbumOnStore(*st.value(), *given, notes);
                if (r.ok()) {
                    ok = true;
                    run = r.value().run;
                    outcome = q(r.value().outcome);
                } else {
                    error = q(r.error().code + ": " + r.error().message);
                }
            }
        } catch (const std::exception& e) {  // never take the studio down from the worker thread
            ok = false;
            error = QStringLiteral("album.loop.failed: ") + QString::fromUtf8(e.what());
        }
        QMetaObject::invokeMethod(this, [this, ok, run, outcome, error] { onDone(ok, run, outcome, error); }, Qt::QueuedConnection);
    });
    thread_->start();
    timer_->start();
    return true;
}

bool AlbumLoopPanel::refresh() {
    if (!song_) return false;
    auto s = ws::WorkspaceService::open(song_->store());
    if (!s.ok()) return false;
    if (run_ == 0) {
        const int top = highestAlbumRun();
        if (top <= baseRun_) return false;  // the run's album branch does not exist yet
        run_ = top;
    }
    orch::SessionService sessions(song_->store());
    orch::DecisionLog log(song_->store(), ws::processIdGenerator(), {});
    auto recs = composer::albumRunRecords(s.value(), sessions, log, run_);
    if (!recs.ok()) return false;  // the session is not there yet
    Json view = composer::albumLoopView(recs.value());
    view["run"] = run_;
    showView(view);
    ++refreshes_;
    return true;
}

void AlbumLoopPanel::showView(const Json& view) {
    view_ = view;
    curve_->clear();
    for (const auto& p : view_["curve"].asArray())
        curve_->addItem(tr("Round %1: %2 of %3 checks met%4")
                            .arg(p["round"].asInt())
                            .arg(p["met"].asInt())
                            .arg(p["total"].asInt())
                            .arg(p["satisfied"].asBool() ? tr(", satisfied") : QString()));
    decisions_->clear();
    for (const auto& d : view_["decisions"].asArray()) {
        QString line = tr("#%1 %2 (pass %3)").arg(d["seq"].asInt()).arg(q(d["kind"].asString())).arg(d["pass"].asInt());
        if (!d["reason"].asString().empty()) line += QStringLiteral(": ") + outcomeText(q(d["reason"].asString()));
        if (!d["code"].asString().empty()) line += QStringLiteral(" [") + q(d["code"].asString()) + QStringLiteral("]");
        decisions_->addItem(line);
    }
    faults_->clear();
    for (const auto& [code, n] : view_["faults"]["counts"].asObject()) faults_->addItem(tr("%1: %2").arg(q(code)).arg(n.asInt()));
    faults_->addItem(tr("Total: %1").arg(view_["faults"]["total"].asInt()));
    // MG-4262: what the command tells as warnings. The record has these lists only when there is something to say.
    notes_->clear();
    if (view_.contains("missing_tracks"))
        for (const auto& m : view_["missing_tracks"].asArray()) {
            const QString title = q(m["title"].asString());
            const QString name = title.isEmpty() ? q(m["track"].asString()) : q(m["track"].asString()) + QStringLiteral(" \"") + title + QLatin1Char('"');
            notes_->addItem(tr("Track %1 has no song; the album is saved without it.").arg(name) + QStringLiteral(" [") + q(m["code"].asString()) + QLatin1Char(']'));
        }
    if (view_.contains("track_warnings"))
        for (const auto& t : view_["track_warnings"].asArray())
            for (const auto& w : t["warnings"].asArray())
                notes_->addItem(tr("Track %1: %2").arg(q(t["track"].asString()), warningText(q(w.asString()))));
    notes_->setVisible(notes_->count() > 0);
    notesTitle_->setVisible(notes_->count() > 0);
}

// MG-3038: the id under which the branches, the inspector and `studio album record` show the stored album.
QString AlbumLoopPanel::albumIdText() const {
    if (!song_) return {};
    const auto album = ws::albumRecord(*song_);
    return album.ok() && album.value() ? tr(" Album id: %1.").arg(q(album.value()->albumId)) : QString();
}

void AlbumLoopPanel::onDone(bool ok, int run, const QString& outcome, const QString& error) {
    timer_->stop();
    if (thread_) {
        thread_->wait();
        thread_->deleteLater();
        thread_ = nullptr;
    }
    if (ok && run > 0) run_ = run;
    const bool shown = ok && refresh();  // once at the end
    runButton_->setEnabled(true);
    outcome_ = outcome;
    if (ok) {
        QString text = tr("Album run %1 finished: %2. Main is unchanged; the tracks are on draft branches.").arg(run_).arg(outcomeText(outcome)) + albumIdText();
        if (notes_->count() > 0) text += tr(" Not every song is as its plan asks: see \"Missing songs and warnings\".");
        if (!shown) text += tr(" The record of the run cannot be read, so missing songs and warnings may not be shown.");
        status_->setText(text);
    } else
        status_->setText(tr("The album run stopped: %1").arg(error));
    emit finished(ok);
}

}  // namespace mg::gui
