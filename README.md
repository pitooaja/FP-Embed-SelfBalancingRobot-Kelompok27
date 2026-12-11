# Final Project Praktikum Sistem Tertanam 2026: Self-Balancing Robot

## 1. Identitas Kelompok
**Kelompok:** 27  
**Anggota:**
| No | Nama Lengkap | NRP |
| :---: | :--- | :--- |
| 1 | Fito Dwi Ardiansah | [Isi NRP] |
| 2 | [Nama Anggota 2] | [Isi NRP] |
| 3 | [Nama Anggota 3] | [Isi NRP] |

---

## 2. Latar Belakang & Tujuan
Self-Balancing Robot merupakan implementasi sistem *inverted pendulum* pada robot beroda dua yang secara alami tidak stabil. Proyek ini bertujuan merancang sistem kendali umpan balik (*closed-loop*) berbasis mikrokontroler agar robot mampu mempertahankan posisi tegak secara mandiri serta bergerak maju melewati lintasan tanpa terjatuh menggunakan kendali jarak jauh.

---

## 3. Spesifikasi Hardware & Bill of Materials (BOM)
| No | Komponen | Spesifikasi | Jumlah | Harga Satuan (Rp) | Subtotal (Rp) |
| :---: | :--- | :--- | :---: | :---: | :---: |
| 1 | Mikrokontroler | ESP32 DevKit V1 | 1 | [...] | [...] |
| 2 | Sensor IMU | MPU6500 | 1 | [...] | [...] |
| 3 | Motor Driver | L298N | 1 | [...] | [...] |
| 4 | Motor DC + Encoder | Motor JGA25 | 2 | [...] | [...] |
| 5 | Sumber Daya | Baterai 18650 (3x Seri) + XT60 + Saklar | 1 set | [...] | [...] |
| 6 | Regulator Daya | Step-Down Buck Converter MP1584 | 1 | [...] | [...] |
| 7 | Komponen Pendukung | Dioda 1N5819, Kapasitor (1000µF, 470µF, 100µF) | 1 set | [...] | [...] |
| 8 | Roda & Sasis | [Sebutkan bahan sasis & ukuran roda] | 1 set | [...] | [...] |
| | **Total Biaya Riil** | | | | **Rp [...]** |

---

## 4. Arsitektur Sistem & Wiring Diagram

### Blok Diagram Sistem
![Blok Diagram Sistem](assets/blok_diagram.png)

### Skematik Rangkaian / Wiring Diagram
![Skematik Rangkaian Robot Kelompok 27](assets/skema_robot.png)

### Manajemen Daya (Power Management)
Daya utama berasal dari baterai 3x 18650 seri (`VBAT`) melalui konektor XT60 dan saklar utama:
* **Jalur Daya Motor:** `VBAT` langsung dihubungkan ke pin `12V` pada driver motor L298N (dipasang kapasitor C3 470µF sebagai peredam lonjakan arus).
* **Jalur Daya Logika:** `VBAT` dilewatkan ke dioda pengaman D1 (1N5819) dan kapasitor C1 (1000µF), lalu diturunkan tegangannya menjadi `5V` menggunakan MP1584 (dengan filter C2 100µF) untuk menyuplai `VIN` ESP32. Sensor MPU6500 disuplai dari pin `3V3` ESP32.

### Tabel Pinout
| Modul / Komponen | Pin Modul | Pin ESP32 DevKit V1 | Keterangan |
| :--- | :--- | :--- | :--- |
| **L298N (Motor Kiri)** | ENA, IN1, IN2 | D5, D19, D18 | PWM & arah Motor Kiri (OUT1, OUT2) |
| **L298N (Motor Kanan)** | ENB, IN3, IN4 | D23, D21, D22 | PWM & arah Motor Kanan (OUT3, OUT4) |
| **Encoder Motor A** | ENC_A Kuning, Hijau | D26, D25 | Pembacaan kecepatan/posisi Motor A |
| **Encoder Motor B** | ENC_B Kuning, Hijau | D33, D32 | Pembacaan kecepatan/posisi Motor B |
| **IMU MPU6500** | SCL, SDA, INT | D4, RX2, TX2 | Komunikasi I2C & Interrupt |
| **IMU MPU6500** | VCC, NCS | 3V3 | Daya & Mode I2C |
| **IMU MPU6500** | GND, AD0, FSYNC | GND | Ground & Alamat I2C |

---

## 5. Implementasi Metode
### a. Data Akuisisi & Filtering
[Jelaskan singkat filter yang dipakai, misal: Complementary Filter / Kalman Filter untuk menggabungkan data akselerometer dan giroskop MPU6500 agar bebas noise dan drift.]

### b. Sistem Kontrol
[Jelaskan algoritma kendali yang dipakai, misal PID, proses tuning, dan nilai akhirnya:]
* **Setpoint Sudut:** `[...]°`
* **Kp:** `[...]`
* **Ki:** `[...]`
* **Kd:** `[...]`

---

## 6. Hasil Pengujian & Data Eksperimen
### Grafik Serial Plotter
![Grafik Serial Plotter](assets/serial_plotter.png)

### Tabel Pengujian Performa Lintasan
| Percobaan Ke- | Jarak Tempuh (m) | Waktu Tempuh (s) | Status (Berhasil / Jatuh) | Catatan |
| :---: | :---: | :---: | :---: | :--- |
| 1 | [...] | [...] | [...] | [...] |
| 2 | [...] | [...] | [...] | [...] |
| 3 | [...] | [...] | [...] | [...] |

---

## 7. Analisis Kendala & Evaluasi
* **Kendala 1:** [Misal: Deadzone pada motor JGA25 / getaran mekanis pada MPU6500 / tegangan baterai drop]  
  **Solusi:** [Jelaskan solusi yang diterapkan]
* **Kendala 2:** [...]  
  **Solusi:** [...]

---

## 8. Kesimpulan & Video Demonstrasi
* [Poin kesimpulan 1: performa keseimbangan robot]
* [Poin kesimpulan 2: pencapaian jarak tempuh / kendali remote]

**Link Video Demonstrasi:** [Klik di sini untuk menonton video demo](https://link-video-kamu.com)
