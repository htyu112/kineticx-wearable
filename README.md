# KineticX Wearable

Open firmware for a two-piece sprint-training wearable: a wrist unit with a touchscreen and a waist unit with a motion sensor.

The wrist runs the start. You pick a run, it calls ON YOUR MARKS, then SET and GO at random intervals with a beep on each, and times the run in hundredths. The waist unit will carry the motion sensor and send its data to the wrist.

<p>
  <img src="docs/images/home.png" width="120" alt="Home screen">
  <img src="docs/images/marks.png" width="120" alt="On your marks">
  <img src="docs/images/set.png" width="120" alt="Set">
  <img src="docs/images/go.png" width="120" alt="Go">
  <img src="docs/images/clock.png" width="120" alt="Finished time">
</p>
<img src="docs/images/picker.png" width="360" alt="Run picker">

*Rendered from the real firmware with the preview tool in `watch/tools/preview/`.*

## Status

| Unit | Firmware | Hardware |
|---|---|---|
| Wrist | Written and building. Screens, start sequence and clock work in the preview tool. | Parts picked, not bought |
| Waist | Data format defined. Firmware not started. | Parts picked, not bought |

Until the timing gates exist, you stop the clock by tapping the screen.

## Parts

Wrist and waist together come to about $100 to $115 USD, plus a wrist battery and mounting. The full list is in [docs/parts.md](docs/parts.md).

## Build the wrist unit

See [watch/README.md](watch/README.md).

## More

- [docs/decisions.md](docs/decisions.md): why it's built this way
- [docs/test-log.md](docs/test-log.md): every test so far, including the failures
- [docs/roadmap.md](docs/roadmap.md): what comes after the wrist and waist

## License

[PolyForm Noncommercial 1.0.0](LICENSE.md): free to build, use and change for non-commercial use.

Required Notice: Copyright 2026 KineticX (https://github.com/htyu112/kineticx-wearable)
