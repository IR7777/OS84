# Power Management

[OS84 overview](../README.md) · Evaluation `0.10.0-0.2-hw3` · 2026-12-14

## What changed

- Reduce unnecessary display redraws and timer wakeups without impairing calculator functions.
- Avoid redundant refreshes when displaying retained plots.
- Record diagnostic activity intervals and counters using a small, bounded static-memory budget.
- Export diagnostic CSV data when USB power is available; analyze it externally rather than add calculator UI overhead.

## Preliminary measurements

An overnight diagnostic recording from December 2–3, before the final plot-display correction, produced the following interval-weighted CPU activity figures:

| Power state | Recorded CPU activity |
| --- | ---: |
| Battery operation | 1.23% |
| USB operation | 26.69% |
| Powered off | 0.0000692% |

No powered-off display refreshes or timer events were observed in that recording. Up to ten lost records limit coverage, and elevated USB intervals could not be attributed to specific commands. These are activity counters, not electrical current or comparative battery-life measurements. Extended verification on the final candidate remains open.
