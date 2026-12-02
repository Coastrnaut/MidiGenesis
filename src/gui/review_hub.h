#pragma once
// MG-600 Review hub: the content of the Round 4 Review page. Seven sections (mg::shell::review table): Approvals,
// Proposals, Compare, Alternatives, Analysis, AI findings and History. Each section shows its purpose, an action bar
// and its views. Views are the studio's existing widgets moved in (adoptView), never second copies; a view taken
// elsewhere (the Panels tab) leaves a placeholder with "Show here". Actions run the window's own commands (bindCommand;
// same enabled state and confirmations), show a view or inner tab, or act on the approval inbox through its own
// methods. Keyboard: Alt+1..Alt+7 choose a section and focus its action bar; a letter key runs an action while the bar
// has focus. Showing the hub or switching sections writes nothing but the per-user view preference ui/review/section
// and contacts no provider. Contract: specs/600-mg-600-review-hub/contracts/review-hub.md.
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QWidget>
#include <functional>
#include <memory>

#include "midigenesis/shell/presentation.h"

class QAbstractButton;
class QAction;
class QListWidget;
class QSettings;
class QStackedWidget;
class QTabWidget;
class QLabel;

namespace mg::gui {

class ApprovalInboxPanel;

class ReviewHub : public QWidget {
    Q_OBJECT
public:
    using SettingsFactory = std::function<std::unique_ptr<QSettings>()>;
    // `prefs` opens the per-user settings (null: no preference is read or stored).
    explicit ReviewHub(SettingsFactory prefs = {}, QWidget* parent = nullptr);
    ~ReviewHub() override;

    // Sections. showSection also reveals a section hidden by the Simple level (explicit request).
    bool showSection(const QString& id);
    bool showHistory();  // Ctrl+5 seam: Review > History
    QString currentSection() const;
    QListWidget* sectionList() const { return list_; }
    QWidget* actionBar(const QString& section) const;
    QTabWidget* viewTabs(const QString& section) const;

    // Views. adoptView moves `w` into the view's container (false for an unknown id or null).
    bool adoptView(const QString& viewId, QWidget* w);
    QWidget* view(const QString& viewId) const;
    bool viewHere(const QString& viewId) const;  // false when the view was taken elsewhere or never adopted
    bool showView(const QString& viewId);        // shows its section and tab, bringing a taken view back first
    QString currentView(const QString& section) const;
    // A tabbed host whose pages do not carry the "mgTab" property selects its inner view through this function.
    void setInnerTabSelector(const QString& viewId, std::function<bool(const QString& subview)> select);

    // Actions.
    void bindCommand(const QString& objectName, QAction* a);
    bool trigger(const QString& actionId);  // the button's path; false when disabled or unavailable
    QAbstractButton* actionButton(const QString& actionId) const;
    QString actionReason(const QString& actionId) const;  // why it is disabled ("" when enabled)
    void refreshActions();

    // MG-602 level filter (view only).
    void setLevel(mg::shell::Level l);
    mg::shell::Level level() const { return level_; }
    bool sectionVisible(const QString& id) const;
    bool actionVisible(const QString& id) const;
    // Level rule for hub entries: catalogue items at the Simple level (null: everything is Simple).
    void setSimpleItems(std::function<bool(const QString& catalogueItem)> isSimple);

signals:
    void sectionChanged(const QString& id);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct ViewSlot;
    struct ActionSlot;
    void build();
    void storePreference(const QString& id) const;
    void focusActionBar(const QString& section);
    void updatePlaceholder(const QString& viewId);
    void applyLevel();
    bool selectInner(const QString& viewId, const QString& subview);
    ApprovalInboxPanel* inbox() const;
    void updateAction(ActionSlot& s);
    bool itemSimple(const QString& item) const;
    bool sectionSimple(const QString& id) const;

    SettingsFactory prefs_;
    QListWidget* list_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QHash<QString, QWidget*> pages_;        // section id -> page
    QHash<QString, QWidget*> bars_;         // section id -> action bar
    QHash<QString, QTabWidget*> tabs_;      // section id -> view tabs
    QHash<QString, std::shared_ptr<ViewSlot>> views_;
    QHash<QString, std::shared_ptr<ActionSlot>> actions_;
    QHash<QString, QPointer<QAction>> commands_;
    QHash<QString, std::function<bool(const QString&)>> selectors_;
    std::function<bool(const QString&)> isSimple_;
    QSet<QString> revealed_;  // sections shown on explicit request while hidden by the level
    mg::shell::Level level_ = mg::shell::Level::Professional;
    bool syncing_ = false;
};

}  // namespace mg::gui
