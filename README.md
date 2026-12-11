# Final Project Praktikum Sistem Tertanam 2026: Self-Balancing Robot

## 1. Identitas Kelompok
**Kelompok:** 27  
**Anggota:**
| No | Nama Lengkap | NRP |
| :---: | :--- | :--- |
| 1 | Fito Dwi Ardiansah | [Isi NRP] |
| 2 | Atika Najwa Azzahra | 5024241091 |
| 3 | Adzkia Anfariza Rizqika | 5024241003 |

---

## 2. Latar Belakang & Tujuan
Self-Balancing Robot merupakan implementasi sistem *inverted pendulum* pada robot beroda dua yang secara alami tidak stabil. Proyek ini bertujuan merancang sistem kendali umpan balik (*closed-loop*) berbasis mikrokontroler agar robot mampu mempertahankan posisi tegak secara mandiri serta bergerak maju melewati lintasan tanpa terjatuh menggunakan kendali jarak jauh.

---

## 3. Spesifikasi Hardware & Bill of Materials (BOM)
| No | Komponen | Spesifikasi | Jumlah | Harga Satuan (Rp) | Subtotal (Rp) |
| :---: | :--- | :--- | :---: | ---: | ---: |
| 1 | Mikrokontroler | ESP32 DevKit V1 30 pin (WiFi + Bluetooth) | 1 | 60.000 *(pinjam praktikum)* | 60.000 |
| 2 | Sensor IMU | MPU6500 6-DOF, I2C (0x68) | 1 | 25.000 *(pinjam praktikum)* | 25.000 |
| 3 | Motor Driver | L298N Dual H-Bridge, 2 A/channel | 1 | 26.640 | 26.640 |
| 4 | Motor DC + Encoder | JGA25-370 12 V 170 rpm, gear 1:35,5, encoder 11 PPR | 2 | 135.000 | 270.000 |
| 5 | Roda | Roda 65 mm, dudukan hex 12 mm | 2 | 27.000 *(pinjam)* | 54.000 |
| 6 | Kopling | Kopling hex kuningan 18 mm, lubang 4 mm | 2 | 47.000 | 94.000 |
| 7 | Baterai | Li-ion 18650 3,7 V (3S seri = 11,1 V) | 3 | 13.500 | 40.500 |
| 8 | Holder Baterai | Holder 18650 3 slot seri, pegas | 1 | 12.000 | 12.000 |
| 9 | Regulator Daya | Step-Down Buck Converter MP1584 (→ 5 V) | 1 | 12.812 | 12.812 |
| 10 | Saklar | Rocker KCD1 3 kaki | 1 | 3.000 | 3.000 |
| 11 | Komponen Pendukung | Dioda 1N5819 + elco 1000 µF | 1 set | 4.000 | 4.000 |
| 12 | Kapasitor | Elco 470 µF 25 V + 100 µF 16 V | 1 set | 2.500 | 2.500 |
| 13 | PCB | PCB bolong 8×12 cm single side | 2 | 18.767 | 37.534 |
| 14 | Pin Header | Female 1×40 ×3, male 1×40 ×1 | 1 set | 11.000 | 11.000 |
| 15 | Terminal Sekrup | 2 pin, pitch 5,08 mm | 2 | 1.500 | 3.000 |
| 16 | Konektor Encoder | JST 2,54 mm 6 pin (housing + pin) | 2 | 3.000 | 6.000 |
| 17 | Kabel | AWG 24 serabut | 1 | 15.000 | 15.000 |
| 18 | Timah Solder | Paragon 0,8 mm | 1 | 15.000 | 15.000 |
| 19 | Baut & Mur | M3×8 ×10, M3×15 ×26, M3×25 ×4 + mur M3 ×40 | 1 set | 20.000 | 20.000 |
| 20 | Sasis | 3D print PLA ±110 g (deck, dudukan motor, klem, pilar, bumper); PLA 1 kg = Rp133.000 | 110 g | 133/gram | 14.630 |
| | **Total Biaya Robot** | | | | **Rp726.616** |

*Komponen bertanda (pinjam) tetap dihitung dengan harga pasar agar total mencerminkan biaya keseluruhan robot.*

---

## 4. Arsitektur Sistem & Wiring Diagram

### Blok Diagram Sistem
![Blok Diagram Sistem](assets/blok_diagram.png)

### Skematik Rangkaian / Wiring Diagram
![Skematik Rangkaian Robot Kelompok 27](assets/skema_robot.png)

### Manajemen Daya (Power Management)
Daya utama berasal dari baterai 3x 18650 seri (`VBAT`) melalui saklar utama KCD1:
* **Jalur Daya Motor:** `VBAT` langsung dihubungkan ke pin `12V` pada driver motor L298N (dipasang kapasitor C3 470µF sebagai peredam lonjakan arus).
* **Jalur Daya Logika:** `VBAT` dilewatkan ke dioda pengaman D1 (1N5819) dan kapasitor C1 (1000µF), lalu diturunkan tegangannya menjadi `5V` menggunakan MP1584 (dengan filter C2 100µF) untuk menyuplai `VIN` ESP32. Sensor MPU6500 disuplai dari pin `3V3` ESP32.

### Tabel Pinout
| Modul / Komponen | Pin Modul | Pin ESP32 DevKit V1 | Keterangan |
| :--- | :--- | :--- | :--- |
| **L298N (Motor Kiri)** | IN1, IN2 | D19 (GPIO19), D18 (GPIO18) | PWM 2 kHz + arah Motor Kiri (OUT1, OUT2) |
| **L298N (Motor Kanan)** | IN3, IN4 | D21 (GPIO21), D22 (GPIO22) | PWM 2 kHz + arah Motor Kanan (OUT3, OUT4) |
| **L298N (Enable)** | ENA, ENB | D5 (GPIO5), D23 (GPIO23) | Dibuat HIGH terus oleh program (pengganti jumper ENA/ENB) |
| **L298N (Daya)** | 12V, GND | VBAT, GND bersama | Daya motor langsung dari baterai 3S |
| **Encoder Motor Kiri** | Kuning (A), Hijau (B) | D26 (GPIO26), D25 (GPIO25) | Interrupt tepi naik untuk kecepatan/posisi roda kiri |
| **Encoder Motor Kanan** | Kuning (A), Hijau (B) | D33 (GPIO33), D32 (GPIO32) | Interrupt tepi naik untuk kecepatan/posisi roda kanan |
| **Encoder (Daya)** | Biru (VCC), Hitam (GND) | 3V3, GND | Daya sensor Hall encoder |
| **IMU MPU6500** | SCL, SDA | D4 (GPIO4), RX2 (GPIO16) | Komunikasi I2C (alamat 0x68) |
| **IMU MPU6500** | VCC, NCS | 3V3 | Daya & memaksa mode I2C |
| **IMU MPU6500** | GND, AD0, FSYNC | GND | Ground, alamat 0x68, FSYNC tidak dipakai |
| **MP1584 (Buck 5V)** | OUT+, OUT− | VIN, GND | Daya logika ESP32 |

---

## 5. Implementasi Metode
### a. Data Akuisisi & Filtering
MPU6500 dibaca lewat I2C (±2 g, ±500 °/s) setiap 5 ms oleh *task* FreeRTOS khusus sehingga loop kontrol berjalan stabil di **200 Hz** dan tidak terganggu oleh WiFi/WebSocket. Sudut kemiringan (*pitch*) dihitung dari dua sumber:

* **Akselerometer** – sudut dari `atan2` gaya gravitasi. Akurat jangka panjang tetapi berisik karena getaran motor.
* **Giroskop** – kecepatan sudut yang diintegralkan terhadap waktu. Halus dan cepat tetapi lama-lama *drift*.

Keduanya digabung dengan **Complementary Filter**:

```
angle = 0.98 × (angle + gyroRate × dt) + 0.02 × accAngle
```

Offset giroskop dikalibrasi otomatis saat *startup* (rata-rata 600 sampel ketika robot diam), dan `dt` diukur dari `micros()` setiap langkah agar integrasi tetap tepat. Sumbu yang dipakai adalah akselerometer X + giroskop Y (dipilih lewat `USE_AXIS_X`) sesuai orientasi pemasangan modul. Jika pembacaan I2C gagal 3 kali berturut-turut, motor langsung dimatikan sebagai pengaman.

Encoder kedua roda (11 PPR × gear 35,5 ≈ 390 pulsa/putaran) dibaca dengan *interrupt* dan difilter (*low-pass* 0,85/0,15) untuk mendapatkan rpm dan kecepatan rata-rata robot.

### b. Sistem Kontrol
Kendali utama adalah **PID terhadap sudut kemiringan**: jika robot condong ke depan, roda berputar ke depan untuk "mengejar" pusat massa, begitu pula sebaliknya.

```
error  = angle − targetAngle
output = Kp·error + Ki·∫error dt + Kd·gyroRate        (dibatasi ±255)
targetAngle = setpoint + lean (remote) + trim − kSpeed·kecepatanRoda
```

Fitur tambahan di sekitar PID:
* **Suku D memakai `gyroRate` langsung** (bukan turunan error) sehingga tidak ada lonjakan saat setpoint berubah.
* **Anti-windup** – integral dibatasi ±3.
* **Auto-trim** – saat robot diam tanpa perintah, target sudut digeser perlahan (0,6 °/s, maks ±3°) agar motor tidak terus berputar ke satu arah akibat titik berat yang tidak pas.
* **Rem kecepatan encoder (`kSpeed`)** – target sudut dikoreksi berdasarkan kecepatan roda supaya robot tidak "lari" maju/mundur sendiri.
* **Kompensasi *deadzone* motor** – PWM minimum 45 dengan zona transisi 15, karena JGA25 tidak berputar di PWM kecil.
* **Gerak dari remote** – maju/mundur dengan memiringkan target sudut (maks 4°, dinaikkan bertahap 20 °/s), belok dengan selisih PWM kiri–kanan.
* **Deteksi jatuh** – motor mati jika sudut > 40° dan aktif lagi otomatis saat robot ditegakkan (< 8°).

**Proses tuning:** dimulai dengan Ki = 0, Kp dinaikkan sampai robot mulai berosilasi, lalu Kd dinaikkan untuk meredam, kemudian Ki ditambah untuk menghilangkan geseran. Setpoint diukur dengan perintah `z` (robot dipegang di titik seimbang). Semua parameter diubah *live* dari web dan disimpan ke flash (Preferences) dengan perintah `w`.

Nilai hasil tuning:
* **Setpoint Sudut:** `3.68°`
* **Kp:** `58.5`
* **Ki:** `103`
* **Kd:** `0.05`
* **Lean maks (maju/mundur):** `4°` · **Belok maks:** `60`

### c. Kendali Jarak Jauh (Wireless Remote)
ESP32 menjadi **WiFi Access Point** (`Robot-Kel27`, sandi `kelompok27`). HP cukup tersambung ke WiFi tersebut dan membuka `http://192.168.4.1` – tidak perlu aplikasi tambahan. Halaman web berisi:
* **Joystick** maju/mundur/belok dan slider kecepatan,
* **Tuning *live*** Kp, Ki, Kd, setpoint, lean, turn, kSpeed beserta tombol simpan,
* **Data *real-time*** sudut, target, PWM kiri/kanan, suku P/I/D, rpm encoder, dan waktu loop.

Komunikasi dua arah memakai **WebSocket port 81** (library *WebSockets* oleh Markus Sattler). Jika perintah joystick tidak diterima selama 500 ms, robot otomatis berhenti dan kembali menyeimbangkan diri di tempat.

---

## 6. Hasil Pengujian & Data Eksperimen
### Grafik Serial Plotter
![Grafik Serial Plotter](assets/serial_plotter.png)

Grafik menampilkan `sudut`, `target`, `pwmKiri`, `pwmKanan`, `rpmKiri`, dan `rpmKanan` (Serial 115200, mode plotter). Saat seimbang, sudut berosilasi kecil di sekitar target dan PWM bergantian tanda maju–mundur.

### Tabel Pengujian Performa Lintasan
| Percobaan Ke- | Jarak Tempuh (m) | Waktu Tempuh (s) | Status (Berhasil / Jatuh) | Catatan |
| :---: | :---: | :---: | :---: | :--- |
| 1 | [...] | [...] | [...] | [...] |
| 2 | [...] | [...] | [...] | [...] |
| 3 | [...] | [...] | [...] | [...] |

---

## 7. Analisis Kendala & Evaluasi
* **Kendala 1: Motor berbunyi "ngiing" tetapi roda tidak berputar.**  
  **Solusi:** Penyebabnya adalah *deadzone* motor JGA25 dan *drop* tegangan L298N (±2–2,5 V): PWM kecil dari PID tidak cukup untuk memutar motor. Dibuat program tes roda terpisah untuk mengukur PWM minimum, lalu ditambahkan kompensasi *deadzone* (PWM minimum 45 dengan *ramp* 15) dan frekuensi PWM diturunkan ke 2 kHz agar torsi di PWM rendah lebih besar.

* **Kendala 2: Arah roda kiri dan kanan berlawanan, serta belok terbalik.**  
  **Solusi:** Kedua motor dipasang saling berhadapan sehingga arah putarnya terbalik. Ditambahkan konstanta `MOTOR_L_DIR`, `MOTOR_R_DIR`, `ENC_L_DIR`, `ENC_R_DIR`, dan `TURN_SIGN` sehingga arah bisa dibalik di program tanpa mengubah kabel. Arah diverifikasi dengan program tes JGA25 (maju 5 s, mundur 5 s, lalu tiap roda bergantian).

* **Kendala 3: Robot hanya bereaksi di satu sudut / titik 0 IMU tidak di tengah.**  
  **Solusi:** Dari analisis log sensor ditemukan sumbu IMU yang dipakai salah karena orientasi pemasangan modul. Sumbu diganti ke akselerometer X + giroskop Y (`USE_AXIS_X`), offset giroskop dikalibrasi saat *startup*, dan setpoint diukur langsung pada posisi seimbang dengan perintah `z`.

* **Kendala 4: Robot bisa seimbang tetapi kadang maju–mundur sendiri.**  
  **Solusi:** Log menunjukkan suku I terlalu besar (Ki tinggi, integral berayun penuh) dan suku D terlalu kecil sehingga redaman kurang, serta titik seimbang sebenarnya berbeda dari setpoint. Ditambahkan *auto-trim*, rem kecepatan encoder (`kSpeed`), dan rekomendasi tuning lanjutan: Ki diturunkan, Kd dinaikkan, setpoint disesuaikan dengan titik seimbang hasil log.

* **Kendala 5: Modul buck converter MP1584 terbakar.**  
  **Solusi:** Kerusakan terjadi saat trimpot diputar dalam keadaan bertegangan sambil diukur multimeter. Modul diganti, tegangan keluaran disetel ke 5 V **sebelum** disambungkan ke ESP32, dan jalur logika diberi dioda 1N5819 + kapasitor 1000 µF agar ESP32 tidak *reset* saat kontak baterai sesaat terputus atau arus motor melonjak.

* **Kendala 6: Kendala perangkat lunak saat upload.**  
  **Solusi:** Board yang terpilih sebelumnya ESP32-S3 sehingga upload gagal – diganti ke **ESP32 Dev Module**. Program terlalu besar sehingga partisi diubah ke *Huge APP*. Untuk PlatformIO, versi platform `espressif32` dikunci agar sesuai dengan library yang dipakai. Remote dipindah dari Bluetooth ke **WiFi AP + WebSocket** agar bisa sekaligus menampilkan data dan tuning *live* dari HP.

---

## 8. Kesimpulan & Video Demonstrasi
* Robot self-balancing berbasis ESP32, MPU6500, dan motor JGA25 berhasil berdiri tegak secara mandiri menggunakan Complementary Filter dan kendali PID 200 Hz, dengan bantuan *auto-trim* dan kompensasi *deadzone* motor.
* Robot dapat dikendalikan maju, mundur, dan belok secara nirkabel dari HP melalui web WebSocket, sekaligus dituning secara *live* tanpa upload ulang program.
* Masih terdapat osilasi maju–mundur pelan saat diam yang dapat diperbaiki dengan tuning Ki/Kd dan pengaktifan rem kecepatan encoder.

**Link Video Demonstrasi:** [Klik di sini untuk menonton video demo](https://link-video-kamu.com)