// MG-601 Settings window. See settings_window.h.
#include "settings_window.h"

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDockWidget>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStackedWidget>
#include <QTabWidget>
#include <QVBoxLayout>

#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "ai_new_song_window.h"
#include "mainwindow.h"
#include "new_song_folder.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/shell/settings_catalog.h"
#include "provider_parameters_panel.h"
#include "role_views_host.h"

#include "mac_enter_activates.h"  // MAC-RUN-011

namespace mg::gui {

namespace st = mg::shell::settings;

namespace {
QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }
// Generated names of the families settingsSection_*, settingsEntry_*, settingsControl_* and settingsPageHost_*
// (`mg_repo_check ux-gui-inventory` dynamic families).
void nameObject(QObject* o, const QString& n) { o->setObjectName(n); }
}  // namespace

SettingsWindow::SettingsWindow(QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("settingsWindow"));
    setWindowTitle(tr("Settings"));
    setAccessibleName(tr("Settings"));
    setAccessibleDescription(tr("All settings in five sections. Ctrl+F searches every setting."));
    setModal(false);
    build();
}

SettingsWindow::~SettingsWindow() = default;

void SettingsWindow::build() {
    auto* root = new QVBoxLayout(this);
    search_ = new QLineEdit(this);
    search_->setObjectName(QStringLiteral("settingsSearch"));
    search_->setPlaceholderText(tr("Search settings (Ctrl+F)"));
    search_->setAccessibleName(tr("Search settings"));
    search_->setAccessibleDescription(tr("Type a word; matching settings of every section are listed below. Enter opens the first."));
    search_->setClearButtonEnabled(true);
    root->addWidget(search_);
    results_ = new QListWidget(this);
    results_->setObjectName(QStringLiteral("settingsResults"));
    results_->setAccessibleName(tr("Matching settings"));
    results_->setAccessibleDescription(tr("Each result names its section; Enter opens it."));
    results_->setMaximumHeight(140);
    results_->hide();
    root->addWidget(results_);

    auto* body = new QHBoxLayout;
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("settingsSections"));
    list_->setAccessibleName(tr("Settings sections"));
    list_->setAccessibleDescription(tr("AI, Audio and MIDI, Appearance, Keyboard and Advanced."));
    list_->setMaximumWidth(200);
    stack_ = new QStackedWidget(this);
    body->addWidget(list_);
    body->addWidget(stack_, 1);
    root->addLayout(body, 1);

    for (const auto& s : st::sections()) {
        const QString sid = qs(s.id);
        auto* item = new QListWidgetItem(qs(s.label), list_);
        item->setData(Qt::UserRole, sid);
        item->setData(Qt::AccessibleDescriptionRole, qs(s.purpose));
        auto* scroll = new QScrollArea(stack_);
        scroll->setWidgetResizable(true);
        auto* page = new QWidget(scroll);
        nameObject(page, QStringLiteral("settingsSection_%1").arg(sid));
        page->setAccessibleName(tr("%1 settings").arg(qs(s.label)));
        page->setAccessibleDescription(qs(s.purpose));
        auto* lay = new QVBoxLayout(page);
        auto* purpose = new QLabel(qs(s.purpose), page);
        purpose->setWordWrap(true);
        lay->addWidget(purpose);
        for (const auto* e : st::entriesOf(s.id)) {
            const QString eid = qs(e->id);
            auto* row = new QWidget(page);
            nameObject(row, QStringLiteral("settingsEntry_%1").arg(eid));
            row->setAccessibleName(qs(e->label));
            row->setAccessibleDescription(qs(e->description));
            auto* rl = new QVBoxLayout(row);
            auto* title = new QLabel(qs(e->label), row);
            QFont f = title->font();
            f.setBold(true);
            title->setFont(f);
            auto* desc = new QLabel(qs(e->description), row);
            desc->setWordWrap(true);
            rl->addWidget(title);
            rl->addWidget(desc);
            const auto targets = st::targetsOf(*e);
            switch (e->kind) {
                case st::EntryKind::Page: {
                    auto* host = new QVBoxLayout;
                    rl->addLayout(host);
                    pageHosts_.insert(qs(e->target), host);
                    break;
                }
                case st::EntryKind::Toggle: {
                    auto* box = new QCheckBox(qs(e->label), row);
                    nameObject(box, QStringLiteral("settingsControl_%1").arg(qs(targets.front())));
                    box->setAccessibleName(qs(e->label));
                    box->setAccessibleDescription(qs(e->description));
                    box->setProperty("mgCommand", qs(targets.front()));
                    rl->addWidget(box);
                    connect(box, &QCheckBox::clicked, this, [this, box](bool on) {
                        QAction* a = commands_.value(box->property("mgCommand").toString());
                        if (a && a->isEnabled() && a->isChecked() != on) a->trigger();
                        refreshBindings();  // the command decides; the box shows its state
                    });
                    break;
                }
                case st::EntryKind::Choice: {
                    auto* group = new QButtonGroup(row);
                    group->setExclusive(true);
                    for (auto t : targets) {
                        auto* rb = new QRadioButton(row);
                        nameObject(rb, QStringLiteral("settingsControl_%1").arg(qs(t)));
                        rb->setProperty("mgCommand", qs(t));
                        rb->setAccessibleDescription(qs(e->description));
                        group->addButton(rb);
                        rl->addWidget(rb);
                        connect(rb, &QRadioButton::clicked, this, [this, rb] {
                            QAction* a = commands_.value(rb->property("mgCommand").toString());
                            if (a && a->isEnabled() && !a->isChecked()) a->trigger();
                            refreshBindings();
                        });
                    }
                    break;
                }
                case st::EntryKind::Command: {
                    auto* b = new QPushButton(tr("Open %1...").arg(qs(e->label)), row);
                    nameObject(b, QStringLiteral("settingsControl_%1").arg(qs(targets.front())));
                    b->setAccessibleName(tr("Open %1").arg(qs(e->label)));
                    b->setAccessibleDescription(qs(e->description));
                    b->setProperty("mgCommand", qs(targets.front()));
                    b->setAutoDefault(false);
                    rl->addWidget(b, 0, Qt::AlignLeft);
                    connect(b, &QPushButton::clicked, this, [this, b] {
                        QAction* a = commands_.value(b->property("mgCommand").toString());
                        if (a && a->isEnabled()) a->trigger();
                    });
                    break;
                }
            }
            lay->addWidget(row);
            entryRows_.insert(eid, row);
        }
        lay->addStretch(1);
        scroll->setWidget(page);
        stack_->addWidget(scroll);
        sectionPages_.insert(sid, scroll);
    }

    connect(list_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (syncing_ || row < 0) return;
        const QString id = list_->item(row)->data(Qt::UserRole).toString();
        ensurePages(id);
        stack_->setCurrentWidget(sectionPages_.value(id));
    });
    connect(search_, &QLineEdit::textChanged, this, [this](const QString& q) { (void)search(q); });
    connect(search_, &QLineEdit::returnPressed, this, [this] {
        if (results_->count() > 0) (void)openEntry(results_->item(0)->data(Qt::UserRole).toString());
    });
#ifdef Q_OS_MACOS
    enterActivates(results_);  // MAC-RUN-011
#endif
    connect(results_, &QListWidget::itemActivated, this, [this](QListWidgetItem* it) { (void)openEntry(it->data(Qt::UserRole).toString()); });
    auto* find = new QShortcut(QKeySequence::Find, this);
    connect(find, &QShortcut::activated, this, [this] {
        search_->setFocus(Qt::ShortcutFocusReason);
        search_->selectAll();
    });
    syncing_ = true;
    list_->setCurrentRow(0);
    stack_->setCurrentIndex(0);
    syncing_ = false;
}

void SettingsWindow::ensurePages(const QString& section) {
    for (const auto* e : st::entriesOf(section.toStdString())) {
        if (e->kind != st::EntryKind::Page) continue;
        const QString target = qs(e->target);
        if (pages_.value(target)) continue;
        auto f = factories_.value(target);
        QVBoxLayout* host = pageHosts_.value(target);
        if (!f || !host) continue;
        QWidget* w = f(host->parentWidget());
        if (!w) continue;
        host->addWidget(w);
        pages_.insert(target, w);
    }
}

void SettingsWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) return;
    QDialog::keyPressEvent(event);
}

void SettingsWindow::setPageFactory(const QString& pageTarget, PageFactory f) {
    factories_.insert(pageTarget, std::move(f));
    if (isVisible()) ensurePages(currentSection());
}

QWidget* SettingsWindow::page(const QString& pageTarget) const { return pages_.value(pageTarget).data(); }
QWidget* SettingsWindow::entryWidget(const QString& entryId) const { return entryRows_.value(entryId); }

QString SettingsWindow::currentSection() const {
    for (auto it = sectionPages_.begin(); it != sectionPages_.end(); ++it)
        if (it.value() == stack_->currentWidget()) return it.key();
    return {};
}

bool SettingsWindow::openSection(const QString& id) {
    const auto* s = st::findSection(id.toStdString());
    if (!s) return false;
    int row = 0;
    for (const auto& x : st::sections()) {
        if (x.id == s->id) break;
        ++row;
    }
    syncing_ = true;
    list_->setCurrentRow(row);
    syncing_ = false;
    ensurePages(id);
    stack_->setCurrentWidget(sectionPages_.value(id));
    refreshBindings();
    show();
    raise();
    activateWindow();
    return true;
}

bool SettingsWindow::openEntry(const QString& entryId) {
    const auto* e = st::findEntry(entryId.toStdString());
    if (!e || !openSection(qs(e->section))) return false;
    QWidget* row = entryRows_.value(entryId);
    if (auto* scroll = qobject_cast<QScrollArea*>(sectionPages_.value(qs(e->section)))) scroll->ensureWidgetVisible(row);
    // Focus the first control of the entry (a page's first focusable child, or the row's control).
    for (QWidget* c : row->findChildren<QWidget*>()) {
        if (c->focusPolicy() != Qt::NoFocus && c->isEnabled() && c->isVisibleTo(row)) {
            c->setFocus(Qt::OtherFocusReason);
            return true;
        }
    }
    row->setFocus(Qt::OtherFocusReason);
    return true;
}

void SettingsWindow::bindCommand(const QString& objectName, QAction* a) {
    if (auto old = commands_.value(objectName)) disconnect(old, nullptr, this, nullptr);
    commands_.insert(objectName, a);
    if (a) {
        connect(a, &QAction::changed, this, &SettingsWindow::refreshBindings);
        connect(a, &QAction::toggled, this, &SettingsWindow::refreshBindings);
    }
    refreshBindings();
}

void SettingsWindow::refreshBindings() {
    for (QAbstractButton* b : findChildren<QAbstractButton*>()) {
        const QString cmd = b->property("mgCommand").toString();
        if (cmd.isEmpty()) continue;
        QAction* a = commands_.value(cmd);
        b->setEnabled(a && a->isEnabled());
        if (!a) b->setToolTip(tr("Not available in this window."));
        if (auto* rb = qobject_cast<QRadioButton*>(b)) {
            if (a) {
                QString text = a->text();
                text.remove(QLatin1Char('&'));
                rb->setText(text);
                rb->setAccessibleName(text);
                rb->setChecked(a->isChecked());
            }
        } else if (auto* box = qobject_cast<QCheckBox*>(b)) {
            if (a) box->setChecked(a->isChecked());
        }
    }
}

QStringList SettingsWindow::search(const QString& query) {
    QStringList ids;
    results_->clear();
    for (const auto* e : st::search(query.toStdString())) {
        const auto* s = st::findSection(e->section);
        auto* it = new QListWidgetItem(tr("%1 (%2)").arg(qs(e->label), qs(s->label)), results_);
        it->setData(Qt::UserRole, qs(e->id));
        it->setData(Qt::AccessibleDescriptionRole, qs(e->description));
        ids << qs(e->id);
    }
    if (!query.trimmed().isEmpty() && ids.isEmpty()) {
        auto* none = new QListWidgetItem(tr("No setting matches \"%1\".").arg(query.trimmed()), results_);
        none->setFlags(Qt::ItemIsEnabled);
    }
    results_->setVisible(!query.trimmed().isEmpty());
    return ids;
}

// ---- wiring ----

SettingsWindow* settingsWindowFor(MainWindow* window) {
    return window ? window->findChild<SettingsWindow*>(QStringLiteral("settingsWindow"), Qt::FindDirectChildrenOnly) : nullptr;
}

SettingsWindow* installSettingsWindow(MainWindow* window) {
    if (!window) return nullptr;
    if (auto* existing = settingsWindowFor(window)) return existing;
    auto* sw = new SettingsWindow(window);
    sw->setWindowFlag(Qt::Window, true);
    QPointer<MainWindow> w(window);

    // MG-591 AI settings page (the window's provider settings file; the status bar wiring supplies the seams).
    sw->setPageFactory(QStringLiteral("aiSettings"), [w](QWidget* parent) -> QWidget* {
        if (!w) return nullptr;
        if (auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly))
            return wiring->createAiSettingsPage(parent);
        AiSettingsDeps deps;  // classic shell: no status wiring; same per-user settings file
        deps.settingsFile = w->settingsFile();
        auto* page = new AiSettingsPage(std::move(deps), parent);
        if (ModelManager* m = w->models()) {  // MG-4286: a replaced key or another change is used at once
            QObject::connect(page, &AiSettingsPage::settingsChanged, m, &ModelManager::reloadProviderSettings);
            QObject::connect(m, &ModelManager::providerChanged, page, &AiSettingsPage::refreshPrivacy);  // MG-4318
        }
        return page;
    });
    // MG-588 provider parameters (Claude), per-user store of this window.
    sw->setPageFactory(QStringLiteral("providerParameters"), [w](QWidget* parent) -> QWidget* {
        if (!w) return nullptr;
        auto store = std::make_shared<qt::ProviderParameterStore>(w->settingsFile());
        auto* page = new ProviderParametersPanel(store, mg::ai::ProviderKind::Claude, parent);
        page->setNewSongCount([w] { return w ? w->startNewSongCount() : QString(); });  // MG-4650 (FR-016): this window's song
        if (ModelManager* m = w->models())  // MG-4318: the Models panel shows and uses the new limits at once
            QObject::connect(page, &ProviderParametersPanel::applied, m, &ModelManager::reloadProviderSettings);
        return page;
    });
    // Providers: the AI providers dock content (Setup and Provider studio) moves into Settings on first show; the dock
    // keeps a placeholder (MG-399 pattern). Classic shell: the Models and Provider studio docks are linked instead.
    sw->setPageFactory(QStringLiteral("providers"), [w](QWidget* parent) -> QWidget* {
        if (!w) return nullptr;
        if (auto* dock = w->findChild<QDockWidget*>(QStringLiteral("dockProviders")); dock && dock->widget()) {
            QWidget* content = dock->widget();
            auto* ph = new QLabel(QObject::tr("Moved to Settings > AI"), dock);
            ph->setAccessibleName(ph->text());
            ph->setAccessibleDescription(ph->text());
            dock->setWidget(ph);
            content->setParent(parent);
            content->show();  // a new parent hides it (Qt); shown with the page, so the moved Models panel is seen (MG-4279)
            return content;
        }
        auto* link = new QWidget(parent);
        auto* l = new QHBoxLayout(link);
        for (const auto& [dockName, label] : {std::pair{"dockModels", QObject::tr("Show the Models panel")},
                                              std::pair{"dockProviderStudio", QObject::tr("Show the Provider studio panel")}}) {
            auto* b = new QPushButton(label, link);
            b->setAutoDefault(false);
            const QString name = QString::fromLatin1(dockName);
            QObject::connect(b, &QPushButton::clicked, link, [w, name] {
                if (w) w->showPanel(name);
            });
            l->addWidget(b);
        }
        l->addStretch(1);
        return link;
    });
    // Role settings (consent and budgets) live in the role views of the open song; this entry opens them there.
    sw->setPageFactory(QStringLiteral("roleSettings"), [w](QWidget* parent) -> QWidget* {
        auto* b = new QPushButton(QObject::tr("Open role settings of the open song"), parent);
        b->setObjectName(QStringLiteral("settingsOpenRoleSettings"));
        b->setAccessibleDescription(QObject::tr("Shows the Role settings view of the AI roles, where consent and budgets are set per role."));
        b->setAutoDefault(false);
        QObject::connect(b, &QPushButton::clicked, b, [w] {
            if (!w) return;
            if (auto* roles = w->findChild<RoleViewsHost*>()) {
                (void)roles->showView(QStringLiteral("settings"));
                for (QWidget* p = roles; p; p = p->parentWidget()) {
                    if (auto* dock = qobject_cast<QDockWidget*>(p)) dock->show(), dock->raise();
                    p->show();
                }
                roles->setFocus(Qt::OtherFocusReason);
            }
        });
        return b;
    });
    // SoundFont and FluidSynth are set in the instrument preview (rights records stay there).
    sw->setPageFactory(QStringLiteral("soundSettings"), [w](QWidget* parent) -> QWidget* {
        auto* b = new QPushButton(QObject::tr("Open the instrument preview sound settings"), parent);
        b->setObjectName(QStringLiteral("settingsOpenSoundSettings"));
        b->setAccessibleDescription(QObject::tr("Shows the instrument preview, where the FluidSynth library and an approved SoundFont are chosen."));
        b->setAutoDefault(false);
        QObject::connect(b, &QPushButton::clicked, b, [w] {
            if (w) w->showPanel(QStringLiteral("instrumentPreviewDock"));
        });
        return b;
    });
    // MG-5250: an open window New song with AI names the new folder at once.
    sw->setPageFactory(QStringLiteral("newSongFolder"), [w](QWidget* parent) -> QWidget* {
        if (!w) return nullptr;
        auto* page = new NewSongFolderPage(w->settingsFile(), parent);
        QObject::connect(page, &NewSongFolderPage::folderChanged, page, [w] {
            if (!w) return;
            for (auto* open : w->findChildren<AiNewSongWindow*>()) open->showFolder();
        });
        return page;
    });
    for (const auto& e : st::entries())
        if (e.kind != st::EntryKind::Page)
            for (auto t : st::targetsOf(e)) sw->bindCommand(qs(t), window->findChild<QAction*>(qs(t)));

    // Tools > Settings... (Ctrl+,) is created with the window's menus (MainWindow::buildMenus, "actionSettings") so it is
    // part of the keyboard map; it opens this window through settingsWindowFor().
    return sw;
}

}  // namespace mg::gui
