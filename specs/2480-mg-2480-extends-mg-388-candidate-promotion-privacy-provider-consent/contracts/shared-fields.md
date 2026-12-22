# Contract: shared-field rows (MG-2480)

`std::vector<SharedFieldRow> scopedContextFields(const Json& context)` and
`std::vector<SharedFieldRow> summaryContextFields(std::string_view summary)`: pure, deterministic, no I/O. Row order is
fixed (see data-model.md). A row appears only when its part of the request is present and non-empty; a row's count is
the number of items of that part (1 for tempo, metre, key and title). `sharedFieldsText(rows)`: "field: covers (count)"
per line.
