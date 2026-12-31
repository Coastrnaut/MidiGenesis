#pragma once
// MG-4318: a number that is typed again. Qt reports only a changed value, but another program may have stored a different one since
// the field was filled, and the person wants the number they typed.
#include <QLineEdit>
#include <memory>

#include "typed_limit.h"

namespace mg::gui {

// Calls store(number) when the person ends typing the number that `box` (a QSpinBox or QDoubleSpinBox) shows already. A different
// number is reported by valueChanged as always. Leaving the field without typing, or with an empty field, calls nothing.
// Call it before connecting valueChanged yourself: a slot that opens a question ends the typing while it still runs.
template <class Box, class Store>
void onTypedAgain(Box* box, Store store) {
    using Number = decltype(box->value());
    struct State {
        bool typed = false;
        Number shown{};
    };
    auto state = std::make_shared<State>();
    auto* text = box->template findChild<QLineEdit*>();
    if (!text) return;
    // MG-4692: a refused text is not a number typed again.
    if (auto* guard = dynamic_cast<NoLimitField*>(box->template findChild<QObject*>(QStringLiteral("mgNoLimitField"), Qt::FindDirectChildrenOnly)))
        guard->onRefused.push_back([state] { state->typed = false; });
    QObject::connect(text, &QLineEdit::textEdited, box, [box, state] {
        if (!state->typed) state->shown = box->value();
        state->typed = box->hasAcceptableInput();
    });
    QObject::connect(box, &Box::valueChanged, box, [state](Number now) {
        if (now != state->shown) state->typed = false;
    });
    // Enter reports the unchanged value first, and the page then shows the stored one: so hand over what was typed.
    QObject::connect(box, &Box::editingFinished, box, [state, store] {
        if (!state->typed) return;
        state->typed = false;
        store(state->shown);
    });
}

}  // namespace mg::gui
