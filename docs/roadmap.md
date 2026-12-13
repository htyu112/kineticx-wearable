# Roadmap

The wrist and waist units come first. These are the ideas after them, in rough order. None of them are started.

1. Timing gates: Magnets placed at the start and finish lines. The waist unit's magnetometer detects each crossing and stops the clock, replacing the screen tap.
2. Splits: A 100 m with times at 10, 20, 30 and 60 m. The firmware already treats a run as a list of gate distances, so this mostly needs more gates and a splits screen.
3. More motion sensors: A second wrist, then elbows and ankles, each a small board (Seeed XIAO ESP32-C3) with the same IMU. They connect to the waist unit, not the wrist, so the wrist keeps a single Bluetooth connection.
4. A louder start: If the piezo is too quiet in the blocks, a small I2S amplifier and speaker, which could also play a recorded voice.
5. Saving runs: Optional sync to a KineticX account.
