# Failures and "cause not known": is it the program, the music, or our check?

2026-12-23 (EST), group R72. Exploratory, made after the results were known. No registered outcome, p value or paper text is
changed here. No provider, build or product program is used.

## 1. Method, fixed before the causes were looked for

**What is collected.** Every printed result in the three papers that is a failure, a missed criterion, a surprise, "not
known", "not estimable" or an outlier.

**Where the cause is sought.** Only in the folder of that run which the paper names, in the code at the recorded build
(3190b5597), and in the frozen entry text. A cause is one of four:

| Cause | Rule |
|---|---|
| program | the product does something that its own text or rule says it should not do |
| music | the songs or plans have the property, and the check reads it rightly |
| our check | the check, test set, script or rule would give this result for a right program too |
| open | the record does not settle it |

A result can have more than one cause; then each part is counted.

**How sure.** *Settled*: a script counts every case from the record and the count agrees with the printed one. *Read*: the code
explains it, and no case speaks against it, but not every case could be counted. *Open*: neither.

**Two planted statements** test the rule on E65, before anything else about E65 is concluded.

| Planted statement | Truth | Must come out as |
|---|---|---|
| "In E65 the 87 cells that pass lie in exactly five presets." | true (counted by an earlier review) | settled |
| "In E65 most cells fail because the tempo is wrong." | false (the earlier review says section count) | rejected by the count |
