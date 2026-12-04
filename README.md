# Arduino UNO Q — Infinite Pac-Man LED Matrix Animation

A standalone, zero-dependency sketch driving the built-in **13×8 blue LED matrix** on the **Arduino UNO Q** using its low-level native Zephyr STM32 matrix driver.

---

## Animation Behavior
The animation runs indefinitely in `void loop()`:
1. **Phase 1 (Left to Right):** Pac-Man chomps across the matrix with an alternating open/closed mouth, eating 2-pixel-tall dots as he advances.
2. **Phase 2 (Right to Left):** Pac-Man flees back across the screen with a classic Ghost (Blinky) chasing him from behind, complete with eyes and animated tentacles.

---

## File Structure
```
arduino/
├── README.md
└── pacman_matrix/
    └── pacman_matrix.ino
```

---

## How It Works Under the Hood
* **Display Spec:** 13 columns $\times$ 8 rows = 104 total LEDs.
* **Hardware Interface:** The Uno Q's STM32U585 microcontroller drives the matrix via timer-based multiplexing exposed through low-level C hooks:
  * `matrixBegin()`: Initializes the matrix timers and DMA.
  * `matrixWrite(const uint32_t *buf)`: Writes a 4-word (`4 × 32-bit = 128-bit`) buffer holding the packed 104-pixel bitmask (`bitIdx = row * 13 + col`).
* **No external libraries needed:** No heavy graphics libraries or dynamic allocations required.

---

## How to Flash / Upload

### Using Arduino IDE 2.x
1. Open [pacman_matrix.ino](file:///c:/Users/krish/Downloads/arduino/pacman_matrix/pacman_matrix.ino).
2. Select Board: **Arduino UNO Q** (`arduino:zephyr:unoq`).
3. Select Port: The USB serial port for your Uno Q (e.g., `COM9`).
4. Click **Upload**.

### Using `arduino-cli`
```powershell
arduino-cli compile --upload -p COM9 --fqbn arduino:zephyr:unoq "pacman_matrix"
```

