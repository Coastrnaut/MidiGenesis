#pragma once
// MG-171 network consent dialog: shows destination, provider, model, data categories, limits and cost note, and
// asks for an affirmative choice. "Do not allow" is the default button; nothing is granted unless the user picks
// "Allow". The chosen scope (this session or always for this destination and model) is returned to the caller,
// which records it in the ConsentStore.
#include <QDialog>

#include <functional>

#include "midigenesis/ai/online_offer.h"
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

// MG-1291: the check every request of the window passes before its provider is used. `needed`: this recipient needs consent
// (a server on this computer usually does not). Asks when consent is needed and not recorded, and also when the request
// goes to another provider, destination or model than the last one, even with consent recorded; the question then names
// the recipient, what the request is for, and what is known about what the recipient keeps. Session or Persistent: the
// request may go there. None: it may not. `prompter` replaces the dialog (tests, embedding windows).
using ConsentPrompt = std::function<qt::ConsentScope(const qt::ConsentRequest&)>;
qt::ConsentScope confirmRecipient(qt::ConsentStore& store, const qt::ConsentRequest& request, bool needed, const QString& feature,
                                  const ConsentPrompt& prompter, QWidget* parent);
// The recipient of a request as the MG-1291 disclosure describes it.
mg::ai::ProviderTarget recipientOf(const qt::ConsentRequest& request);

// Asks (modally) and records the answer; returns the resulting scope. Never grants without the user's click.
qt::ConsentScope requestConsent(qt::ConsentStore& store, const qt::ConsentRequest& request, QWidget* parent = nullptr);

}  // namespace mg::gui
