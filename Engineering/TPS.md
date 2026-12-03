# DB50X Technical Product Specification (TPS)

**Status:** Updated working draft, 2026-12-02 (equation-library scope reconciliation). No controlled revision assigned. The nine-section structure and documented decisions below are recovered from the firmware project discussion. This is not a verbatim copy or a replacement for a later controlled original. Unresolved requirements remain open.

## 1.0 Product overview

DB50X is an independently developed calculator firmware derived from DB48X. The HP 48S/G family is the reference for interaction; HP Prime is a source of ideas, not a compatibility target. The physical SwissMicros DM32 is the acceptance platform. Product goals are better access to scientific and engineering calculations, an efficient RPL workflow, and the ability to maintain an independent firmware identity. Use **shall** for mandatory requirements; preserve trace identifiers and avoid promoting discussion items to approved requirements.

## 2.0 User interface

### 2.1 Display and fonts

- Historical 2.1.1 (fonts): support user-configurable stack font sizes. Recovered requirement wording; implementation status not assigned here.
- Historical 2.1.1 (directory path; CR-00004): the product shall display the current hierarchical path as the user navigates, retain directory-name capitalization and provide persistent Line, Header and Off modes. Line is the default. When applicable, preserve existing header behavior.
- **Document control:** Both requirements used 2.1.1 in the discussion. Preserve both; assign distinct IDs at controlled revision. The earlier header-only wording is superseded.

### 2.2 Menu organization and navigation

- 2.2.1: Provide accessible directory creation, navigation and management.
- 2.2.2: Provide direct access to local objects and make subdirectories distinguishable from ordinary variable softkeys. This is recovered design direction; no verification claim is made here.
- CR-00007-R08: The solver shall provide access to the local equation catalog. See §3.3 for navigation and selection requirements.

### 2.3 Softkey labels and scrolling

| ID | Requirement or disposition |
| --- | --- |
| 2.3.1 | Use established scientific and engineering abbreviations where applicable. |
| 2.3.2 | Fit text within the nominal 63-pixel usable width wherever practical. |
| 2.3.3 | Deleted: no four-second scrolling requirement. |
| 2.3.4 | Let the user enable or disable label scrolling on battery and USB. |
| 2.3.5 | Keep labels that fit stationary. |
| 2.3.6 | Left-align overlong labels when scrolling is disabled. |

DM32 reference: six softkeys per row; nominal key width is (400 − 10)/6 = 65 pixels, of which about 63 are available for text before any extra indicators.

### 2.4 Keyboard and shortcuts

Reserved. No new acceptance requirements are assigned by this recovery.

### 2.5 User-configurable parameters and settings

The recovered draft calls for a configuration register, functional grouping in Modes, and documentation of options and defaults. Preserve HOME custom menus and preference/state-file support as separately tracked draft requirements. Historical 2.5.1–2.5.3 were reused for those custom-menu requirements; resolve aliases before assigning controlled IDs. Personal shortcut assignments are not factory defaults.

## 3.0 Mathematical functionality

Retain existing symbolic differentiation. The evaluation-at-a-point syntax was reported accepted on hardware. No replacement CAS, additional calculus algorithms, or plotting changes are specified by CR-00007.

### 3.3 Equation solving: user-defined equation library (local equation catalog; CR-00007, open)

The product shall support a directory-local user-defined equation library, accessible from the solver, with individually named, persistent equations. The functional requirements below define this capability. Section 4.1 distinguishes it from the built-in scientific and engineering equation library. These CR-00007 requirements remain draft requirements pending formal approval.

| Trace ID | Requirement |
| --- | --- |
| CR-00007-R01 | The product shall provide a user-accessible catalog of named user equations in the current directory, separate from the built-in equation library. |
| CR-00007-R02 | The user shall be able to create and save individual named equations without replacing previously saved entries or manually building an equation list. |
| CR-00007-R03 | The user shall be able to scroll through and select equations with navigation keys, in an interaction comparable to the HP48 catalog. |
| CR-00007-R04 | The user shall be able to activate a saved equation and solve it using the existing solver without re-entry. |
| CR-00007-R05 | The user shall be able to edit or delete an individual entry without unintended overwrite or changes to unrelated entries. |
| CR-00007-R06 | Entries shall persist through supported state save/restore and remain directory-local. |
| CR-00007-R07 | Existing STEQ, RCEQ and list-based solver workflows shall remain compatible. |
| CR-00007-R08 | Ordinary catalog use shall be accessible from the solver interface without using the general command catalog. |

Plotting, graph tracing and graph analysis are out of scope.

## 4.0 Engineering functionality

### 4.1 Equation libraries

**Built-in equation library (CR-00001):** Recovered requirements 4.1.1–4.1.3: category and equation labels shall follow §2.3; abbreviations shall preserve engineering meaning; label changes shall not alter underlying mathematical expressions.

**User-defined equation library (CR-00007):** The product shall provide a user-defined equation library in addition to the built-in scientific and engineering equation library. Users shall be able to create, retain, browse, select, edit, delete and solve their individually named equations within the current directory. The detailed functional requirements are specified in §3.3 (CR-00007-R01 through R08); this paragraph is a cross-reference to those requirements, not a separate set of trace IDs. Existing built-in equations remain independently accessible.

No new constants or unit-conversion requirements are established here.

## 5.0 Programming functionality

### 5.3 Directories and variables

5.3.1: Support hierarchical directories rooted at HOME. 5.3.2: Preserve existing hierarchical variable lookup from the current directory through its parents. This is distinct from the local-only catalog listing required by CR-00007.

## 6.0 System requirements

Target the DM32 and its 400 × 240 display. Minimize flash, QSPI and RAM overhead; reuse existing mechanisms where practical. Compare matched baseline and candidate builds before accepting increases. CR-00007 has no agreed numeric budget. CR-00006 battery monitoring, power optimization and diagnostics are implemented and baselined; extended battery validation remains open. The diagnostics shall reuse existing wakeups and measurements, with minimal incremental power consumption. The recorded static RAM limit of 1 KiB and USB-only CSV export apply to CR-00006, not CR-00007.

## 7.0 Development environment

Recovered 7.1–7.3: support macOS firmware compilation and a functional simulator; reconcile QSPI size and CRC before successful firmware packaging.

## 8.0 Verification and validation

Use source review and simulator regression before final DM32 acceptance. Verify the matched PG5/QSPI pair and build integrity. Physical DM32 behavior takes precedence over the simulator. CR-00007 acceptance is not yet executed; the DDD gives the proposed verification handoff. The VVP is not revised by this draft.

## 9.0 Configuration management

Keep product requirements in TPS, implementation in DDD and verification evidence in VVP. Maintain a five-digit CR register. Last documented local stable baseline: `d387958e`, DB48X v0.10.0 ancestry, with archive `CR-00004-00006-d387958e`; verify the current checkout before assigning revisions or implementing. No publish or firmware change is implied.

| Change request | Last recovered status |
| --- | --- |
| CR-00001 Equation library labels | Closed |
| CR-00002 QSPI CRC build correction | Closed |
| CR-00003 Static softkey labels and scrolling | Closed; DM32 acceptance recorded |
| CR-00004 Directory path display | Closed; DM32 visual acceptance recorded |
| CR-00005 Static built-in help | Open |
| CR-00006 Battery monitoring, power optimization and diagnostics | Implemented and baselined; extended validation open |
| CR-00007 User-defined equation library (local equation catalog) | Open; next development objective; requirements and draft design only |

## Decision records

- [Section structure](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=746ded8b-fc4b-45c0-8338-f57a1d278635) · [Requirements wording and numbering](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=afe145ad-1e4b-4dca-9ba9-6f443d9f5342) · [Directory draft](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=12b8056d-ba88-4539-8f56-86def702e936)
- [Static requirements](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=d816035b-2d6e-48b3-b993-031655f538ef) · [Configuration register draft](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=aface296-c8b2-4f11-9896-6647a6e8426f) · [Local baseline](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=0ac3d1b8-e901-4b41-8039-a21c97f46b41)
- [CR-00007 scope and trace requirements](https://chatgpt.com/c/6b108d72-1628-83ea-82a6-58477e3f284f?messageId=46478c88-9c42-471f-abcf-59083d2f8b73)

## CR-00008 — Approved plotting and menu requirements (superseding)

These requirements govern menu selection (§2.2–2.3), plotting (§3) and verification (§8). CR-specific trace identifiers are used to avoid renumbering existing controlled requirements. They supersede bitmap-only retention, provisioned menus and availability-based highlighting.

| Trace ID | Requirement |
| --- | --- |
| CR8-T01 | The product shall expose only implemented functionality in menus. |
| CR8-T02 | The product shall preserve native shift-row selection feedback: unshifted bottom row, yellow second row and blue third row where present; only the selected row shall be highlighted in native rounded menu mode. |
| CR8-T03 | The product shall plot the current equation selected in EQ when Draw is executed. |
| CR8-T04 | The product shall retain independently plotted equations until the user explicitly clears the retained plot set. |
| CR8-T05 | On Draw after a change in plotting scale or axis ranges, the product shall redraw all retained equations using a common coordinate system. |
| CR8-T06 | The product shall preserve retained plots when the user clears the stack. |
| CR8-T07 | The product shall provide a plot-clearing operation that removes all retained curves and axes regardless of their number, preserving EQ, stack, stored variables, plot settings and unrelated graphics. The next Draw shall plot only the current equation. |
| CR8-T08 | The product shall preserve native command notifications, warnings, errors and ordinary shift navigation during plotting and clearing. Normal plot presentation shall avoid repeated transient command-name flashes and unnecessary display flicker. |
| CR8-T09 | The product shall retain existing monochrome-compatible plot and graphics functionality, including the independently available LCD clear operation. |

Direct stack-driven plot commands remain available under their existing behavior; direct stack input to Draw and multi-equation catalog selection are outside CR-00008. The prohibition on provisional entries is product-wide; inventory and cleanup of pre-existing unavailable entries outside these changed menus remain outstanding. Physical DM32 acceptance is required; matching PG5/QSPI build provenance is separately verified before release.
