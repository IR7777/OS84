# DB50X Detailed Design Document (DDD)

**Status:** Updated working draft, 2026-12-02 (equation-library scope reconciliation). No controlled revision assigned. The section numbers match the TPS. Sections marked proposed describe work not yet implemented. Last documented local baseline: `stable` at `d387958e`; confirm the checkout before implementation.

## 1.0 Product architecture

Retain the upstream RPL runtime and solver where possible. DB50X changes should be narrow, measured and traceable to a CR. Keep the built-in equation library, directory variables and active solver equation separate.

## 2.0 User interface

**§2.1 Directory path (CR-00004, baselined):** Reuse the existing directory path and update on navigation without a new timer. Render paths from HOME, retain case and truncate long paths from the left. Persist Line, Header and Off, with Line the default; retain existing custom header behavior. Earlier header-only design and unresolved truncation are superseded. Stack font settings remain separately traceable to the historical duplicate TPS §2.1.1.

**§2.2 Navigation:** Preserve the native directory model and normal variable navigation. Add an entry point in the solver for CR-00007, using §3.3. Exact label and position are open; preserve existing keys where possible.

**§2.3 Static and scrolling (CR-00003, accepted):** Reuse the existing 256 ms increment and existing Static control; handle refresh and restart behavior independently of USB power without replacing the cursor animation or battery protection logic. Do not implement adaptive timing to satisfy a four-second target; that requirement was removed. Built-in help for Static remains a separate open CR-00005.

**§2.5 Configuration:** The register fields are menu location, label, description, available values, factory default and origin. Initial groups include angular units and feedback; numeric format and precision; symbolic/simplification behavior; stack, result and editor fonts; graphical display, softkey layout and labels; library/variable visibility. Verify exact locations and defaults against the local baseline. Use existing settings and state persistence.

## 3.0 Mathematical functionality

Retain existing symbolic differentiation and immediate point evaluation. No algorithm change is specified here.

### 3.3 User-defined equation library / local equation catalog (CR-00007, proposed)

Parent requirements: TPS §3.3, CR-00007-R01 through R08; cross-references TPS §§2.2 and 4.1. The proposed design implements the personal equation library as a solver-accessible catalog of existing directory objects. Implementation has not started.

| Design element | TPS trace | Implementation direction |
| --- | --- | --- |
| Local storage | R01, R02, R05, R06 | Store one named equation per existing directory variable. Enumerate only current-directory entries of supported equation-like types. Exclude reserved active-equation bookkeeping. Reuse existing validation and state save/restore; no new database, index or file format. |
| Browse and manage | R02, R03, R05, R08 | Reuse existing navigation and editing code. Provide new, select/solve, edit and delete. Do not commit an invalid edit or a cancelled operation. Check collisions against all local variable types, not just visible equations. Define ordering, labels and exact eligible types after baseline inspection. |
| Solver integration | R04, R07 | Route selection through the existing EQ/current-equation mechanism and solver. Leave direct and list-based storage, recall and cycling compatible. Do not add a new solver. |
| Memory | TPS §6.0 | Avoid duplicate equation contents for bookkeeping, permanent caches and independent UI infrastructure. Report the smallest practicable increment against the matched baseline. |

**Active reference decision.** Prefer an existing named reference only if its lookup is safely bound to the owner directory for catalog selections. Upstream follows equation symbols through the directory chain. A child selection named Q must not silently resolve to a same-named parent Q after child Q is deleted, renamed or changes type. Investigate the existing clear/update paths, including ordinary variable commands; clearing only inside the catalog is insufficient if other commands can remove or replace the target. If no small safe named-reference route exists, compare setting the active EQ to an equation value via the existing store path. That fallback avoids name lookup but needs explicit edit/delete behavior, documented refresh/reselection rules and measurement of its memory cost. The representation is not approved or implemented.

**Failure and cancellation behavior (proposed).** The empty catalog provides a creation entry point. Name and equation validation precede storage changes; invalid or reserved names, invalid contents and cancelled operations leave stored data intact. Creation checks for existing local objects; editing and deletion target the selected entry. Enumeration uses only the current directory, excluding parent and sibling entries. Plotting and graph analysis are outside this design.

## 4.0 Engineering functionality

### 4.1 Equation libraries

Parent requirements: TPS §4.1 and §3.3 (CR-00007-R01 through R08).

- Built-in library (CR-00001, closed): `src/equations.cc` retains the existing mathematical expressions with abbreviated labels.
- User-defined library (CR-00007, proposed): existing directory variables provide named equation storage. The solver entry point and catalog operations are described in §3.3. The built-in library remains independent. No separate database or duplicate persistent index is proposed.

Exact catalog eligibility, naming flow, active-equation representation and menu placement remain open design decisions.

## 5.0 Programming functionality

Reuse HOME hierarchy, native variable storage and normal RPL scoping. Only the catalog listing is restricted to the current directory; do not change general parent lookup. Preserve custom HOME menus and existing saved-state compatibility; personal assignments are not defaults.

## 6.0 System requirements

**CR-00006, implemented and baselined:** The calculator records intervals and activity counters; diagnostics/CSV analysis belongs on the Mac. The recorded design caps the power monitor's static RAM at 1 KiB and permits CSV export on USB only. Existing changes reduce needless redraws and timer activity; extended battery-life and diagnostic verification remain open. The 1 KiB cap belongs to CR-00006, not CR-00007.

**CR-00007, proposed:** Use identical toolchain/configuration for matched builds. Record baseline and candidate PG5 and QSPI sizes, linked flash sections, static RAM (.data/.bss), and practical runtime memory at representative catalog sizes. Investigate avoidable growth. No numeric cap is assigned.

## 7.0 Development environment

Use macOS simulator and DM32 target builds. Keep the PG5 and QSPI image matched; verify build and QSPI CRC/size metadata before packaging. CR-00002 is the established correction for this build path.

## 8.0 Verification handoff

This is a draft acceptance matrix, not a VVP revision or a test result.

| Test | Expected result |
| --- | --- |
| Create three entries individually; browse and activate each | All names remain available; the solver can use the selection without re-entry. |
| Empty catalog, duplicate name, invalid type, cancelled edit | No overwrite, unrelated mutation or unintended active-equation change. |
| Edit and delete selected/inactive entries | Changes affect only the target. Active-selection behavior is explicit and never substitutes a different equation silently. |
| Parent and child each contain Q; select child Q, then remove or replace it using the relevant paths | No silent substitution of the parent's equation. Verify sibling isolation as well. |
| State save and restore; restart | Entries are restored to the correct directories under the supported state workflow. |
| Legacy STEQ, RCEQ, NextEq and list solving | Existing direct and list-based behavior remains unchanged. |
| Matched builds, size comparison and DM32 final check | Compare size/RAM and verify PG5/QSPI integrity; simulator regression precedes final hardware acceptance. |

## 9.0 Configuration management

Use the existing five-digit CR register. No source edits, commits, release or acceptance claim for CR-00007. Before baselining the TPS/DDD, reconcile conflicting historical requirement identifiers, verify the current checkout and check for a later authoritative document. The historical firmware archive is `CR-00004-00006-d387958e`.

## Decision records

- [Document hierarchy and traceability](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=12574663-48cb-444c-a686-1a83769d88f2) · [Path and power commit record](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=7e4badc2-73c7-4260-981a-0fe57159fcbf) · [Static design](https://chatgpt.com/c/6b0d9cd3-e238-83ea-b93c-bc4b1d91a9bf?messageId=d816035b-2d6e-48b3-b993-031655f538ef)
- [CR-00007 design addendum](https://chatgpt.com/c/6b108d72-1628-83ea-82a6-58477e3f284f?messageId=46478c88-9c42-471f-abcf-59083d2f8b73) · [Upstream variable enumeration](https://github.com/c3d/db48x/blob/v0.10.0/src/variables.cc#L1494-L1584) · [Lookup](https://github.com/c3d/db48x/blob/v0.10.0/src/variables.cc#L644-L658) · [Current equation resolution](https://github.com/c3d/db48x/blob/v0.10.0/src/expression.cc#L2452-L2507) · [STEQ/RCEQ implementation](https://github.com/c3d/db48x/blob/v0.10.0/src/solve.cc#L1401-L1466)

## CR-00008 — Plotting design (superseding)

Implementation decomposition and traceability (descriptive; TPS defines product requirements).

| Design element | TPS trace | Source and implementation |
| --- | --- | --- |
| D01 Menu organization and native selection | T01, T02, T03, T09 | `src/menu.cc`, `src/ids.tbl`: PLOT groups Draw, Xrange, Yrange, Types and Options; Auto, Graph and Conic are absent. CLR preserves LCD in its original position and adds ClrPlot. The inherited shift-row renderer is unchanged; no custom availability renderer. PlotRefreshRate remains in Modes/UI; monochrome-compatible graphics remain available. |
| D02 Retained data | T03–T05 | `src/plot.cc/.h`, `src/variables.cc`: DrawRetained reads active EQ for equation plots (existing statistical data path for statistical types); captures input, type, sampling, columns and style. HOME-owned PlotBitmap state contains `{bitmap geometry entries}`. EQ and explicit user Pict are separate. |
| D03 Replay and geometry | T04–T05 | `src/plot.cc/.h`: identical geometry and a distinct entry support overlay; changed geometry replays retained entries on common axes. Identical entries are not duplicated. Temporary bitmap and state are committed together on successful completion. Existing standalone stack-driven plots keep their original path. |
| D04 Clear and isolation | T06, T07, T09 | `src/plot.cc`, `src/graphics.cc/.h`, `src/user_interface.cc/.h`: ClrPlot purges retained state and legacy metadata, then blanks the full LCD via the plot graphics path; stack clear does not purge plot state. User Pict, EQ and separate LCD command are not replaced by this mechanism. |
| D05 Retained display lifecycle (v2) | T08, T09 | `src/plot.cc`: managed replay shares the configured refresh clock across entries; suppresses redundant managed per-curve terminal refreshes, publishes the composite once before committing, checks halt/error after final refresh. `src/user_interface.cc`: managed grob refresh avoids a duplicate transfer; retained graphics wait for native keyboard dismissal rather than reentering the generic Show viewer. Standalone plotting and user graphics retain original paths. Native notification generation and error reporting are not suppressed. |
| D06 Resource and failure behavior | T04–T09 | Scoped managed target, temporary bitmap, retained entry list and geometry key; 400 × 240 monochrome bitmap payload 12,000 bytes. Additional allocations/peak RAM and long-term power impact are unmeasured. No new periodic timer. Halt/error before state commit preserves the previously committed retained state when possible. |

Source-level RCA: inherited plotting and graphics paths contain refresh/stack redraw operations appropriate to their original use. CR-00008 routed retained plots through the generic viewer and repeated transfers during replay, creating opportunities for the live command preview to reappear. The v2 change narrows the correction to the retained path; normal command previews remain intact. Hardware testing indicates the symptom is resolved in the exercised workflow, but the exact number of flashes and specific cause during ClrPlot were not independently instrumented. The earlier notification-suppression candidate was withdrawn and is excluded. Legacy bitmap-only trial state is not recoverable as equation entries. See CR-00008 and VVP for tested and open cases.
