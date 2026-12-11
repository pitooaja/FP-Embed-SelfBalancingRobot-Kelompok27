/*
 * SELF BALANCING ROBOT + KONTROL WEB (WiFi Access Point + WebSocket) - Kelompok 27
 * VERSI PERBAIKAN
 * ESP32 DevKit V1 + MPU6500 (I2C) + L298N + 2x JGA25-370 12V (Encoder), baterai 3S
 *
 * PERUBAHAN DARI VERSI LAMA:
 *  1. Kontrol robot dipindah ke task FreeRTOS (tepat 200 Hz, tidak terganggu WiFi)
 *  2. dt dihitung dari waktu ASLI, bukan asumsi 5 ms
 *  3. Pengaman: kalau sensor MPU gagal dibaca, motor mati
 *  4. Deadzone motor dibuat halus (tidak melompat tiba-tiba) -> motor tidak bergetar
 *  5. Filter gyro 92 Hz (lebih cepat dari 41 Hz)
 *  6. RESTART_ANGLE 8 derajat (lebih mudah aktif lagi)
 *  7. BUG FIX: tombol Simpan (w) dan Ganti sumbu (x) dari web sebelumnya diabaikan
 *
 * LIBRARY YANG HARUS DI-INSTALL (sekali saja):
 *   Arduino IDE -> Sketch -> Include Library -> Manage Libraries...
 *   cari "WebSockets" -> pilih yang dibuat "Markus Sattler" -> Install
 *
 * CARA PAKAI:
 *   1. Nyalakan robot (diam/rebah 2 detik untuk kalibrasi gyro).
 *   2. HP/laptop: sambung WiFi "Robot-Kel27", sandi "kelompok27".
 *   3. Buka browser: http://192.168.4.1
 *
 * Wiring:
 *   MPU6500 : SDA=RX2 (GPIO16), SCL=D4, VCC=3V3, GND, AD0=GND, NCS=3V3, FSYNC=GND
 *   L298N   : ENA=D5, IN1=D19, IN2=D18, IN3=D21, IN4=D22, ENB=D23
 *   Encoder : Kiri D26/D25, Kanan D33/D32
 */

#include <Arduino.h>
#include <Wire.h>
#include <stdarg.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>   // library "WebSockets" by Markus Sattler
#include <Preferences.h>

const char *WIFI_SSID = "Robot-Kel27";
const char *WIFI_PASS = "kelompok27";     // minimal 8 karakter
WebServer server(80);
WebSocketsServer ws(81);
Preferences prefs;

// ---------- Mutex: supaya perintah lama (tes motor, kalibrasi) tidak bentrok dengan kontrol ----------
SemaphoreHandle_t mtx;
#define LOCK()   xSemaphoreTake(mtx, portMAX_DELAY)
#define UNLOCK() xSemaphoreGive(mtx)

const char INDEX_HTML[] = R"rawliteral(<!DOCTYPE html>
<html lang="id"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Robot Kelompok 27</title>
<style>
:root{--bg:#0f1420;--card:#182033;--line:#2a3550;--tx:#e8edf7;--mut:#8b97b3;--acc:#3b8cff;--ok:#22c55e;--bad:#ef4444;--warn:#f59e0b}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;background:var(--bg);color:var(--tx);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;user-select:none;-webkit-user-select:none}
header{display:flex;align-items:center;gap:10px;padding:12px 14px;background:#121a2b;border-bottom:1px solid var(--line);position:sticky;top:0;z-index:5}
.dot{width:10px;height:10px;border-radius:50%;background:var(--bad)}.badge{margin-left:auto;padding:4px 10px;border-radius:99px;font-size:12px;font-weight:700;background:#475569}
main{max-width:520px;margin:0 auto;padding:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:12px;margin-bottom:12px}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}.stat{background:#10172a;border-radius:10px;padding:8px;text-align:center}
.stat small{color:var(--mut);display:block;font-size:11px}.stat span{font-size:18px;font-weight:700}
.tabs{display:flex;gap:6px;margin-bottom:12px}.tabs button{flex:1}
button{background:#22304d;color:var(--tx);border:1px solid var(--line);border-radius:10px;padding:10px;font-size:14px;font-weight:600}
button.on,button.pri{background:var(--acc);border-color:var(--acc)}button.ok{background:var(--ok);border-color:var(--ok);color:#06210f}button.bad{background:var(--bad);border-color:var(--bad)}
button:active{transform:scale(.97)}
.btns{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.tune{display:grid;grid-template-columns:78px 1fr 70px;gap:8px;align-items:center;margin:8px 0}
.tune label{font-weight:700;font-size:14px}.tune input[type=number]{width:70px;background:#10172a;color:var(--tx);border:1px solid var(--line);border-radius:8px;padding:6px;font-size:14px}
input[type=range]{width:100%;accent-color:var(--acc)}
#joy{width:250px;height:250px;margin:6px auto;display:block;touch-action:none}canvas{width:100%}
.dt{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}.dt td{padding:5px 4px;border-bottom:1px solid var(--line)}.dt td:last-child{text-align:right;font-weight:700;font-family:ui-monospace,monospace}
.hint{color:var(--mut);font-size:12.5px;margin:6px 0 0}h3{margin:0 0 6px;font-size:15px}.hide{display:none}
pre{background:#0a0f1b;border:1px solid var(--line);border-radius:10px;padding:10px;font-size:12px;white-space:pre-wrap;height:130px;overflow:auto;margin:8px 0 0;user-select:text}
</style></head><body>
<header><div class="dot" id="dot"></div><b>Robot Kelompok 27</b><span class="badge" id="st">MENYAMBUNG...</span></header>
<main>
<div class="card stats">
 <div class="stat"><small>Sudut</small><span id="ang">—</span></div>
 <div class="stat"><small>Target</small><span id="tgt">—</span></div>
 <div class="stat"><small>Output motor</small><span id="out">—</span></div>
</div>
<div class="card"><canvas id="chart" width="1000" height="300"></canvas>
 <p class="hint"><span style="color:#3b8cff">■</span> sudut &nbsp;<span style="color:#a274d6">■</span> target &nbsp;<span style="color:#f59e0b">■</span> output/10</p></div>
<div class="tabs"><button class="on" data-t="tune">🎛️ Tuning</button><button data-t="drive">🎮 Kontrol</button><button data-t="data">📊 Data</button></div>

<section id="tune">
 <div class="card btns">
  <button id="mot" class="bad" onclick="send('e')">⏻ Motor</button>
  <button class="pri" onclick="if(confirm('Pegang robot TEGAK SEIMBANG & diam 1 detik, lalu OK'))send('z')">🎯 Ukur titik seimbang</button>
 </div>
 <div class="card" id="tuneBox"></div>
 <div class="card btns">
  <button class="ok" onclick="send('w')">💾 Simpan</button>
  <button onclick="send('c')">🔄 Baca ulang</button>
  <button onclick="if(confirm('Robot harus DIAM (rebahkan). Lanjut?'))send('g')">🧭 Kalibrasi gyro</button>
  <button onclick="if(confirm('ANGKAT robot dulu. Lanjut tes motor?'))send('m')">⚙️ Tes motor</button>
  <button onclick="send('x')">🔀 Ganti sumbu</button>
  <button onclick="send('n')">± Balik tanda sudut</button>
 </div>
 <div class="card"><h3>Pesan robot</h3><pre id="log"></pre>
  <p class="hint">Kp: kekuatan koreksi (lembek → naik). Kd: rem ayunan (kebablasan → naik, bergetar → turun). Ki: hilangkan kabur pelan (mulai 0). Setpoint: titik seimbang. Perubahan langsung berlaku; tekan <b>Simpan</b> supaya tidak hilang saat robot dimatikan.</p></div>
</section>

<section id="data" class="hide">
 <div class="card"><h3>Sensor MPU6500</h3><table class="dt" id="tSensor"></table></div>
 <div class="card"><h3>Perhitungan sudut & PID</h3><table class="dt" id="tPid"></table></div>
 <div class="card"><h3>Encoder roda</h3><table class="dt" id="tEnc"></table>
  <p class="hint">Hitungan total naik saat roda maju, turun saat mundur. RPM + = maju.</p></div>
 <div class="card"><h3>Rincian Target</h3><table class="dt" id="tTgt"></table></div>
 <div class="card"><h3>PWM ke motor (0-255)</h3><table class="dt" id="tPwm"></table>
  <p class="hint">PWM akhir sudah termasuk deadzone & arah motor. + = maju, − = mundur. IN1/IN2 motor kiri, IN3/IN4 motor kanan.</p></div>
</section>
<section id="drive" class="hide">
 <div class="card"><canvas id="joy" width="500" height="500"></canvas>
  <div style="display:flex;gap:10px;align-items:center"><span>Kecepatan</span><input type="range" id="spd" min="0" max="100" step="10" value="50" style="flex:1"><b id="spdv">50%</b></div>
  <p class="hint">Robot harus AKTIF (seimbang) dulu. Geser joystick: atas maju, bawah mundur, kiri/kanan belok. Lepas = berhenti. Di laptop: tombol panah.</p></div>
</section>
</main>
<script>
const $=id=>document.getElementById(id);
const TUNE=[["p","Kp",0,80,0.5],["d","Kd",0,5,0.05],["i","Ki",0,200,1],["s","Setpoint°",-15,15,0.05],["a","Condong°",0,10,0.5],["t","Belok",0,150,5]];
const KEY={p:"kp",d:"kd",i:"ki",s:"sp",a:"lean",t:"turn"};
let ws,editing=0,hist=[];
document.querySelectorAll('.tabs button').forEach(b=>b.onclick=()=>{document.querySelectorAll('.tabs button').forEach(x=>x.classList.toggle('on',x==b));['tune','drive','data'].forEach(s=>$(s).classList.toggle('hide',s!=b.dataset.t))});
TUNE.forEach(([k,lab,mn,mx,st])=>{const d=document.createElement('div');d.className='tune';
 d.innerHTML=`<label>${lab}</label><input type=range id=r_${k} min=${mn} max=${mx} step=${st}><input type=number id=n_${k} step=${st}>`;$('tuneBox').appendChild(d);
 const r=$('r_'+k),n=$('n_'+k);let tm;const go=v=>{editing=Date.now();clearTimeout(tm);tm=setTimeout(()=>send(k+' '+v),120)};
 r.oninput=()=>{n.value=r.value;go(r.value)};n.onchange=()=>{r.value=n.value;go(n.value)}});
function log(t){const l=$('log');l.textContent+=t;if(l.textContent.length>3000)l.textContent=l.textContent.slice(-2000);l.scrollTop=1e9}
function send(m){if(ws&&ws.readyState==1)ws.send(m)}
function connect(){ws=new WebSocket('ws://'+(location.hostname||'192.168.4.1')+':81/');
 ws.onopen=()=>{$('dot').style.background='var(--ok)';send('c')};
 ws.onclose=()=>{$('dot').style.background='var(--bad)';$('st').textContent='TERPUTUS';$('st').style.background='#7f1d1d';setTimeout(connect,1000)};
 ws.onmessage=e=>{const m=e.data;if(m[0]!='{'){log(m);return}
  const s=JSON.parse(m);$('ang').textContent=s.a.toFixed(2)+'°';$('tgt').textContent=s.t.toFixed(2)+'°';$('out').textContent=s.o.toFixed(0);
  const c={AKTIF:'#16a34a',JATUH:'#dc2626',OFF:'#475569'}[s.st]||'#475569';$('st').textContent=s.st;$('st').style.background=c;
  $('mot').textContent=s.en?'⏻ Motor ON':'⏻ Motor OFF';$('mot').className=s.en?'ok':'bad';
  if(Date.now()-editing>1500)Object.entries(KEY).forEach(([k,j])=>{$('r_'+k).value=s[j];$('n_'+k).value=+s[j].toFixed(3)});
  const f=(v,n)=>(v>=0?'+':'')+v.toFixed(n),tb=(id,rows)=>{$(id).innerHTML=rows.map(r=>`<tr><td>${r[0]}</td><td>${r[1]}</td></tr>`).join('')};
  if(s.ax!==undefined){tb('tSensor',[['Accel X (g)',f(s.ax,3)],['Accel Y (g)',f(s.ay,3)],['Accel Z (g)',f(s.az,3)],['Gyro X (°/s)',f(s.gx,2)],['Gyro Y (°/s)',f(s.gy,2)],['Gyro Z (°/s)',f(s.gz,2)]]);
   tb('tPid',[['Sudut dari accel',f(s.acc,2)+'°'],['Laju gyro (koreksi)',f(s.gr,2)+'°/s'],['SUDUT (filter)',f(s.a,2)+'°'],['Target',f(s.t,2)+'°'],['P = Kp×error',f(s.P,1)],['I = Ki×integral',f(s.I,1)],['D = Kd×gyro',f(s.D,1)],['OUTPUT PID',f(s.o,1)]]);
   tb('tPwm',[['PWM motor kiri',f(s.pl,0)],['PWM motor kanan',f(s.pr,0)],['IN1 (kiri)',s.d1],['IN2 (kiri)',s.d2],['IN3 (kanan)',s.d3],['IN4 (kanan)',s.d4]]);
   if(s.el!==undefined){tb('tEnc',[['Hitungan total kiri',s.el],['Hitungan total kanan',s.er],['RPM kiri',f(s.rl,1)],['RPM kanan',f(s.rr,1)],['Kecepatan rata-rata (pulsa/loop)',f(s.vf,2)],['Waktu loop kontrol',s.dt.toFixed(2)+' ms']]);
    tb('tTgt',[['Setpoint',f(s.sp,2)+'°'],['+ condong joystick',f(s.lc,2)+'°'],['+ auto-trim',f(s.tr,2)+'°'],['− rem encoder (kSpeed '+s.ks.toFixed(3)+')',f(s.br,2)+'°'],['= Target',f(s.t,2)+'°']])}}
  hist.push([s.a,s.t,s.o/10]);if(hist.length>100)hist.shift();draw()}}
connect();
function draw(){const c=$('chart'),g=c.getContext('2d'),W=c.width,H=c.height;g.clearRect(0,0,W,H);let m=5;hist.forEach(h=>h.forEach(v=>m=Math.max(m,Math.abs(v))));m=Math.ceil(m/5)*5;
 g.strokeStyle='#2a3550';g.lineWidth=1;g.fillStyle='#8b97b3';g.font='22px system-ui';[-m,0,m].forEach(v=>{const y=H/2-v/m*(H/2-12);g.beginPath();g.moveTo(46,y);g.lineTo(W,y);g.stroke();g.fillText(v,2,y+7)});
 [[2,'#f59e0b',2],[1,'#a274d6',3],[0,'#3b8cff',4]].forEach(([i,col,lw])=>{g.strokeStyle=col;g.lineWidth=lw;g.beginPath();hist.forEach((h,j)=>{const x=46+j/99*(W-50),y=H/2-h[i]/m*(H/2-12);j?g.lineTo(x,y):g.moveTo(x,y)});g.stroke()})}
// joystick
const J=$('joy'),jg=J.getContext('2d');let jx=0,jy=0,act=false;
function dj(){const W=J.width,R=W/2;jg.clearRect(0,0,W,W);jg.fillStyle='#10172a';jg.beginPath();jg.arc(R,R,R-6,0,7);jg.fill();jg.strokeStyle='#2a3550';jg.lineWidth=4;jg.stroke();
 jg.fillStyle='#8b97b3';jg.font='bold 32px system-ui';jg.textAlign='center';jg.fillText('MAJU',R,58);jg.fillText('MUNDUR',R,W-32);jg.fillText('◀',42,R+11);jg.fillText('▶',W-42,R+11);
 jg.fillStyle=act?'#3b8cff':'#22304d';jg.beginPath();jg.arc(R+jx*(R-66),R-jy*(R-66),58,0,7);jg.fill()}
function jp(e){const b=J.getBoundingClientRect(),t=e.touches?e.touches[0]:e;let x=(t.clientX-b.left)/b.width*2-1,y=-((t.clientY-b.top)/b.height*2-1);const d=Math.hypot(x,y),mx=.75;if(d>mx){x*=mx/d;y*=mx/d}
 jx=x/mx;jy=y/mx;if(Math.abs(jx)<.12)jx=0;if(Math.abs(jy)<.12)jy=0;dj()}
function je(){act=false;jx=0;jy=0;dj();sj();setTimeout(sj,80)}
J.addEventListener('touchstart',e=>{e.preventDefault();act=true;jp(e)},{passive:false});J.addEventListener('touchmove',e=>{e.preventDefault();jp(e)},{passive:false});J.addEventListener('touchend',je);
J.addEventListener('mousedown',e=>{act=true;jp(e)});addEventListener('mousemove',e=>{if(act)jp(e)});addEventListener('mouseup',()=>{if(act)je()});
const k={};addEventListener('keydown',e=>{k[e.key]=1;kk()});addEventListener('keyup',e=>{k[e.key]=0;kk()});
function kk(){const y=(k.ArrowUp?1:0)-(k.ArrowDown?1:0),x=(k.ArrowRight?1:0)-(k.ArrowLeft?1:0);const was=act;act=!!(x||y);jx=x;jy=y;dj();if(was&&!act)je()}
function sj(){send('J '+jy.toFixed(2)+' '+jx.toFixed(2))}
setInterval(()=>{if(act)sj()},100);
$('spd').oninput=()=>{$('spdv').textContent=$('spd').value+'%';send('v '+$('spd').value)};
dj();
</script></body></html>
)rawliteral";

// ================== PIN ==================
const int PIN_SDA = 16;   // RX2
const int PIN_SCL = 4;    // D4

const int ENA = 5;        // dibuat HIGH terus (pengganti jumper)
const int ENB = 23;
const int IN1 = 19;       // motor KIRI  (OUT1/OUT2)
const int IN2 = 18;
const int IN3 = 21;       // motor KANAN (OUT3/OUT4)
const int IN4 = 22;

const int ENC_L1 = 26, ENC_L2 = 25;   // encoder KIRI
const int ENC_R1 = 33, ENC_R2 = 32;   // encoder KANAN

// ================== PENGATURAN (UBAH DI SINI) ==================
bool USE_AXIS_X = false;      // false = ACC x + GYRO y. Bisa diganti: perintah 'x'
float ANGLE_SIGN = 1.0;       // balik tanda sudut: perintah 'n'
const int MOTOR_L_DIR = -1;    // balik arah motor kiri (1 atau -1)
const int MOTOR_R_DIR = 1;   // balik arah motor kanan (1 atau -1)
const int ENC_L_DIR   = 1;    // samakan dengan hasil tes roda (1 atau -1)
const int ENC_R_DIR   = -1;   // samakan dengan hasil tes roda (1 atau -1)
const int TURN_SIGN   = -1;   // balik arah belok (1 atau -1) -> -1: joystick kanan = belok kanan

// PID awal
float Kp = 38.0;     // hasil tuning akhir
float Ki = 200.0;    // hasil tuning akhir
float Kd = 0.3;      // hasil tuning akhir
float setpoint = -0.15; // sudut saat robot benar-benar seimbang (pakai 'z')

// Gerak
float maxLean = 8.0;
float maxTurn = 140.0;
const float LEAN_SLEW = 20.0;
int speedPct = 20;

const float FALL_ANGLE = 40.0;
const float RESTART_ANGLE = 8.0;     // (dulu 5.0)
const float I_LIMIT = 3.0;
const int MOTOR_DEADZONE = 45;       // PWM minimum agar motor mulai berputar (ukur sendiri!)
const int DEAD_RAMP = 15;            // lebar zona transisi deadzone

// ================== PWM ==================
const int PWM_FREQ = 2000;
const int PWM_RES = 8;
const int PWM_MAX = 255;
const int CH_IN1 = 0, CH_IN2 = 1, CH_IN3 = 2, CH_IN4 = 3;

// ================== MPU6500 ==================
const uint8_t MPU_ADDR = 0x68;
const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE = 65.5;
const float ALPHA = 0.98;

// ================== LOOP ==================
const float DT = 0.005;            // 200 Hz (nilai cadangan; dt asli dihitung tiap langkah)

// ================== VARIABEL ==================
volatile long encL = 0, encR = 0;
void IRAM_ATTR isrL() { if (digitalRead(ENC_L2)) encL++; else encL--; }
void IRAM_ATTR isrR() { if (digitalRead(ENC_R2)) encR++; else encR--; }
float velFilt = 0;                 // kecepatan roda terfilter (pulse per loop)
// --- tambahan untuk tampilan data ---
const float ENC_CPR = 11.0f * 35.5f;   // pulsa encoder per 1 putaran roda (hitung tepi naik)
long encTotL = 0, encTotR = 0;         // total hitungan encoder sejak menyala
float rpmL = 0, rpmR = 0;              // kecepatan roda kiri/kanan (rpm, terfilter)
float brakeNow = 0;                    // koreksi rem encoder (derajat)
float dtNow = 0;                       // waktu 1 langkah kontrol (ms)

float gyroOffset = 0;
float angle = 0;
float accAngleNow = 0;
float gyroRate = 0;
float integral = 0;
float output = 0;
float leanCur = 0;
float targetAngle = 0;
float trim = 0;
const float TRIM_RATE = 0.6;
float kSpeed = 0.000;              // rem kecepatan encoder (coba 'k 0.15' setelah PID stabil)
float rawAx = 0, rawAy = 0, rawAz = 0;
float rawGx = 0, rawGy = 0, rawGz = 0;

float driveFwd = 0;
float driveTurn = 0;
uint32_t lastDriveMs = 0;
bool driveFromWeb = false;

bool motorsEnabled = true;
bool fallen = true;
bool logEnabled = true;
bool rawLog = false;
uint16_t logMs = 200;

float pTerm = 0, iTerm = 0, dTerm = 0;
int dutyPin[4] = {0, 0, 0, 0};
int pwmL = 0, pwmR = 0;
uint32_t lastPrint = 0;
String serialBuf = "";

// ---------- Balasan ke Serial Monitor + WebSocket ----------
void reply(const char *fmt, ...) {
  char buf[220];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  Serial.print(buf);
  ws.broadcastTXT(buf);
}

// ---------- Simpan / muat nilai tuning ----------
void loadParams() {
  prefs.begin("bal27", true);
  Kp = prefs.getFloat("kp", Kp);
  Ki = prefs.getFloat("ki", Ki);
  Kd = prefs.getFloat("kd", Kd);
  setpoint = prefs.getFloat("sp", setpoint);
  maxLean = prefs.getFloat("ln", maxLean);
  maxTurn = prefs.getFloat("tn", maxTurn);
  kSpeed = prefs.getFloat("ks", kSpeed);
  USE_AXIS_X = prefs.getBool("axv2", USE_AXIS_X);
  ANGLE_SIGN = prefs.getFloat("sgv2", ANGLE_SIGN);
  prefs.end();
}

void saveParams() {
  prefs.begin("bal27", false);
  prefs.putFloat("kp", Kp);
  prefs.putFloat("ki", Ki);
  prefs.putFloat("kd", Kd);
  prefs.putFloat("sp", setpoint);
  prefs.putFloat("ln", maxLean);
  prefs.putFloat("tn", maxTurn);
  prefs.putFloat("ks", kSpeed);
  prefs.putBool("axv2", USE_AXIS_X);
  prefs.putFloat("sgv2", ANGLE_SIGN);
  prefs.end();
}

// ---------- I2C helper ----------
void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

uint8_t readReg(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom((int)MPU_ADDR, 1);
  return Wire.available() ? Wire.read() : 0xFF;
}

bool readMPU(int16_t &ax, int16_t &ay, int16_t &az,
             int16_t &gx, int16_t &gy, int16_t &gz) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU_ADDR, 14) != 14) return false;
  ax = (Wire.read() << 8) | Wire.read();
  ay = (Wire.read() << 8) | Wire.read();
  az = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read();
  gx = (Wire.read() << 8) | Wire.read();
  gy = (Wire.read() << 8) | Wire.read();
  gz = (Wire.read() << 8) | Wire.read();
  return true;
}

void setupMPU() {
  writeReg(0x6B, 0x80);
  delay(100);
  writeReg(0x6B, 0x01);
  delay(50);
  writeReg(0x1A, 0x02);   // filter gyro 92 Hz (dulu 0x03 = 41 Hz)
  writeReg(0x1B, 0x08);
  writeReg(0x1C, 0x00);
  writeReg(0x1D, 0x03);
  delay(50);

  uint8_t who = readReg(0x75);
  Serial.printf("WHO_AM_I = 0x%02X ", who);
  if (who == 0x70) Serial.println("(MPU6500, OK)");
  else if (who == 0x00 || who == 0xFF) Serial.println("(TIDAK TERDETEKSI! cek kabel SDA/SCL/VCC)");
  else Serial.println("(chip lain, tetap dicoba)");
}

// Mengembalikan false kalau sensor gagal dibaca
bool getAngleData(float &accAngle, float &rate) {
  int16_t ax, ay, az, gx, gy, gz;
  if (!readMPU(ax, ay, az, gx, gy, gz)) return false;

  rawAx = ax / ACCEL_SCALE; rawAy = ay / ACCEL_SCALE; rawAz = az / ACCEL_SCALE;
  rawGx = gx / GYRO_SCALE;  rawGy = gy / GYRO_SCALE;  rawGz = gz / GYRO_SCALE;

  if (USE_AXIS_X) {
    accAngle = atan2((float)ay, sqrt((float)ax * ax + (float)az * az)) * RAD_TO_DEG;
    rate = rawGx;
  } else {
    accAngle = atan2(-(float)ax, sqrt((float)ay * ay + (float)az * az)) * RAD_TO_DEG;
    rate = rawGy;
  }
  accAngle *= ANGLE_SIGN;
  rate *= ANGLE_SIGN;
  return true;
}

void setMotors(int left, int right);

void calibrateGyro() {
  reply("Kalibrasi gyro... JANGAN SENTUH / GERAKKAN ROBOT\n");
  float dummy, rate = 0;
  const int N = 600;
  for (int ulang = 0; ulang < 5; ulang++) {
    float sum = 0, mn = 1e9, mx = -1e9;
    for (int i = 0; i < N; i++) {
      getAngleData(dummy, rate);
      sum += rate; mn = min(mn, rate); mx = max(mx, rate);
      delay(3);
    }
    gyroOffset = sum / N;
    if (mx - mn < 3.0) { reply("Offset gyro = %.3f deg/s (OK, robot diam)\n", gyroOffset); return; }
    reply("Robot bergerak saat kalibrasi (goyang %.1f deg/s), diulang...\n", mx - mn);
  }
  reply("Offset gyro = %.3f deg/s (robot tidak benar-benar diam, ketik g untuk ulang)\n", gyroOffset);
}

void ukurSetpoint() {
  reply("Ukur titik seimbang: tahan robot TEGAK SEIMBANG & diam 1 detik...\n");
  bool prev = motorsEnabled; motorsEnabled = false; setMotors(0, 0);
  float sum = 0; const int N = 200;
  for (int i = 0; i < N; i++) {
    float acc = angle, rate = 0;
    getAngleData(acc, rate);
    angle = ALPHA * (angle + (rate - gyroOffset) * DT) + (1.0 - ALPHA) * acc;
    sum += angle;
    delay(5);
  }
  setpoint = sum / N; trim = 0;
  motorsEnabled = prev;
  reply("setpoint = %.2f (titik seimbang baru). Tekan Simpan supaya permanen.\n", setpoint);
}

// ---------- Motor ----------
void pwmOut(int pin, int ch, int val) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, val);
#else
  ledcWrite(ch, val);
#endif
}

void attachPwm(int pin, int ch) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(pin, PWM_FREQ, PWM_RES);
#else
  ledcSetup(ch, PWM_FREQ, PWM_RES);
  ledcAttachPin(pin, ch);
#endif
  pwmOut(pin, ch, 0);
}

void setupMotors() {
  pinMode(ENA, OUTPUT); digitalWrite(ENA, HIGH);
  pinMode(ENB, OUTPUT); digitalWrite(ENB, HIGH);
  attachPwm(IN1, CH_IN1);
  attachPwm(IN2, CH_IN2);
  attachPwm(IN3, CH_IN3);
  attachPwm(IN4, CH_IN4);
}

// Deadzone halus: 0 -> 0, kecil -> naik pelan sampai MOTOR_DEADZONE, lalu naik normal
int driveMotor(int speed, int pinA, int pinB, int chA, int chB) {
  speed = constrain(speed, -PWM_MAX, PWM_MAX);
  int a = abs(speed), mag;
  if (a == 0)             mag = 0;
  else if (a < DEAD_RAMP) mag = a * MOTOR_DEADZONE / DEAD_RAMP;
  else                    mag = MOTOR_DEADZONE +
                                (a - DEAD_RAMP) * (PWM_MAX - MOTOR_DEADZONE) / (PWM_MAX - DEAD_RAMP);
  int dA = speed > 0 ? mag : 0, dB = speed < 0 ? mag : 0;
  pwmOut(pinA, chA, dA); pwmOut(pinB, chB, dB);
  dutyPin[chA] = dA; dutyPin[chB] = dB;
  return speed > 0 ? mag : (speed < 0 ? -mag : 0);
}

void setMotors(int left, int right) {
  pwmL = driveMotor(left * MOTOR_L_DIR, IN1, IN2, CH_IN1, CH_IN2);
  pwmR = driveMotor(right * MOTOR_R_DIR, IN3, IN4, CH_IN3, CH_IN4);
}

void motorTest() {
  reply("TES MOTOR: motor 1 (kiri) maju...\n");
  setMotors(150, 0);  delay(1500);
  reply("motor 2 (kanan) maju...\n");
  setMotors(0, 150);  delay(1500);
  reply("dua-duanya mundur...\n");
  setMotors(-150, -150); delay(1500);
  setMotors(0, 0);
  reply("Selesai. Kalau ada yang arahnya salah, ubah MOTOR_L_DIR / MOTOR_R_DIR.\n");
}

// ================== LANGKAH KONTROL (dipanggil tepat tiap 5 ms oleh task) ==================
void controlStep() {
  static uint32_t lastUs = 0;
  static uint8_t imuFail = 0;
  uint32_t nowUs = micros();
  float dt = (nowUs - lastUs) * 1e-6f;
  lastUs = nowUs;
  if (dt < 0.001f || dt > 0.02f) dt = DT;          // pakai dt ASLI
  dtNow = dt * 1000.0f;

  // Pengaman joystick web
  if (driveFromWeb && millis() - lastDriveMs > 500) {
    driveFwd = 0; driveTurn = 0; driveFromWeb = false;
  }

  // 1. Baca sensor & hitung sudut (complementary filter)
  float accAngle = angle, rate = 0;
  if (!getAngleData(accAngle, rate)) {              // pengaman I2C
    if (++imuFail >= 3) { fallen = true; output = 0; setMotors(0, 0); }
    return;
  }
  imuFail = 0;
  accAngleNow = accAngle;
  gyroRate = rate - gyroOffset;
  angle = ALPHA * (angle + gyroRate * dt) + (1.0f - ALPHA) * accAngle;

  // 2. Cek robot jatuh / berdiri lagi
  float balErr = angle - setpoint;
  if (fabs(balErr) > FALL_ANGLE) {
    fallen = true;
  } else if (fallen && fabs(balErr) < RESTART_ANGLE) {
    fallen = false; integral = 0; leanCur = 0; velFilt = 0; trim = 0;
  }

  // 3. Encoder & target sudut
  noInterrupts();
  long dL = encL * ENC_L_DIR, dR = encR * ENC_R_DIR;
  encL = 0; encR = 0;
  interrupts();
  velFilt = velFilt * 0.85f + ((dL + dR) * 0.5f) * 0.15f;
  encTotL += dL; encTotR += dR;
  rpmL = rpmL * 0.85f + (dL / ENC_CPR / dt * 60.0f) * 0.15f;
  rpmR = rpmR * 0.85f + (dR / ENC_CPR / dt * 60.0f) * 0.15f;

  float leanTarget = driveFwd * maxLean * speedPct / 100.0f;
  float step = LEAN_SLEW * dt;
  if (leanCur < leanTarget) leanCur = min(leanCur + step, leanTarget);
  else                      leanCur = max(leanCur - step, leanTarget);

  if (!fallen && motorsEnabled && driveFwd == 0 && driveTurn == 0) {
    if (output > 10)       trim -= TRIM_RATE * dt;
    else if (output < -10) trim += TRIM_RATE * dt;
    trim = constrain(trim, -3.0f, 3.0f);
  }
  float brake = (!fallen && motorsEnabled && driveFwd == 0) ? velFilt * kSpeed : 0;
  brake = constrain(brake, -4.0f, 4.0f);
  brakeNow = brake;
  targetAngle = setpoint + leanCur + trim - brake;

  // 4. PID (output positif = roda maju)
  if (!fallen && motorsEnabled) {
    float err = angle - targetAngle;
    integral = constrain(integral + err * dt, -I_LIMIT, I_LIMIT);
    pTerm = Kp * err;
    iTerm = Ki * integral;
    dTerm = Kd * gyroRate;
    output = constrain(pTerm + iTerm + dTerm, -PWM_MAX, PWM_MAX);
    float turn = driveTurn * TURN_SIGN * maxTurn * speedPct / 100.0f;
    setMotors((int)(output + turn), (int)(output - turn));
  } else {
    output = 0; integral = 0; leanCur = 0; velFilt = 0;
    pTerm = iTerm = dTerm = 0;
    setMotors(0, 0);
  }
}

void controlTask(void *) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&last, pdMS_TO_TICKS(5));      // tepat 200 Hz
    if (xSemaphoreTake(mtx, 0)) { controlStep(); xSemaphoreGive(mtx); }
  }
}

// ---------- Perintah ----------
void printConfig() {
  reply("Kp=%.2f Ki=%.2f Kd=%.2f sp=%.2f kSpeed=%.3f lean=%.1f turn=%.0f speed=%d%% sumbu=%s tanda=%+.0f\n",
        Kp, Ki, Kd, setpoint, kSpeed, maxLean, maxTurn, speedPct,
        USE_AXIS_X ? "ACCy/GYROx" : "ACCx/GYROy", ANGLE_SIGN);
}

// Huruf kemudi satu karakter. (w, x, v sudah DIHAPUS dari sini = perbaikan bug)
bool handleDriveChar(char c) {
  switch (c) {
    case 'F': driveFwd =  1; driveTurn =  0; return true;
    case 'B': driveFwd = -1; driveTurn =  0; return true;
    case 'L': driveFwd =  0; driveTurn = -1; return true;
    case 'R': driveFwd =  0; driveTurn =  1; return true;
    case 'G': driveFwd =  1; driveTurn = -1; return true;
    case 'I': driveFwd =  1; driveTurn =  1; return true;
    case 'H': driveFwd = -1; driveTurn = -1; return true;
    case 'J': driveFwd = -1; driveTurn =  1; return true;
    case 'S':
    case 'D': driveFwd = 0;  driveTurn =  0; return true;
    case 'q': speedPct = 100; return true;
    case 'W': case 'U': case 'u':
    case 'V': case 'X': return true;
    default:
      if (c >= '0' && c <= '9') { speedPct = (c - '0') * 10; return true; }
      return false;
  }
}

void handleCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;
  char c = cmd.charAt(0);
  float val = cmd.substring(1).toFloat();

  switch (c) {
    case 'p': Kp = val; break;
    case 'i': Ki = val; integral = 0; break;
    case 'd': Kd = val; break;
    case 's': setpoint = val; break;
    case 'a': maxLean = val; break;
    case 't': maxTurn = val; break;
    case 'e':
      motorsEnabled = !motorsEnabled;
      setMotors(0, 0);
      reply(motorsEnabled ? "Motor ON\n" : "Motor OFF\n");
      return;
    case 'm': {
      LOCK();
      bool prev = motorsEnabled;
      motorsEnabled = false;
      motorTest();
      motorsEnabled = prev;
      UNLOCK();
      return;
    }
    case 'l':
      logEnabled = !logEnabled;
      reply(logEnabled ? "Log IMU ON\n" : "Log IMU OFF\n");
      return;
    case 'r':
      rawLog = !rawLog;
      reply(rawLog ? "Format Serial Plotter ON\n" : "Format teks lengkap ON\n");
      return;
    case 'f':
      logMs = constrain((int)val, 20, 5000);
      reply("Interval log = %u ms\n", logMs);
      return;
    case 'c': break;
    case 'g': {
      LOCK();
      bool prev = motorsEnabled; motorsEnabled = false; setMotors(0, 0);
      calibrateGyro();
      motorsEnabled = prev;
      UNLOCK();
      return;
    }
    case 'z': LOCK(); ukurSetpoint(); UNLOCK(); return;
    case 'k': kSpeed = val; break;
    case 'v': speedPct = constrain((int)val, 0, 100); break;
    case 'x':
      USE_AXIS_X = !USE_AXIS_X; trim = 0; integral = 0;
      reply("Sumbu sudut = %s (kalibrasi gyro: g, ukur titik seimbang: z, lalu simpan: w)\n",
            USE_AXIS_X ? "ACC y + GYRO x" : "ACC x + GYRO y"); return;
    case 'n':
      ANGLE_SIGN = -ANGLE_SIGN; trim = 0; integral = 0;
      reply("Tanda sudut = %+.0f (kalibrasi gyro: g, ukur titik seimbang: z, lalu simpan: w)\n", ANGLE_SIGN); return;
    case 'w': saveParams(); reply("TERSIMPAN permanen\n"); break;
    default:
      reply("Perintah tidak dikenal. Pakai: p i d s k a t v e m l r c g z w x n\n");
      return;
  }
  printConfig();
}

void processChar(char c, String &buf) {
  if (c == '\n' || c == '\r') {
    if (buf.length()) handleCommand(buf);
    buf = "";
    return;
  }
  if (buf.length() == 0) {
    if (handleDriveChar(c)) return;
    if (c == 0 || !strchr("pidsatemlrckgzvwfxn", c)) return;
  }
  if (buf.length() < 24) buf += c;
}

void readInputs() {
  while (Serial.available()) processChar((char)Serial.read(), serialBuf);
}

// ---------- WebSocket ----------
void wsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t len) {
  if (type == WStype_CONNECTED) {
    Serial.printf("[WEB] klien %u terhubung\n", num);
  } else if (type == WStype_DISCONNECTED) {
    driveFwd = 0; driveTurn = 0;
    Serial.printf("[WEB] klien %u terputus -> robot berhenti bergerak\n", num);
  } else if (type == WStype_TEXT) {
    String msg;
    for (size_t i = 0; i < len; i++) msg += (char)payload[i];
    msg.trim();
    if (msg.length() == 0) return;
    if (msg.charAt(0) == 'J' && msg.length() > 2) {
      int sp = msg.indexOf(' ', 2);
      if (sp < 0) return;
      driveFwd  = constrain(msg.substring(2, sp).toFloat(), -1.0f, 1.0f);
      driveTurn = constrain(msg.substring(sp + 1).toFloat(), -1.0f, 1.0f);
      lastDriveMs = millis(); driveFromWeb = true;
    } else if (msg.length() == 1 && handleDriveChar(msg.charAt(0))) {
      // huruf kemudi tunggal
    } else {
      handleCommand(msg);
    }
  }
}

void sendTelemetry() {
  char b[1000];
  const char *st = fallen ? "JATUH" : (motorsEnabled ? "AKTIF" : "OFF");
  snprintf(b, sizeof(b),
    "{\"a\":%.2f,\"t\":%.2f,\"o\":%.1f,\"st\":\"%s\",\"en\":%d,\"kp\":%.2f,\"ki\":%.2f,\"kd\":%.3f,\"sp\":%.2f,\"lean\":%.1f,\"turn\":%.0f,\"spd\":%d,"
    "\"ax\":%.3f,\"ay\":%.3f,\"az\":%.3f,\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f,\"acc\":%.2f,\"gr\":%.2f,"
    "\"P\":%.1f,\"I\":%.1f,\"D\":%.1f,\"pl\":%d,\"pr\":%d,\"d1\":%d,\"d2\":%d,\"d3\":%d,\"d4\":%d,"
    "\"el\":%ld,\"er\":%ld,\"rl\":%.1f,\"rr\":%.1f,\"vf\":%.2f,\"tr\":%.2f,\"br\":%.2f,\"lc\":%.2f,\"ks\":%.3f,\"dt\":%.2f}",
    angle, targetAngle, output, st, motorsEnabled ? 1 : 0, Kp, Ki, Kd, setpoint, maxLean, maxTurn, speedPct,
    rawAx, rawAy, rawAz, rawGx, rawGy, rawGz, accAngleNow, gyroRate,
    pTerm, iTerm, dTerm, pwmL, pwmR, dutyPin[0], dutyPin[1], dutyPin[2], dutyPin[3],
    encTotL, encTotR, rpmL, rpmR, velFilt, trim, brakeNow, leanCur, kSpeed, dtNow);
  ws.broadcastTXT(b);
}

// ================== SETUP ==================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== Self Balancing Robot (Web + Encoder) VERSI PERBAIKAN ===");
  mtx = xSemaphoreCreateMutex();
  loadParams();

  setupMotors();
  setMotors(0, 0);

  pinMode(ENC_L1, INPUT_PULLUP); pinMode(ENC_L2, INPUT_PULLUP);
  pinMode(ENC_R1, INPUT_PULLUP); pinMode(ENC_R2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_L1), isrL, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_R1), isrR, RISING);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  setupMPU();
  calibrateGyro();

  float accAngle = 0, rate = 0;
  getAngleData(accAngle, rate);
  angle = accAngle;

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_SSID, WIFI_PASS);
  server.on("/", []() { server.send(200, "text/html", INDEX_HTML); });
  server.begin();
  ws.begin();
  ws.onEvent(wsEvent);
  Serial.printf("WiFi \"%s\" (sandi %s) -> buka http://%s\n", WIFI_SSID, WIFI_PASS, WiFi.softAPIP().toString().c_str());

  printConfig();

  // Task kontrol dijalankan PALING AKHIR, prioritas lebih tinggi dari loop()
  xTaskCreatePinnedToCore(controlTask, "ctrl", 8192, NULL, 5, NULL, 1);
}

// ================== LOOP (hanya web, serial, telemetri) ==================
void loop() {
  readInputs();
  server.handleClient();
  ws.loop();

  static uint32_t lastTele = 0;
  if (millis() - lastTele >= 100) { lastTele = millis(); sendTelemetry(); }

  if (logEnabled && millis() - lastPrint >= logMs) {
    lastPrint = millis();
    const char *state = fallen ? "JATUH" : (motorsEnabled ? "AKTIF" : "OFF");
    if (rawLog) {
      Serial.printf("sudut:%.2f,target:%.2f,accSudut:%.2f,gyro:%.1f,out:%.1f,rpmKiri:%.1f,rpmKanan:%.1f,pwmKiri:%d,pwmKanan:%d\n",
                    angle, targetAngle, accAngleNow, gyroRate, output, rpmL, rpmR, pwmL, pwmR);
    } else {
      Serial.printf("ACC[g] x=%+.3f y=%+.3f z=%+.3f | GYRO[dps] x=%+7.2f y=%+7.2f z=%+7.2f | "
                    "accSudut=%+6.2f gyroRate=%+7.2f SUDUT=%+6.2f target=%+5.2f | "
                    "trim=%+5.2f rem=%+5.2f | P=%+7.1f I=%+6.1f D=%+7.1f OUT=%+6.1f | "
                    "ENC kiri=%ld (%+6.1f rpm) kanan=%ld (%+6.1f rpm) VEL=%+5.2f | PWM kiri=%+4d kanan=%+4d "
                    "(IN1=%3d IN2=%3d IN3=%3d IN4=%3d) | dt=%.2fms | %s\n",
                    rawAx, rawAy, rawAz, rawGx, rawGy, rawGz,
                    accAngleNow, gyroRate, angle, targetAngle,
                    trim, brakeNow, pTerm, iTerm, dTerm, output,
                    encTotL, rpmL, encTotR, rpmR, velFilt, pwmL, pwmR,
                    dutyPin[0], dutyPin[1], dutyPin[2], dutyPin[3], dtNow, state);
    }
  }
  delay(1);
}