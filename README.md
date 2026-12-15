# VaporFolkDelay

A granular-smeared tape delay audio plugin built in C++ with the JUCE framework (VST3 & Standalone). Designed to blend warm analog tape character with dreamy, atmospheric granular textures—tailored for acoustic instruments, folk melodies, and vaporwave soundscapes.

---

## Signal Flow

```text
Input (Dry) ──► Circular Delay Buffer ──► Tape Warp (LFO) ──► Warmth (LPF) ──► Granular Smear (8-Grain) ──► Dry/Wet Mix ──► Output
                       ▲                                                                 │
                       └─────────────────────── Feedback & Stereo Routing ───────────────┘
```

## Delay & Routing
- Delay (ms): Sets the base echo time between repeats. Smoothly interpolated so sweeping the knob bends pitch cleanly without clicks.

- Feedback: Controls how much of the processed wet signal is fed back into the delay line (capped safely at 95% to prevent runaway oscillation).

## Stereo Mode:

- Mono: Left and right channels feed back independently into themselves, keeping repeats centered or preserving the input's existing stereo image.

- Ping-Pong: Cross-feeds left echoes into the right channel and right echoes into the left channel, bouncing repeats back and forth across the stereo field.

## Tape Character
- Warp: Modulates the delay read head by up to +/-6 ms. Set the LFO Rate from 0.05-8 Hz and choose Triangle, Saw, Square, Random Sine, or Random Square motion for tape-style pitch drift and rhythmic modulation.

- Warmth (Hz): A state-variable low-pass filter (120 Hz - 16,000 Hz) placed inside the feedback loop. Lowering the cutoff progressively darkens each repeat like aging magnetic tape; raising it keeps echoes bright and open.

## Granular Texture
- Smear: Blends an 8-grain, Hann-windowed cloud into the delayed signal.

- Grain Size (15-150 ms) sets each grain's duration; Density (1-4) sets the overlap for smooth crossfades. Time Flow (0.1x-1.0x) controls how quickly new grains move through the recent capture window, while Scatter (0-1) adds bounded position variation and subtle stereo micro-detune.

## Output
- Wet Mix blends the processed signal with the unaffected input. Dry Level sets the input level, and Pitch Shift lowers the processed signal by up to two octaves.
