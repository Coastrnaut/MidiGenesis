#pragma once
// MG-588 Advanced provider parameters: every derived value (context window, model output maximum, output limit per
// request, effort, structured output, tool use, timeout, requests and token budget per session) with where it came from,
// an editor for each editable value, Apply (validated; an invalid value is refused with a message and nothing changes)
// and Reset to automatic. Reusable for Claude (Connect Claude dialog) and local models (MG-589/590). Keyboard operable;
// every value, source and editor has an accessible name.
#include <QWidget>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>

#include "midigenesis/ai/model_parameters.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;

namespace mg::qt {
class ProviderParameterStore;
}

namespace mg::gui {

class ProviderParametersPanel : public QWidget {
    Q_OBJECT
public:
    ProviderParametersPanel(std::shared_ptr<qt::ProviderParameterStore> store, mg::ai::ProviderKind kind, QWidget* parent = nullptr);
    void refresh();           // reload the derived values and overrides from the store
    bool apply();             // = Apply: the values the person changed; one that differs from automatic becomes an override
    void resetToAutomatic();  // = Reset to automatic
    QString message() const;
    bool hasModel() const { return hasModel_; }
    QString valueText(const QString& key) const;
    QString sourceText(const QString& key) const;
    // MG-2577: the plan's input per request for the context-fit warning (default ai::kPlannedRequestInputTokens); refreshes.
    void setPlannedInputTokens(std::int64_t tokens);
    // MG-4650 (FR-016): what Start a new count does in the window this page belongs to (MainWindow::startNewSongCount); returns
    // the sentence to show. Unset (a page with no window song): the button is hidden.
    void setNewSongCount(std::function<QString()> f);

signals:
    void applied();

private:
    mg::ai::ParameterOverrides editors() const;  // every editor's value
    void showValues(const mg::ai::DerivedParameters& p);
    void showContextFit(const mg::ai::DerivedParameters& p);

    std::shared_ptr<qt::ProviderParameterStore> store_;
    mg::ai::ProviderKind kind_;
    bool hasModel_ = false;
    mg::ai::ParameterOverrides shown_;  // MG-4318: the editors as last filled; one that still holds this was not changed here
    std::map<std::string, QLabel*> values_, sources_;
    QSpinBox* context_ = nullptr;
    QSpinBox* output_ = nullptr;
    QComboBox* effort_ = nullptr;
    QCheckBox* structured_ = nullptr;
    QCheckBox* tools_ = nullptr;
    QSpinBox* timeout_ = nullptr;
    QSpinBox* requests_ = nullptr;
    QSpinBox* budget_ = nullptr;  // thousands of tokens
    QLabel* message_ = nullptr;
    QPushButton* newCount_ = nullptr;
    QLabel* newCountSays_ = nullptr;
    std::function<QString()> newSongCount_;
    QPushButton* apply_ = nullptr;
    QPushButton* reset_ = nullptr;
    std::int64_t plannedInput_ = mg::ai::kPlannedRequestInputTokens;
};

}  // namespace mg::gui
