#include "document.h"

#include <QFileInfo>

#include "midigenesis/export/package.h"

namespace mg::gui {

StudioDocument::StudioDocument(QObject* parent) : QObject(parent) {
    comp_.title = "Untitled";
    history_.push(comp_, "new");
}

bool StudioDocument::apply(const QString& label, const std::function<Status(Composition&)>& op, QString* error) {
    Composition next = comp_;
    auto st = op(next);
    if (!st) { if (error) *error = QString::fromStdString(st.error().message); return false; }
    comp_ = std::move(next);
    history_.push(comp_, label.toStdString());
    dirty_ = true;
    emit changed();
    return true;
}

void StudioDocument::setComposition(const Composition& c, const QString& label) {
    comp_ = c;
    history_.push(comp_, label.toStdString());
    dirty_ = true;
    emit changed();
}

std::optional<gen::ComposeRequest> StudioDocument::composeRequest() const {
    auto it = comp_.metadata.find("request");
    if (it == comp_.metadata.end()) return std::nullopt;
    auto j = Json::parse(it->second);
    if (!j || !j.value().isObject()) return std::nullopt;
    return exporter::requestFromJson(j.value());
}

void StudioDocument::undo() { if (auto* c = history_.undo()) { comp_ = *c; dirty_ = true; emit changed(); } }
void StudioDocument::redo() { if (auto* c = history_.redo()) { comp_ = *c; dirty_ = true; emit changed(); } }

Status StudioDocument::save(const QString& path) {
    auto st = saveProject(path.toStdString(), comp_);
    if (!st) return st;
    path_ = path;
    dirty_ = false;
    clearJournal();
    emit changed();
    return okStatus();
}

Status StudioDocument::load(const QString& path) {
    auto c = loadProject(path.toStdString());
    if (!c) return c.error();  // invalid/corrupt project: document untouched
    comp_ = c.value();
    history_ = UndoHistory(200);
    history_.push(comp_, "open");
    path_ = path;
    dirty_ = false;
    emit changed();
    return okStatus();
}

Status StudioDocument::autosave() {
    if (journalPath_.isEmpty()) return Status::fail("doc.no_journal", "no journal path");
    return RecoveryJournal(journalPath_.toStdString()).append(comp_);
}

bool StudioDocument::hasRecovery() const { return !journalPath_.isEmpty() && QFileInfo::exists(journalPath_) && RecoveryJournal(journalPath_.toStdString()).recoverLatest().ok(); }

Status StudioDocument::recover() {
    auto c = RecoveryJournal(journalPath_.toStdString()).recoverLatest();
    if (!c) return c.error();
    setComposition(c.value(), "recovered from journal");
    return okStatus();
}

void StudioDocument::clearJournal() { if (!journalPath_.isEmpty()) RecoveryJournal(journalPath_.toStdString()).clear(); }

}  // namespace mg::gui
