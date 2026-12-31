// MG-465 composer tabs. See composer_tabs.h.
#include "composer_tabs.h"

#include <QLabel>
#include <QVBoxLayout>

#include "midigenesis/orchestration/contextual_actions.h"

namespace mg::gui {

ComposerServices::ComposerServices(ws::WorkspaceService& s)
    : song(s), sessions(s.store()), journal(s.store()), variants(s, sessions), policy(s, sessions), controls(s, sessions, journal) {}

std::optional<ws::SessionId> ComposerServices::latestOpenSession() {
    auto list = sessions.list();
    if (!list.ok()) return std::nullopt;
    // MG-2582: contextual edits do not take over the Create page; their session is shown only when there is no other.
    const auto edits = orch::contextActionSessions(song.store());
    std::optional<ws::SessionId> out, edit;
    for (const auto& r : list.value()) {  // insertion order: the last open one wins
        if (r.status == ws::SessionStatus::Completed || r.status == ws::SessionStatus::Cancelled) continue;
        (edits.ok() && edits.value().count(r.id) ? edit : out) = r.id;
    }
    return out ? out : edit;
}

ComposerServicesProvider::ComposerServicesProvider(WorkspaceSource source, QObject* parent) : QObject(parent), source_(std::move(source)) {}
ComposerServicesProvider::~ComposerServicesProvider() = default;

ComposerServices* ComposerServicesProvider::services() {
    ws::WorkspaceService* now = source_ ? source_() : nullptr;
    if (now != for_ || (now && !services_)) {
        services_.reset();
        for_ = now;
        if (now) services_ = std::make_unique<ComposerServices>(*now);
        if (services_ && trackerSource_) services_->journal.setSaveTracker(trackerSource_());  // MG-4707 FR-003
        ++generation_;
    }
    return services_.get();
}

WorkspacePanelHost::WorkspacePanelHost(const QString& what, Factory factory, ComposerServicesProvider* provider, QWidget* parent)
    : QWidget(parent), what_(what), factory_(std::move(factory)), provider_(provider) {
    layout_ = new QVBoxLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    placeholder_ = new QLabel(tr("Open a song workspace to use %1. Nothing is shown until a song is open.").arg(what_), this);
    placeholder_->setObjectName(QStringLiteral("composerHostPlaceholder"));
    placeholder_->setWordWrap(true);
    placeholder_->setTextFormat(Qt::PlainText);
    layout_->addWidget(placeholder_);
    layout_->addStretch(1);
}

QString WorkspacePanelHost::placeholderText() const { return placeholder_->text(); }

QWidget* WorkspacePanelHost::ensurePanel() {
    ComposerServices* s = provider_ ? provider_->services() : nullptr;
    const int gen = provider_ ? provider_->generation() : -1;
    if (panel_ && gen == generation_ && s) return panel_;
    if (panel_) {
        delete panel_;
        panel_ = nullptr;
    }
    generation_ = gen;
    if (!s) {
        placeholder_->show();
        return nullptr;
    }
    panel_ = factory_(*s, this);
    if (panel_) {
        layout_->insertWidget(0, panel_, 1);
        placeholder_->hide();
        panel_->show();
    }
    return panel_;
}

void WorkspacePanelHost::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    ensurePanel();
}

}  // namespace mg::gui
