# SQLite Song storage

## Outcome

Explore a per-Song SQLite store as a new primary Song format, with XML import/export for compatibility. Keep WAV
samples and recordings external unless a later decision changes that scope. This work must not change or overwrite the
operator's Songs, current storage defaults, or firmware until the design and prototype have been validated.

Operator direction: make the SQLite implementation as lightweight as practical. Measure and minimize target code,
RAM, database size, write amplification and audio disruption; compare compile-time SQLite options and schema choices.
Keep the durability, compatibility and functional requirements above while reducing cost, and report measured tradeoffs.

## Product integration

- The current model saves Songs as XML by default and references separately stored audio files. JSON is an alternative
  representation, not the default Song format.
- The intended gain is a useful database format with indexed access, partial updates and transactions, rather than a
  second text serialization of the same data.
- A clean integration needs one database per Song, a deliberate Song schema, compatibility via XML import/export,
  and storage operations that do not disrupt playback or sample streaming.
- Existing serializers and Song loading cannot simply be removed: presets, SysEx and older projects may still use them.
- SQLite requires a Deluge-specific FatFs VFS and real validation of sync, failure recovery, memory and latency. The
  target SD driver's `CTRL_SYNC` currently reports success without an explicit cache flush, so transaction durability
  must not be assumed.

## Active work

- Operator direction: perform the SQLite work in a separate Git branch and worktree. Base it on the current committed
  checkout revision; the main checkout's uncommitted routing work stays in place and is not copied or overwritten.
- Worktree: `/Users/nonlogical/.codex/worktrees/sqlite-song-storage/fork.DelugeFirmware`, branch
  `codex/sqlite-song-storage`, based on `ef621f63dbce725c6d656633a13e18249417375b`; attached to the current chat.
- `/root/sqlite_storage` returned the RAM-disk study. With 153 Clips, indexing only Clip names and WAV paths
  took 3,020 sector writes on import and 19 for an edit at a 128 KiB cache. The 64 KiB cache took 4,093 writes
  on import. See `prototypes/sqlite-song/README.md` in the separate worktree. No firmware storage change.
- Pending: verify target sync, power-loss recovery and timing before considering a production Song store.
  Keep rollback and verified sync under the typed Song API. Preserve XML import/export and external WAVs.
- `/root` coordinates with the active FX routing plan. Keep workstreams independent and do not start a full firmware
  build while their source inputs are changing.

## Prototype evidence

- A single-connection SQLite VFS prototype passes transaction, rollback, injected sector-write and sync failure,
  unmount/remount and integrity checks using the firmware's FatFs implementation over a disposable RAM block device.
  SQLite's read-past-EOF behavior needs special handling because FatFs can extend a writable file on seek. The probe is
  in the separate worktree at `build/checks/sqlite-song/`; it does not prove physical SD recovery, audio scheduling,
  target RAM, code size or locking correctness.
- The SQLite 3.51.3 amalgamation compiles for the ARM target as an isolated object (386,931 bytes text and 6,682 bytes
  data/BSS before linking). The FatFs RAM-disk test also recovered across 22 simulated interruptions after complete
  sector writes; it does not model torn sectors, reordering or real power loss.
- A disposable XML-to-database schema probe under the separate worktree's `prototypes/sqlite-song` preserves unknown
  XML content and external WAV paths, tests an incremental Clip update and transaction rollback, and exports XML.
  It is a generic tree schema rather than a complete native Song schema; packed notes and real Song compatibility need
  further validation.
- The schema also semantically round-trips a corrected, annotation-stripped upstream wiki example containing two
  Instrument Clips, one Audio Clip and seven packed-note rows. It is not a current device-generated Song. An ARM
  stub-VFS link succeeds at 425,328 bytes text, 7,920 data and 940 BSS, including newlib and a dummy application; it
  cannot open files and is neither a target firmware integration nor the final size delta.
- The extracted single-connection FatFs VFS now links for ARM with SQLite and the actual FatFs objects; only the SD
  block driver and libc syscalls are stubs. Its standalone image is 459,792 bytes text, 7,936 data and 1,504 BSS, not
  a firmware size delta. It fails closed unless durable sync is verified. RAM-disk tests cover zero-filled gaps, short
  reads, injected errors and 42 sector-boundary interruptions; physical SD behavior remains unverified. Chunked I/O
  increased test write count and requires target latency and write-amplification measurements.
- A typed experimental Song API enforces one serialized writer, rollback journaling and FULL sync without exposing a
  raw SQL handle. Its FatFs RAM-disk checks cover XML import/export, incremental edits, rollback, sync/write errors,
  refusal to overwrite existing or foreign files, re-entry and unsafe-pragma rejection. Normal target writable opens
  remain disabled until real SD sync is verified; host heap usage is not a target measurement.
- On the same two small RAM-disk fixtures, a candidate with trimmed SQL features, a 64 KiB cache, 16 × 128-byte
  lookaside and 1 KiB pages reduced a Clip-attribute update from 57 to 20 sector writes, host peak heap from 200,096 to
  120,336 bytes, and the synthetic database from 40,960 to 12,288 bytes. The standalone ARM image used 441,296 bytes
  text, 6,480 data and 1,520 BSS. Journal, FULL sync, authorization and foreign keys remained enabled; these results
  do not establish target latency, available RAM, flash wear or a final page-size choice.

## Completion criteria

- Decide a per-Song database schema and import/export strategy from actual Song data and workflows.
- Demonstrate correct saves, loads, transactions and failure recovery with a suitable SD-card VFS.
- Verify available target memory, code size, I/O latency, audio continuity and real power-loss behavior.
- Preserve existing Songs and tools through XML import/export, and describe the player-facing workflow.
- Integrate and verify the complete firmware only after the prototype supports these claims. Hardware validation needs
  the operator's device; no flashing or publication is authorized by this plan.
