# OS84

Independent RPL calculator firmware derived from [DB48X](https://github.com/c3d/db48x), for the SwissMicros DM32.

**Evaluation source: 0.10.0-0.2-hw3.** This is a development checkpoint, not a formally accepted firmware release. It is provided for independent use, building and experimentation. DM32 is the acceptance platform; DM42n compatibility is maintained without formal hardware verification; the original DM42 is unsupported by OS84.

OS84 is maintained by its owner. This repository is provided without a support service, issue tracker, solicitation of contributions, or commitment to further releases. Users are free to copy, modify and redistribute covered material under its applicable licenses. Independent forks are welcome as permitted by those licenses.

## Source lineage

- Upstream: [DB48X v0.10.0](https://github.com/c3d/db48x/tree/5d5a638a5b7f56bfdcdbae55dfa726dcbd18de4f), `stable`, commit `5d5a638a5b7f56bfdcdbae55dfa726dcbd18de4f`.
- Original OS84 hw3 build base: `3626b04e5d3b56308c30939f6e4890683e561ff7`. The equivalent published parent `25b5a991ab6657155885544c1c2265182907bf33` preserves the upstream ancestry and OS84 implementation; two OS84 history entries have narrowly sanitized documentation paths.
- Evaluation source applies CR-00009, CR-00004 deferral, CR-00001/CR-00009/CR-00008 follow-up, and CR-00010 recovery, in that order. The 23 changed-source SHA-256 entries in `OS84-hw3-source.sha256` describe the pre-build checkpoint. They are checked before publication; the build may regenerate help and QSPI metadata.
- The original local DM32 build reported matching PG5/QSPI IDs 27/27 and same-ELF verification. This is historical evidence, not a guarantee that an independent build is byte-identical or that the full regression suite has passed. CR-00004 and CR-00007 remain deferred; release integrity, state recovery, custom-header investigation and remaining regressions are open. No firmware binaries are distributed here as part of this source checkpoint.

## Build for DM32

Install Git, GNU Make, the ARM bare-metal GNU toolchain (`arm-none-eabi-gcc`, `arm-none-eabi-g++`, binutils, newlib), Python 3, FreeType development tools, and the standard utilities specified in [BUILD.md](BUILD.md). On macOS, ensure GNU coreutils and GNU Make are on PATH; the known hw3 build used Arm GNU Toolchain 15.3.rel2. Qt is needed for simulator builds. See the inherited build instructions for platform-specific prerequisites; their upstream hardware support and contribution instructions are not OS84 policy.

```sh
git clone https://github.com/IR7777/OS84.git
cd OS84
git submodule update --init --recursive
```

From the fresh checkout, verify the pre-build source hashes (macOS):

```sh
shasum -a 256 -c OS84-hw3-source.sha256
```

On Linux use `sha256sum -c OS84-hw3-source.sha256` instead. Use GNU Make (`gmake` on macOS if installed under that name). The native DM32 distribution build used:

```sh
gmake dm32-fw-fwdist VERSION=0.10.0-0.2-hw3
python3 tools/verify-os84-pair.py . 0.10.0-0.2-hw3
```

On Linux substitute `make` if it is GNU Make. Keep the version string within 15 characters to fit the native program metadata. Do not invoke installation targets merely to build. Preserve build output, map, linked ELF and both firmware images. A fresh build generates its own matching build IDs. The native build may retry after QSPI metadata changes; do not suppress this check.

**Never mix `db50x.pg5` and `db50x_qspi.bin` from different builds.** Back up calculator state and programs before any experimental installation. Only use a pair that passes the same-ELF verification. Follow the relevant DM32 installation guidance in [INSTALL.md](INSTALL.md); do not follow the upstream instructions for an original DM42. No installation, warranty or support is implied.

## Attribution and licenses

The DB48X project's original authors, history, copyright notices and [AUTHORS](AUTHORS) record are preserved. OS84 modifications are identified in the Git history and this dated evaluation record (2026-12-14). OS84 is independent of DB48X, HP and SwissMicros and is not endorsed or supported by those parties.

The covered core software is distributed under the inherited [GNU LGPL v3](LICENSE.txt), incorporating the [GNU GPL v3](LICENSE-GPL-3.0.txt). Dependencies and assets retain their own applicable terms and notices; this statement does not grant additional rights in third-party material. Pinned dependencies retain their original repositories and licenses. The historical upstream engineering and other documentation remains available, but may describe earlier candidates rather than the hw3 evaluation checkpoint.

Provided as-is, without warranty, subject to applicable license terms.
