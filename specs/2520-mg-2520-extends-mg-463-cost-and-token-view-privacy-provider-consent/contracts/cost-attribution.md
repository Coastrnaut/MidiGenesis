# Contract: cost attribution (MG-2520)

`costAttribution(view)` - pure. Line: "cost by source: R from reported usage (a attempts), V at the reservation
(b attempts), u with an unknown cost; C per completed attempt over n completed"; "at least C" when lowerBound; "none
(0 completed)" when n = 0. Amounts use `formatCostMicros` with the view's currency.
