#include <Arduino.h>
#include <LiquidCrystal.h>

// ======================= KONSTANTA PIN =======================
const uint8_t PIN_MAJU           = 10;  // IN1 L298 (PWM)
const uint8_t PIN_MUNDUR         = 9;   // IN2 L298 (PWM)
const uint8_t PIN_THROTTLE       = A0;  // potensiometer (pedal gas)
const uint8_t PIN_TOMBOL_MODE    = 2;   // BTN1: ganti mode / arah
const uint8_t PIN_TOMBOL_DARURAT = 3;   // BTN2: berhenti darurat

// Pin LCD 16x2 (mode 4-bit). RW dan VSS ke GND, VDD ke +5V.
const uint8_t PIN_LCD_RS = 12;
const uint8_t PIN_LCD_E  = 11;
const uint8_t PIN_LCD_D4 = 8;
const uint8_t PIN_LCD_D5 = 7;
const uint8_t PIN_LCD_D6 = 6;
const uint8_t PIN_LCD_D7 = 5;

// ======================= KONSTANTA PWM =======================
const int PWM_MIN         = 0;                  // motor berhenti
const int PWM_MAKS_MAJU   = 255;                // 100% duty
const int PWM_MAKS_MUNDUR = PWM_MAKS_MAJU / 2;  // ~50% duty (127)
const int PERSEN_PENUH    = 100;
const int ADC_MAKS        = 1023;               // resolusi ADC 10 bit

// ======================= KONSTANTA WAKTU (ms) =======================
const unsigned long DURASI_DIAM          = 2000UL;
const unsigned long DURASI_MAJU_AKSEL    = 4000UL;
const unsigned long DURASI_MAJU_KONSTAN  = 3000UL;
const unsigned long DURASI_MAJU_DESEL    = 4000UL;
const unsigned long DURASI_JEDA          = 1000UL;
const unsigned long DURASI_MUNDUR_AKSEL  = 2000UL;
const unsigned long DURASI_MUNDUR_KONST  = 3000UL;
const unsigned long DURASI_MUNDUR_DESEL  = 2000UL;

// Mode manual: PWM naik/turun bertahap, tidak meloncat
const unsigned long INTERVAL_RAMP   = 8UL;   // setiap 8 ms PWM berubah
const int           LANGKAH_RAMP    = 1;     // sebesar 1 (0-255 sekitar 2 detik)

// Tombol dan tampilan
const unsigned long WAKTU_DEBOUNCE  = 30UL;
const unsigned long INTERVAL_LCD    = 200UL;
const uint8_t       LEBAR_LCD       = 16;
const uint8_t       BARIS_LCD       = 2;

// Log CSV ke Virtual Terminal
const bool          LOG_AKTIF       = true;
const unsigned long INTERVAL_LOG    = 200UL;
const long          BAUD_RATE       = 9600;

// ======================= TIPE DATA =======================
enum Arah : uint8_t { ARAH_BERHENTI, ARAH_MAJU, ARAH_MUNDUR };
enum Mode : uint8_t { MODE_OTOMATIS, MODE_MANUAL_MAJU, MODE_MANUAL_MUNDUR };

// Definisi satu fase: nama, lama, arah, PWM awal, PWM akhir
struct Fase {
  const char*   nama;
  unsigned long durasi;
  Arah          arah;
  int           pwmAwal;
  int           pwmAkhir;
};

// Status satu tombol (dengan debounce)
struct Tombol {
  uint8_t       pin;
  bool          stabil;
  bool          bacaTerakhir;
  unsigned long waktuUbah;
};

// Tabel 8 fase siklus (urutan sesuai spesifikasi)
const Fase DAFTAR_FASE[] = {
  { "DIAM",            DURASI_DIAM,         ARAH_BERHENTI, PWM_MIN,         PWM_MIN         },
  { "MAJU_AKSEL",      DURASI_MAJU_AKSEL,   ARAH_MAJU,     PWM_MIN,         PWM_MAKS_MAJU   },
  { "MAJU_KONSTAN",    DURASI_MAJU_KONSTAN, ARAH_MAJU,     PWM_MAKS_MAJU,   PWM_MAKS_MAJU   },
  { "MAJU_DESEL",      DURASI_MAJU_DESEL,   ARAH_MAJU,     PWM_MAKS_MAJU,   PWM_MIN         },
  { "JEDA_BALIK",      DURASI_JEDA,         ARAH_BERHENTI, PWM_MIN,         PWM_MIN         },
  { "MUNDUR_AKSEL",    DURASI_MUNDUR_AKSEL, ARAH_MUNDUR,   PWM_MIN,         PWM_MAKS_MUNDUR },
  { "MUNDUR_KONSTAN",  DURASI_MUNDUR_KONST, ARAH_MUNDUR,   PWM_MAKS_MUNDUR, PWM_MAKS_MUNDUR },
  { "MUNDUR_DESEL",    DURASI_MUNDUR_DESEL, ARAH_MUNDUR,   PWM_MAKS_MUNDUR, PWM_MIN         }
};
const uint8_t JUMLAH_FASE = sizeof(DAFTAR_FASE) / sizeof(DAFTAR_FASE[0]);

// ======================= OBJEK DAN VARIABEL STATUS =======================
LiquidCrystal lcd(PIN_LCD_RS, PIN_LCD_E, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7);

Tombol tombolMode    = { PIN_TOMBOL_MODE,    HIGH, HIGH, 0 };
Tombol tombolDarurat = { PIN_TOMBOL_DARURAT, HIGH, HIGH, 0 };

Mode          modeSaatIni      = MODE_OTOMATIS;
bool          daruratAktif     = false;

// Mode otomatis
uint8_t       indeksFase       = 0;
unsigned long waktuMulaiFase   = 0;

// Mode manual
Arah          arahManualAktif  = ARAH_BERHENTI;
int           pwmManual        = PWM_MIN;
bool          jedaManualJalan  = false;
unsigned long waktuMulaiJeda   = 0;
unsigned long waktuRampTerakhir = 0;

// Keadaan motor yang sebenarnya (dipakai LCD dan log)
Arah          arahSaatIni      = ARAH_BERHENTI;
int           pwmSaatIni       = PWM_MIN;

unsigned long waktuLogTerakhir = 0;
unsigned long waktuLcdTerakhir = 0;

// ======================= FUNGSI MOTOR =======================

// Kedua input LOW dengan ENA aktif = rem cepat
void berhentiMotor() {
  analogWrite(PIN_MAJU, PWM_MIN);
  analogWrite(PIN_MUNDUR, PWM_MIN);
  arahSaatIni = ARAH_BERHENTI;
  pwmSaatIni  = PWM_MIN;
}

// Gerakkan motor. Arah baru HANYA diterima jika PWM sebelumnya sudah 0.
void gerakkanMotor(Arah arahBaru, int pwm) {
  if (arahBaru == ARAH_BERHENTI) {
    berhentiMotor();
    return;
  }

  // Pengaman: ganti arah hanya setelah motor benar-benar berhenti
  if (arahBaru != arahSaatIni && pwmSaatIni != PWM_MIN) {
    berhentiMotor();
    return;
  }

  pwm = constrain(pwm, PWM_MIN, PWM_MAKS_MAJU);

  // Sisi lawan dimatikan lebih dulu agar IN1 dan IN2 tidak aktif bersamaan
  if (arahBaru == ARAH_MAJU) {
    analogWrite(PIN_MUNDUR, PWM_MIN);
    analogWrite(PIN_MAJU, pwm);
  } else {
    analogWrite(PIN_MAJU, PWM_MIN);
    analogWrite(PIN_MUNDUR, pwm);
  }
  arahSaatIni = arahBaru;
  pwmSaatIni  = pwm;
}

// ======================= MODE OTOMATIS =======================

// Mulai siklus dari fase 1 (motor dipastikan berhenti)
void mulaiOtomatis(unsigned long sekarang) {
  berhentiMotor();
  indeksFase     = 0;
  waktuMulaiFase = sekarang;
}

// Pindah ke fase berikutnya jika durasi fase sekarang habis
void perbaruiFase(unsigned long sekarang) {
  while (sekarang - waktuMulaiFase >= DAFTAR_FASE[indeksFase].durasi) {
    waktuMulaiFase += DAFTAR_FASE[indeksFase].durasi;   // tanpa drift
    indeksFase = (indeksFase + 1) % JUMLAH_FASE;        // kembali ke fase 1
  }
}

// Interpolasi linear PWM dari pwmAwal ke pwmAkhir selama durasi fase
int hitungPwm(unsigned long sekarang) {
  const Fase& f = DAFTAR_FASE[indeksFase];
  long lewat   = (long)(sekarang - waktuMulaiFase);
  long selisih = (long)f.pwmAkhir - (long)f.pwmAwal;
  long pwm     = f.pwmAwal + (selisih * lewat) / (long)f.durasi;
  return constrain((int)pwm, PWM_MIN, PWM_MAKS_MAJU);
}

void jalankanOtomatis(unsigned long sekarang) {
  perbaruiFase(sekarang);                               // 1. tentukan fase
  int pwm = hitungPwm(sekarang);                        // 2. hitung PWM
  gerakkanMotor(DAFTAR_FASE[indeksFase].arah, pwm);     // 3. gerakkan motor
}

// ======================= MODE MANUAL (THROTTLE) =======================

// Siapkan keadaan manual: motor berhenti, arah belum aktif
void siapkanManual() {
  berhentiMotor();
  arahManualAktif = ARAH_BERHENTI;
  pwmManual       = PWM_MIN;
  jedaManualJalan = false;
}

// PWM mengikuti potensiometer secara bertahap. Arah baru baru aktif
// setelah PWM turun ke 0 dan jeda selesai.
void jalankanManual(unsigned long sekarang) {
  if (sekarang - waktuRampTerakhir < INTERVAL_RAMP) return;
  waktuRampTerakhir = sekarang;

  Arah arahTarget = (modeSaatIni == MODE_MANUAL_MAJU) ? ARAH_MAJU : ARAH_MUNDUR;
  bool arahSama   = (arahTarget == arahManualAktif);

  // Target PWM dari potensiometer; 0 bila arah masih harus diganti
  int targetPwm = PWM_MIN;
  if (arahSama) {
    int batas = (arahTarget == ARAH_MAJU) ? PWM_MAKS_MAJU : PWM_MAKS_MUNDUR;
    targetPwm = map(analogRead(PIN_THROTTLE), 0, ADC_MAKS, PWM_MIN, batas);
    jedaManualJalan = false;
  }

  // Ramp: PWM mendekati target selangkah demi selangkah
  if (pwmManual < targetPwm) {
    pwmManual = min(pwmManual + LANGKAH_RAMP, targetPwm);
  } else if (pwmManual > targetPwm) {
    pwmManual = max(pwmManual - LANGKAH_RAMP, targetPwm);
  }

  // Ganti arah: hanya setelah PWM 0 dan jeda selesai
  if (!arahSama && pwmManual == PWM_MIN) {
    if (!jedaManualJalan) {
      jedaManualJalan = true;
      waktuMulaiJeda  = sekarang;
    } else if (sekarang - waktuMulaiJeda >= DURASI_JEDA) {
      arahManualAktif = arahTarget;
      jedaManualJalan = false;
    }
  }

  gerakkanMotor(arahManualAktif, pwmManual);
}

// ======================= TOMBOL =======================

// Mengembalikan true satu kali saat tombol baru saja ditekan (setelah debounce)
bool tombolDitekan(Tombol& t, unsigned long sekarang) {
  bool baca = digitalRead(t.pin);
  if (baca != t.bacaTerakhir) {
    t.bacaTerakhir = baca;
    t.waktuUbah    = sekarang;
  }
  if ((sekarang - t.waktuUbah >= WAKTU_DEBOUNCE) && (baca != t.stabil)) {
    t.stabil = baca;
    return (t.stabil == LOW);          // INPUT_PULLUP: ditekan = LOW
  }
  return false;
}

// BTN1: OTOMATIS -> MANUAL MAJU -> MANUAL MUNDUR -> OTOMATIS
void gantiMode(unsigned long sekarang) {
  Mode modeLama = modeSaatIni;

  if (modeLama == MODE_OTOMATIS)          modeSaatIni = MODE_MANUAL_MAJU;
  else if (modeLama == MODE_MANUAL_MAJU)  modeSaatIni = MODE_MANUAL_MUNDUR;
  else                                    modeSaatIni = MODE_OTOMATIS;

  if (modeSaatIni == MODE_OTOMATIS) {
    mulaiOtomatis(sekarang);
  } else if (modeLama == MODE_OTOMATIS) {
    siapkanManual();
  }
}

// BTN2: berhenti darurat. Motor langsung berhenti, tekan lagi untuk lepas.
void aktifkanDarurat() {
  daruratAktif = true;
  siapkanManual();                     // motor berhenti, keadaan manual direset
}

void lepasDarurat(unsigned long sekarang) {
  daruratAktif = false;
  modeSaatIni  = MODE_OTOMATIS;        // kembali ke siklus otomatis dari fase 1
  mulaiOtomatis(sekarang);
}

void prosesTombol(unsigned long sekarang) {
  if (tombolDitekan(tombolDarurat, sekarang)) {
    if (daruratAktif) lepasDarurat(sekarang);
    else              aktifkanDarurat();
  }
  if (tombolDitekan(tombolMode, sekarang) && !daruratAktif) {
    gantiMode(sekarang);
  }
}

// ======================= LCD =======================
const char* namaArah(Arah a) {
  if (a == ARAH_MAJU)   return "MAJU";
  if (a == ARAH_MUNDUR) return "MUNDUR";
  return "BERHENTI";
}

// Persentase kecepatan terhadap PWM 255 (dibulatkan)
int hitungPersen(int pwm) {
  return (int)(((long)pwm * PERSEN_PENUH + PWM_MAKS_MAJU / 2) / PWM_MAKS_MAJU);
}

// Tulis satu baris LCD dan isi sisanya dengan spasi (menghapus sisa teks lama)
void tampilBaris(uint8_t baris, const char* teks) {
  char buf[LEBAR_LCD + 1];
  uint8_t i = 0;
  while (i < LEBAR_LCD && teks[i] != '\0') {
    buf[i] = teks[i];
    i++;
  }
  while (i < LEBAR_LCD) buf[i++] = ' ';
  buf[LEBAR_LCD] = '\0';
  lcd.setCursor(0, baris);
  lcd.print(buf);
}

void perbaruiLcd(unsigned long sekarang) {
  if (sekarang - waktuLcdTerakhir < INTERVAL_LCD) return;
  waktuLcdTerakhir = sekarang;

  char baris[LEBAR_LCD + 1];

  if (daruratAktif) {
    tampilBaris(0, "!! DARURAT !!");
  } else {
    snprintf(baris, sizeof(baris), "%s %s",
             (modeSaatIni == MODE_OTOMATIS) ? "OTO" : "MAN",
             namaArah(arahSaatIni));
    tampilBaris(0, baris);
  }

  snprintf(baris, sizeof(baris), "Kecepatan: %3d%%", hitungPersen(pwmSaatIni));
  tampilBaris(1, baris);
}

// ======================= LOG CSV (BONUS) =======================
const char* namaFaseSaatIni() {
  if (daruratAktif)                return "DARURAT";
  if (modeSaatIni != MODE_OTOMATIS) return "MANUAL";
  return DAFTAR_FASE[indeksFase].nama;
}

// Format CSV: waktu_ms,fase,arah,pwm
void catatCsv(unsigned long sekarang) {
  if (!LOG_AKTIF) return;
  if (sekarang - waktuLogTerakhir < INTERVAL_LOG) return;
  waktuLogTerakhir = sekarang;

  Serial.print(sekarang);              Serial.print(',');
  Serial.print(namaFaseSaatIni());     Serial.print(',');
  Serial.print(namaArah(arahSaatIni)); Serial.print(',');
  Serial.println(pwmSaatIni);
}

// ======================= PROGRAM UTAMA =======================
void setup() {
  pinMode(PIN_MAJU, OUTPUT);
  pinMode(PIN_MUNDUR, OUTPUT);
  pinMode(PIN_TOMBOL_MODE, INPUT_PULLUP);
  pinMode(PIN_TOMBOL_DARURAT, INPUT_PULLUP);
  berhentiMotor();                       // motor diam saat program mulai

  lcd.begin(LEBAR_LCD, BARIS_LCD);

  if (LOG_AKTIF) {
    Serial.begin(BAUD_RATE);
    Serial.println(F("waktu_ms,fase,arah,pwm"));
  }
  mulaiOtomatis(millis());
}

void loop() {
  unsigned long sekarang = millis();

  prosesTombol(sekarang);                // 1. baca tombol

  if (!daruratAktif) {                   // 2. jalankan mode aktif
    if (modeSaatIni == MODE_OTOMATIS) jalankanOtomatis(sekarang);
    else                              jalankanManual(sekarang);
  }

  perbaruiLcd(sekarang);                 // 3. tampilkan arah dan kecepatan
  catatCsv(sekarang);                    // 4. log CSV
}