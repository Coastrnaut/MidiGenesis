#include "shell_presentation.h"

#include "document.h"

namespace mg::gui {

ShellPresentation::ShellPresentation(StudioDocument* doc, QObject* parent) : QObject(parent), doc_(doc) {
    model_.subscribe([this](const mg::shell::SongView& v) { emit songPublished(QString::fromStdString(v.revision)); });
    model_.subscribeViewState([this](mg::shell::Workspace, mg::shell::Level) { emit viewStateChanged(); });
    connect(doc_, &StudioDocument::changed, this, &ShellPresentation::republish);
    republish();
}

void ShellPresentation::republish() {
    (void)model_.publish(doc_->revisionToken().toStdString(), &doc_->comp(), doc_->attached() && doc_->workspaceReadOnly());
}

bool ShellPresentation::dispatch(const QString& id, mg::shell::CommandSource source, std::optional<QString> expectedRevision) {
    republish();  // the document may have changed without a signal reaching us yet (same thread: keeps the view exact)
    std::optional<std::string> rev;
    if (expectedRevision) rev = expectedRevision->toStdString();
    auto st = dispatcher_.dispatch(id.toStdString(), source, rev);
    if (st) {
        lastRefusal_.clear();
        return true;
    }
    const QString code = QString::fromStdString(st.error().code);
    lastRefusal_ = code == QStringLiteral("shell.command.disabled") ? QString() : QString::fromStdString(st.error().message);
    emit commandRefused(id, code, lastRefusal_);
    return false;
}

}  // namespace mg::gui
