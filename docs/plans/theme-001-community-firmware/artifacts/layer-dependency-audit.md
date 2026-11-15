# Layer dependency audit

The graph records prerequisites needed to apply the current patches as well as code prerequisites. Each declared dependency closure was replayed against an isolated v1.3.0 base using three-way patch application. Added header references were checked against earlier layers. A successful patch replay alone does not prove that a subset compiles.

## Corrections

| Layer | Previous prerequisites | Current prerequisites | Reason |
| --- | --- | --- | --- |
| 0012 Shared Audio and Grid colors | 0007, 0011 | 0001 | The earlier layers supplied patch context, not color behavior. Reanchor the tests and narrow the Output patch context. |
| 0015 OLED Clip ruler | 0006 | 0001 | Move two formatting-only changes back into the Kit clipboard layer. |
| 0017 Recoverable Audio Clip Start | 0008, 0014, 0015 | 0008, 0015 | The OLED waveform layer supplied unrelated renderer context. |
| 0019 Velocity Drums profiles | 0015 | 0001 | Anchor keyboard changes on existing declarations instead of the ruler's render method. |
| 0021 Externally stepped MIDI Clips | 0007, 0009, 0020 | 0009, 0020 | Move an include-order change back into Kit reuse; retain the runtime-setting and compatibility prerequisites. |
| 0022 Preview-only note input | 0002, 0019 | 0002 | The velocity profile supplied adjacent header context, not recording behavior. |
| 0025 Kit choke groups | 0006, 0012, 0016, 0021 | 0006, 0016, 0021 | Shared track-color code supplied unrelated Output context. |
| 0026 Shared Song scale menu | 0005, 0010, 0022, 0024, 0025 | 0017 | The scale menu changes the undo logger helper introduced by Audio Clip Start editing; the other edges were inherited or contextual. |
| 0027 Precise envelope time controls | 0026 | 0001 | Envelope controls do not use the scale menu. |

## Retained context dependencies

Some edges are needed by the current patch form even where the features are conceptually separate. In particular, 0017's Clip View hunk is anchored next to the ruler's invalidation call, 0021's runtime-setting changes are adjacent to the sustain setting, and 0022's keyboard state hunk is adjacent to the chord layer's press-order state. These edges are retained so a selected stack applies reliably without changing the final firmware tree.

## Verification

- All 26 non-base layers replayed with their declared dependency closures in isolated object stores. The complete layerctl projection reproduced the previous firmware tree exactly, excluding the catalog moved to this repository.
- Release builds passed for: 0015 alone; 0019 alone; 0002 + 0012 + 0022 + 0027; 0008 + 0015 + 0017 + 0026; and 0006 + 0009 + 0016 + 0020 + 0021 + 0025. Each combination also includes the base.
- The host UnitTests suite passed for the 0002 + 0012 + 0022 + 0027 combination. Physical device behavior was not tested.
