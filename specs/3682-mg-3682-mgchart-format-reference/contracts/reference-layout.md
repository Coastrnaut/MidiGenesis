# Contract: layout of docs/mgl/chart.md (MG-3682)

The test reads the reference by these rules. Anything else in the document is free prose.

1. **Entries.** An entry starts at a line `### `<id>`` (three hashes, a space, the id in backticks, nothing after
   it). The id is `<family>.<name>` in lower case. The entry runs to the next line that starts with `#` followed by a
   space, or with `##` or `###`, or to the end of the file. Ids repeat across families only as written in the
   catalogue.
2. **Entry fields.** Each entry holds these bold labels, in this order: **Syntax**, **Where**, **Accepted**,
   **Units and ranges**, **Effect**, **Precedence**, **Refusals**. A field that does not apply says so in one sentence
   (for example "None.").
3. **Codes.** A diagnostic code is written in backticks as `chart.<area>.<name>`, followed by its severity in words
   (error, warning or note).
4. **Examples.** A checked example is a fenced block whose info string is `chart example <name>`. `<name>` is one of
   the names the test knows. The test compares the block's content byte for byte, with LF line endings, against its
   own copy. The block's dialect is given on the line just before it, as `Dialect: funk` or `Dialect: industrial`.
5. **No other id headings.** No other `###` heading may have the form of a single backticked lower-case dotted id.

Failure messages name the id: `missing <id>`, `duplicate <id>`, `unknown <id>`, `entry <id> lacks <word>`,
`example <name> not found`.
