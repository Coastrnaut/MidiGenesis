#pragma once
// MG-441 energy curve panel: intended (section targets, dashed) against measured (MG-276 per-bar energy, solid) energy,
// a readable per-section list, a target editor that changes only the target (one undo step via StudioDocument::apply,
// MG-327 seam) and an explicit "request generation" action that only emits a request.
// Shown on the Arrange page as the Energy curve dock.
// MG-1438: the selected section's inspection (per-bar values, the mean's denominator and the busiest-bar scale) is
// shown as plain text under the selector (energySectionInspection).
#include <QMetaType>
#include <QWidget>

#include "document.h"
#include "midigenesis/arrange/energy_curve.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;

namespace mg::gui {

// Painted chart: dashed step line for targets, solid polyline with dots for measured values; non-colour cues only.
class EnergyCurveChart : public QWidget {
    Q_OBJECT
public:
    explicit EnergyCurveChart(QWidget* parent = nullptr);
    void setCurve(const arrange::EnergyCurve& c);
    QSize sizeHint() const override { return {360, 120}; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    arrange::EnergyCurve curve_;
};

class EnergyCurvePanel : public QWidget {
    Q_OBJECT
public:
    explicit EnergyCurvePanel(StudioDocument* doc, QWidget* parent = nullptr);
    QString curveText() const;
    QString statusText() const;
    QString inspectionText() const;  // MG-1438: inspection of the selected section ("" when none)
    bool setTarget();         // applies the editor value to the selected section
    bool requestGeneration();  // emits generationRequested for the selected section

signals:
    void generationRequested(const mg::arrange::EnergyGenerationRequest& request);

private:
    void rebuild();
    void showInspection();
    int selectedSection() const;

    StudioDocument* doc_;
    arrange::EnergyCurve curve_;
    EnergyCurveChart* chart_ = nullptr;
    QListWidget* list_ = nullptr;
    QComboBox* section_ = nullptr;
    QDoubleSpinBox* value_ = nullptr;
    QPushButton* set_ = nullptr;
    QPushButton* request_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* inspection_ = nullptr;
};

}  // namespace mg::gui

Q_DECLARE_METATYPE(mg::arrange::EnergyGenerationRequest)
