# Data model: MG-528

- **FocusRegion**: id (a dock objectName, `timeline` or `pianoRoll`) and root widget. Included only when visible, docked (not floating) and in front of its tab group. Order: the left dock area, then the central timeline and piano roll, then the right dock area, then the bottom dock area. Within an area, docks keep their creation order.
- **Tab sequence**: the focus targets in region order. Each target is a visible, enabled widget whose focus policy includes TabFocus, after resolving focus proxies and removing duplicates. Within a region, targets keep Qt's chain order.
- Nothing is persisted. Layout changes are reflected at the next key press.
