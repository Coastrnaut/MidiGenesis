#pragma once
// MG-402 eliding status label for the Studio 2.0 header. Keeps its whole text (text(), the spoken name and the tooltip)
// but asks the layout only for a short minimum width; when it is narrower than its text it draws the text cut off with
// an ellipsis. Used for secondary header text (song title, branch, revision, drafts, providers, tempo, key, meter,
// transport state) so that a 1280x720 window never pushes critical controls out of view. Critical text (position,
// save state) keeps plain labels. The MG-534 clip scan treats a FitLabel like an eliding tab bar: not clipped,
// because nothing is lost (the full text stays in the spoken name and the tooltip).
#include <QLabel>

namespace mg::gui {

class FitLabel : public QLabel {
    Q_OBJECT
public:
    explicit FitLabel(QWidget* parent = nullptr);
    QSize minimumSizeHint() const override;
    bool elided() const;  // the text does not fit the current width and is drawn with an ellipsis

protected:
    void paintEvent(QPaintEvent* e) override;
};

}  // namespace mg::gui
