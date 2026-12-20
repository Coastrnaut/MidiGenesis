#pragma once
// Studio 2.0 Simple mode Compose page (MG-394): AI-first onboarding inline in the Compose workspace. Prompt, optional
// musical settings (style, tempo, length, key), the actual job state (no invented percentage) and exactly one named next
// action: Create song -> Listen -> Open in Edit. The song is composed offline by the existing engine through the
// window's job path (MainWindow::composeAsync); a completed job replaces the song as one change through the document
// (one committed version when a song workspace is attached). Nothing is sent to any provider from this page; model
// planning stays in Generate > Compose (More options).
#include <QWidget>
#include <functional>

#include "midigenesis/shell/recovery.h"
#include "midigenesis/shell/simple.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTimer;

namespace mg::gui {

class MainWindow;

class SimpleComposePage : public QWidget {
    Q_OBJECT
public:
    explicit SimpleComposePage(MainWindow* window, QWidget* parent = nullptr);

    QPlainTextEdit* promptEdit() const { return prompt_; }
    QComboBox* styleBox() const { return style_; }
    QSpinBox* tempoBox() const { return tempo_; }
    QSpinBox* lengthBox() const { return length_; }
    QComboBox* keyBox() const { return key_; }
    QPushButton* createButton() const { return create_; }
    QPushButton* nextButton() const { return next_; }
    QPushButton* cancelButton() const { return cancel_; }
    QPushButton* altNextButton() const { return alt_; }  // MG-539: the alternative next action (Open in Edit next to Listen)
    QPushButton* saveButton() const { return saveBtn_; }  // MG-539: runs File > Save
    // MG-1074: Export MIDI writes the song through File > Export production MIDI's writer (shown once a song exists).
    QPushButton* exportButton() const { return exportBtn_; }
    QLabel* exportStateLabel() const { return exportState_; }
    // MG-1074 (FR-003): replaces the folder dialog for automated runs; an empty answer is a cancelled choice. Unset:
    // the window's export folder choice (its provider or the dialog).
    void setExportFolderProvider(std::function<QString()> f) { exportFolder_ = std::move(f); }
    QLabel* keyboardGuideLabel() const { return guide_; }  // MG-539: keys from the live key map
    // MG-539 first run: the description gets keyboard focus the next time the page is shown (once).
    void focusDescriptionOnShow();
    QLabel* stateLabel() const { return state_; }
    QLabel* progressLabel() const { return progress_; }
    QLabel* saveLabel() const { return save_; }
    QLabel* adherenceCardLabel() const { return card_; }  // MG-3780
    const mg::shell::FirstSongFlow& flow() const { return flow_; }
    mg::shell::SimpleSettings settings() const;  // explicit settings only (unset = from the description)
    // MG-3589 T010: when Claude Code is the chosen AI (a verb backend is installed), Create hands the description to this
    // handler (the AI verbs panel) instead of the offline engine; it returns "" when the panel took it, else the reason.
    // Unset or no backend: the offline path, unchanged.
    void setAiCreateHandler(std::function<QString(const QString& sentence)> h) { aiCreate_ = std::move(h); }
    // MG-3603 (proof E, FR-001): Brief and Write hand the description to this handler (the AI verbs panel's brief
    // editor); write = Write. It returns "" when the panel took it, else the reason (shown). Unset: refused, shown.
    void setProofEHandler(std::function<QString(const QString& sentence, bool write)> h) { proofE_ = std::move(h); }
    // MG-3660: the reason the chosen verb route ("cli" or "api") cannot be used now, shown in the ai.backend.unavailable
    // refusal. Unset: a generic reason.
    void setAiUnavailableReason(std::function<QString(const std::string& route)> r) { aiUnavailable_ = std::move(r); }
    // MG-3660: "Make an offline song instead", shown only with that refusal.
    QPushButton* offlineInsteadButton() const { return offline_; }
    QPushButton* briefButton() const { return briefBtn_; }
    QPushButton* writeButton() const { return writeBtn_; }

public slots:
    bool proofE(bool write);  // MG-3603: Brief (false) or Write (true) on the description
    bool create();     // compiles the brief and starts one compose job; false (with the reason shown) when refused
    // MG-3660: the offline song, only on the person's explicit choice (the offline button) or with no AI chosen.
    bool createOffline();
    void runNext();    // performs the named next action
    void cancelJob();
    void runAlternative();  // MG-539: performs the alternative next action
    void refreshGuide();    // MG-539: rebuilds the keyboard guide from the window's key map
    bool exportMidi();      // MG-1074: false (with the reason shown, nothing written) when refused or cancelled

protected:
    void showEvent(QShowEvent* e) override;
    bool eventFilter(QObject* watched, QEvent* e) override;

private:
    MainWindow* w_;
    std::function<QString(const QString&)> aiCreate_;
    std::function<QString(const std::string&)> aiUnavailable_;
    QPushButton* offline_ = nullptr;
    std::function<QString(const QString&, bool)> proofE_;
    QPushButton* briefBtn_ = nullptr;
    QPushButton* writeBtn_ = nullptr;
    mg::shell::FirstSongFlow flow_;
    QLabel* state_;
    QPlainTextEdit* prompt_;
    QComboBox* style_;
    QSpinBox* tempo_;
    QSpinBox* length_;
    QComboBox* key_;
    QPushButton* create_;
    QPushButton* cancel_;
    QPushButton* next_;
    QPushButton* more_;
    QPushButton* alt_;
    QPushButton* saveBtn_;
    QPushButton* exportBtn_;
    QLabel* exportState_;
    std::function<QString()> exportFolder_;
    QLabel* guide_;
    bool focusOnShow_ = false;
    QString lastState_;
    QLabel* progress_;
    QLabel* save_;
    QLabel* card_ = nullptr;  // MG-3780 adherence card
    QTimer* poll_;
    std::uint64_t seed_ = 1;
    QString refusal_;
    QString refusalDetail_;  // MG-1077: "<text> (<code>: <message>)" for the tooltip, description and log
    void showRefusal(const mg::shell::RecoveryMessage& m, const QString& message);
    QString presetNote_;  // MG-634: how the description chose the preset, or the announced fallback
    void briefChanged();
    void jobFinished(int id, const QString& state);
    void refresh();
    void updateCard();  // MG-3780
    void perform(const std::string& id);
    bool guideConnected_ = false;
};

}  // namespace mg::gui
