# DB50X Change Request Register

**Status:** Updated working register, 2026-12-02 (equation-library scope reconciliation). No controlled revision assigned.

Five-digit CR identifiers are used for new records. Existing Git commit messages retain their original identifiers. Statuses are aligned with the updated TPS, section 9.0; they do not imply additional verification or approval.

| CR | Description | Status | Recorded Git reference | TPS reference |
| --- | --- | --- | --- | --- |
| CR-00001 | Equation library label abbreviations | Closed | `5c5b3cda` | 2.3, 4.1 |
| CR-00002 | QSPI CRC build correction | Closed | `ba7d43c5`, `ee4a281e` | 7.0 |
| CR-00003 | Static softkey labels and scrolling | Closed; DM32 acceptance recorded | `05b3fef4` | 2.3 |
| CR-00004 | Directory path display | Closed; DM32 visual acceptance recorded | Shared recovered baseline `d387958e` | 2.1, 2.2, 5.3 |
| CR-00005 | Static toggle built-in help | Open | Not established | 2.3 |
| CR-00006 | Battery monitoring, power optimization and diagnostics | Implemented and baselined; extended validation open | Shared recovered baseline `d387958e` | 6.0 |
| CR-00007 | [User-defined equation library (Local Equation Catalog)](ChangeRequests/CR-00007.md) | Open; next development objective; requirements and draft design only | Not implemented | 2.2, 3.3, 4.1, 6.0 |

Last documented local stable baseline: `d387958e`. Historical firmware archive: `CR-00004-00006-d387958e`. Confirm local checkout and individual commit mappings before implementation or formal baselining.

## Document control

- [TPS](TPS.md): product requirements and hardware constraints.
- [DDD](DDD.md): implementation description and requirement traceability.
- [VVP](VVP.md): preliminary verification notes; detailed procedures deferred.
- Individual change request records reside in `ChangeRequests/`. Only CR-00007 has an existing standalone record in this export; earlier entries are summarized above.
- Review and approve proposed changes before implementation. Use physical DM32 hardware for final acceptance. Preserve required upstream attribution and local Git history.

## CR-00008 — Register update

| CR | Description | Status | Base | TPS trace |
| --- | --- | --- | --- | --- |
| CR-00008 | [Plot menu organization, retained plots and display stability](ChangeRequests/CR-00008.md) | Hardware functional acceptance PASS; build-ID warning and detailed regression evidence open; not closed | d387958e | CR8-T01–T09 |

CR-00007 remains open and deferred; its rejected candidate is not included. CR-00008 remains on `cr-00008-plotting` for future review/push as an isolated change series. No merge or push has been performed.
