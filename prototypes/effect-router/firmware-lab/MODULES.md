# Preset module-value audit

This inventory describes the current staged editor and native firmware menus. It is not proof that the full graph,
preset browser, automation or audio handoff is integrated.

| Module | Captured by the staged preset | Scope |
| --- | --- | --- |
| Input, Output, Recorder | Layout, color and connected cables; no parameter values | Graph-local |
| EQ | Bass, treble and both frequency parameters | Native track or Sound parameters |
| Delay | Rate, feedback, ping-pong, analog/digital and sync level/type | Native track or Sound parameters and settings |
| Mod FX | Rate, depth, feedback, offset and type | Native track or Sound parameters and settings |
| Stutter | Rate, Song-following selection, quantization, reverse and ping-pong | Native track or Sound parameter and settings |
| Saturation | Clipping amount | Native track setting |
| Filters | LPF and HPF modes, frequency, resonance, morph and routing | Native Audio/Kit track parameters and settings |
| Bit reduction | Bitcrush and sample-rate reduction | Native track or Sound parameters |
| Level / Pan | Level and pan, including the Sound graph's separate post-mix pan | Native track or Sound parameters |
| Compressor | Threshold | Native track or Sound parameter |
| Reverb Send | Send amount and cables | Native track or Sound parameter; graph-local cables |
| Reverb Bus | Layout and cables; no shared Reverb settings | The bus refers to the Song-wide Reverb |
| LFO | Shape, rate, layout and control cables | Staged graph-local settings and wiring |

These rows follow the staged `FxRoutingEditor::parameterAt` and its horizontal menus, plus the upstream EQ, Delay,
Stutter, Mod FX and Reverb menus. The supported processor definitions are in the staged `model/fx_routing/patch.h`.
The combined draft supports an LFO control connection to EQ Bass, but that route is not yet exposed in production.

The native Reverb menu also displays room size, damping, width, model, pan, filters and sidechain. Those controls refer
to the Song-wide Reverb, so the track preset deliberately does not capture or overwrite them. A future independent
Reverb processor needs its own fields. `StutterSong` retains the choice to follow the destination Song's stutter
configuration; the destination Song's settings are not stored in the preset.

Native track/Sound parameter automation remains in the Clip or Kit row. The preset contains current values only, not
automation nodes. Existing native automation continues to control its corresponding parameter after load. Independent
graph-module parameters need separate persisted instance identities and fresh identities on preset load; that work is
not implemented in this lab.

The current field registry uses fixed native module IDs and is not a general solution for multiple independent
instances of the same effect. If module limits or owner-local parameter models change, update the registry, codec and
tests together. Static processor changes, graph publication, target capacity and old-resource retirement remain gated.
