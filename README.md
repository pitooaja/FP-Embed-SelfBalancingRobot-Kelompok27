# Final Project Praktikum Sistem Tertanam 2026: Self-Balancing Robot

## 1. Identitas Kelompok
**Kelompok:** 27  
**Anggota:**
| No | Nama Lengkap | NRP |
| :---: | :--- | :--- |
| 1 | Fito Dwi Ardiansah | 5024241053 |
| 2 | Atika Najwa Azzahra | 5024241091 |
| 3 | Adzkia Anfariza Rizqika | 5024241003 |

---

## 2. Latar Belakang dan Tujuan
*Self-balancing robot* merupakan penerapan sistem *inverted pendulum* pada robot beroda dua. Sistem ini pada dasarnya tidak stabil sehingga robot akan jatuh jika tidak dikendalikan secara terus-menerus.

Tujuan proyek ini adalah sebagai berikut.
1. Merancang sistem kendali umpan balik (*closed-loop*) berbasis mikrokontroler agar robot dapat berdiri tegak secara mandiri tanpa ditopang.
2. Membuat robot dapat bergerak maju hingga ujung lintasan pengujian tanpa terjatuh. Kecepatan robot sengaja dibatasi rendah (kecepatan 20%) karena kestabilan lebih diutamakan daripada kecepatan.
3. Mengendalikan robot secara nirkabel menggunakan *remote* dari ponsel, baik untuk bergerak maupun untuk mengatur parameter kendali.
4. Memenuhi batasan dimensi robot, yaitu lebar maksimal 20 cm dan tinggi maksimal 30 cm.

---

## 3. Spesifikasi Perangkat Keras dan Bill of Materials (BOM)

### a. Spesifikasi Robot
| Parameter | Nilai |
| :--- | :--- |
| Dimensi (lebar × panjang × tinggi) | 19 × 10,5 × 11,5 cm |
| Batas dimensi aturan | Lebar ≤ 20 cm, tinggi ≤ 30 cm (terpenuhi) |
| Mikrokontroler | ESP32 DevKit V1 (dual core 240 MHz, WiFi) |
| Sensor | IMU MPU6500 dan *encoder* magnetik pada kedua motor |
| Aktuator | 2 motor DC JGA25-370 12 V 170 rpm |
| Sumber daya | Baterai Li-ion 3 sel seri (11,1 V nominal, 12,6 V penuh) |
| Komunikasi | WiFi *access point* dan WebSocket |
| Frekuensi kendali | 200 Hz |

![Foto Robot Kelompok 27](assets/foto_robot.jpg)

### b. Bill of Materials (BOM)
| No | Komponen | Spesifikasi | Jumlah | Harga Satuan (Rp) | Subtotal (Rp) |
| :---: | :--- | :--- | :---: | ---: | ---: |
| 1 | Mikrokontroler | ESP32 DevKit V1 30 pin (WiFi dan Bluetooth) | 1 | 60.000 *(pinjam praktikum)* | 60.000 |
| 2 | Sensor IMU | MPU6500 6-DOF, I2C (0x68) | 1 | 25.000 *(pinjam praktikum)* | 25.000 |
| 3 | *Driver* motor | L298N *dual H-bridge*, 2 A per kanal | 1 | 26.640 | 26.640 |
| 4 | Motor DC dan *encoder* | JGA25-370 12 V 170 rpm, rasio *gear* 1:35,5, *encoder* 11 PPR | 2 | 135.000 | 270.000 |
| 5 | Roda | Diameter 65 mm, dudukan hex 12 mm | 2 | 27.000 *(pinjam)* | 54.000 |
| 6 | Kopling | Kopling hex kuningan 18 mm, lubang 4 mm | 2 | 47.000 | 94.000 |
| 7 | Baterai | Li-ion 18650 3,7 V (3 sel seri = 11,1 V) | 3 | 13.500 | 40.500 |
| 8 | Dudukan baterai | *Holder* 18650 3 slot seri dengan pegas | 1 | 12.000 | 12.000 |
| 9 | Regulator daya | *Buck converter* MP1584 (keluaran 5 V) | 1 | 12.812 | 12.812 |
| 10 | Saklar | *Rocker* KCD1 3 kaki | 1 | 3.000 | 3.000 |
| 11 | Komponen pendukung | Dioda D1 1N5819 dan kapasitor elektrolit C1 1000 µF | 1 set | 4.000 | 4.000 |
| 12 | Kapasitor | Kapasitor elektrolit C3 470 µF 25 V dan C2 100 µF 16 V | 1 set | 2.500 | 2.500 |
| 13 | PCB | PCB berlubang 8 × 12 cm satu sisi | 2 | 18.767 | 37.534 |
| 14 | *Pin header* | *Female* 1×40 (3 buah) dan *male* 1×40 (1 buah) | 1 set | 11.000 | 11.000 |
| 15 | Terminal sekrup | 2 pin, *pitch* 5,08 mm | 2 | 1.500 | 3.000 |
| 16 | Konektor *encoder* | JST 2,54 mm 6 pin (*housing* dan pin) | 2 | 3.000 | 6.000 |
| 17 | Kabel | AWG 24 serabut | 1 | 15.000 | 15.000 |
| 18 | Timah solder | Paragon 0,8 mm | 1 | 15.000 | 15.000 |
| 19 | Baut dan mur | M3×8 (10 buah), M3×15 (26 buah), M3×25 (4 buah), mur M3 (40 buah) | 1 set | 20.000 | 20.000 |
| 20 | Sasis | Cetak 3D PLA ±110 g (dek, dudukan motor, klem, pilar, *bumper*); harga PLA Rp133.000/kg | 110 g | 133/g | 14.630 |
| | **Total Biaya Robot** | | | | **Rp726.616** |
| | **Total Biaya Riil (tanpa komponen pinjaman)** | | | | **Rp587.616** |

*Total biaya robot menghitung seluruh komponen, termasuk komponen pinjaman (ESP32, MPU6500, dan roda) dengan harga pasar. Total biaya riil hanya menghitung komponen yang dibeli oleh kelompok. Alat kerja dan pengisi daya baterai tidak dimasukkan karena tidak terpasang pada robot.*

---

## 4. Arsitektur Sistem dan Diagram Rangkaian

### a. Diagram Blok Sistem
![Diagram Blok Sistem](assets/blok_diagram.png)

### b. Skematik Rangkaian
![Skematik Rangkaian Robot Kelompok 27](assets/skema_robot.png)

### c. Manajemen Daya
Sumber daya utama berasal dari tiga sel baterai 18650 yang disusun seri (`VBAT`). Daya dari baterai melewati saklar utama KCD1, kemudian dibagi menjadi dua jalur.

1. **Jalur daya motor.** `VBAT` dihubungkan langsung ke pin `12V` pada *driver* motor L298N. Kapasitor C3 470 µF dipasang pada jalur ini untuk meredam lonjakan arus motor.
2. **Jalur daya logika.** `VBAT` melewati dioda pengaman D1 (1N5819) dan kapasitor C1 1000 µF, lalu diturunkan menjadi `5V` oleh MP1584. Keluaran 5 V diberi kapasitor filter C2 100 µF dan digunakan untuk menyuplai pin `VIN` ESP32. Sensor MPU6500 mendapat daya dari pin `3V3` ESP32.

Pemisahan ini dilakukan agar gangguan dan penurunan tegangan akibat motor tidak mengganggu kerja ESP32.

Robot tidak menggunakan modul BMS maupun modul pengisi daya. Sel baterai dilepas dari *holder* dan diisi menggunakan *charger* Li-ion eksternal. Dengan cara ini, setiap sel terisi hingga 4,2 V secara terpisah sehingga tegangan ketiga sel tetap seimbang. Tegangan baterai diperiksa dengan multimeter sebelum pengujian, dan baterai diisi ulang jika tegangannya turun di bawah ±10,5 V (±3,5 V per sel).

### d. Tabel Pinout
| Modul / Komponen | Pin Modul | Pin ESP32 DevKit V1 | Keterangan |
| :--- | :--- | :--- | :--- |
| **L298N (motor kiri)** | IN1, IN2 | D19 (GPIO19), D18 (GPIO18) | PWM 2 kHz dan arah motor kiri (OUT1, OUT2) |
| **L298N (motor kanan)** | IN3, IN4 | D21 (GPIO21), D22 (GPIO22) | PWM 2 kHz dan arah motor kanan (OUT3, OUT4) |
| **L298N (*enable*)** | ENA, ENB | D5 (GPIO5), D23 (GPIO23) | Diberi logika HIGH oleh program sebagai pengganti *jumper* |
| **L298N (daya)** | 12V, GND | VBAT, GND bersama | Daya motor langsung dari baterai |
| ***Encoder* motor kiri** | Kuning (A), hijau (B) | D26 (GPIO26), D25 (GPIO25) | Pembacaan kecepatan dan posisi roda kiri |
| ***Encoder* motor kanan** | Kuning (A), hijau (B) | D33 (GPIO33), D32 (GPIO32) | Pembacaan kecepatan dan posisi roda kanan |
| ***Encoder* (daya)** | Biru (VCC), hitam (GND) | 3V3, GND | Daya sensor Hall pada *encoder* |
| **IMU MPU6500** | SCL, SDA | D4 (GPIO4), RX2 (GPIO16) | Komunikasi I2C (alamat 0x68) |
| **IMU MPU6500** | INT | TX2 (GPIO17) | Terhubung, tetapi tidak digunakan oleh program |
| **IMU MPU6500** | VCC, NCS | 3V3 | Daya dan pemilihan mode I2C |
| **IMU MPU6500** | GND, AD0, FSYNC | GND | *Ground*, alamat 0x68, FSYNC tidak digunakan |
| **MP1584 (*buck* 5 V)** | OUT+, OUT− | VIN, GND | Daya logika ESP32 |

---

## 5. Implementasi Metode

### a. Akuisisi Data dan Filter
Data MPU6500 dibaca melalui I2C dengan rentang ±2 g untuk akselerometer dan ±500 °/s untuk giroskop. Pembacaan dilakukan setiap 5 ms oleh *task* FreeRTOS tersendiri sehingga *loop* kendali berjalan stabil pada frekuensi 200 Hz dan tidak terganggu oleh proses WiFi.

Sudut kemiringan robot (*pitch*) diperoleh dari dua sumber.
1. **Akselerometer**, yaitu sudut yang dihitung dari arah gravitasi menggunakan fungsi `atan2`. Nilainya akurat dalam jangka panjang, tetapi mudah terganggu getaran motor.
2. **Giroskop**, yaitu kecepatan sudut yang diintegralkan terhadap waktu. Nilainya halus dan cepat merespons, tetapi mengalami *drift* seiring waktu.

Kedua data tersebut digabungkan menggunakan *complementary filter*:

```
angle = 0.98 × (angle + gyroRate × dt) + 0.02 × accAngle
```

Offset giroskop dikalibrasi secara otomatis saat robot dinyalakan, yaitu dengan merata-ratakan 600 sampel ketika robot diam. Nilai `dt` diukur menggunakan `micros()` pada setiap langkah agar hasil integrasi tetap tepat. Sumbu yang digunakan adalah sumbu X akselerometer dan sumbu Y giroskop (diatur melalui `USE_AXIS_X`) sesuai dengan posisi pemasangan modul. Apabila pembacaan I2C gagal tiga kali berturut-turut, motor dimatikan sebagai pengaman.

*Encoder* pada kedua roda menghasilkan sekitar 390 pulsa per putaran roda (11 PPR × rasio *gear* 35,5). Pulsa dibaca menggunakan *interrupt*, kemudian difilter untuk memperoleh kecepatan setiap roda dalam rpm.

### b. Sistem Kendali
Robot dikendalikan menggunakan **PID** dengan masukan berupa sudut kemiringan. Saat robot condong ke depan, roda berputar ke depan untuk mengejar pusat massa robot. Hal yang sama berlaku saat robot condong ke belakang.

```
error       = angle − targetAngle
output      = Kp·error + Ki·∫error dt + Kd·gyroRate   (dibatasi ±255)
targetAngle = setpoint + lean (remote) + trim − kSpeed·kecepatanRoda
```

Selain PID, program dilengkapi beberapa fitur berikut.
1. **Suku D dari `gyroRate`.** Suku D menggunakan kecepatan sudut dari giroskop secara langsung sehingga keluaran tidak melonjak ketika target sudut berubah.
2. **Anti-*windup*.** Nilai integral dibatasi ±3 agar suku I tidak membesar tanpa batas.
3. ***Auto-trim*.** Ketika robot diam tanpa perintah, target sudut digeser perlahan (0,6 °/s, maksimal ±3°) agar motor tidak terus berputar ke satu arah akibat titik berat yang kurang tepat.
4. **Rem kecepatan *encoder* (`kSpeed`).** Target sudut dikoreksi berdasarkan kecepatan roda agar robot tidak bergerak maju atau mundur dengan sendirinya.
5. **Kompensasi *deadzone* motor.** Nilai PWM minimum diatur 45 dengan zona transisi 15 karena motor JGA25 tidak berputar pada PWM kecil.
6. **Gerakan dari *remote*.** Robot bergerak maju dan mundur dengan cara memiringkan target sudut. Besar kemiringan adalah nilai condong dikali persentase kecepatan, lalu dinaikkan bertahap 20 °/s. Robot berbelok dengan memberikan selisih PWM pada roda kiri dan kanan.
7. **Deteksi jatuh.** Motor dimatikan jika sudut lebih dari 40° dan aktif kembali secara otomatis setelah robot ditegakkan (sudut kurang dari 8°).

**Proses tuning** dilakukan secara bertahap. Pertama, Ki diatur 0 dan Kp dinaikkan hingga robot mampu menahan diri, tetapi mulai berosilasi. Selanjutnya, Kd dinaikkan untuk meredam osilasi. Terakhir, Ki ditambahkan untuk menghilangkan pergeseran posisi. Pada tahap awal digunakan Kp = 58,5, Ki = 103, Kd = 0,05, dan setpoint 3,68°. Dengan nilai tersebut, robot dapat berdiri, tetapi sering bergerak maju dan mundur sendiri. Oleh karena itu, Kp diturunkan, Kd dinaikkan, dan setpoint diukur ulang. Setpoint diukur dengan perintah `z` saat robot dipegang pada titik seimbangnya. Seluruh parameter dapat diubah secara langsung melalui web dan disimpan ke memori *flash* (Preferences) dengan perintah `w`.

Nilai akhir yang digunakan adalah sebagai berikut. Nilai ini juga dijadikan nilai awal pada `src/main.ino`.
* **Setpoint sudut:** `-0.15°`
* **Kp:** `38`
* **Ki:** `200`
* **Kd:** `0.3`
* **kSpeed:** `0` (belum diaktifkan)
* **Condong maksimal (maju/mundur):** `8°`
* **Nilai belok maksimal:** `140`
* **Kecepatan:** `20%`
* **Sumbu IMU:** akselerometer X dan giroskop Y

Dengan nilai tersebut, gerakan koreksi robot lebih halus dibandingkan tahap tuning awal. Namun, robot masih terkadang bergerak maju dan mundur sendiri, meskipun tidak separah sebelumnya. Penyebabnya dibahas pada Kendala 4.

### c. Kendali Jarak Jauh
ESP32 dikonfigurasi sebagai **WiFi *access point*** dengan nama `Robot-Kel27` dan kata sandi `kelompok27`. Ponsel cukup terhubung ke jaringan tersebut, lalu membuka alamat `http://192.168.4.1` tanpa memerlukan aplikasi tambahan. Halaman web tersebut berisi:
1. *joystick* untuk maju, mundur, dan berbelok, serta *slider* kecepatan;
2. pengaturan parameter Kp, Ki, Kd, setpoint, *lean*, *turn*, dan kSpeed secara langsung, beserta tombol simpan;
3. tampilan data waktu nyata, meliputi sudut, target, PWM kiri dan kanan, suku P/I/D, kecepatan roda, dan waktu *loop*.

Komunikasi dua arah menggunakan **WebSocket** pada port 81 (*library* WebSockets oleh Markus Sattler). Jika tidak ada perintah *joystick* yang diterima selama 500 ms, robot berhenti bergerak dan tetap menyeimbangkan diri di tempat.

---

## 6. Hasil Pengujian dan Data Eksperimen

### a. Pengujian Keseimbangan dan Gerak (Uji Mandiri)
Pengujian dilakukan secara mandiri di permukaan datar sebelum pengujian lintasan resmi. Setiap tahap dilakukan setelah perbaikan dari tahap sebelumnya.

| Percobaan Ke- | Jenis Pengujian | Hasil | Status | Catatan |
| :---: | :--- | :--- | :---: | :--- |
| 1 | Arah putar motor dan *encoder* (`test/motor_pwm`) | Roda kiri dan kanan awalnya berputar berlawanan; setelah konstanta arah disesuaikan, kedua roda berputar searah dan RPM bernilai positif saat maju | Berhasil | Roda diuji satu per satu, lalu bersamaan maju dan mundur |
| 2 | Keseimbangan awal | Motor hanya berdengung dan robot hanya bereaksi pada satu sudut | Jatuh | Sumbu IMU belum sesuai dan PWM berada di bawah *deadzone* motor |
| 3 | Keseimbangan setelah perbaikan sumbu IMU dan *deadzone* | Robot mampu berdiri, tetapi masih berosilasi | Berhasil | Dilanjutkan dengan tuning PID melalui web |
| 4 | Berdiri diam dengan tuning awal (Kp 58,5; Ki 103; Kd 0,05; setpoint 3,68°) | Robot berdiri tegak tanpa ditopang, tetapi sering bergerak maju dan mundur sendiri | Berhasil, belum stabil | Kd terlalu kecil sehingga redaman kurang |
| 5 | Berdiri diam dengan tuning akhir (Kp 38; Ki 200; Kd 0,3; setpoint −0,15°) | Robot berdiri tegak dengan gerakan koreksi yang lebih halus | Berhasil, belum sepenuhnya stabil | Masih terkadang bergerak maju dan mundur, tetapi tidak separah sebelumnya (lihat Kendala 4) |
| 6 | Maju dan mundur melalui *joystick* | Robot bergerak sesuai arah perintah dan tetap seimbang | Berhasil | Condong 8° dengan kecepatan 20% |
| 7 | Belok kiri dan kanan melalui *joystick* | Awalnya arah belok terbalik; setelah `TURN_SIGN` diubah, arah belok sesuai | Berhasil | Belok menggunakan selisih PWM roda kiri dan kanan |

Berdasarkan pengujian mandiri tersebut, robot **sudah mampu berdiri dan bergerak** maju, mundur, serta berbelok melalui *remote* tanpa terjatuh. Gerakan koreksi saat diam sudah lebih halus, tetapi keseimbangannya **belum sepenuhnya stabil** karena robot masih terkadang bergerak maju dan mundur sendiri.

---

## 7. Analisis Kendala dan Evaluasi

**Kendala 1: Motor berbunyi mendengung, tetapi roda tidak berputar.**  
**Solusi:** Kendala ini disebabkan oleh *deadzone* motor JGA25 dan penurunan tegangan pada L298N sebesar ±2–2,5 V. Akibatnya, PWM kecil dari PID tidak cukup untuk memutar motor. Program uji `test/motor_pwm` dibuat untuk mengukur PWM minimum dengan menaikkan PWM secara bertahap dari 0 hingga 255. Setelah itu, kompensasi *deadzone* ditambahkan (PWM minimum 45 dengan zona transisi 15) dan frekuensi PWM diturunkan menjadi 2 kHz agar torsi pada PWM rendah lebih besar.

**Kendala 2: Arah putar roda kiri dan kanan berlawanan, serta arah belok terbalik.**  
**Solusi:** Kedua motor dipasang saling berhadapan sehingga arah putarnya berlawanan. Oleh karena itu, ditambahkan konstanta `MOTOR_L_DIR`, `MOTOR_R_DIR`, `ENC_L_DIR`, `ENC_R_DIR`, dan `TURN_SIGN` agar arah dapat dibalik melalui program tanpa mengubah kabel. Arah putar roda dan arah hitungan *encoder* diperiksa menggunakan program uji `test/motor_pwm`.

**Kendala 3: Robot hanya merespons pada satu sudut dan titik nol IMU tidak tepat.**  
**Solusi:** Berdasarkan analisis data sensor, sumbu IMU yang digunakan ternyata tidak sesuai dengan posisi pemasangan modul. Sumbu dan offset sensor diperiksa menggunakan program uji `test/imu_offset`, kemudian sumbu diganti menjadi sumbu X akselerometer dan sumbu Y giroskop (`USE_AXIS_X`). Selain itu, offset giroskop dikalibrasi saat robot dinyalakan dan setpoint diukur langsung pada posisi seimbang menggunakan perintah `z`.

**Kendala 4: Robot dapat seimbang, tetapi terkadang bergerak maju dan mundur dengan sendirinya.**  
**Analisis:** Pada tuning awal (Kp = 58,5; Ki = 103; Kd = 0,05), data Serial Monitor menunjukkan bahwa Kd terlalu kecil sehingga redaman hampir tidak ada. Selain itu, sudut rata-rata saat robot seimbang berbeda dari setpoint 3,68° sehingga *auto-trim* harus terus menggeser target sebesar −1,5° hingga −2°.  
**Solusi:** Kp diturunkan menjadi 38, Kd dinaikkan menjadi 0,3, dan setpoint diukur ulang menjadi −0,15°. Hasilnya, gerakan koreksi robot menjadi lebih halus dan pergeseran maju–mundur berkurang.  
**Evaluasi:** Robot masih terkadang bergerak maju dan mundur karena nilai Ki = 200 cukup besar. Dengan batas integral ±3, suku I dapat mencapai ±600, sehingga koreksinya masih bisa berlebihan dan membuat robot terdorong bolak-balik secara perlahan. Perbaikan berikutnya adalah menurunkan Ki secara bertahap dan mengaktifkan rem kecepatan *encoder* (`kSpeed` sekitar 0,1) yang saat ini masih bernilai 0.

**Kendala 5: Modul *buck converter* MP1584 terbakar.**  
**Solusi:** Kerusakan terjadi saat trimpot diputar dalam keadaan bertegangan sambil diukur menggunakan multimeter. Modul kemudian diganti, dan tegangan keluarannya diatur ke 5 V sebelum dihubungkan ke ESP32. Jalur logika juga diberi dioda D1 1N5819 dan kapasitor C1 1000 µF agar ESP32 tidak *reset* ketika kontak baterai terlepas sesaat atau arus motor melonjak.

**Kendala 6: Kendala perangkat lunak saat mengunggah program.**  
**Solusi:** Unggah program gagal karena *board* yang dipilih adalah ESP32-S3, sehingga *board* diganti menjadi **ESP32 Dev Module**. Ukuran program yang terlalu besar diatasi dengan mengubah skema partisi menjadi *Huge APP*. Selain itu, *remote* dipindahkan dari Bluetooth ke WiFi *access point* dengan WebSocket agar data dapat ditampilkan dan parameter dapat diatur secara langsung dari ponsel.

---

## 8. Kesimpulan dan Video Demonstrasi
1. Robot *self-balancing* berbasis ESP32, MPU6500, dan motor JGA25 berhasil berdiri tegak secara mandiri menggunakan *complementary filter* dan kendali PID 200 Hz, dengan dukungan fitur *auto-trim* dan kompensasi *deadzone* motor.
2. Robot dapat dikendalikan maju, mundur, dan berbelok secara nirkabel dari ponsel melalui web berbasis WebSocket. Parameter kendali juga dapat diatur secara langsung tanpa mengunggah ulang program.
3. Dimensi robot 19 × 10,5 × 11,5 cm sudah memenuhi batas aturan lebar maksimal 20 cm dan tinggi maksimal 30 cm.
4. Penurunan Kp (58,5 → 38), kenaikan Kd (0,05 → 0,3), dan pengukuran ulang setpoint berhasil mengurangi osilasi maju dan mundur saat robot diam. Namun, osilasi tersebut belum hilang sepenuhnya. Keseimbangan masih dapat ditingkatkan dengan menurunkan Ki dan mengaktifkan rem kecepatan *encoder*.

**Tautan Video Demonstrasi:** [Video Demo (Google Drive)](https://drive.google.com/drive/folders/1Z-AdvGOBA6BMhUbMqYJxOMc-w7XRkly-?usp=sharing)

---

## 9. Struktur Repositori dan Cara Penggunaan

### a. Struktur Repositori
```
FP-Embed-SelfBalancingRobot-Kelompok27/
├── src/
│   └── main.ino            # Program utama robot (balancing, WebSocket, tuning)
├── test/
│   ├── imu_offset/
│   │   └── imu_offset.ino  # Uji pembacaan MPU6500, offset sensor, dan arah sudut
│   └── motor_pwm/
│       └── motor_pwm.ino   # Uji arah motor, encoder, dan PWM minimum (deadzone)
├── assets/
│   ├── blok_diagram.png    # Diagram blok sistem
│   ├── skema_robot.png     # Skematik rangkaian
│   └── foto_robot.jpg      # Foto robot
└── README.md               # Laporan proyek
```

### b. Cara Mengunggah Program
1. Pasang *board* ESP32 pada Arduino IDE, lalu pilih *board* **ESP32 Dev Module**.
2. Pasang *library* **WebSockets** oleh Markus Sattler melalui Library Manager.
3. Buka `src/main.ino`. Jika Arduino IDE meminta untuk memindahkan *file* ke folder baru, pilih **OK**.
4. Jika muncul pesan ukuran program terlalu besar, pilih skema partisi **Huge APP** pada menu Tools.
5. Unggah program ke ESP32.

Program uji pada folder `test/` diunggah dengan cara yang sama. Hasilnya dilihat melalui Serial Monitor dengan *baud rate* 115200.

### c. Cara Mengoperasikan Robot
1. Nyalakan robot dalam keadaan diam agar kalibrasi giroskop berjalan dengan benar.
2. Hubungkan ponsel ke WiFi `Robot-Kel27` dengan kata sandi `kelompok27`.
3. Buka `http://192.168.4.1` pada peramban ponsel.
4. Tegakkan robot hingga motor aktif, lalu kendalikan robot menggunakan *joystick* pada halaman web.

