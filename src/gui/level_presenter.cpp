// MG-602 level presenter. See level_presenter.h.
#include "level_presenter.h"

#include <QDockWidget>
#include <QTabWidget>

#include "mainwindow.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/levels.h"
#include "review_hub.h"
#include "shell_presentation.h"

namespace mg::gui {

namespace lv = mg::shell::levels;
using mg::shell::Level;

namespace {
[[maybe_unused]] QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }
}  // namespace

LevelPresenter::LevelPresenter(MainWindow* window) : QObject(window), w_(window) {
    setObjectName(QStringLiteral("levelPresenter"));
    if (auto* p = window->presentation()) {
        connect(p, &ShellPresentation::viewStateChanged, this, [this] {
            if (w_ && w_->presentation()) apply(w_->presentation()->model().level());
        });
        apply(p->model().level());
    }
    // Professional docks the person has open at Professional are remembered as they open and close, so that the ones
    // the Simple layout closes come back at Professional (the MG-395 layout step runs before this presenter).
    for (QDockWidget* d : window->findChildren<QDockWidget*>()) {
        connect(d, &QDockWidget::visibilityChanged, this, [this, d](bool) { track(d); });
        track(d);
    }
}

void LevelPresenter::track(QDockWidget* d) {
    if (!w_ || !w_->presentation() || applied_ != Level::Professional) return;
    if (w_->presentation()->model().level() != Level::Professional) return;  // a switch to Simple is under way
    const QString name = d->objectName();
    if (name.isEmpty() || lv::itemVisibleAt(("dock:" + name.toStdString()), Level::Simple)) return;
    if (d->isHidden()) proOpen_.remove(name);
    else proOpen_.insert(name);
}

void LevelPresenter::applyTabs(QTabWidget* tabs, const QString& dock, Level l) {
    if (!tabs) return;
    for (int i = 0; i < tabs->count(); ++i) {
        const QString tab = tabs->widget(i)->property("mgTab").toString();
        if (tab.isEmpty()) continue;
        const bool visible = lv::itemVisibleAt(QStringLiteral("tab:%1/%2").arg(dock, tab).toStdString(), l);
        tabs->setTabVisible(i, visible);
    }
    if (!tabs->isTabVisible(tabs->currentIndex()))
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->isTabVisible(i)) {
                tabs->setCurrentIndex(i);
                break;
            }
}

void LevelPresenter::apply(Level l) {
    if (!w_) return;
    const bool changed = l != applied_;
    applied_ = l;
    applyTabs(w_->findChild<QTabWidget*>(QStringLiteral("composerTabs")), QStringLiteral("dockComposer"), l);
    applyTabs(w_->findChild<QTabWidget*>(QStringLiteral("compareTabs")), QStringLiteral("dockCompare"), l);
    if (changed) {
        if (l == Level::Simple) {
            closed_ = proOpen_;
            for (const QString& name : closed_)
                if (auto* d = w_->findChild<QDockWidget*>(name); d && !d->isHidden()) d->hide();
        } else {
            for (const QString& name : closed_)
                if (auto* d = w_->findChild<QDockWidget*>(name)) d->show();
            closed_.clear();
        }
    }
    for (const auto& hub : hubs_) {
        if (!hub) continue;
        // Panels moved into the Review hub (the Compare dock) keep following the rule there.
        applyTabs(hub->findChild<QTabWidget*>(QStringLiteral("compareTabs")), QStringLiteral("dockCompare"), l);
        // MG-596 join: only a level change re-applies the hub's rule; a page or section change (every view-state
        // change reaches apply) must keep a section the person revealed (Ctrl+5 opens History at Simple too).
        if (changed || hub->level() != l) hub->setLevel(l);
    }
}

void LevelPresenter::addReviewHub(ReviewHub* hub) {
    if (!hub || hubs_.contains(hub)) return;
    hubs_.append(hub);
    hub->setSimpleItems([](const QString& item) { return lv::itemVisibleAt(item.toStdString(), Level::Simple); });
    hub->setLevel(applied_);
}

LevelPresenter* installLevelPresenter(MainWindow* window) {
    if (!window || !window->studioShell()) return nullptr;
    if (auto* p = window->findChild<LevelPresenter*>(QStringLiteral("levelPresenter"), Qt::FindDirectChildrenOnly)) return p;
    return new LevelPresenter(window);
}

}  // namespace mg::gui
