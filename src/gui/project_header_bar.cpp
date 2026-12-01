// Studio 2.0 global project header row (MG-397). See project_header_bar.h.
#include "project_header_bar.h"

#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>

#include "document.h"
#include "fit_label.h"
#include "midigenesis/shell/icons.h"
#include "semantic_icons.h"
#include "mainwindow.h"
#include "midigenesis/workspace/document_bridge.h"
#include "panels.h"

namespace mg::gui {

namespace {
QLabel* makeLabel(QWidget* parent, const char* objectName, bool elides = true) {
    // MG-402: header text elides in a narrow window (whole text kept as the spoken text and tooltip); the save state never does.
    QLabel* l = elides ? new FitLabel(parent) : new QLabel(parent);
    l->setObjectName(QString::fromLatin1(objectName));
    l->setTextFormat(Qt::PlainText);
    l->setFocusPolicy(Qt::NoFocus);
    return l;
}
void apply(QLabel* l, const mg::shell::HeaderElement& e) {
    l->setText(QString::fromStdString(e.text));
    l->setToolTip(QString::fromStdString(e.tooltip));
    // MG-529 convention: a status label speaks its text; the complete name and details are its description.
    l->setAccessibleDescription(QString::fromStdString(e.accessibleName) + QStringLiteral(". ") + QString::fromStdString(e.tooltip));
}
}  // namespace

ProjectHeaderBar::ProjectHeaderBar(MainWindow* window, QWidget* parent) : QWidget(parent), w_(window) {
    setObjectName(QStringLiteral("projectHeader"));
    setAccessibleName(tr("Project header"));
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(6, 2, 6, 2);
    row->setSpacing(14);
    song_ = makeLabel(this, "headerSong");
    QFont f = song_->font();
    f.setBold(true);
    song_->setFont(f);
    branch_ = makeLabel(this, "headerBranch");
    revision_ = makeLabel(this, "headerRevision");
    save_ = makeLabel(this, "headerSaveState", false);
    // MG-403: the save state's MG-312 icon beside its word (never instead of it); spoken as the word.
    saveIcon_ = new QLabel(this);
    saveIcon_->setObjectName(QStringLiteral("headerSaveIcon"));
    saveIcon_->setFocusPolicy(Qt::NoFocus);
    retry_ = new QToolButton(this);
    retry_->setObjectName(QStringLiteral("headerRetrySave"));
    retry_->setText(tr("Retry save"));
    retry_->setAccessibleName(tr("Retry save"));
    retry_->setToolTip(tr("Tries the failed save again (Edit > Retry save)"));
    retry_->setVisible(false);
    drafts_ = makeLabel(this, "headerDrafts");
    providers_ = makeLabel(this, "headerProviders");
    row->addWidget(song_);
    row->addWidget(branch_);
    row->addWidget(revision_);
    row->addWidget(saveIcon_);
    row->addWidget(save_);
    row->addWidget(retry_);
    row->addStretch(1);
    row->addWidget(drafts_);
    row->addWidget(providers_);

    connect(retry_, &QToolButton::clicked, this, [this] {
        if (QAction* a = w_->retrySaveAction()) a->trigger();
    });
    StudioDocument* doc = w_->document();
    connect(doc, &StudioDocument::changed, this, &ProjectHeaderBar::refresh);
    connect(doc, &StudioDocument::saveStateChanged, this, &ProjectHeaderBar::refresh);
    connect(w_, &MainWindow::providerJobsChanged, this, &ProjectHeaderBar::refresh);
    connect(w_->models(), &ModelManager::providerChanged, this, &ProjectHeaderBar::refresh);  // Models panel choice
    refresh();
}

mg::shell::HeaderInput ProjectHeaderBar::currentInput() const {
    using namespace mg::shell;
    HeaderInput in;
    StudioDocument* doc = w_->document();
    in.songTitle = doc->comp().title;
    in.revisionToken = doc->committedRevisionToken().toStdString();  // never flushes pending edits
    if (doc->attached()) {
        if (ws::DocumentBridge* b = doc->bridge()) in.branch = b->branch();
        in.branchIsMain = in.branch == "main";
        in.mode = doc->workspaceReadOnly() ? StorageMode::ReadOnly : StorageMode::Attached;
        in.save = doc->saveView();
        if (const ws::CheckpointView* cv = doc->checkpointView()) in.checkpoint = *cv;
    } else {
        in.mode = StorageMode::Legacy;
        in.legacyDirty = doc->dirty();
        in.legacyHasPath = !doc->path().isEmpty();
    }
    in.providers = providerBadges(w_->routingTable(), w_->providerProfiles());
    // The provider selected in the Models panel (used by Compose with provider) counts as one route.
    const qt::ProviderSettings& ps = w_->models()->providerSettings();
    if (ps.provider == qt::ProviderChoice::Claude) {
        mergeProvider(in.providers, HeaderProvider{ProviderBadge::Claude, std::string(providerBadgeLabel(ProviderBadge::Claude)), 1});
    } else if (ps.provider == qt::ProviderChoice::LocalCompatible) {
        const ProviderBadge b = isLoopbackEndpoint(ps.localEndpoint.toStdString()) ? ProviderBadge::LocalModel : ProviderBadge::Other;
        mergeProvider(in.providers, HeaderProvider{b, std::string(providerBadgeLabel(b)), 1});
    }
    in.runningProviderJobs = static_cast<std::size_t>(w_->providerJobsActive());
    return in;
}

void ProjectHeaderBar::refresh() {
    view_ = mg::shell::buildProjectHeader(currentInput());
    apply(song_, view_.song);
    apply(branch_, view_.branch);
    apply(revision_, view_.revision);
    apply(save_, view_.saveState);
    const auto icon = mg::shell::saveStateIcon(mg::shell::headerSaveId(view_.save));
    setSemanticIconLabel(saveIcon_, QString::fromUtf8(icon.data(), int(icon.size())));
    saveIcon_->setAccessibleName(save_->text());
    apply(drafts_, view_.drafts);
    apply(providers_, view_.providers);
    retry_->setVisible(view_.retryOffered);
}

}  // namespace mg::gui
