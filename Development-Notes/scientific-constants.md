# Scientific Constants

[OS84 overview](../README.md) · Evaluation `0.10.0-0.2-hw3` · 2026-12-14

## What changed

- Comprehensive overhaul of inherited DB48X constants, categories, labels, units and numerical values.
- Independent revalidation against published government and scientific authority data.
- Removal of unnecessary and scientifically irrelevant entries.
- No automatic acceptance of inherited reference data.
- Complete research, sources and selection rationale documented in Excel.

## Catalog review

| Disposition | Entries |
| --- | ---: |
| Keep | 94 |
| Keep / update | 239 |
| Remove | 115 |
| Total reviewed inventory | 448 |

The resulting catalog retains 333 reference entries. The inventory includes historical HP comparison entries, so its total is not a count of DB48X built-in constants alone. Keep / update is the approved review category, not a claim that every one of those 239 entries needed a different numerical value.

## Reference policy

- CODATA 2022 recommended values as published by [NIST](https://physics.nist.gov/cuu/Constants/) for applicable physical constants.
- [BIPM SI defining constants](https://www.bipm.org/en/measurement-units/si-defining-constants) for exact SI definitions; appropriate domain authorities for quantities outside CODATA.
- Document units, identity, material conditions and published uncertainty where applicable. Ordinary catalog evaluation returns the approved nominal value; uncertainty evidence remains in the workbook.
- Preserve native mathematical evaluators, configurable precision and ordinary constant actions. The default remains 24 significant digits; this is computational precision, not a claim of measurement accuracy.
- Remove the historical/holiday date catalog without removing native calendar arithmetic.

A concrete example is the shared electron-volt conversion: the inherited factor `1.60217733E-19 J` is corrected to the exact SI value `1.602176634E-19 J` per [NIST CODATA](https://physics.nist.gov/cgi-bin/cuu/Value?Revj).

## Research workbook

**[Download the complete Constants Requirements workbook (.xlsx)](references/OS84-Constants-Requirements.xlsx)**

The Constants sheet records the approved 448-row disposition, reference sources and numerical targets. Constants Evidence and Equations preserve earlier comparison and investigation records; their historical counts and unresolved items are not the final catalog decision. The workbook documents the review and its limits rather than certifying all runtime calculations.

For category and label changes, see [Scientific Nomenclature](scientific-nomenclature.md).
