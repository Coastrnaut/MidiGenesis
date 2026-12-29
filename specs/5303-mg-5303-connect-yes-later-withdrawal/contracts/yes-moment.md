# Contract: the moment of a yes that is stored later

## mg_core, consent_withdrawals.h

- `struct YesMoment { std::int64_t highest; std::uint64_t order; }`
- `YesMoment WithdrawalsView::moment() const`: the state of this view.
- `Result<YesMoment> ConsentWithdrawals::yesNow() const`: the same from a fresh reading; the error of `read()`.
- `ConsentStanding WithdrawalsView::since(const ConsentSubject&, const YesMoment& yes) const`: `TakenBack` when a withdrawal later than `yes` covers the subject, stored or not; `InDoubt` when an entry after `yes` is damaged or missing, or the record is shorter than at the yes; else `Counts`.
- `rememberYes(subject, order)`: ends unstored withdrawals up to `order` for this way. Without `order`: up to now, as today.

## mg_core, consent_store.h

- `update(change, yes)`, `recordProvider(…, yes)`: a new grant is stored with `yes.highest`. Without `yes` the moment is the start of the call, as today.

## Window's store, consent.h

- `Result<YesMoment> yesNow() const`. Error: `ws.consent.withdrawals_unreadable`.
- `ConsentStanding standingSince(request, yes) const`: `InDoubt` when the record can't be read.
- `grant(request, scope, yes)`: both scopes store with `yes` when it is given.

## Commit port, claude_connect.h

| Function | Called | Default |
|---|---|---|
| `void noteYes()` | on the window's thread, at each press that means yes, before anything is sent | nothing |
| `Status yesStands(model)` | at the start of `commit`, before `keepModelList` and `storeKey` | ok |

- A fault with the code `connect.consent_withdrawn` (constant `kConnectConsentWithdrawn`) from `yesStands` or `recordConsent`: `ConnectErrorKind::Cancelled`, code `connect.cancelled`, text "Connecting was cancelled. Nothing was stored. (the consent was withdrawn)".
- Any other fault: `StoreFailed`, as today.
- A fault of `yesStands`: no other function of the port is called, `rollback` neither. A fault of `recordConsent`: `rollback`, as today.
- `noteYes` met a record that couldn't be read: `recordConsent` uses a saved permission that counts, and stores no new one.
- `rollback` fails after a withdrawal: `StoreFailed`, reason `not_put_back`, MG-4855's text, with the withdrawal in its brackets.

## Unchanged

The steps' order, `ConnectErrorKind`, every stored format, the consent register and its wording.
