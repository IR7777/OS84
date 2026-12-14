# Equation Library

[OS84 overview](../README.md) · Evaluation `0.10.0-0.2-hw3` · 2026-12-14

## What changed

- Focus on scientific accuracy, relevance and practical utility rather than catalog size.
- Reduction from 1,491 equations to a focused library of 673 equations.
- Elimination of excessively long menu labels, some requiring over 70 seconds to scroll in observed use.
- Restoration of concise, HP 48SX-style softkey naming.
- Abbreviations based on recognized government, scientific and engineering conventions wherever applicable.
- Complete nomenclature research and naming decisions documented in Excel.

| Catalog | Equation sets | Equations |
| --- | ---: | ---: |
| DB48X v0.10.0 | 333 | 1,491 |
| OS84 hw3 | 163 | 673 |
| Excluded newer additions | 170 | 818 |

OS84 retains the more focused DB48X v0.9.20 equation catalog within the v0.10.0 firmware foundation. The retained equation expressions are preserved, while their constant dependencies were reviewed against the revised constants catalog. This is a deliberate scope decision, not a rollback of the firmware engine or a claim that the excluded equations were mathematically incorrect.

The longer-term standard is independent scientific revalidation rather than automatic acceptance of inherited equations. The current inventory and dependency review do not establish that every retained formulation or solver path has been independently validated.

## Technical references

- [Softkey Naming Review (.xlsx)](references/OS84-CR00001-Softkey-Naming-Review.xlsx) — approved scientific and engineering abbreviations, source locations and label widths.
- [Constants Requirements (.xlsx)](references/OS84-Constants-Requirements.xlsx) — constants research and the original equation-library comparison on the Equations sheet.
- [Scientific Constants](scientific-constants.md) and [Scientific Nomenclature](scientific-nomenclature.md).
