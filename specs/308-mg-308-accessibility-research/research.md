# Research: MG-308

## Decision 1: normative basis
- Decision: WCAG 2.2 Recommendation (S335) read through WCAG2ICT (S336) for non-web software; AA targets.
- Alternatives: EN 301 549 (references WCAG2ICT; not fetched), platform guidance only (no thresholds).

## Decision 2: Qt mapping
- Decision: QAccessibleInterface/QAccessibleWidget with child elements for custom-painted canvases, events after state changes, installFactory (S337, S338); QAccessibilityHints for contrast/motion on Qt >= 6.10/6.12, Win32 SPI_GETHIGHCONTRAST fallback (S339, S342).

## Decision 3: verification instruments
- Decision: automated Qt tests for names/roles/children/keyboard; manual UIA inspection with Accessibility Insights (S344, S340), Narrator smoke script (S341) and the four Windows contrast themes (S343), all labelled manual.

## Decision 4: contrast computation
- Decision: WCAG relative luminance with 0.04045 threshold, ratio (L1+0.05)/(L2+0.05), rounded to 2 decimals; alpha-blended note fills computed as integer-rounded linear blends of 8-bit sRGB values (stated assumption).
