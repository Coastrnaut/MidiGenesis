#pragma once
// Studio 2.0 Simple mode Compose page (MG-394): AI-first onboarding inline in the Compose workspace. Prompt, optional
// musical settings (style, tempo, length, key), the actual job state (no invented percentage) and exactly one named next
// action: Create song -> Listen -> Open in Edit. The song is composed offline by the existing engine through the
// window's job path (MainWindow::composeAsync); a completed job replaces the song as one change through the document
// (one committed version when a song workspace is attached). Nothing is sent to any provider from this page; model
// planning stays in Generate > Compose (More options).
#include <QWidget>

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
    QLabel* stateLabel() const { return state_; }
    QLabel* progressLabel() const { return progress_; }
    QLabel* saveLabel() const { return save_; }
    const mg::shell::FirstSongFlow& flow() const { return flow_; }
    mg::shell::SimpleSettings settings() const;  // explicit settings only (unset = from the description)

public slots:
    bool create();     // compiles the brief and starts one compose job; false (with the reason shown) when refused
    void runNext();    // performs the named next action
    void cancelJob();

private:
    MainWindow* w_;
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
    QLabel* progress_;
    QLabel* save_;
    QTimer* poll_;
    std::uint64_t seed_ = 1;
    QString refusal_;
    void briefChanged();
    void jobFinished(int id, const QString& state);
    void refresh();
};

}  // namespace mg::gui
