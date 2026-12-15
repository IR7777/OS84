# OS84 changelog

## 0.10.0-0.2-st2 — 2026-12-15 (evaluation)

- Reorganize STAT into three task-oriented pages: descriptive statistics, regression/plots, and data management. Preserve the original 35 menu actions and expose 45 in total.
- Simplify Σ+ entry: first row establishes its width; enter later observations as ordinary stack values.
- Use familiar statistical symbols, sample/population standard deviation and variance, covariance, correlation and R².
- Return one numerical-coefficient expression from each interactive model-fit key; retain separate coefficient retrieval and programmed RPL semantics.
- Correct BestFit to compare correlation magnitude; reuse shared statistical calculations and skip invalid logarithmic domains.
- Retain Scatter, FitPlot and JoinPts with independent marker/curve styles, common-axis rescaling and background ClrPlot.
- Measured combined native image size: 1,113,344 bytes (+4,040 (+0.364%) versus hd3). Matched build IDs 42/42.

Owner-approved STAT source publication. Full native runtime, state and hardware regression remain open. See the [statistics article](Development-Notes/statistics.md) and [firmware-size measurements](Development-Notes/firmware-size.md).

## 0.10.0-0.2-hd3 — 2026-12-14 (evaluation)

- Native configurable directory path under Setup → Status bar (CR-00004).
- Automatic one- or two-row layout based on actual available width; explicit Header mode overrides date and time.
- Whole-row stack rendering when the second status row is needed, preserving all stack objects and native fonts.
- Remove the DB50X fallback name from the status bar when no date, time or path is selected.
- Retire automatic programmable Header execution and its refresh timer (CR-00011). Remove retired controls from menus and the catalog while retaining legacy saved-data and parser compatibility.
- Measured combined firmware size: 1,109,304 bytes, 61,568 bytes (5.258%) below the rebuilt original DB48X v0.10.0 baseline. Programmable Header removal saves 664 bytes compared with hd2.

Positive DM32 hardware feedback; full regression and formal release acceptance remain open. See [status bar details](Development-Notes/status-bar.md) and [firmware size analysis](Development-Notes/firmware-size.md).

## 0.10.0-0.2-hw3 — 2026-12-14 (evaluation)

- Curated scientific constants and equation libraries; 333 constants, 163 equation sets and 673 equations.
- 68 research-based display-only label changes; native constant operations and configurable precision retained.
- Retained plots on common axes, explicit background ClrPlot, and revised plot controls.
- Scrolling and power-management improvements; native saved-directory recovery correction.
- Matched firmware-image verification and public source-build instructions.

See the [development notes](README.md#development-notes-and-technical-references) for details. Upstream historical release notes remain in [doc/5-ReleaseNotes.md](doc/5-ReleaseNotes.md).
