// MG-1414 album panel.
// The album and studio headers come first: they use the word "slots" (album arc slots), which Qt's headers define as
// a keyword macro.
#include "midigenesis/workspace/album_store.h"
#include "studio_core.h"

#include "album_panel.h"

#include "accessible_naming.h"

#include <QFormLayout>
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
}  // namespace

AlbumPanel::AlbumPanel(StudioDocument* doc, QString projectDir, QWidget* parent) : QWidget(parent), doc_(doc), dir_(std::move(projectDir)) {
    setObjectName("albumPanel");
    setAccessibleName(tr("Album"));
    auto* root = new QVBoxLayout(this);
    tracks_ = new QListWidget(this);
    tracks_->setObjectName("albumTrackList");
    tracks_->setAccessibleName(tr("Album tracks in order"));
    root->addWidget(tracks_, 1);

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
    tracks_->clear();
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
    for (std::size_t i = 0; i < al.tracks.size(); ++i) {
        const auto& t = al.tracks[i];
        tracks_->addItem(tr("%1. %2 (%3): %4, %5%6")
                             .arg(static_cast<int>(i + 1))
                             .arg(q(t.title), q(t.id), q(album::trackValuesText(entries[i])), q(t.slot),
                                  t.branch ? QString() : tr(", no music yet")));
    }
    if (al.tracks.empty()) tracks_->addItem(tr("Album '%1' has no tracks yet").arg(q(al.title)));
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

}  // namespace mg::gui
