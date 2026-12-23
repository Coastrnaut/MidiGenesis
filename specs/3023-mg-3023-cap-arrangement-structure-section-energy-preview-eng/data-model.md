# Data Model: MG-3023

- **SectionPreviewRow**: index, label, startBar, bars, target (0..1), measured (0..1 or unknown), entering (part names), leaving (part names), motions (ControllerMotion list), programChanges (strings).
- **ControllerMotion**: part, kind (cc | pitch_bend), number, name, first, last, lowest, highest, direction (up | down | both).
