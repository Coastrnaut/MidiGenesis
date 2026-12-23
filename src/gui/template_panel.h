#pragma once
// MG-449 prompt template panel: browse the built-in original templates (category and text filter), edit the selected
// template's parameters (generated editors: choice list, number box, short text), see the exact description the
// template produces and apply it to a BriefPanel. Applying replaces the brief (after confirmation when it is not empty)
// and only marks the workspace draft dirty: nothing is sent or started. Shown in the composer tabs (Templates).
#include <QString>
#include <QWidget>
#include <functional>
#include <map>

#include "midigenesis/composer/templates.h"

class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class BriefPanel;

class TemplatePanel : public QWidget {
    Q_OBJECT
public:
    explicit TemplatePanel(BriefPanel* target, QWidget* parent = nullptr);

    int listedCount() const;
    bool selectTemplate(const QString& id);
    QString selectedTemplateId() const;
    bool setValue(const QString& parameter, const QString& value);  // false when the parameter is not shown
    QString previewText() const;
    QString statusText() const;
    // Applies the preview to the brief. With a non-empty brief the confirmation hook decides (default: ask the person).
    bool applyTemplate();
    void setConfirmHook(std::function<bool()> confirm) { confirm_ = std::move(confirm); }

signals:
    void applied(const QString& templateId);

private:
    void refill();
    void rebuildEditors();
    void updatePreview();
    composer::TemplateValues values() const;

    BriefPanel* target_;
    QLineEdit* filter_ = nullptr;
    QComboBox* category_ = nullptr;
    QListWidget* list_ = nullptr;
    QLabel* description_ = nullptr;
    QWidget* editorsHost_ = nullptr;
    QFormLayout* editors_ = nullptr;
    std::map<std::string, QWidget*> editorFor_;
    QPlainTextEdit* preview_ = nullptr;
    QPushButton* apply_ = nullptr;
    QLabel* status_ = nullptr;
    std::function<bool()> confirm_;
    bool previewOk_ = false;
};

}  // namespace mg::gui
