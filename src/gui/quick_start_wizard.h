#pragma once
// MG-448 quick-start wizard ("New song"): title and brief (the MG-447 BriefPanel without its Plan button), provider
// (offline native algorithms first and selected by default; configured provider profiles listed; choosing one contacts
// nothing), location (proposed folder name, problems and warnings for network shares and synchronised folders) and a
// review page with "Start planning now". The pre-creation draft is kept in the given per-user settings (group
// quickstart/) on Next, Cancel and close, so cancelling never loses what was typed and creates nothing on disk. Create
// song creates and opens the song workspace through the given (unattached) studio document, stores the brief and the
// provider choice in one checkpoint, clears the kept draft, emits songCreated and only then, with "Start planning now",
// obtains an MG-447 ticket and emits planRequested. Nothing is ever deleted. Not wired into the Studio 2.0 shell yet
// (seam for MG-402..406: construct with a fresh StudioDocument and the user's settings and profile registry).
#include <QDialog>
#include <functional>
#include <QSettings>
#include <QString>

#include "document.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/composer/quickstart.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;

namespace mg::gui {

class BriefPanel;

class QuickStartWizard : public QDialog {
    Q_OBJECT
public:
    QuickStartWizard(StudioDocument* doc, QSettings& settings, mg::ai::ProviderProfileRegistry registry, QWidget* parent = nullptr);

    composer::QuickStartDraft draft() const;  // what the pages show
    composer::QuickStartStep step() const { return flow_.step(); }
    bool next();             // validates the page; false with the reason in statusText()
    void back();
    bool createSong();       // only on the review page
    void cancelWizard();     // keeps the draft, creates nothing, closes
    QString statusText() const;
    QString createdDir() const { return createdDir_; }
    BriefPanel* briefPanel() const { return brief_; }
    // Host hook: called after the song was created and before planning is requested; returning false skips planning
    // (for example while the host is busy). Default: plan.
    void setPlanGate(std::function<bool()> gate) { planGate_ = std::move(gate); }

    static QString settingsKey();  // "quickstart/draft"

signals:
    void songCreated(const QString& dir);
    void planRequested(const mg::composer::BriefTicket& ticket);

protected:
    void closeEvent(QCloseEvent* e) override;
    void reject() override;

private:
    void showStep();
    void keepDraft();  // MG-4498: never while the title or the brief holds something that looks like a key
    void refreshKeyNote();
    void loadKeptDraft();
    void refreshLocation();
    void refreshReview();
    composer::LocationFacts facts(const QString& dir) const;

    StudioDocument* doc_;
    QSettings& settings_;
    mg::ai::ProviderProfileRegistry registry_;
    composer::QuickStartFlow flow_;
    QStackedWidget* pages_ = nullptr;
    QLineEdit* title_ = nullptr;
    BriefPanel* brief_ = nullptr;
    QListWidget* providers_ = nullptr;
    QLabel* providerNote_ = nullptr;
    QLineEdit* parent_ = nullptr;
    QPushButton* browse_ = nullptr;
    QLabel* folder_ = nullptr;
    QLabel* locationNotes_ = nullptr;
    QPushButton* suggest_ = nullptr;  // MG-5250: a folder that isn't synced, for this song only
    QString filled_;                  // MG-5250: the folder that was filled in, not chosen
    QPlainTextEdit* review_ = nullptr;
    QCheckBox* planNow_ = nullptr;
    QPushButton* back_ = nullptr;
    QPushButton* next_ = nullptr;
    QPushButton* create_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QLabel* keyNote_ = nullptr;
    QLabel* status_ = nullptr;
    QString createdDir_;
    std::function<bool()> planGate_;
    bool done_ = false;
    void showRefusal(const QString& text, const Error& e);  // the words on the status line; the code in the tooltip, the description and the log
    // MG-4932: the kept draft could not be read; it stays stored until the form differs from how it opened.
    bool keptUnread_ = false;
    std::string openedText_;
};

}  // namespace mg::gui
