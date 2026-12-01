#pragma once
// MG-403 semantic icons in the GUI: draws the project's original MG-312 icons (parsed by mg::shell::builtinIcons) with
// QPainter, as vectors, at any size and device pixel ratio (no image files, no SVG renderer). An icon is drawn in one
// colour - the text colour of the control that shows it - so it keeps that text's contrast in every theme. Icons never
// carry meaning alone: the controls that show them keep their text or spoken name.
#include <QColor>
#include <QIcon>
#include <QString>

class QAbstractButton;
class QLabel;
class QPainter;
class QRectF;
class QWidget;

namespace mg::gui {

// Icon `id` ("play", "save-failed", ...) in `normal` (and `disabled` for the disabled mode); null for unknown ids.
QIcon semanticIcon(const QString& id, const QColor& normal, const QColor& disabled);
// Paints icon `id` into `r` with `color`; false for unknown ids.
bool paintSemanticIcon(QPainter& p, const QString& id, const QRectF& r, const QColor& color);
// Gives `b` the icon `id` next to its text (tool buttons: text beside icon), in the button's text colours; records the
// id in the property "mgIcon" so a theme change can redraw it.
void setSemanticIcon(QAbstractButton* b, const QString& id);
// Shows icon `id` in `label` (16 logical pixels, the label's text colour) or hides the label for an empty id; records
// the id in "mgIcon".
void setSemanticIconLabel(QLabel* label, const QString& id);
// Redraws every button and label under `root` that carries an "mgIcon" in its current palette (after a theme change).
void recolourSemanticIcons(QWidget* root);

}  // namespace mg::gui
