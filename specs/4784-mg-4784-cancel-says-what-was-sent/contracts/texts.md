# Texts

SENTENCE is "Cancelled. A request had already been sent, so it may still be charged." It is the engineering lead's reversible decision; the owner may change it.

| Place | A request had left | None had left |
|---|---|---|
| AI verb page | SENTENCE Nothing was written and nothing will be resent. | Cancelled. Nothing was written and nothing will be resent. |
| AI verb page, part of an answer had arrived | SENTENCE Nothing was written and nothing will be resent. This is what had arrived before the call was cancelled. | the same with "Cancelled." |
| AI verb page, whole answer arrived, not saved | SENTENCE Nothing was written and nothing will be resent. The answer had arrived whole, but it could not be saved on this computer. | does not occur |
| Sentence window, brief or Write (STEP) | Cancelled. The request had already been sent, so it may still be charged. It is never sent again. Press "Close the open send" when you have checked it. (MG-5256; the line stands alone) | Stopped before anything was sent. The song is unchanged. (MG-5256; MG-4805: recorded as not sent, code `ai.verb.stopped`) |
| Sentence window, repair | Nothing was kept (CODE) ... as today, then SENTENCE; also as a line of the result | The repair request was not sent: you stopped it before it left. |
| Sentence window, closing | MG-5256: Closed 1 send whose outcome is not known. It had already been sent, so it may still be charged. Nothing was sent again; you can start a new run. For several: Closed N sends whose outcome is not known. They had already been sent, so they may still be charged. Nothing was sent again; you can start a new run. When only some had left, SENTENCE without "Cancelled." stands in the middle | nothing to close; the same without the second sentence after a stop by a setting |
| AI song flow, plan request | SENTENCE followed by today's text | today's text |

The codes `proof_e.send_cancelled`, `proof_e.repair_cancelled` and `uncertain_closed` stay.
