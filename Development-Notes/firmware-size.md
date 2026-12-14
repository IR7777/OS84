# Firmware size and optimization

**OS84 hd3 is 5.258% smaller than the original DB48X v0.10.0 build**, saving 61,568 bytes of combined firmware image storage. The PG5 image alone is 7.613% smaller.

![OS84 firmware size evolution](figures/firmware-size-evolution.svg)

## Native build measurements

| Checkpoint | PG5 bytes | QSPI bytes | Combined bytes | ELF text | ELF data | ELF bss |
|---|---:|---:|---:|---:|---:|---:|
| DB48X v0.10.0 | 842,060 | 328,812 | 1,170,872 | 1,002,344 | 168,504 | 4,164 |
| OS84 hw3 | 776,308 | 331,228 | 1,107,536 | 1,019,520 | 87,992 | 4,988 |
| OS84 hd1 | 778,500 | 331,356 | 1,109,856 | 1,021,784 | 88,048 | 4,988 |
| OS84 hd2 | 778,620 | 331,348 | 1,109,968 | 1,021,896 | 88,048 | 4,972 |
| OS84 hd3 | 777,956 | 331,348 | 1,109,304 | 1,021,232 | 88,048 | 4,968 |

## Incremental effects

| Change | PG5 delta | QSPI delta | Combined delta |
|---|---:|---:|---:|
| Earlier OS84 work (cumulative) | -65,752 (-7.808%) | +2,416 (+0.735%) | -63,336 (-5.409%) |
| Directory path + whole stack rows | +2,192 (+0.282%) | +128 (+0.039%) | +2,320 (+0.209%) |
| Adaptive layout / fallback removal | +120 (+0.015%) | -8 (-0.002%) | +112 (+0.010%) |
| Retire programmable Header | -664 (-0.085%) | +0 (+0.000%) | -664 (-0.060%) |
| Net header work (CR-00004 / CR-00011) | +1,648 (+0.212%) | +120 (+0.036%) | +1,768 (+0.160%) |
| Total OS84 vs. upstream | -64,104 (-7.613%) | +2,536 (+0.771%) | -61,568 (-5.258%) |

The new adaptive status bar and directory display cost 2,432 bytes before the inherited programmable-header mechanism was retired. Retiring that mechanism recovered 664 bytes. The net header work adds 1,768 bytes (0.160%) relative to hw3 while providing the new layout and eliminating automatic background Header evaluation.

## Measurement method

- Original baseline: DB48X v0.10.0, commit `5d5a638a5b7f56bfdcdbae55dfa726dcbd18de4f`, rebuilt from source rather than using a downloaded binary.
- Five native DM32 checkpoints, identical recorded toolchain and dependency pins, equal-length version overrides; the comparison spans two local build runs.
- Each reported pair passed same-ELF, CRC, native build-ID, distribution and archive checksum checks.
- PG5 includes the 20-byte SHA-1 trailer; QSPI includes four CRC correction bytes. The combined metric is their actual file lengths, not compressed archive size or simulator executable size.
- Earlier OS84 work is a cumulative interval; the individual header deltas are measured successive patches. The December 3 OS84 candidate is not the upstream baseline.
- ELF section totals are supplied for context only; they are not peak working RAM, stack usage or battery-life measurements.

[Download measured data (CSV)](references/firmware-sizes.csv) · [Changelog](../CHANGELOG.md)

## Evaluation identity

`0.10.0-0.2-hd3`, matched native build IDs 38/38. Positive owner DM32 feedback; full regression and formal release acceptance remain open.

SHA-256 of the measured local artifacts:

- `db50x.pg5`: `be9c7d4a4540c23dd41d5ed652d50b6119e2cba7d7c1b17add752920da59c529`
- `db50x_qspi.bin`: `5cf0011a4da0e0c119bb4a988fa2029241a390699222627d82efd0ff444e0c60`
- `db50x.elf`: `77f39b495bad4a50c089df830cfaf6b3b0874a9945354160f0eae6900ea431f1`
