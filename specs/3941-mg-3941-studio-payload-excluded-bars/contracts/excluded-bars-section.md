# Contract: excluded-bars section of the payload inspector

Interface (src/gui/payload_inspector.h, studio only):

- `struct ExcludedBarsInput { mg::Result<mg::ai::ExcludedBarListing> listing; mg::Json context; int songBars; }`
- `using ExcludedBarsSource = std::function<ExcludedBarsInput(bool shareTitle, bool shareTrackNames)>;` (no I/O)
- `void setExcludedBarsSource(ExcludedBarsSource s);` re-renders.
- Read-only accessors: `bool excludedBarsShown()`, `QStringList excludedBarRows()`, `QString excludedBarsText()`.

Widgets: section label "Bars left out of this request" (`payloadExcludedTitle`), list (`payloadExcludedBars`,
accessible name "Bars left out of this request", description = the section text), text label (`payloadExcludedText`).

Row text (1-based, inclusive; "bar N" when first == last, else "bars N-M"):

| reason | row |
|--------|-----|
| outside_selection | `<bars>: outside the selection` |
| private_track | `<track>, <bars>: private track` |
| private_region | `<track>, <bars>: private region` |

Section text:
- rows > 0: the core `listing.text` unchanged.
- rows = 0: `No bars are left out of this request. ` + core text.
- check failed: `The list of bars left out does not match this request (<code>): nothing can be sent from this preview.`
- listing error: `The bars left out could not be listed: <error message>`
In the last two states the list is empty, Send is disabled and its tooltip is the section text; otherwise Send follows
the existing rule (policy allowed and a body).

The payload text (`previewText()`) is never changed by the section.
