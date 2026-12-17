# Kit choke groups

Choke groups let one Sound Drum stop another in the same group, such as an open hat stopped by a closed hat.

1. Select a Kit Sound Drum and open **Sound → Voice → Polyphony**.
2. Set Polyphony to **CHOKE** and press **Select** on that value.
3. Choose a **Choke group** from 1 to 16. On a seven-segment display it appears as `CHGP`, with values `G01`–`G16`.
4. Assign CHOKE and the same group to the other Sound Drums that should stop one another.

Starting a participating drum fast-releases sounding drums in its group, including its own previous hit. Other groups
remain independent. A row set to another Polyphony mode keeps its group number but does not participate. New rows and
older Kits default to group 1. Delay and reverb tails continue naturally.

Groups apply to audio Sound Drums, not MIDI or Gate rows. Group settings survive Song, Kit, and row preset saves and
row copy or reorder. Groups 2–16 require firmware that supports the local save schema; older firmware must not load
them as one shared choke group.
