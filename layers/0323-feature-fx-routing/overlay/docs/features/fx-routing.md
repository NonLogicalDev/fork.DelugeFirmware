# Experimental track effects routing

FX Graph lets you change the order of built-in effects and connect parallel paths. It is experimental; save a copy of
your Song before testing it. Audio tracks, Synth tracks, and Kit buses have their own routing. Song effects do not.

## Open the editor

1. Enable **NL FX Routing** in Community Features.
2. Open an Audio, Synth, or Kit Clip. For an Audio track, set its Audio Clip **Mode** to **Player** for this test.
3. Stop transport and let the target track go quiet, including any effect tails.
4. Open the Clip's **FX** menu, select **Track FX mode**, and choose **FX Graph**. **Fixed Chain** selects the upstream fixed chain.
5. Choose **FX Routing → Edit**. Press **Back** to leave the editor, then play the Clip to hear the route.

Mode changes are rejected while transport runs. A busy or sounding track can also reject a change; stop playback and
wait for its tails to end before trying again. Switching back to Fixed Chain does not delete the saved graph. The feature
flag disables graph playback without deleting it. Graph-specific parameter and connection automation is not supported.

Once in **FX Graph**, you can disconnect and reconnect cables while the track is silent. You do not need to play a
note between edits. The grid shows the latest wiring even if a fade has not finished. On playback, the engine can
skip intermediate routes. Undo still follows your edits. Rewiring does not change parameter values or automation.

The initial Audio and Kit bus routing runs **IN → Saturation → Filters → Bit Reduction → Mod FX → EQ → Delay MIX →
Stutter → Level/Pan → Compressor → OUT**. On Synth tracks, Saturation and Filters remain before the graph in each voice.
Reverb Send and Reverb Bus are on the next page, with a separate Grain-to-Bus connection. IN and OUT represent the
track's signal path, not the physical sockets. The default graph also includes track level/pan and compressor stages.
On a Kit, enable **Affect Entire** to edit the Kit bus. With Affect Entire off, select a Sound Drum to edit its route.

The main 16 × 8 pads show the routing. In the initial layout, counting columns from the left and rows from the top:

- IN outputs are at columns 1–2, row 1; OUT inputs are at columns 15–16, row 1. Each pair is left then right.
- Saturation, Filters, Bit Reduction and Mod FX start in column 2 on rows 2–5, respectively.
- EQ occupies columns 2–9, row 6: left and right inputs, Bass, Bass Frequency, Treble, Treble Frequency, left and right outputs.
- Delay occupies columns 2–9, row 7: left and right inputs, Rate, Amount, left and right MIX, left and right WET. Sync, Ping Pong and Analog remain
  available in the Delay menu without their own pads.
- Stutter starts in column 2, row 8. Reverb Send and Reverb Bus are on page 2.

The pads use different colours for EQ and Delay. Hold an endpoint to identify it on the display and highlight its
connected peers. The rightmost sidebar column shows the current page and pages that contain modules.
Tap a pad in that column to jump to its page, including an empty page. The top pad selects the first page in the
current bank of eight. Turn **Vertical** to reach another bank.

**C[2/4]** means connection 2 of 4 on the selected pad. **C[0]** means no connections. Turn **Select** to inspect one
connection at a time. Each page shows the source, destination and gain or modulation depth. Browsing does not change
the value. Select the cable with both endpoints to edit it.

**Shift + tap an endpoint** to latch it. Only this pad blinks. Release both, turn **Vertical** to change pages if needed, then tap the
other endpoint. This works on the same page and after returning to the original page. **Back** cancels the latch.

Turn **Vertical** without holding a pad to change pages. To connect endpoints on different pages, tap the first
endpoint, change pages, then tap the second endpoint. Press **Back** to cancel a pending connection. On one page,
hold one endpoint and press the other. Holding any module pad and turning **Horizontal** or **Vertical** moves the
module within the page. Its selected pad follows the move and remains highlighted after release. After moving, tap the
new pad once to select it before tapping again to edit. Tap a pad to show its connection count and peers. Turn
**Select** to scroll the list. Tap the same effect pad again to open its horizontal menu at that parameter.
**Back** returns to routing. On page 2, Level/Pan has two inputs, Volume, Pan and two outputs, in that order.
Double-tap Volume or Pan to open the corresponding control. Compressor is also on page 2.

Saturation has left and right inputs followed by left and right outputs. Its menu contains the existing saturation
setting, which is not automatable and has no parameter pad. Filters has left and right inputs, LPF frequency, resonance
and morph, HPF frequency, resonance and morph, then left and right outputs. Its menu also contains the filter modes.
Bit Reduction has left and right inputs, Bitcrush, Decimation, and left and right outputs. These controls edit the
track's existing parameters and settings.

The Default Audio and Kit bus route keeps the fixed Saturation → Filters → Bit Reduction processing. In a custom route,
connect each stage you want to hear; an omitted or disconnected stage is bypassed. Synth voice Saturation and Filters
remain outside the graph.

Add Stutter through the Effects browser. Its five pads are left input, right input, Rate, left output and right output.
Its horizontal menu also contains Direction and Quantize. Stutter uses the existing Stutter controls and state; adding
the module does not start Stutter. In a custom route, connect the module where you want Stutter to run. If it is not on
the signal path, the custom route bypasses it. The initial Default route retains the normal fixed Stutter stage.

Mod FX has left and right inputs, Depth, Rate, Feedback, Offset, left and right outputs, and a Grain reverb output. Its horizontal menu also
selects the effect type. It uses the track's existing Mod FX processor and settings. In a custom route, its gain
compensation applies to its branch, so a parallel dry connection is not turned down by the effect. The fixed Default
route keeps the original Mod FX processing.
The Grain reverb output carries Grain's extra mono wet send. Connect it to the Reverb Bus to use it in a custom route.
Other Mod FX types send silence from this pad. The Default route retains the original Grain send.
An exact unity-wired serial Mod FX → EQ → Delay route also keeps the original recording level.

## Modulate EQ Bass

Use a bass-rich loop to hear this. Start with the default graph. Count rows from the top and columns from the left.

1. Tap an empty pad, for example page 1, row 6, column 11. Turn and press **Select** to choose **Control → LFO**.
   The LFO occupies one pad. It does not change the sound until connected.
2. Hold the LFO pad and press **EQ Bass** (page 1, row 6, column 4). You can also hold Bass first.
   Release both pads. The display shows **LFO OUT → EQ BASS**.
3. Turn **Select** to change depth. Try **+25%** for a subtle change, **0%** to compare with the original sound,
   or a negative value to invert the modulation. Press **Select** to mute or disconnect. Press **Back** to return.
4. Double-tap the LFO. In the horizontal menu, press **Synth** or **Kit** for Rate and **MIDI** or **CV** for Shape.
   - Turn **Select** slowly for 0.10 Hz steps. Hold **Shift** while turning for 0.01 Hz steps. Range: 0.01–100 Hz.
   - Try **1.00 Hz** and **Triangle** for one smooth cycle per second. Choose **Square** for two alternating levels.
     Sine and saw are also available.
5. Press **Back**. Double-tap **EQ Bass** to edit its base value. Modulation leaves the automation points intact.

## Control several parameters with one knob

1. Tap an empty pad and choose **Control → Value**. Double-tap the new pad. Turn **Select** to set a value between
   −100% and +100%. Start at zero for no change. Press **Back**.
2. Hold Value and press Bass. Set the cable depth to **+50%**. Press **Back** and repeat for Treble at **−50%**.
3. Double-tap Value and turn **Select**. Raising Value boosts the bass and cuts the treble. Returning to zero
   restores the underlying EQ. Mute or remove either cable independently.

LFO and Value can each drive Bass, Bass Frequency, Treble, Treble Frequency and Reverb Send. Set a nonzero gain
for the relevant EQ band to hear its frequency change. Reverb modulation scales the existing send, so raise the
send first. Neither source connects to audio inputs. Songs and routing presets store the settings and cable depths,
but not the LFO phase.

## Route reverb

Reverb Send and Bus are connected in the initial layout. In a custom route, a Reverb Bus replaces the automatic track
reverb send, even while the Bus has no cables. To restore the send after removing either module:

1. If needed, tap an empty pad, choose **Effects**, and add **Reverb Send**. Its pads are left input, right input, Amount and mono output.
2. If needed, add **Reverb Bus** from **Audio I/O**. Its one pad is the mono input to the shared song reverb.
3. Connect the left and right signal you want to send to the corresponding Reverb Send inputs. Connect its mono output
   to the Reverb Bus input. The Amount pad edits the existing track Reverb Amount; its horizontal menu also contains the
   normal shared reverb settings.
4. If using Grain, connect the ninth Mod FX pad to the Reverb Bus as well. The second connection starts at -12 dB; turn
   Select on that cable to change its level.

The Bus is shared reverb input, not an inline reverb effect. Its connections can be muted or adjusted independently of
the dry OUT. Removing the Bus restores the automatic send. A straight chain in the original order at unity gain
sends before Level/Pan. Other layouts send from OUT. Wire a Reverb Bus to choose a different point explicitly.

## Edit a connection

- Hold an output pad and press an input pad, or hold the input and press the output. This creates or selects a cable.
  Each cable carries one channel; cross-connect left to right when desired. Repeating the gesture selects the existing
  cable; it does not delete it. Wire both channels separately when you want a stereo path.
- The selected cable's endpoint pads stay bright after release, including the visible endpoint on another page.
  Press **Back** to leave cable detail and return to the grid without changing the connection.
- Hold an endpoint and press **Select** to list its connected peers. Turn **Select** to choose one, then press it to
  select that cable. The list includes muted connections.
- Turn **Select** while a cable is selected to change its gain. A first cable starts at unity; an additional cable to
  an occupied input starts at -12 dB. Selecting mute is separate from setting the minimum gain.
- The OLED shows the source and destination module and channel, the gain or mute state, and a scale with a 0 dB mark.
- Press **Select** on a selected cable for its actions, including disconnect, mute, insert and bypass. Insert keeps the
  original cable's gain on the downstream connection. Bypass requires an unambiguous connection.
- Tap an effect pad twice to open its native horizontal menu. Turn and press **Select** to choose and edit its
  settings, including settings without pads. **Back** returns to routing.
- Tap an effect pad once, then press **Select** to open its horizontal module menu. Choose **Edit**, **Replace**,
  **Delete**, or **Color**. After choosing **Edit**, **Back** returns to this module menu. Replace uses the category
  browser and previews the new module at the same position. Compatible channel
  connections keep their gain and mute. A Delay with a connected WET output cannot be replaced by EQ, Stutter or Mod FX; disconnect that
  cable first. A rejected or cancelled replacement leaves the old module and its connections intact.
- Choose **Color**, turn Select to preview a palette color or **Auto**, and press Select to apply it. For Input or Output,
  tap a pad and press Select to open Color directly. Back cancels and returns to the module menu, or to the grid for
  Input and Output. The color is saved with the routing layout.
- Tap an empty pad to choose where to add a module. Turn and press **Select** to choose Effects or Audio I/O, then preview an
  available module at that pad, and press it again to place the module. The anchor is white; a red preview does not fit.
  **Back** returns to the selected category, then cancels. Modules already present are not offered.
- Press **Back** to clear a pad or cable selection. With nothing selected, press **Select** for routing actions:
  **Load**, **Save As**, **Move EQ**, **Move Delay**, **Add EQ**, **Add Delay**, module removal, **Undo**,
  and **Redo**. The routing editor's Undo and Redo actions apply when the next action in history is a routing edit.
  - Select a free pad to place an added or moved module. A module cannot overlap another or extend beyond the grid.
  - A built-in can appear only once. To add an already placed effect, move it instead.
  - Removing an effect shows how many cables it affects and asks for confirmation. Its original settings are kept.
- Press **Back** to cancel a pending action or leave Routing. Disconnected graphs can be saved and reloaded.

## Disconnect a cable

Hold one endpoint and press the other. Cable settings appear on the second press. Press **Save/Delete** while
holding the pads or after releasing them. **Select → Disconnect** does the same thing. Browsing a pad's connections
does not select a cable for deletion.

You can remove the last connection to OUT or from IN. An unwired OUT channel is silent. Separate paths to Recorder
or Reverb Bus can still receive audio. Use **Select → Undo** to restore the last cable or reconnect the endpoints.

## Let echoes ring while you rewire

- Disconnect both **inputs** to Delay. Existing repeats continue through MIX or WET without new hits. Reconnect
  the inputs to add new hits to the remaining repeats. With infinite feedback the repeats can continue indefinitely.
- Disconnect **outputs** to silence those paths. Check Recorder and Reverb Bus as well as OUT. A path to any of
  them keeps an effect connected. Grain has its own send to Reverb Bus.
- After the last path disappears, Delay, Mod FX and Stutter have one second of processing time to run silently.
  Reconnect within that time to hear what remains. The timer pauses if the track stops rendering.
- Moving a module preserves its sound. Removing or replacing it cuts its tail at the route switch. Undo restores
  the wiring, not discarded audio. Removing a reverb send leaves the Song's existing reverb ringing.
- Use **Panic** to stop runaway feedback immediately.

## Make only the echoes dark

1. Start an Audio Clip with a drum loop and open **FX Routing → Edit**.
2. Select and disconnect both channels of Mod FX → EQ, EQ → Delay, and Delay MIX → Stutter. Existing tails may ring
   before the track falls silent.
3. Connect each Mod FX output to the corresponding Stutter and Delay inputs.
4. Connect each Delay WET output to the corresponding EQ input, then each EQ output to the corresponding Stutter input.
   Adjust the cable gains to balance the dry signal and echoes.
5. Select the EQ Treble parameter and reduce it. The dry hit stays bright while the audible repeats become darker.

To restore the original routing, press **Back** until you see **FX Routing**. Choose **Reset To Default → Confirm**.

The EQ in this example is after Delay's WET output, not inside its feedback loop. Its settings do not change the
feedback on successive repeats. Delay MIX includes the dry signal and repeats; Delay WET contains only repeats and
still follows the existing Delay Amount setting.

## Recording tap

On page 2, Recorder starts in column 2, row 5. Audio and Kit buses initially record the Stutter output before Level/Pan.
Synth tracks initially record the Compressor output. Connect the left and right Recorder inputs to the points you
want to capture. Without a Recorder module, recording uses the graph output; a present but unconnected Recorder captures
silence. The tap can differ from what reaches OUT.

## Reset routing

Open **FX → FX Routing**. If you are on the grid, press **Back** to clear any selection, then **Back** to leave the grid.
Choose one of these options:

- **Reset To Default** (**DFLT**) restores the track's standard modules, positions and cables.
- **Reset To Blank** (**BLNK**) leaves only Input and Output on the top row. The track is silent until you connect
  them. Connect left to left and right to right for a direct stereo path.

Both prompts start on **Cancel**. Press **Select** or **Back** to keep the current graph. To reset, turn **Select** to
**Confirm** (**YES** on 7SEG) and press it. The editor opens on page 1. Effect settings and Clip automation stay intact.
Use **Undo** to recover the previous graph.
To bypass a graph without replacing it, choose **Fixed Chain** instead.

## Save and restore

The Song contains its own copy of the accepted routing. **Save As** saves a named preset in `FXROUTING/`; **Load** recalls it
on a compatible track. Stop transport and let the target track become quiet before loading. The preset's Mod FX type
must match the target's current Mod FX type. Presets do not contain Clip automation. Changing or deleting the preset
file later does not change a Song that already uses it. **Reset To Default** restores the original wiring.

### Check preset recall on the Deluge

Use a copy of a Song. Start with the default graph on an Audio Clip in **Player** mode. Count rows from the top
and columns from the left, starting at 1. Keep playback stopped during recall and Undo.

1. On page 1, hold EQ left output (row 6, column 8) and press Delay left input (row 7, column 2). Release both pads.
   The display should identify **EQ L OUT → Delay L IN**. Turn **Select** to −12 dB.
2. Press **Back** to clear the cable selection. Press **Select → Save As**. Choose an unused name and save it.
3. Select the same cable and turn it back to 0 dB. Press **Back**, then **Select → Load**. Choose the saved preset.
4. Select the same cable again. Check for −12 dB. Press **Back**, then **Select → Undo**. Check for 0 dB.
   Use **Redo** the same way and check for −12 dB. The right cable should stay at 0 dB throughout.
5. Save the Song copy and reload it without loading the preset. The left cable should still read −12 dB.

To check automation, load the preset on a second Audio Clip with its own EQ Bass automation and the same Mod FX type.
Compare the Bass automation lane before and after recall. The existing points should remain in place.

### Check that a Kit keeps its graph in Fixed Chain

1. Open a Kit with a repeating pattern. Turn on **Affect Entire** so the editor targets the Kit bus.
2. Start with the default FX Graph. Set the left EQ → Delay cable to −12 dB as above. Leave the right cable at 0 dB.
3. Play the pattern. Stop and wait for the tails to fade. Switch to **Fixed Chain** and play the pattern again.
   The left channel should return to its original level.
4. Stop, save a copy of the Song and reload it. Check that **Track FX mode** still says **Fixed Chain**.
5. Switch to **FX Graph** without loading a preset. Check that the left cable still reads −12 dB and the right reads 0 dB.
   Play the pattern again. The change in level should return.

### Community Features reset

If a Community Features reset fails after routing has been prepared for reset, **NL FX Routing** may already be off.
Check the setting before continuing. On a 7SEG display, **FAIL** means reset failed; **RSTR** also means that the root
Community Features backup needs manual recovery. See `docs/features/community-settings-reset.md` for the backup names
and recovery steps.

Songs without routing data retain the original effects path. With **NL FX Routing** off, playback uses that fixed path
and retains any stored custom route. Songs with non-default routing require firmware that supports the routing format.
