/*
 * Arduino UNO Q - Infinite Pac-Man & Ghost LED Matrix Animation
 * 
 * Target Board: Arduino UNO Q (arduino:zephyr:unoq)
 * Display: Onboard 13x8 blue LED matrix (104 LEDs)
 * Architecture: STM32U585 microcontroller (Zephyr RTOS core)
 *
 * This sketch interfaces directly with the low-level Zephyr hardware
 * matrix driver (matrixBegin / matrixWrite) for reliable, zero-latency
 * rendering without requiring external graphics dependencies.
 */

#include <Arduino.h>

// Low-level C hooks to the Uno Q's Zephyr hardware matrix multiplexer
extern "C" {
  void matrixBegin(void);
  void matrixWrite(const uint32_t *buf);
}

// 8 rows x 13 columns screen buffer (Row 0 = top, Col 0 = left)
uint8_t grid[8][13];

// 8x8 Pac-Man facing Right (Open Mouth)
const uint8_t pacmanOpen[8][8] = {
  {0, 0, 1, 1, 1, 1, 0, 0},
  {0, 1, 1, 1, 1, 1, 1, 0},
  {1, 1, 1, 1, 1, 1, 0, 0},
  {1, 1, 1, 1, 0, 0, 0, 0},
  {1, 1, 1, 1, 0, 0, 0, 0},
  {1, 1, 1, 1, 1, 1, 0, 0},
  {0, 1, 1, 1, 1, 1, 1, 0},
  {0, 0, 1, 1, 1, 1, 0, 0}
};

// 8x8 Pac-Man facing Right (Closed Mouth)
const uint8_t pacmanClosed[8][8] = {
  {0, 0, 1, 1, 1, 1, 0, 0},
  {0, 1, 1, 1, 1, 1, 1, 0},
  {1, 1, 1, 1, 1, 1, 1, 1},
  {1, 1, 1, 1, 1, 1, 1, 1},
  {1, 1, 1, 1, 1, 1, 1, 1},
  {1, 1, 1, 1, 1, 1, 1, 1},
  {0, 1, 1, 1, 1, 1, 1, 0},
  {0, 0, 1, 1, 1, 1, 0, 0}
};

// 8x8 Pac-Man facing Left (Open Mouth)
const uint8_t pacmanOpenL[8][8] = {
  {0, 0, 1, 1, 1, 1, 0, 0},
  {0, 1, 1, 1, 1, 1, 1, 0},
  {0, 0, 1, 1, 1, 1, 1, 1},
  {0, 0, 0, 0, 1, 1, 1, 1},
  {0, 0, 0, 0, 1, 1, 1, 1},
  {0, 0, 1, 1, 1, 1, 1, 1},
  {0, 1, 1, 1, 1, 1, 1, 0},
  {0, 0, 1, 1, 1, 1, 0, 0}
};

// 8x8 Ghost Sprite (Blinky) with eyes and tentacles
const uint8_t ghost[8][8] = {
  {0, 0, 1, 1, 1, 1, 0, 0},
  {0, 1, 1, 1, 1, 1, 1, 0},
  {1, 0, 1, 1, 0, 1, 1, 1}, // Eyes
  {1, 0, 1, 1, 0, 1, 1, 1},
  {1, 1, 1, 1, 1, 1, 1, 1},
  {1, 1, 1, 1, 1, 1, 1, 1},
  {1, 1, 1, 1, 1, 1, 1, 1},
  {1, 0, 1, 0, 0, 1, 0, 1}  // Tentacles
};

// Clears the 8x13 virtual display buffer
void clearGrid() {
  memset(grid, 0, sizeof(grid));
}

// Sets a single pixel on the 8x13 display with bounds safety
void setGridPixel(int x, int y, uint8_t val) {
  if (x >= 0 && x < 13 && y >= 0 && y < 8) {
    grid[y][x] = val ? 1 : 0;
  }
}

// Draws an 8x8 sprite onto the grid at horizontal offset posX
void drawSprite(const uint8_t sprite[8][8], int posX) {
  for (int r = 0; r < 8; r++) {
    for (int c = 0; c < 8; c++) {
      if (sprite[r][c]) {
        setGridPixel(posX + c, r, 1);
      }
    }
  }
}

// Packs the 8x13 grid into a 4-word (128-bit) bitmask and pushes it to hardware
void renderGrid() {
  uint32_t buf[4] = {0, 0, 0, 0};

  for (int r = 0; r < 8; r++) {
    for (int c = 0; c < 13; c++) {
      if (grid[r][c]) {
        int bitIdx = r * 13 + c;      // Maps to bit 0..103 in the matrix
        int wordIdx = bitIdx / 32;     // Selects which 32-bit integer (0..3)
        int bitInWord = bitIdx % 32;   // Selects bit within word
        buf[wordIdx] |= (1UL << bitInWord);
      }
    }
  }
  matrixWrite(buf);
}

void setup() {
  // Initialize the Uno Q hardware matrix timers & DMA
  matrixBegin();
}

void loop() {
  // ========================================================
  // PHASE 1: Pac-Man chomping dots LEFT -> RIGHT
  // ========================================================
  for (int x = -8; x <= 14; x++) {
    clearGrid();

    // Draw edible pellets ahead of Pac-Man (2-pixel tall dots)
    for (int dotX = 1; dotX < 13; dotX += 3) {
      if (dotX > (x + 5)) {
        setGridPixel(dotX, 3, 1);
        setGridPixel(dotX, 4, 1);
      }
    }

    // Toggle mouth opening every step
    bool openMouth = (abs(x) % 2 == 0);
    drawSprite(openMouth ? pacmanOpen : pacmanClosed, x);

    renderGrid();
    delay(90);
  }

  delay(200);

  // ========================================================
  // PHASE 2: Ghost chases Pac-Man RIGHT -> LEFT
  // ========================================================
  for (int x = 14; x >= -20; x--) {
    clearGrid();

    // Pac-Man fleeing left
    bool openMouth = (abs(x) % 2 == 0);
    drawSprite(openMouth ? pacmanOpenL : pacmanClosed, x);

    // Ghost hot on his heels (trailing 10 pixels behind)
    drawSprite(ghost, x + 10);

    renderGrid();
    delay(80);
  }

  delay(300);
}
