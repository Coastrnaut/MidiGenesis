#pragma once
// MG-171 network consent dialog: shows destination, provider, model, data categories, limits and cost note, and
// asks for an affirmative choice. "Do not allow" is the default button; nothing is granted unless the user picks
// "Allow". The chosen scope (this session or always for this destination and model) is returned to the caller,
// which records it in the ConsentStore.
#include <QDialog>

#include "midigenesis/qt/consent.h"

class QLabel;
class QPushButton;
class QRadioButton;

namespace mg::gui {

class ConsentDialog : public QDialog {
    Q_OBJECT
public:
    explicit ConsentDialog(const qt::ConsentRequest& request, QWidget* parent = nullptr);
    qt::ConsentScope chosenScope() const { return scope_; }  // None unless "Allow" was pressed
    QString summaryText() const;
    void allow();  // as if "Allow" was clicked
    void deny();   // as if "Do not allow" was clicked

private:
    qt::ConsentScope scope_ = qt::ConsentScope::None;
    QLabel* summary_ = nullptr;
    QRadioButton* session_ = nullptr;
    QRadioButton* persistent_ = nullptr;
    QPushButton* allow_ = nullptr;
    QPushButton* deny_ = nullptr;
};

// Asks (modally) and records the answer; returns the resulting scope. Never grants without the user's click.
qt::ConsentScope requestConsent(qt::ConsentStore& store, const qt::ConsentRequest& request, QWidget* parent = nullptr);

}  // namespace mg::gui
