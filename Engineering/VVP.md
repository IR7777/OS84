# DB50X Verification and Validation Plan (VVP)

**Status:** Placeholder / preliminary notes, 2026-12-02. No controlled revision assigned. Detailed verification procedures are deferred.

- Physical SwissMicros DM32 hardware is the authoritative acceptance platform. Simulator testing supports development and preliminary verification.
- CR-00003: manual hardware verification of Static on battery and USB power, and menu pagination, was reported successful. Automated regression testing remained outstanding at closure.
- CR-00004: visual DM32 acceptance recorded in the recovered TPS. Detailed evidence is not included in this export.
- CR-00006: baselined; extended battery and diagnostic verification remain open.
- CR-00007: not implemented or accepted. The proposed verification matrix is in [DDD section 8.0](DDD.md#80-verification-handoff) and the individual [change request](ChangeRequests/CR-00007.md).
- Verify matched PG5/QSPI build integrity before hardware loading. Preserve source and test records with the relevant CR.

These notes are not a completed verification report.

## CR-00008 — Verification update

**Functional DM32 acceptance reported by user, 2026-12-03. Release integrity remains open.**

| Case | TPS trace | Evidence/status |
| --- | --- | --- |
| Native shift navigation / no placeholder entries | T01–T02 | Simulator overall operational after reverting custom rendering and removing plot placeholders; detailed final shift-row hardware matrix not separately recorded. |
| EQ workflow and first plot | T03 | Hardware PASS (user report). |
| Overlay two equations | T04 | Hardware PASS (user report). |
| Multiple X/Y range changes | T05 | Hardware PASS: both curves retained through multiple changes. |
| Stack clearing independence | T06 | Required; final hardware-specific result not explicitly recorded. |
| ClrPlot and fresh Draw | T07 | Hardware PASS: after clearing, only newly selected `2*X` was plotted. Zero/one/20-curve stress cases and unrelated-object preservation not individually recorded. |
| Display stability | T08 | Initial DM32 candidate exhibited repeated rapid flashes around Draw/ClrPlot. v2 hardware workflow reported working great; no separate measurement or broad notification regression result. |
| Legacy LCD/graphics, non-function plots, interruption, directory and memory/power behavior | T09 | Detailed final hardware regression and resource measurements not recorded. |
| Build/package integrity | §8 | Initial build archived successfully; user observed `incompatible db50x build ID` during loading of the v2 candidate, which subsequently ran. Exact installed PG5/QSPI pairing and absence of warning on reload not yet confirmed. |

Simulator acceptance was provisional, with an unidentified minor observation; it remains an observation unless reproducible and dispositioned. Source/patch and archival integrity checks are distinct from hardware test evidence. Do not mark unreported cases PASS. See CR-00008 for corrective history and final archive manifest.
