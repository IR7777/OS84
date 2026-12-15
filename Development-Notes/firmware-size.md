# Firmware size and optimization

**OS84 st2 measured combined firmware: 1,113,344 bytes.** Change versus rebuilt original DB48X v0.10.0: -57,528 (-4.913%).

![OS84 firmware size evolution](figures/firmware-size-evolution.svg)

## Native build measurements

| Checkpoint | PG5 bytes | QSPI bytes | Combined bytes | ELF text | ELF data | ELF bss |
|---|---:|---:|---:|---:|---:|---:|
| DB48X v0.10.0 | 842,060 | 328,812 | 1,170,872 | 1,002,344 | 168,504 | 4,164 |
| OS84 hw3 | 776,308 | 331,228 | 1,107,536 | 1,019,520 | 87,992 | 4,988 |
| OS84 hd1 | 778,500 | 331,356 | 1,109,856 | 1,021,784 | 88,048 | 4,988 |
| OS84 hd2 | 778,620 | 331,348 | 1,109,968 | 1,021,896 | 88,048 | 4,972 |
| OS84 hd3 | 777,956 | 331,348 | 1,109,304 | 1,021,232 | 88,048 | 4,968 |
| OS84 st1 | 781,308 | 331,644 | 1,112,952 | 1,024,832 | 88,096 | 4,968 |
| OS84 st2 | 781,748 | 331,596 | 1,113,344 | 1,025,224 | 88,096 | 4,968 |

## Incremental image-size changes

| Interval | PG5 delta | QSPI delta | Combined delta |
|---|---:|---:|---:|
| DB48X v0.10.0 → OS84 hw3 | -65,752 (-7.808%) | +2,416 (+0.735%) | -63,336 (-5.409%) |
| OS84 hw3 → OS84 hd1 | +2,192 (+0.282%) | +128 (+0.039%) | +2,320 (+0.209%) |
| OS84 hd1 → OS84 hd2 | +120 (+0.015%) | -8 (-0.002%) | +112 (+0.010%) |
| OS84 hd2 → OS84 hd3 | -664 (-0.085%) | +0 (+0.000%) | -664 (-0.060%) |
| OS84 hd3 → OS84 st1 | +3,352 (+0.431%) | +296 (+0.089%) | +3,648 (+0.329%) |
| OS84 st1 → OS84 st2 | +440 (+0.056%) | -48 (-0.014%) | +392 (+0.035%) |
| Original DB48X → st2 | -60,312 (-7.162%) | +2,784 (+0.847%) | -57,528 (-4.913%) |

The st1 checkpoint is retained as historical evaluation evidence, not a published firmware. The st2 checkpoint is the corrected STAT source evaluation. The owner authorized source publication as-is; no broad optimization or unrelated feature removal is included.

## Measurement method

The original upstream baseline is DB48X v0.10.0, commit `5d5a638a5b7f56bfdcdbae55dfa726dcbd18de4f`, rebuilt from source. Recorded native measurements for upstream through hd3 were made with identical recorded tools and dependency pins; st1 was measured against hd3 using the same recorded tools and pins. The st2 size is independently remeasured from the archived linked ELF and matching image bytes. hd3 toolchain and pins match; st1 toolchain and pins match

PG5 includes its SHA-1 trailer; QSPI includes the four CRC-correction bytes. Combined size is the sum of actual image lengths, not compressed archive size. ELF static sections are not peak working RAM or battery measurements.

## Current evaluation identity

Native version `0.10.0-0.2-st2`, matching build IDs 42/42. Verified same-ELF PG5/QSPI, CRC, build-ID and archived distribution integrity. The measured combined size is 1,113,344 bytes (+4,040 (+0.364%) versus hd3; -57,528 (-4.913%) versus original DB48X v0.10.0). hd3 toolchain and pins match; st1 toolchain and pins match Full native runtime and physical regression coverage remain open.

SHA-256 of the measured artifacts (not public binary downloads):

- `db50x.pg5`: `0524b677a3ed47de2a8fcddcf13b529b85bf6727af426ceca276dbc0694e08f6`
- `db50x_qspi.bin`: `73f9c861245e254bd1187e907e046c931c6f25ff12e75c861b420d7c8f4e506f`
- `db50x.elf`: `cab66b6b3686feafe19647fe2a2ff75ede287261118d046fcb92318c2f1abec8`
- `db50x-v0.10.0-0.2-st2.tgz`: `d7de1f16da5c4ad7ebe4c667ecb30965971cb91aa939f93ef3eb366f5677133c`

[Measured data (CSV)](references/firmware-sizes.csv) · [Statistics](statistics.md) · [Changelog](../CHANGELOG.md)
