#pragma once
// First-run guided tour window (MG-603): a non-modal, describe-only window over the studio with the seven steps of
// mg::shell::tourSteps(). Back, Next (Finish on the last step, default button) and Skip tour, with Alt mnemonics;
// Escape or closing the window skips. Each step shows "Step N of 7", its title, its text and the key that reaches the
// place, and the window's accessible description says the same. It changes nothing in the studio and contacts
// nothing; when it ends it reports Completed or Skipped through the store callback (the shell writes the per-user
// state). Colours come from the application token palette (MG-403); no style sheet.
#include <QDialog>
#include <QPointer>
#include <functional>

#include "midigenesis/shell/guided_tour.h"

class QLabel;
class QPushButton;

namespace mg::gui {

class GuidedTourDialog : public QDialog {
    Q_OBJECT
public:
    using Store = std::function<void(mg::shell::TourState)>;
    GuidedTourDialog(QWidget* parent, Store store);

    std::size_t stepIndex() const { return session_.index(); }
    QLabel* positionLabel() const { return position_; }
    QLabel* titleLabel() const { return title_; }
    QLabel* textLabel() const { return text_; }
    QLabel* keysLabel() const { return keys_; }
    QPushButton* backButton() const { return back_; }
    QPushButton* nextButton() const { return next_; }
    QPushButton* skipButton() const { return skip_; }

public slots:
    void goNext();  // Finish on the last step
    void goBack();
    void skipTour();

signals:
    void tourEnded(mg::shell::TourState state);

protected:
    void done(int result) override;

private:
    mg::shell::TourSession session_;
    Store store_;
    bool ended_ = false;
    QPointer<QWidget> returnFocus_;
    QLabel* position_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* text_ = nullptr;
    QLabel* keys_ = nullptr;
    QPushButton* back_ = nullptr;
    QPushButton* next_ = nullptr;
    QPushButton* skip_ = nullptr;
    void showStep();
};

}  // namespace mg::gui
