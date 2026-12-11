# Missing and partly-done ideas: docs/lab/round6/tools (part e-round6-tools)

Read at commit 58868b246. All 226 feature definitions (F calls) match a ledger record by exact name
(MG-644..MG-869: 168 pass, 58 pending), so none of them is missing. Only the items below have no
ledger id or are only partly done.

Reading method: every file was parsed line by line by a script. Every F (feature), X (experiment entry)
and th (theme) call was extracted and matched to the ledger, and each feature's scope was compared with
the ledger scope (225 of 226 identical; MG-661 was amended later). Module and function docstrings, shared
constants and the optional-extensions table were read in full. The long feature and entry bodies were not
read line by line, so coverage.tsv says read_in_full = no for those files.

## Experiment extensions left outside Round 6

- R-IDEA-5283 (missing): a second toolchain or machine for the E01 determinism census, i.e. a cross-compiler
  hash comparison. E01 (MG-772, pending) uses one machine plus the /fp ablation. Linux and macOS now exist as
  development platforms, so a cross-toolchain arm would be cheap to add when someone next plans E01 work.
- R-IDEA-5284 (missing): a power-cut arm for the E08 kill-and-recover study. Round 6 marks it optional and says
  it needs a separate owner decision. Only the process-kill arm is planned (MG-773, pending).
- R-IDEA-5286 (missing): operator-authored plans compared with direct note lists (former R6-227 and E61, D3 M12).
  It needs new model output from a desktop operator session, so it was kept out of every batch and count.
  It only becomes possible once paid or operator runs are approved for it.

## Plan generator tooling

- R-IDEA-5306 (partly done): retiring the Round 6 plan generator. The Round 8 Python inventory
  (F35-python-inventory.tsv:51-68) marks every file here "retire", and the Python census marks them
  historical. The files are still in the tree, though, and no MG or RP id owns the deletion (MG-1017 says this
  retirement is research work). It belongs with the research docs/lab clean-up (RP-189 or a new RP).
