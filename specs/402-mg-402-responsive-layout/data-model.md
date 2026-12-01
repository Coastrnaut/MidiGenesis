# Data model: MG-402

| Entity | Fields | Rules |
|---|---|---|
| Area fold | area (left/right/bottom), mode (none/user/automatic), panels (dock object names visible when folded), front (dock names raised) | user fold wins over automatic; unfold of an automatic fold only when it fits; panel names must be catalog docks |
| Fold state | three area folds; text `v1;left=u:dockA,dockB/dockA;right=;bottom=a:dockQuality/dockQuality` | key `shell/fold/<workspace>/<level>`; unknown version or malformed text -> no folds, nothing else changes |
| Edit splitter sizes | QSplitter state per level | key `shell/editSplitter/<level>`; restore failure -> default sizes |
| Auto-fold input | window logical size, extents of the visible areas (left width, right width, bottom height), header+status height | centre = window - chrome - areas; fits when >= 960x420 (MG-403 revision); `pinned` areas (brought back by the musician after an automatic fold) are never folded automatically until every area fits |
