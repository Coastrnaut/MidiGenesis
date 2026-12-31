# Contract: Stop action of the provider window

- Control: QPushButton, object name `studioBatchStop`, text "Stop the batch (Alt+W)", accessible name "Stop the open batch; nothing is sent again", accessible description "Shortcut Alt+W".
- Placed after "Get the batch results" in the Batch route group and in the tab order.
- Enabled: at least one open batch and the window not busy.
- Action `ProviderStudio::stopBatches()` returns the note text:
  - no open batch: "There is no open batch." (contacts nothing)
  - per stopped batch: "Batch <id> was stopped. Answered: <names or none>. Cancelled: <names or none>. Nothing was sent again."
    - after "Cancelled: <names>.", when the highest cost of each of them is known: "The highest possible cost of the cancelled requests stays booked." (MG-2354)
    - after a request that expired, "Batch <id> is finished. The request failed: <reason>." and, when its highest cost is known, "Its highest possible cost stays booked." (MG-2354)
  - batch sent to another address: the existing sender message; the batch stays open.
- Provider traffic per open batch: one `POST .../batches/<id>/cancel`, then the status read and, when ended, one results read. Never `POST .../batches`.
- Shortcut Alt+W scoped to the provider window clicks the button when enabled.
