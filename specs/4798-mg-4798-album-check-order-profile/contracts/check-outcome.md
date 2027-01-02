# Contract: rule outcomes in `album check` (MG-4798)

`result.order.rules[].outcome` (studio) and `arc.rules[].outcome` (midigenesis_ws) take one of `pass`, `fail`,
`not_applicable`, `not_counted`. `not_counted`: an order-dependent rule that ran under classic-v1; its `failures` and
`detail` are shown and it is not counted in `violations` or in the outcome. `template` names the profile in force:
`order_profile`, else `arc_template`. Export bundles never contain `not_counted`.

`order_note` (optional; a `note:` line in text): why the order isn't counted, or that no order of the tracks passes the
chosen profile. The proposed order (`sequence.arc`) has it when its own order still breaks the profile.
