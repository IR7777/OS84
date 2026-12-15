# OS84

**An independent RPL scientific and engineering calculator firmware for the SwissMicros DM32.**

Inspired by the HP 48SX and HP 48GX, OS84 aims to carry the traditional HP48 calculator experience forward: mathematical depth, a powerful stack-based programming environment and intuitive everyday operation on modern hardware.

[Project history](#heritage-and-lineage) · [Development philosophy](#why-os84) · [Current changes](#whats-different-so-far) · [Development notes](#development-notes-and-technical-references) · [Changelog](CHANGELOG.md) · [Build instructions](#build-for-dm32)

> **Current evaluation: `0.10.0-0.2-st2`** — source available for independent building and experimentation. This is not a formally accepted firmware release.

## Heritage and lineage

The name **OS84** commemorates 1984, when Hewlett-Packard began designing the operating system that became RPL. The HP 48 series subsequently established the calculator experience that inspires OS84.

OS84 was established in 2026 as an independent derivative of Christophe de Dinechin's [DB48X](https://github.com/c3d/db48x), branching from its [v0.10.0](https://github.com/c3d/db48x/tree/v0.10.0) codebase. It preserves the original software ancestry, authorship and attribution while pursuing a different product direction.

<p align="center">
  <img src="Engineering/figures/OS84-project-lineage.jpg" alt="Calculator software lineage from the HP-42S and HP 48 series through WP34S, WP43, C47/R47, newRPL and DB48X to OS84 in 2026" width="850">
</p>

The HP48 tradition also inspired [newRPL](https://sourceforge.net/projects/newrpl/). The WP calculator projects and [C47/R47](https://47calc.com/) represent a separate lineage that has contributed ideas and techniques to the broader calculator firmware community. DB48X acknowledges influences from both; OS84 directly inherits DB48X rather than the WP/C47 codebase.

## Why OS84?

DB48X pursues a broad, self-contained scientific and engineering computing environment. OS84 shares that foundation but places greater emphasis on the traditional scientific calculator experience: **mathematical depth without unnecessary operational complexity**.

The independent development direction emphasizes:

- **Core mathematics:** exact and numerical computation, symbolic algebra, calculus, equation solving, linear algebra, statistics, probability and complex numbers.
- **Practical scientific and engineering workflows:** units, dimensional analysis, plotting, useful reference constants and equations, and RPL programmability.
- **Ease of use:** consistent menus, familiar HP48-style interactions and a restrained display, without sacrificing existing useful functionality.
- **Efficient and reliable operation:** responsiveness, sensible use of limited hardware resources and careful regression testing.
- **Independent evolution:** selectively incorporate relevant DB48X improvements while developing capabilities aligned with OS84's own objectives.

## What's different so far?

| Area | Changes in the current evaluation source |
| --- | --- |
| Interface and navigation | Shorter, more readable scientific and engineering softkey names, including 68 display-only catalog label changes; optional static labels and improved scrolling behavior. |
| Constants | A curated catalog of 333 reference constants, with reviewed nominal values and units. Native constant actions and the configurable numerical precision are retained; the default remains 24 significant digits. Shipped historical/holiday date entries are removed without removing calendar arithmetic. |
| Equation library | Retains the focused DB48X v0.9.20 library scope of 163 equation sets and 673 equations, with more compact menu labels. |
| Statistics | Three-page STAT menu with 45 actions, direct multicolumn entry, sample/population statistics, equation-first fits, corrected BestFit and retained statistical plots. [Statistics details](Development-Notes/statistics.md). |
| Plotting | Reorganized plot controls, retained equations and statistical data on common axes when ranges change, and explicit clearing without switching the current display. |
| Status bar | Configurable directory path, adaptive single-/two-row display and complete stack rows. Retired programmable Header execution. |
| Power management | Reduced unnecessary redraws and wakeups, with diagnostic facilities to help assess activity. No battery-life improvement is quantified. |
| Reliability | Corrected saved-directory parsing for native special names and strengthened verification of matched firmware images. |

The current st2 source is published with a verified native DM32 build and owner approval of the STAT workflow. The earlier st1 mathematical and plotting changes received positive preliminary physical feedback. Full native runtime, hardware regression and state-recovery verification remain open.

**Measured combined firmware: 1,113,344 bytes** — -57,528 (-4.913%) versus the original DB48X v0.10.0 build.

![OS84 firmware size evolution](Development-Notes/figures/firmware-size-evolution.svg)

[Measured firmware sizes and methodology](Development-Notes/firmware-size.md).

## Development notes and technical references

- [Statistics](Development-Notes/statistics.md) — complete STAT menu tables, simplified data entry, mathematical definitions, direct fitted equations and retained statistical plots.
- [Persistent Plotting](Development-Notes/plotting.md) — Plot Hold, Clear Plot and dynamic rescaling.
- [Scientific Constants](Development-Notes/scientific-constants.md) — Categories, labels, units and numerical values; independent revalidation with a downloadable research workbook.
- [Scientific Nomenclature](Development-Notes/scientific-nomenclature.md) — HP48-style softkeys and documented scientific abbreviations, with the complete Excel naming review.
- [Equation Library](Development-Notes/equation-library.md) — A focused library, scientific relevance and concise menu labels.
- [Power Management](Development-Notes/power-management.md) — Reduced unnecessary activity and diagnostic measurements.
- [Adaptive Status Bar](Development-Notes/status-bar.md) — Directory navigation, automatic layout and retirement of programmable headers.
- [Firmware Size and Optimization](Development-Notes/firmware-size.md) — Native build measurements and incremental size changes.

## Hardware and availability

| Platform | Status |
| --- | --- |
| SwissMicros DM32 | Primary development and hardware acceptance platform |
| SwissMicros DM42n | Compatibility maintained at risk; not formally hardware-verified |
| Original SwissMicros DM42 | Outside OS84 support scope |

OS84 is an owner-maintained, public source project. Anyone may obtain the source and independently build, experiment with, modify or redistribute covered material under its applicable licenses. This repository is not a community-support or collaborative-development service: it does not accept bug reports, pull requests or requests for assistance, and makes no commitment to future releases. No new firmware binaries are distributed as part of this evaluation checkpoint.

## Build for DM32

Install Git, GNU Make, the ARM bare-metal GNU toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-g++`, binutils, newlib), Python 3, FreeType development tools, and the standard utilities specified in [BUILD.md](BUILD.md). On macOS, ensure GNU coreutils and GNU Make are on PATH; the known hw3 build used Arm GNU Toolchain 15.3.rel2. Qt is needed for simulator builds. See the inherited build instructions for platform-specific prerequisites; their upstream hardware support and contribution instructions are not OS84 policy.

```sh
git clone https://github.com/IR7777/OS84.git
cd OS84
git submodule update --init --recursive
```

From the fresh checkout, verify the pre-build source hashes (macOS):

```sh
shasum -a 256 -c OS84-st2-source.sha256
```

On Linux use `sha256sum -c OS84-st2-source.sha256` instead. Use GNU Make (`gmake` on macOS if installed under that name). The native DM32 distribution build used:

```sh
gmake dm32-fw-fwdist VERSION=0.10.0-0.2-st2
python3 tools/verify-os84-pair.py . 0.10.0-0.2-st2
```

On Linux substitute `make` if it is GNU Make. Keep the version string within 15 characters to fit the native program metadata. Do not invoke installation targets merely to build. Preserve build output, map, linked ELF and both firmware images. A fresh build generates its own matching build IDs. The native build may retry after QSPI metadata changes; do not suppress this check.

**Never mix `db50x.pg5` and `db50x_qspi.bin` from different builds.** Back up calculator state and programs before any experimental installation. Only use a pair that passes the same-ELF verification. Follow the relevant DM32 installation guidance in [INSTALL.md](INSTALL.md); do not follow the upstream instructions for an original DM42. No installation, warranty or support is implied.

## Technical provenance

- Upstream: [DB48X v0.10.0](https://github.com/c3d/db48x/tree/5d5a638a5b7f56bfdcdbae55dfa726dcbd18de4f), `stable`, commit `5d5a638a5b7f56bfdcdbae55dfa726dcbd18de4f`.
- Original OS84 hw3 build base: `3626b04e5d3b56308c30939f6e4890683e561ff7`. The equivalent published parent `25b5a991ab6657155885544c1c2265182907bf33` preserves the upstream ancestry and OS84 implementation; two OS84 history entries have narrowly sanitized documentation paths.
- Published hw3 source: `ac37e71e7d462f4b6c6d33795922b149a0c98010`. The hd3 evaluation applied the CR-00004 and CR-00011 header changes. The st2 evaluation adds CR-00012 statistics and retained statistical plotting. The 35 entries in `OS84-st2-source.sha256` describe the cumulative changed pre-build source. The build may regenerate help and QSPI metadata.
- The local st2 native build was reverified against its linked ELF; matched IDs 42/42. The owner authorized publication of the accepted STAT workflow; individual st2 physical test results are not separately enumerated here. CR-00007 remains deferred; full regression, state recovery and release integrity remain open. This evidence does not establish a formally accepted release or guarantee a byte-identical independent build.

## Attribution and licenses

The DB48X project's original authors, history, copyright notices and [AUTHORS](AUTHORS) record are preserved. OS84 modifications are identified in the Git history and this dated evaluation record (2026-12-15). OS84 is independent of DB48X, HP and SwissMicros and is not endorsed or supported by those parties.

The covered core software is distributed under the inherited [GNU LGPL v3](LICENSE.txt), incorporating the [GNU GPL v3](LICENSE-GPL-3.0.txt). Dependencies and assets retain their own applicable terms and notices; this statement does not grant additional rights in third-party material. Pinned dependencies retain their original repositories and licenses. The historical upstream engineering and other documentation remains available, but may describe earlier candidates rather than the st2 evaluation checkpoint.
