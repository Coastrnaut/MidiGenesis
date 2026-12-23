# Contract: ledger tests

| Test | Slot | Pass | Planted fault |
|------|------|------|---------------|
| backlog.r8_314.ac01 | startScreenAnnounces | 1 assertive (failed) + 1 polite (offline), text = line, 0 without client | no announceTo in showAnnouncement |
| backlog.r8_314.ac02, ac05 | enterInNamedViews | 5 views x 2 keys = 1 activation each; 0 with an editor open | a view that swallows Enter |
| backlog.r8_314.ac03, ac06 | comboNames | "Key tonic", "Tempo", unnamed | name taken from the current text |
| backlog.r8_314.ac04, ac07 | dialogButtonsContrast | OK/Cancel/Close >= 4.5:1 in 3 themes | Cancel text at 1.49:1 is reported |
