#include <DMD2.h>
#include <fonts/SystemFont5x7.h>
//#include <fonts/Arial_Black_16.h>
#include "bignum.h"        // font besar untuk mode Americano

SoftDMD dmd(1,1);

// =====================================
// PIN
// =====================================
int tambahKiri  = 2;
int tambahKanan = 3;
int kurangKiri  = 4;
int kurangKanan = 5;
int buzzer      = A0;

// =====================================
// MODE
// =====================================
enum Mode { MENU, TENIS, AMERICANO };
Mode currentMode = MENU;
int menuIndex = 0;

// =====================================
// TENIS
// =====================================
int tenisPointKiri  = 0;
int tenisPointKanan = 0;
int tenisGameKiri   = 0;
int tenisGameKanan  = 0;

// ===============================
// UNDO GAME WIN TENIS (tanpa mode history)
// Cukup simpan poin lawan sesaat sebelum hilang
// karena reset 0-0 akibat game win.
// sisaMenangUntukUndo:
//   0 = tidak ada game win yang bisa dibatalkan
//   1 = kiri baru saja menang game
//   2 = kanan baru saja menang game
// ===============================
int savedLawanSaatKiriMenang  = 0;
int savedLawanSaatKananMenang = 0;
int sisaMenangUntukUndo = 0;

// =====================================
// AMERICANO
// =====================================
int scoreKiri  = 0;
int scoreKanan = 0;
int lastKiri   = -1;
int lastKanan  = -1;

//============================ revisi 13
//set brigthness
//=============================
int brightnessLevels[5] = {10, 30, 50, 70, 100};
int brightnessIndex     = 2;   // mulai dari 70, sesuai setBrightness(70) di setup()


// =====================================
// BUTTON STATE
// =====================================
bool lTK  = HIGH;
bool lTKa = HIGH;
bool lKK  = HIGH;
bool lKKa = HIGH;

// =====================================
// TIMER
// =====================================
unsigned long lastDot = 0;
bool dotState = true;

// =====================================
// EFEK +1 / -1
// =====================================
bool showEfek        = false;
String efekText      = "";
int efekSisi         = 0;
unsigned long efekTimer = 0;
#define EFEK_DURASI 600

// =====================================
// MATCH POINT (21)
// =====================================
bool matchPoint        = false;
unsigned long lastFlip = 0;
bool flipState         = false;
#define FLIP_INTERVAL 500

void tampilTenis();
void tampilAmericano();

// =====================================
// SOUND
// =====================================
void bunyiPlus()  { tone(buzzer, 5000, 80); }
void bunyiMinus() { tone(buzzer, 3000, 120); }

void bunyiReset() {
  for (int i = 0; i < 2; i++) {
    tone(buzzer, 1500, 100);
    delay(150);
  }
}

void bunyiSelect() { tone(buzzer, 4000, 120); }

//logo score big
// =====================================
// BITMAP HURUF "SECOR" (dobel tinggi = full frame)
// =====================================
// =====================================
// BITMAP HURUF "SECOR"
// S, E, C, O = 5 lebar | R = 6 lebar
// =====================================
const byte fontS[7] = {
  0b11111,
  0b11000,
  0b11000,
  0b11111,
  0b00011,
  0b00011,
  0b11111
};

const byte fontE[7] = {
  0b11111,
  0b11000,
  0b11000,
  0b11111,
  0b11000,
  0b11000,
  0b11111
};

const byte fontC[7] = {
  0b11111,
  0b11000,
  0b11000,
  0b11000,
  0b11000,
  0b11000,
  0b11111
};

const byte fontO[7] = {
  0b11111,
  0b11011,
  0b11011,
  0b11011,
  0b11011,
  0b11011,
  0b11111
};

const byte fontR[7] = {
  0b111110,
  0b110011,
  0b110011,
  0b111110,
  0b111100,
  0b110110,
  0b110011
};

// lebarHuruf: berapa bit/kolom yang dipakai untuk huruf ini (5 atau 6)

// belum animasi
//void drawLetterBig(const byte* letter, int lebarHuruf, int xOffset, int yOffset) {
//  for (int row = 0; row < 7; row++) {
//    for (int col = 0; col < lebarHuruf; col++) {
//      bool on = (letter[row] >> (lebarHuruf - 1 - col)) & 0x01;
//      if (on) {
//        dmd.setPixel(xOffset + col, yOffset + row * 2,     GRAPHICS_ON);
//        dmd.setPixel(xOffset + col, yOffset + row * 2 + 1, GRAPHICS_ON);
//      }
//    }
//  }
//}

//animasi sapu
//===============
// lebarHuruf: berapa bit/kolom huruf ini (5 atau 6)
// maxRow: gambar cuma sampai baris ke-berapa (0 = belum ada, 7 = penuh)
void drawLetterBig(const byte* letter, int lebarHuruf, int xOffset, int yOffset, int maxRow) {
  for (int row = 0; row < maxRow; row++) {
    for (int col = 0; col < lebarHuruf; col++) {
      bool on = (letter[row] >> (lebarHuruf - 1 - col)) & 0x01;
      if (on) {
        dmd.setPixel(xOffset + col, yOffset + row * 2,     GRAPHICS_ON);
        dmd.setPixel(xOffset + col, yOffset + row * 2 + 1, GRAPHICS_ON);
      }
    }
  }
}

void tampilSecorSapu() {
  const byte* huruf[5]  = { fontS, fontE, fontC, fontO, fontR };
  int lebarPerHuruf[5]  = { 5,     5,     5,     5,     6    };
  int gap = 1;

  int totalLebar = 0;
  for (int i = 0; i < 5; i++) totalLebar += lebarPerHuruf[i];
  totalLebar += gap * 4;

  int startX = (32 - totalLebar) / 2;
  int startY = 1;

  // animasi sapu: maxRow dari 1 sampai 7 (baris bitmap asli sebelum digandakan)
  for (int maxRow = 1; maxRow <= 7; maxRow++) {
    dmd.clearScreen();

    int x = startX;
    for (int i = 0; i < 5; i++) {
      drawLetterBig(huruf[i], lebarPerHuruf[i], x, startY, maxRow);
      x += lebarPerHuruf[i] + gap;
    }

    delay(120);   // kecepatan sapu, kecilkan biar lebih cepat, besarkan biar lebih pelan
  }
}

//error animasi , fix delete ini
//void tampilSecorBesar() {
//  dmd.clearScreen();

  //const byte* huruf[5]   = { fontS, fontE, fontC, fontO, fontR };
  //int lebarPerHuruf[5]   = { 5,     5,     5,     5,     6    };
  //int gap = 1;

  //int totalLebar = 0;
  //for (int i = 0; i < 5; i++) totalLebar += lebarPerHuruf[i];
  //totalLebar += gap * 4;   // 4 jarak antar 5 huruf

  //int startX = (32 - totalLebar) / 2;
  //int startY = 1;

  //int x = startX;
  //for (int i = 0; i < 5; i++) {
    //drawLetterBig(huruf[i], lebarPerHuruf[i], x, startY);
    //x += lebarPerHuruf[i] + gap;
  //}
//}

//
// =====================================
// STARTUP ANIMASI
// layar kosong 5s → scroll SECOR
// =====================================
void startupAnim() {
  dmd.clearScreen();
  delay(5000);

// belum animasi
//  tampilSecorBesar();
  //delay(4000);
//

//sudah animasi secor
//==============
tampilSecorSapu();   // animasi menyapu atas ke bawah
  delay(3000);          // tulisan full tetap diam sejenak setelah selesai disapu


//
  dmd.clearScreen();
}

// =====================================
// RESET UNIVERSAL (pin 2+3 bersamaan)
// berlaku semua mode kecuali MENU
// =====================================
void resetUniversal() {
  showEfek   = false;
  matchPoint = false;
  flipState  = false;
  noTone(buzzer);

  bunyiReset();
  startupAnim();

  if (currentMode == TENIS) {
    tenisPointKiri  = 0;
    tenisPointKanan = 0;
    tenisGameKiri   = 0;
    tenisGameKanan  = 0;
    sisaMenangUntukUndo = 0;   // reset flag undo juga
    dmd.selectFont(SystemFont5x7);
    tampilTenis();

  } else if (currentMode == AMERICANO) {
    scoreKiri  = 0;
    scoreKanan = 0;
    tampilAmericano();  // pakai bignum, tanpa selectFont
  }
}

// =====================================
// EFEK +1 / -1 (pakai SystemFont5x7)
// =====================================
void mulaiEfek(String txt, int sisi) {
  efekText  = txt;
  efekSisi  = sisi;
  showEfek  = true;
  efekTimer = millis();

  dmd.selectFont(SystemFont5x7);
  dmd.clearScreen();

  if (sisi == 0) {
    dmd.drawString(1, 4, txt);
  } else {
    int pos = 32 - txt.length() * 6;
    dmd.drawString(pos, 4, txt);
  }
}

void cekEfekSelesai() {
  if (showEfek && millis() - efekTimer > EFEK_DURASI) {
    showEfek = false;
    if (currentMode == TENIS) {
      dmd.selectFont(SystemFont5x7);
      tampilTenis();
    }
    if (currentMode == AMERICANO) {
      tampilAmericano();  // kembali ke bignum
    }
  }
}

// =====================================
// MENU (SystemFont5x7)
// =====================================
void tampilMenu() {
  dmd.selectFont(SystemFont5x7);
  dmd.clearScreen();
  int x = 2;
  if (menuIndex == 0) {
    dmd.drawString(x, 0, ">TEN");
    dmd.drawString(x, 8, " AM21");
  } else {
    dmd.drawString(x, 0, " TEN");
    dmd.drawString(x, 8, ">AM21");
  }
}

// =====================================
// TENIS DISPLAY (SystemFont5x7)
// =====================================
String konversiPoint(int p) {
  if (p == 0) return "0";
  if (p == 1) return "15";
  if (p == 2) return "30";
  if (p == 3) return "40";
  return "0";
}

void tampilTenis() {
  if (showEfek) return;

  dmd.selectFont(SystemFont5x7);
  dmd.clearScreen();

  String kiri  = konversiPoint(tenisPointKiri);
  String kanan = konversiPoint(tenisPointKanan);

  dmd.drawString(1, 0, kiri);
  int posKanan = 32 - kanan.length() * 6;
  dmd.drawString(posKanan, 0, kanan);

  // ================================
  // GAME SCORE BAWAH (kiri - kanan)
  // digambar terpisah agar bisa digeser manual
  // ================================
  String gKiri  = String(tenisGameKiri);
  String gKanan = String(tenisGameKanan);

int dashWidth  = 4;   // lebar strip minus
  int gapSebelum = 1;   // jarak kosong sebelum strip
  int gapSesudah = 2;   // jarak kosong sesudah strip (ditambah 1 dot lagi)

  int lebarKiri  = gKiri.length()  * 6;
  int lebarDash  = dashWidth + gapSebelum + gapSesudah;
  int lebarKanan = gKanan.length() * 6;
  int totalLebar = lebarKiri + lebarDash + lebarKanan;

//editline simetris
int geserKanan = 1; 
int startPos = ((32 - totalLebar) / 2) + geserKanan;
//
 // int startPos = (32 - totalLebar) / 2;

  int posKiriGame  = startPos;
  int posDash      = posKiriGame + lebarKiri + gapSebelum;
  int posKananGame = posDash + dashWidth + gapSesudah;

  dmd.drawString(posKiriGame,  8, gKiri);
  dmd.drawString(posKananGame, 8, gKanan);

  // Gambar strip minus manual (4 dot), ganti nilai dashY kalau posisinya belum pas
  int dashY = 11;
  for (int x = posDash; x < posDash + dashWidth; x++) {
    dmd.setPixel(x, dashY, GRAPHICS_ON);
  }
}

// =====================================
// TAMBAH POIN TENIS
// =====================================
void tambahPointTenisKiri() {
  bunyiPlus();
  if (tenisPointKiri < 3) {
    tenisPointKiri++;
    sisaMenangUntukUndo = 0;   // poin biasa, bukan game win
  } else {
    savedLawanSaatKiriMenang = tenisPointKanan; // simpan poin lawan sebelum hilang
    tenisGameKiri++;
    tenisPointKiri  = 0;
    tenisPointKanan = 0;
    sisaMenangUntukUndo = 1;   // tandai: kiri baru saja menang game
  }
  mulaiEfek("+1", 0);
}

void tambahPointTenisKanan() {
  bunyiPlus();
  if (tenisPointKanan < 3) {
    tenisPointKanan++;
    sisaMenangUntukUndo = 0;
  } else {
    savedLawanSaatKananMenang = tenisPointKiri;
    tenisGameKanan++;
    tenisPointKiri  = 0;
    tenisPointKanan = 0;
    sisaMenangUntukUndo = 2;   // tandai: kanan baru saja menang game
  }
  mulaiEfek("+1", 1);
}

// =====================================
// KURANG POIN TENIS
// Kalau poin masih ada -> kurangi normal.
// Kalau poin sudah 0 karena baru saja game win -> batalkan game win itu.
// =====================================
void kurangPointTenisKiri() {
  if (tenisPointKiri > 0) {
    tenisPointKiri--;
    bunyiMinus();
    mulaiEfek("-1", 0);
  }
  else if (sisaMenangUntukUndo == 1) {
    // batalkan game yang baru saja dimenangkan kiri
    tenisGameKiri--;
    tenisPointKiri  = 3;                          // balik ke 40
    tenisPointKanan = savedLawanSaatKiriMenang;    // poin lawan dikembalikan
    sisaMenangUntukUndo = 0;
    bunyiMinus();
    mulaiEfek("-1", 0);
  }
}

void kurangPointTenisKanan() {
  if (tenisPointKanan > 0) {
    tenisPointKanan--;
    bunyiMinus();
    mulaiEfek("-1", 1);
  }
  else if (sisaMenangUntukUndo == 2) {
    tenisGameKanan--;
    tenisPointKanan = 3;
    tenisPointKiri  = savedLawanSaatKananMenang;
    sisaMenangUntukUndo = 0;
    bunyiMinus();
    mulaiEfek("-1", 1);
  }
}

// =====================================
// BAR INDIKATOR AMERICANO
// =====================================
bool barKanan(int total)
{
  switch (total)
  {
    case 0:
    case 2:
    case 4:
    case 5:
    case 7:
    case 9:
    case 10:
    case 12:
    case 14:
    case 15:
    case 17:
    case 19:
    case 20:
      return true;
  }
  return false;
}

byte panjangBar(int total)
{
    if (total <= 0) return 0;
    if (total >= 20) return 10;

    return (total + 1) / 2;
}

void drawAmericanoBar()
{
    int total = scoreKiri + scoreKanan;

    // Hapus bar kiri
    for (byte x = 0; x <= 9; x++)
    {
        dmd.setPixel(x, 15, GRAPHICS_OFF);
    }

    // Hapus bar kanan
    for (byte x = 22; x <= 31; x++)
    {
        dmd.setPixel(x, 15, GRAPHICS_OFF);
    }

    if (total >= 21)
        return;

    if (barKanan(total))
    {
        // Bar kanan penuh (10 LED)
        for (byte x = 22; x <= 31; x++)
        {
            dmd.setPixel(x, 15, GRAPHICS_ON);
        }
    }
    else
    {
        // Bar kiri penuh (10 LED)
        for (byte x = 0; x <= 9; x++)
        {
            dmd.setPixel(x, 15, GRAPHICS_ON);
        }
    }
}

// =====================================
// AMERICANO DISPLAY (bignum.h)
// tidak pakai selectFont — gambar pixel
// =====================================
void tampilAmericano() {
  if (showEfek)   return;
  if (matchPoint) return;

  drawBigScore(dmd, scoreKiri, scoreKanan);

  // Tambahkan bar indikator di bawah
  drawAmericanoBar();
}

// =====================================
// MATCH POINT FLIP
// false = skor bignum, true = "X WIN"
// =====================================
void handleMatchPoint() {
  if (millis() - lastFlip < FLIP_INTERVAL) return;

  lastFlip  = millis();
  flipState = !flipState;

  if (!flipState) {
    // tampil skor besar
    drawBigScore(dmd, scoreKiri, scoreKanan);
    drawAmericanoBar();

    noTone(buzzer);

  } else {
    // tampil teks WIN pakai sistem font
    dmd.selectFont(SystemFont5x7);
    String w = (scoreKiri > scoreKanan) ? "A WIN" : "B WIN";
    drawWinText(dmd, w, "!!");
    tone(buzzer, 4000);
  }
}

// =====================================
// SETUP
// =====================================
void setup() {
  pinMode(tambahKiri,  INPUT_PULLUP);
  pinMode(tambahKanan, INPUT_PULLUP);
  pinMode(kurangKiri,  INPUT_PULLUP);
  pinMode(kurangKanan, INPUT_PULLUP);
  pinMode(buzzer, OUTPUT);

  dmd.setBrightness(50);
  dmd.selectFont(SystemFont5x7);
  dmd.begin();

  startupAnim();
  tampilMenu();
}
// =============================
//set brightness
// ============================
// =====================================
// GANTI BRIGHTNESS (loop 10-30-50-70-100)
// =====================================
void ubahBrightness() {
  brightnessIndex++;
  if (brightnessIndex > 4) brightnessIndex = 0;

  int level = brightnessLevels[brightnessIndex];
  dmd.setBrightness(level);
  bunyiSelect();

  dmd.selectFont(SystemFont5x7);
  dmd.clearScreen();
  String txt = "BR" + String(level);
  int pos = (32 - txt.length() * 6) / 2;
  dmd.drawString(pos, 4, txt);
  delay(800);

  // balik ke tampilan mode yang sedang aktif
  if (currentMode == MENU) {
    tampilMenu();
  } else if (currentMode == TENIS) {
    dmd.selectFont(SystemFont5x7);
    tampilTenis();
  } else if (currentMode == AMERICANO) {
    tampilAmericano();
  }
}



// =====================================
// LOOP
// =====================================
void loop() {

  bool tK  = digitalRead(tambahKiri);
  bool tKa = digitalRead(tambahKanan);
  bool kK  = digitalRead(kurangKiri);
  bool kKa = digitalRead(kurangKanan);

  cekEfekSelesai();
//=======================
//set brightness
//========================

// =====================================
  // GANTI BRIGHTNESS - pin3 + pin4 bersamaan
  // (tambahKanan + kurangKiri), berlaku di semua mode
  // =====================================
  if (tKa == LOW && kK == LOW) {
    ubahBrightness();
    while (digitalRead(tambahKanan) == LOW || digitalRead(kurangKiri) == LOW);
    delay(200);
    lTK = digitalRead(tambahKiri); lTKa = HIGH; lKK = HIGH; lKKa = digitalRead(kurangKanan);
    return;
  }


  // =====================================
  // RESET UNIVERSAL - pin 2+3 bersamaan
  // =====================================
  if (tK == LOW && tKa == LOW && currentMode != MENU) {
    resetUniversal();
    lTK = tK; lTKa = tKa; lKK = kK; lKKa = kKa;
    delay(500);
    return;
  }

  // =====================================
  // MENU
  // =====================================
  if (currentMode == MENU) {

    if (tK == LOW && lTK == HIGH) {
      menuIndex--;
      if (menuIndex < 0) menuIndex = 1;
      bunyiSelect();
      tampilMenu();
    }

    if (tKa == LOW && lTKa == HIGH) {
      menuIndex++;
      if (menuIndex > 1) menuIndex = 0;
      bunyiSelect();
      tampilMenu();
    }

    if (kK == LOW && lKK == HIGH) {
      bunyiSelect();
      dmd.clearScreen();
      delay(300);

      if (menuIndex == 0) {
        currentMode    = TENIS;
        tenisPointKiri = tenisPointKanan = 0;
        tenisGameKiri  = tenisGameKanan  = 0;
        sisaMenangUntukUndo = 0;
        dmd.selectFont(SystemFont5x7);
        tampilTenis();
      } else {
        currentMode = AMERICANO;
        scoreKiri   = scoreKanan = 0;
        tampilAmericano();  // langsung bignum
      }
    }
  }

  // =====================================
  // MODE TENIS (font sistem, tidak berubah)
  // =====================================
  else if (currentMode == TENIS) {

    if (kK == LOW && kKa == LOW) {
      currentMode = MENU;
      showEfek    = false;
      noTone(buzzer);
      tampilMenu();
      delay(500);
      return;
    }

    if (!showEfek) {
      if (tK  == LOW && lTK  == HIGH) tambahPointTenisKiri();
      if (tKa == LOW && lTKa == HIGH) tambahPointTenisKanan();
      if (kK  == LOW && lKK  == HIGH) kurangPointTenisKiri();
      if (kKa == LOW && lKKa == HIGH) kurangPointTenisKanan();
    }
  }

  // =====================================
  // MODE AMERICANO (font bignum)
  // =====================================
  else if (currentMode == AMERICANO) {

    // kembali menu
    if (kK == LOW && kKa == LOW) {
      currentMode = MENU;
      showEfek    = false;
      matchPoint  = false;
      noTone(buzzer);
      tampilMenu();
      delay(500);
      return;
    }

    // ----------------------------------
    // MATCH POINT AKTIF
    // ----------------------------------
    if (matchPoint) {
      handleMatchPoint();

      // kurang kiri — batalkan match point
      if (kK == LOW && lKK == HIGH) {
        if (scoreKiri > 0) {
          scoreKiri--;
          bunyiMinus();
          matchPoint = false;
          flipState  = false;
          noTone(buzzer);
          mulaiEfek("-1", 0);
        }
      }

      // kurang kanan — batalkan match point
      if (kKa == LOW && lKKa == HIGH) {
        if (scoreKanan > 0) {
          scoreKanan--;
          bunyiMinus();
          matchPoint = false;
          flipState  = false;
          noTone(buzzer);
          mulaiEfek("-1", 1);
        }
      }

      lTK = tK; lTKa = tKa; lKK = kK; lKKa = kKa;
      delay(40);
      return;
    }

    // ----------------------------------
    // NORMAL PLAY
    // ----------------------------------
    if (!showEfek) {

      if (tK == LOW && lTK == HIGH) {
        if (scoreKiri + scoreKanan < 21) {
          scoreKiri++;
          bunyiPlus();
          mulaiEfek("+1", 0);
          if (scoreKiri + scoreKanan >= 21) {
            showEfek   = false;
            matchPoint = true;
            lastFlip   = millis();
          }
        }
      }

      if (tKa == LOW && lTKa == HIGH) {
        if (scoreKiri + scoreKanan < 21) {
          scoreKanan++;
          bunyiPlus();
          mulaiEfek("+1", 1);
          if (scoreKiri + scoreKanan >= 21) {
            showEfek   = false;
            matchPoint = true;
            lastFlip   = millis();
          }
        }
      }

      if (kK == LOW && lKK == HIGH) {
        if (scoreKiri > 0) {
          scoreKiri--;
          bunyiMinus();
          mulaiEfek("-1", 0);
        }
      }

      if (kKa == LOW && lKKa == HIGH) {
        if (scoreKanan > 0) {
          scoreKanan--;
          bunyiMinus();
          mulaiEfek("-1", 1);
        }
      }
    }

    // titik kedip tidak dipakai —
    // drawBigScore sudah tampil titik statis
  }

  // =====================================
  // SIMPAN STATE
  // =====================================
  lTK  = tK;
  lTKa = tKa;
  lKK  = kK;
  lKKa = kKa;

  delay(40);
}
