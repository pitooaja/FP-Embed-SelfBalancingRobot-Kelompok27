/*
  TES PWM MOTOR DAN ENCODER - JGA25-370 + L298N
  Robot Self-Balancing Kelompok 27

  Tujuan:
    1. Memastikan arah putar roda kiri dan kanan sudah benar (MAJU = roda ke depan).
    2. Memastikan arah hitungan encoder benar (roda maju -> RPM positif).
    3. Mencari PWM minimum agar roda mulai berputar (deadzone motor).

  Cara kendali motor sama dengan program utama:
    PWM 2 kHz dikirim ke pin IN1-IN4, sedangkan ENA dan ENB dibuat HIGH.

  Sambungan:
    L298N ENA -> D5,  IN1 -> D19, IN2 -> D18  (motor kiri,  OUT1/OUT2)
    L298N ENB -> D23, IN3 -> D21, IN4 -> D22  (motor kanan, OUT3/OUT4)
    Encoder kiri : kuning -> D26, hijau -> D25, biru -> 3V3, hitam -> GND
    Encoder kanan: kuning -> D33, hijau -> D32, biru -> 3V3, hitam -> GND
    L298N 12V -> VBAT, GND L298N disatukan dengan GND ESP32.

  PENTING: ANGKAT ROBOT sehingga roda tidak menyentuh lantai.

  Urutan otomatis (dijalankan sekali saat menyala, ulangi dengan perintah 'a'):
    1. Roda kiri maju 3 detik
    2. Roda kanan maju 3 detik
    3. Kedua roda maju 3 detik
    4. Kedua roda mundur 3 detik
    5. Sapu PWM 0 -> 255 (naik 5 setiap 0,4 detik) untuk mencari deadzone

  Perintah Serial Monitor 115200 (akhiran Newline):
    a        -> jalankan urutan otomatis
    k 120    -> kedua roda PWM 120 (negatif = mundur)
    l 120    -> roda kiri saja
    r 120    -> roda kanan saja
    s        -> berhenti
*/

// ---------------- PIN ----------------
const int ENA = 5,  IN1 = 19, IN2 = 18;   // motor kiri
const int ENB = 23, IN3 = 21, IN4 = 22;   // motor kanan
const int ENC_L1 = 26, ENC_L2 = 25;       // encoder kiri
const int ENC_R1 = 33, ENC_R2 = 32;       // encoder kanan

// ---------------- SETELAN (sama dengan program utama) ----------------
const int MOTOR_L_DIR = -1;
const int MOTOR_R_DIR = 1;
const int ENC_L_DIR   = 1;
const int ENC_R_DIR   = -1;
const int PWM_FREQ = 2000;
const int PWM_RES  = 8;                     // 0..255
const float ENC_CPR = 11.0f * 35.5f;        // pulsa per putaran roda (11 PPR x gear 35,5)
const int TES_PWM = 150;                    // PWM untuk langkah 1-4
const float RPM_BERPUTAR = 5.0;             // batas RPM dianggap "sudah berputar"

// ---------------- ENCODER ----------------
volatile long encL = 0, encR = 0;
void IRAM_ATTR isrL() { if (digitalRead(ENC_L2)) encL++; else encL--; }
void IRAM_ATTR isrR() { if (digitalRead(ENC_R2)) encR++; else encR--; }

// ---------------- PWM ----------------
const int PIN_IN[4] = {IN1, IN2, IN3, IN4};

void pwmTulis(int idx, int val) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_IN[idx], val);
#else
  ledcWrite(idx, val);
#endif
}

void pwmSiapkan() {
  for (int i = 0; i < 4; i++) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(PIN_IN[i], PWM_FREQ, PWM_RES);
#else
    ledcSetup(i, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_IN[i], i);
#endif
    pwmTulis(i, 0);
  }
}

int pwmKiri = 0, pwmKanan = 0;

// speed -255..255, positif = maju
void putarMotor(int idxA, int idxB, int speed) {
  speed = constrain(speed, -255, 255);
  pwmTulis(idxA, speed > 0 ? speed : 0);
  pwmTulis(idxB, speed < 0 ? -speed : 0);
}

void setMotor(int kiri, int kanan) {
  pwmKiri = kiri; pwmKanan = kanan;
  putarMotor(0, 1, kiri * MOTOR_L_DIR);
  putarMotor(2, 3, kanan * MOTOR_R_DIR);
}

// ---------------- PENGUKURAN KECEPATAN ----------------
float rpmL = 0, rpmR = 0;
long totalL = 0, totalR = 0;
unsigned long tUkur = 0;

void ukurKecepatan() {
  unsigned long now = millis();
  if (now - tUkur < 100) return;
  float dt = (now - tUkur) / 1000.0f;
  tUkur = now;
  noInterrupts();
  long dL = encL * ENC_L_DIR, dR = encR * ENC_R_DIR;
  encL = 0; encR = 0;
  interrupts();
  totalL += dL; totalR += dR;
  rpmL = dL / ENC_CPR / dt * 60.0f;
  rpmR = dR / ENC_CPR / dt * 60.0f;
}

// ---------------- URUTAN OTOMATIS ----------------
enum Langkah { DIAM, KIRI_MAJU, KANAN_MAJU, DUA_MAJU, DUA_MUNDUR, SAPU, MANUAL };
Langkah langkah = DIAM;
unsigned long tMulai = 0;
int pwmSapu = 0;
int deadKiri = -1, deadKanan = -1;

const char *namaLangkah(int l) {   // int, bukan enum, agar aman untuk prototipe otomatis Arduino
  switch (l) {
    case KIRI_MAJU:  return "1. Kiri maju   ";
    case KANAN_MAJU: return "2. Kanan maju  ";
    case DUA_MAJU:   return "3. Dua maju    ";
    case DUA_MUNDUR: return "4. Dua mundur  ";
    case SAPU:       return "5. Sapu PWM    ";
    case MANUAL:     return "Manual         ";
    default:         return "Diam           ";
  }
}

void mulaiLangkah(int l) {
  langkah = (Langkah)l;
  tMulai = millis();
  switch (l) {
    case KIRI_MAJU:  setMotor(TES_PWM, 0); Serial.println("\n>> Roda KIRI harus berputar MAJU, RPM kiri positif"); break;
    case KANAN_MAJU: setMotor(0, TES_PWM); Serial.println("\n>> Roda KANAN harus berputar MAJU, RPM kanan positif"); break;
    case DUA_MAJU:   setMotor(TES_PWM, TES_PWM); Serial.println("\n>> Kedua roda MAJU"); break;
    case DUA_MUNDUR: setMotor(-TES_PWM, -TES_PWM); Serial.println("\n>> Kedua roda MUNDUR, RPM negatif"); break;
    case SAPU:
      pwmSapu = 0; deadKiri = -1; deadKanan = -1;
      setMotor(0, 0);
      Serial.println("\n>> Sapu PWM 0 -> 255 untuk mencari deadzone");
      break;
    default: setMotor(0, 0); break;
  }
}

void jalankanUrutan() {
  unsigned long lama = millis() - tMulai;
  switch (langkah) {
    case KIRI_MAJU:  if (lama > 3000) { setMotor(0, 0); delay(500); mulaiLangkah(KANAN_MAJU); } break;
    case KANAN_MAJU: if (lama > 3000) { setMotor(0, 0); delay(500); mulaiLangkah(DUA_MAJU); }   break;
    case DUA_MAJU:   if (lama > 3000) { setMotor(0, 0); delay(500); mulaiLangkah(DUA_MUNDUR); } break;
    case DUA_MUNDUR: if (lama > 3000) { setMotor(0, 0); delay(500); mulaiLangkah(SAPU); }       break;
    case SAPU:
      if (lama > 400) {
        tMulai = millis();
        if (deadKiri < 0 && rpmL > RPM_BERPUTAR)  deadKiri = pwmSapu;
        if (deadKanan < 0 && rpmR > RPM_BERPUTAR) deadKanan = pwmSapu;
        pwmSapu += 5;
        if (pwmSapu > 255) {
          setMotor(0, 0);
          Serial.println("\n=========== HASIL TES ===========");
          Serial.printf("PWM minimum roda kiri  = %d\n", deadKiri);
          Serial.printf("PWM minimum roda kanan = %d\n", deadKanan);
          Serial.println("Gunakan nilai terbesar sebagai MOTOR_DEADZONE di program utama.");
          Serial.println("Ketik 'a' untuk mengulang tes.");
          Serial.println("=================================");
          langkah = DIAM;
        } else {
          setMotor(pwmSapu, pwmSapu);
        }
      }
      break;
    default: break;
  }
}

// ---------------- PERINTAH SERIAL ----------------
void bacaPerintah() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;
  char c = cmd.charAt(0);
  int val = cmd.substring(1).toInt();
  if (c == 'a')      mulaiLangkah(KIRI_MAJU);
  else if (c == 's') { mulaiLangkah(DIAM); Serial.println("Berhenti"); }
  else if (c == 'k') { langkah = MANUAL; setMotor(val, val); }
  else if (c == 'l') { langkah = MANUAL; setMotor(val, 0); }
  else if (c == 'r') { langkah = MANUAL; setMotor(0, val); }
}

// ---------------- SETUP dan LOOP ----------------
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== TES PWM MOTOR DAN ENCODER - Kelompok 27 ===");
  Serial.println("Pastikan robot DIANGKAT. Tes dimulai 3 detik lagi...");

  pinMode(ENA, OUTPUT); digitalWrite(ENA, HIGH);
  pinMode(ENB, OUTPUT); digitalWrite(ENB, HIGH);
  pwmSiapkan();

  pinMode(ENC_L1, INPUT_PULLUP); pinMode(ENC_L2, INPUT_PULLUP);
  pinMode(ENC_R1, INPUT_PULLUP); pinMode(ENC_R2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_L1), isrL, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_R1), isrR, RISING);

  delay(3000);
  tUkur = millis();
  mulaiLangkah(KIRI_MAJU);
}

void loop() {
  bacaPerintah();
  ukurKecepatan();
  jalankanUrutan();

  static unsigned long tCetak = 0;
  if (millis() - tCetak >= 500 && langkah != DIAM) {
    tCetak = millis();
    Serial.printf("%s | PWM kiri=%4d kanan=%4d | RPM kiri=%7.1f kanan=%7.1f | total enc kiri=%7ld kanan=%7ld\n",
                  namaLangkah(langkah), pwmKiri, pwmKanan, rpmL, rpmR, totalL, totalR);
  }
}
