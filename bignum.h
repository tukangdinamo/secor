#ifndef BIGNUM_H
#define BIGNUM_H

// =====================================================
// BIGNUM.H - Bold digit 0-9 untuk P10 DMD 32x16
// =====================================================

const uint8_t DIGIT_W = 7;
const uint8_t DIGIT_H = 13;

const uint8_t bigDigit[10][13] PROGMEM = {

  // 0
  { 0b01111100,
    0b11111110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11111110,
    0b01111100 },

  // 1
  { 0b00110000,
    0b01110000,
    0b11110000,
    0b00110000,
    0b00110000,
    0b00110000,
    0b00110000,
    0b00110000,
    0b00110000,
    0b00110000,
    0b00110000,
    0b01111000,
    0b01111000 },

  // 2
  { 0b11111100,
    0b11111110,
    0b11000110,
    0b00000110,
    0b00000110,
    0b00011100,
    0b00111000,
    0b01110000,
    0b11100000,
    0b11000000,
    0b11000000,
    0b11111110,
    0b11111110 },

  // 3
  { 0b11111100,
    0b11111110,
    0b00000110,
    0b00000110,
    0b00001100,
    0b01111100,
    0b01111100,
    0b00001100,
    0b00000110,
    0b00000110,
    0b00000110,
    0b11111110,
    0b11111100 },

  // 4
  { 0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11111110,
    0b11111110,
    0b00000110,
    0b00000110,
    0b00000110,
    0b00000110,
    0b00000110,
    0b00000110 },

  // 5
  { 0b11111110,
    0b11111110,
    0b11000000,
    0b11000000,
    0b11000000,
    0b11111100,
    0b11111110,
    0b00000110,
    0b00000110,
    0b00000110,
    0b00000110,
    0b11111110,
    0b11111100 },

  // 6
  { 0b01111110,
    0b11111110,
    0b11000000,
    0b11000000,
    0b11000000,
    0b11111100,
    0b11111110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11111110,
    0b01111100 },

  // 7
  { 0b11111110,
    0b11111110,
    0b00000110,
    0b00000110,
    0b00001100,
    0b00011000,
    0b00110000,
    0b01100000,
    0b01100000,
    0b01100000,
    0b01100000,
    0b01100000,
    0b01100000 },

  // 8
  { 0b01111100,
    0b11111110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b01111100,
    0b01111100,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11111110,
    0b01111100 },

  // 9
  { 0b01111100,
    0b11111110,
    0b11000110,
    0b11000110,
    0b11000110,
    0b11111110,
    0b01111110,
    0b00000110,
    0b00000110,
    0b00000110,
    0b00000110,
    0b11111110,
    0b11111100 }
};

//======================================================

void drawBigDigit(SoftDMD& d, uint8_t num, int x, int y) {
  if (num > 9) return;

  for (uint8_t row = 0; row < DIGIT_H; row++) {
    uint8_t bits = pgm_read_byte(&bigDigit[num][row]);

    for (uint8_t col = 0; col < 8; col++) {
      if ((bits >> (7 - col)) & 1)
        d.setPixel(x + col, y + row, GRAPHICS_ON);
    }
  }
}

void drawBigDot(SoftDMD& d, int x, int y) {
  d.drawFilledBox(x, y + 9, x + 1, y + 11, GRAPHICS_ON);
}

//======================================================
// DRAW SCORE
//======================================================

void drawBigScore(SoftDMD& d, int kiri, int kanan) {

  d.clearScreen();

  uint8_t dK  = (kiri >= 10) ? 2 : 1;
  uint8_t dKn = (kanan >= 10) ? 2 : 1;

  const uint8_t dotW = 3;

  int total  = dK * DIGIT_W + dotW + dKn * DIGIT_W;
  int startX = (32 - total) / 2;
  int y = 1;

  //==========================
  // KIRI
  //==========================
  if (dK == 2) {

    drawBigDigit(d, kiri / 10, startX, y);

    int x2 = startX + DIGIT_W;

    // Tambah gap khusus 20 & 21
    if (kiri == 20 || kiri == 21)
      x2++;

    drawBigDigit(d, kiri % 10, x2, y);

  } else {

    drawBigDigit(d, kiri, startX, y);

  }

  //==========================
  // TITIK
  //==========================
  int dotX = startX + dK * DIGIT_W + 1;

// Khusus skor kiri = 20, beri jarak 1 pixel ke titik
if (kiri == 20) {
    dotX++;
}

  drawBigDot(d, dotX, y);

  //==========================
  // KANAN
  //==========================
  int rightX = dotX + dotW;

  if (dKn == 2) {

    drawBigDigit(d, kanan / 10, rightX, y);

    int x2 = rightX + DIGIT_W;

    // Tambah gap khusus 20 & 21
    if (kanan == 20 || kanan == 21)
      x2++;

    drawBigDigit(d, kanan % 10, x2, y);

  } else {

    drawBigDigit(d, kanan, rightX, y);

  }
}

//======================================================

void drawWinText(SoftDMD& d, String line1, String line2) {
  d.clearScreen();

  int x1 = max(0, (32 - (int)line1.length() * 6) / 2);
  int x2 = max(0, (32 - (int)line2.length() * 6) / 2);

  d.drawString(x1, 1, line1);
  d.drawString(x2, 9, line2);
}

#endif