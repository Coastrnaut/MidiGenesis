# Contract: alerts

| Trigger | Level | Text |
|---|---|---|
| Save badge becomes Failed | Assertive | "<badge text>. Choose Edit > Retry save to try again." |
| Save badge Saved after Failed | Polite | "Saved again (version N)." |
| Composer status starts with "Failed:", "Cannot start:", "Offline: provider unavailable", "Offline: network use was not allowed", "Offline: provider use needs consent" | Assertive | the status text |
| Approvable changes count changes to N > 0 | Polite | "N change(s) wait for your approval." |
| Approvable changes count falls to 0 | Polite | "No changes wait for your approval." |

Delivery: status bar message (visible, mirrored into its tooltip and description) and, while an accessibility client
is active, an announcement event on the status bar. Keyboard focus never changes.
