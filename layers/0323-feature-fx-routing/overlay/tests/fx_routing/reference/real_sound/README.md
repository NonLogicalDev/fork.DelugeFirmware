# Sound routing host reference

The fixture renders a seeded Delay tail through the production Sound renderer. It compares the default graph with the
fixed chain, including active compression and the input to a host recorder. It also switches Graph → Fixed → Graph with
non-center Graph Pan, creates automation nodes for that parameter, and round-trips them through Sound's XML parameter
writer and reader. After clearing the Delay, it starts a real oscillator Voice and checks that it produces audio through
the graph and remains active during the mode switches.

The host recorder captures buffers instead of writing a file. The fixture supplies bounded, contiguous host array
storage for its automation nodes and an in-memory file reader. It does not exercise per-voice pan modulation, real
recorder storage, complete Song or preset files, target timing, or hardware.

Run from a configured firmware projection:

```sh
sh tests/fx_routing/reference/real_sound/run.sh <output-directory>
```
