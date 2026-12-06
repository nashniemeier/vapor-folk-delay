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
- Warp: Modulates the delay read head with a subtle 0.85 Hz sine LFO (up to ±6 ms excursion), introducing vintage tape wow and flutter pitch drift.

- Warmth (Hz): A state-variable low-pass filter (120 Hz – 16,000 Hz) placed inside the feedback loop. Lowering the cutoff progressively darkens each repeat like aging magnetic tape; raising it keeps echoes bright and open.

## Granular Texture
- Smear: Blends in an 8-grain, Hann-windowed granular cloud engine with randomized read offsets and subtle stereo/pitch micro-jitter, blurring sharp transients into an ambient wash.

- Paul Stretch (-1.0 to +1.0, default 0.0): Controls grain duration (80 ms up to 220 ms) and read-head playback speed:

  - 0.0 (Center): Standard playback speed (1.0x), focusing purely on granular smearing.

  - Negative (< 0.0): Slows down grain playback speed (down to 0.25x), elongating notes into lush, frozen vaporwave pads.

  - Positive (> 0.0): Speeds up grain playback speed (up to 2.5x), scrubbing rapidly forward through recent audio.
  - Note, Paul Stretch does not sound exactly like it would normally, and rather acts as a pitching effect. It is currently more experimental than reliable

## Output
- Mix: Blends between the unaffected dry input (0%) and the fully processed delay/granular signal (100%).
