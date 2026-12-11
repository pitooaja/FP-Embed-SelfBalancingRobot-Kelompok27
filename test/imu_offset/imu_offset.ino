/*
  TES IMU MPU6500 - Cek Offset dan Sudut
  Robot Self-Balancing Kelompok 27

  Tujuan:
    1. Memastikan MPU6500 terbaca lewat I2C (WHO_AM_I = 0x70).
    2. Mengukur offset (bias) giroskop saat robot diam.
    3. Mengukur offset akselerometer (nilai saat robot diam tegak).
    4. Menampilkan sudut dari akselerometer, giroskop, dan complementary filter
       untuk memastikan sumbu dan arah sudut sudah benar.

  Sambungan:
    MPU6500 SCL -> D4 (GPIO4)      MPU6500 VCC -> 3V3
    MPU6500 SDA -> RX2 (GPIO16)    MPU6500 NCS -> 3V3
    MPU6500 GND, AD0, FSYNC -> GND

  Cara pakai:
    1. Upload, buka Serial Monitor 115200 baud.
    2. Letakkan robot diam dan tegak saat kalibrasi (sekitar 3 detik).
    3. Setelah kalibrasi, miringkan robot ke depan dan ke belakang.
       Sudut "filter" harus POSITIF saat robot condong ke depan.
    4. Pegang robot pada titik seimbangnya. Nilai sudut "filter" saat itu
       adalah setpoint.

  Perintah Serial Monitor (akhiran Newline):
    k  -> ulangi kalibrasi
    p  -> mode Serial Plotter (sudut akselerometer vs filter)
    m  -> kembali ke mode teks
*/
#include <Wire.h>

// ---------------- PIN dan SETELAN ----------------
const int PIN_SDA = 16;   // RX2
const int PIN_SCL = 4;    // D4
const uint8_t MPU_ADDR = 0x68;

const float ACCEL_SCALE = 16384.0;  // +-2 g
const float GYRO_SCALE  = 65.5;     // +-500 deg/s
const float ALPHA       = 0.98;     // complementary filter (sama dengan program utama)
const int   N_KALIBRASI = 600;      // jumlah sampel kalibrasi
const bool  USE_AXIS_X  = false;    // false = akselerometer X + giroskop Y (sama dengan program utama)

// ---------------- VARIABEL ----------------
float gyroOffX = 0, gyroOffY = 0, gyroOffZ = 0;
float accOffX = 0, accOffY = 0, accOffZ = 0;
float sudutAcc = 0, sudutGyro = 0, sudutFilter = 0;
bool modePlotter = false;
unsigned long tSebelum = 0, tCetak = 0;

// ---------------- I2C ----------------
void tulisReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

uint8_t bacaReg(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom((int)MPU_ADDR, 1);
  return Wire.available() ? Wire.read() : 0xFF;
}

bool bacaMPU(float &ax, float &ay, float &az, float &gx, float &gy, float &gz) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU_ADDR, 14) != 14) return false;
  int16_t rax = (Wire.read() << 8) | Wire.read();
  int16_t ray = (Wire.read() << 8) | Wire.read();
  int16_t raz = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read();                       // suhu (tidak dipakai)
  int16_t rgx = (Wire.read() << 8) | Wire.read();
  int16_t rgy = (Wire.read() << 8) | Wire.read();
  int16_t rgz = (Wire.read() << 8) | Wire.read();
  ax = rax / ACCEL_SCALE; ay = ray / ACCEL_SCALE; az = raz / ACCEL_SCALE;
  gx = rgx / GYRO_SCALE;  gy = rgy / GYRO_SCALE;  gz = rgz / GYRO_SCALE;
  return true;
}

void setupMPU() {
  tulisReg(0x6B, 0x80); delay(100);   // reset
  tulisReg(0x6B, 0x01); delay(50);    // clock dari giroskop
  tulisReg(0x1A, 0x02);               // low-pass filter 92 Hz
  tulisReg(0x1B, 0x08);               // giroskop +-500 deg/s
  tulisReg(0x1C, 0x00);               // akselerometer +-2 g
  tulisReg(0x1D, 0x03);
  delay(50);
}

// sudut dari akselerometer dan kecepatan sudut dari giroskop (sumbu sama dengan program utama)
void hitungSudut(float ax, float ay, float az, float gx, float gy, float &acc, float &rate) {
  if (USE_AXIS_X) {
    acc  = atan2(ay, sqrt(ax * ax + az * az)) * RAD_TO_DEG;
    rate = gx - gyroOffX;
  } else {
    acc  = atan2(-ax, sqrt(ay * ay + az * az)) * RAD_TO_DEG;
    rate = gy - gyroOffY;
  }
}

// ---------------- KALIBRASI ----------------
void kalibrasi() {
  Serial.println("\nKalibrasi... robot harus DIAM dan TEGAK.");
  delay(1000);
  for (int ulang = 0; ulang < 5; ulang++) {
    float sgx = 0, sgy = 0, sgz = 0, sax = 0, say = 0, saz = 0;
    float mn = 1e9, mx = -1e9;
    int ok = 0;
    for (int i = 0; i < N_KALIBRASI; i++) {
      float ax, ay, az, gx, gy, gz;
      if (bacaMPU(ax, ay, az, gx, gy, gz)) {
        sgx += gx; sgy += gy; sgz += gz;
        sax += ax; say += ay; saz += az;
        float g = USE_AXIS_X ? gx : gy;
        mn = min(mn, g); mx = max(mx, g);
        ok++;
      }
      delay(3);
    }
    if (ok == 0) { Serial.println("GAGAL membaca sensor. Cek kabel."); return; }
    gyroOffX = sgx / ok; gyroOffY = sgy / ok; gyroOffZ = sgz / ok;
    accOffX = sax / ok;  accOffY = say / ok;  accOffZ = saz / ok;

    if (mx - mn < 3.0) {
      Serial.println("----------- HASIL KALIBRASI -----------");
      Serial.printf("Offset giroskop  X = %7.3f  Y = %7.3f  Z = %7.3f  (deg/s)\n", gyroOffX, gyroOffY, gyroOffZ);
      Serial.printf("Akselerometer    X = %7.3f  Y = %7.3f  Z = %7.3f  (g)\n", accOffX, accOffY, accOffZ);
      Serial.printf("Total gravitasi  = %.3f g (normalnya mendekati 1,000)\n",
                    sqrt(accOffX * accOffX + accOffY * accOffY + accOffZ * accOffZ));
      Serial.printf("Goyangan giroskop saat diam = %.2f deg/s (OK jika < 3)\n", mx - mn);
      Serial.println("---------------------------------------");
      // sudut awal filter = sudut akselerometer saat ini
      float ax, ay, az, gx, gy, gz, acc, rate;
      if (bacaMPU(ax, ay, az, gx, gy, gz)) {
        hitungSudut(ax, ay, az, gx, gy, acc, rate);
        sudutFilter = acc; sudutGyro = acc;
      }
      tSebelum = micros();
      return;
    }
    Serial.printf("Robot bergerak saat kalibrasi (goyang %.1f deg/s), diulang...\n", mx - mn);
  }
  Serial.println("Robot tidak benar-benar diam. Ketik k untuk mengulang.");
}

// ---------------- SETUP dan LOOP ----------------
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== TES IMU MPU6500 - Kelompok 27 ===");
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  setupMPU();

  uint8_t who = bacaReg(0x75);
  Serial.printf("WHO_AM_I = 0x%02X ", who);
  if (who == 0x70)                    Serial.println("-> MPU6500 terdeteksi (OK)");
  else if (who == 0x00 || who == 0xFF) Serial.println("-> TIDAK TERDETEKSI! Cek kabel SDA/SCL/VCC/GND");
  else                                 Serial.println("-> chip lain, pengujian tetap dilanjutkan");

  kalibrasi();
}

void loop() {
  // perintah dari Serial Monitor
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'k') kalibrasi();
    else if (c == 'p') modePlotter = true;
    else if (c == 'm') modePlotter = false;
  }

  // baca sensor setiap 5 ms (200 Hz, sama dengan program utama)
  static unsigned long tLoop = 0;
  if (micros() - tLoop < 5000) return;
  tLoop = micros();

  float ax, ay, az, gx, gy, gz, acc, rate;
  if (!bacaMPU(ax, ay, az, gx, gy, gz)) { Serial.println("Sensor gagal dibaca"); delay(200); return; }

  unsigned long now = micros();
  float dt = (now - tSebelum) * 1e-6f;
  tSebelum = now;
  if (dt <= 0 || dt > 0.05f) dt = 0.005f;

  hitungSudut(ax, ay, az, gx, gy, acc, rate);
  sudutAcc = acc;
  sudutGyro += rate * dt;                                           // giroskop saja (akan drift)
  sudutFilter = ALPHA * (sudutFilter + rate * dt) + (1 - ALPHA) * acc;  // complementary filter

  // tampilkan setiap 100 ms
  if (millis() - tCetak < 100) return;
  tCetak = millis();
  if (modePlotter) {
    Serial.printf("sudutAcc:%.2f,sudutFilter:%.2f\n", sudutAcc, sudutFilter);
  } else {
    Serial.printf("acc=%7.2f  gyro=%7.2f  filter=%7.2f deg | laju=%7.2f deg/s | ax=%6.3f ay=%6.3f az=%6.3f\n",
                  sudutAcc, sudutGyro, sudutFilter, rate, ax, ay, az);
  }
}
