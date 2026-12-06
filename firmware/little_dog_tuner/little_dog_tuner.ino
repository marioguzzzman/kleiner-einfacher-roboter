/*
 * LITTLE DOG TUNER: live gait control from your phone over WiFi
 * =============================================================
 * Same robot behavior as little_dog_walk (crawl / trot, obstacle-stop, modem
 * voice), but every setting can be changed live from a web page.
 *
 *   1. Upload, open the Serial Monitor (115200) to see it start.
 *   2. On your phone, join the WiFi network  "LittleDog"  (password: littledog).
 *   3. Open  http://192.168.4.1  in the browser.
 *
 * The robot boots standing still. Press WALK on the page to start.
 * SAVE stores the current settings in the ESP32's flash (kept after restart),
 * RESET goes back to the defaults below.
 *
 * Pins (ESP32-C3 SuperMini, v4a board):
 *   GPIO0 TRIG   GPIO6 SDA   GPIO3 BCLK
 *   GPIO1 ECHO   GPIO7 SCL   GPIO4 LRC
 *                            GPIO5 DIN
 *   PCA9685 OE : unconnected (onboard pulldown enables outputs)
 * Servos: 4x SG90 180 deg (DIYMall 9g).
 */

#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "driver/i2s.h"

// ---------- WiFi ----------
const char* AP_SSID = "LittleDog";
const char* AP_PASS = "littledog";      // at least 8 characters

// ---------- pins ----------
#define PIN_TRIG 0
#define PIN_ECHO 1
#define PIN_SDA  6
#define PIN_SCL  7
#define I2S_BCLK 3
#define I2S_LRC  4
#define I2S_DIN  5

// ---------- servos ----------
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);
#define SERVO_FREQ 50
#define CENTER  307
#define STOP_CM 10          // obstacle threshold (cm)

// Safety limits for the sliders (PWM ticks; 1 tick ~ 4.9 us, ~0.9 deg on an SG90)
#define SWING_MAX 100
#define TRIM_MAX   40

// ---------- leg map (measured 2026-12-06 with diagnostics/leg_map) ----------
const int LEG_BL = 0;
const int LEG_BR = 1;
const int LEG_FL = 2;
const int LEG_FR = 3;
const int LEG_DIR[4] = { -1, +1, -1, +1 };   // ch0 BL, ch1 BR, ch2 FL, ch3 FR

// ---------- live settings (changed from the page, saved to flash) ----------
struct Settings {
  int  swing;       // leg travel each side of center (ticks)
  int  legStepMs;   // crawl: time for one leg to swing forward
  int  pushMs;      // crawl: duration of the slow all-legs push back
  int  trotMs;      // trot: time per half-step
  int  trim[4];     // per-channel center correction (ticks)
  bool crawl;       // true = crawl, false = trot
  bool obstacle;    // obstacle-stop on/off
  bool voice;       // modem voice on stop on/off
  int  volume;      // 0..100
};
const Settings DEFAULTS = { 60, 180, 900, 350, {0, 0, 0, 0}, true, true, true, 100 };
Settings S = DEFAULTS;
#define SETTINGS_VERSION 1

// ---------- audio ----------
#define SAMPLE_RATE 16000
#define I2S_PORT I2S_NUM_0
float g_volume = 1.0f;      // master software volume (0..1)

// =====================================================
//  AUDIO ENGINE
// =====================================================
static inline void writeSample(int16_t s) {
  int32_t v = (int32_t)(s * g_volume);
  if (v > 32767) v = 32767; else if (v < -32767) v = -32767;
  int16_t o = (int16_t)v;
  size_t bw;
  i2s_write(I2S_PORT, &o, sizeof(o), &bw, pdMS_TO_TICKS(50));  // finite: never hang
}

void silence(int ms) {
  int n = SAMPLE_RATE * ms / 1000;
  for (int i = 0; i < n; i++) writeSample(0);
}

void toneMix(float f1, float f2, int ms, int a1, int a2) {
  int n = SAMPLE_RATE * ms / 1000;
  float p1 = 0, p2 = 0;
  float i1 = 2.0f * PI * f1 / SAMPLE_RATE, i2 = 2.0f * PI * f2 / SAMPLE_RATE;
  for (int i = 0; i < n; i++) {
    int32_t s = (int32_t)(a1 * sinf(p1)) + (int32_t)(a2 * sinf(p2));
    if (s > 32767) s = 32767; else if (s < -32767) s = -32767;
    p1 += i1; if (p1 > TWO_PI) p1 -= TWO_PI;
    p2 += i2; if (p2 > TWO_PI) p2 -= TWO_PI;
    writeSample((int16_t)s);
  }
}
void tone1(float f, int ms, int a) { toneMix(f, 0, ms, a, 0); }

void sweepTone(float f0, float f1, int ms, int a) {
  int n = SAMPLE_RATE * ms / 1000;
  float ph = 0;
  for (int i = 0; i < n; i++) {
    float f = f0 + (f1 - f0) * ((float)i / n);
    ph += 2.0f * PI * f / SAMPLE_RATE; if (ph > TWO_PI) ph -= TWO_PI;
    writeSample((int16_t)(a * sinf(ph)));
  }
}
void noiseBurst(int ms, int a) {
  int n = SAMPLE_RATE * ms / 1000;
  for (int i = 0; i < n; i++) writeSample((int16_t)random(-a, a));
}

// The authentic dial-up handshake (~5 s): dial tone -> dialing ->
// answer tone -> probing tones -> long warble -> scrambled data -> connect.
void modemHandshake() {
  // 1) dial tone
  toneMix(350, 440, 400, 9000, 9000);
  silence(150);

  // 2) DTMF "dialing" — 7 digits
  const float dtmf[7][2] = {
    {697,1336},{770,1477},{852,1209},{941,1336},
    {697,1477},{770,1209},{852,1477}
  };
  for (int d = 0; d < 7; d++) { toneMix(dtmf[d][0], dtmf[d][1], 110, 9000, 9000); silence(55); }
  silence(220);

  // 3) answer tone (~2100 Hz "bong")
  tone1(2100, 480, 15000);
  silence(60);

  // 4) probing tones — the scanning "doo-doo-doo"
  const float probe[7] = {1200, 1800, 1500, 2100, 1650, 2400, 1350};
  for (int i = 0; i < 7; i++) tone1(probe[i], 70, 12000);
  silence(90);

  // 5) the iconic warble — long "reeee-ooo" glides + trilling
  for (int k = 0; k < 3; k++) {
    sweepTone(1500, 2450, 210, 12000);
    sweepTone(2450, 1500, 210, 12000);
  }
  for (int k = 0; k < 6; k++) {
    toneMix(1650, 2250, 55, 8000, 8000);
    toneMix(1850, 2100, 55, 8000, 8000);
  }

  // 6) scrambled data — the loud hiss, building
  noiseBurst(170, 7000);
  for (int k = 0; k < 4; k++) {
    noiseBurst(120, 11000);
    toneMix(1900, 2400, 65, 6000, 6000);
  }
  noiseBurst(210, 12000);

  // 7) carrier connect + settle
  toneMix(1070, 2400, 300, 8000, 8000);
  sweepTone(2400, 1000, 240, 10000);
  silence(40);
}

void setupI2S() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = 0,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  i2s_pin_config_t pins = {
    .bck_io_num = I2S_BCLK, .ws_io_num = I2S_LRC,
    .data_out_num = I2S_DIN, .data_in_num = I2S_PIN_NO_CHANGE
  };
  i2s_driver_install(I2S_PORT, &cfg, 0, NULL);
  i2s_set_pin(I2S_PORT, &pins);
  i2s_zero_dma_buffer(I2S_PORT);
}

// =====================================================
//  DISTANCE
// =====================================================
long pingCM() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(3);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long dur = pulseIn(PIN_ECHO, HIGH, 25000UL);
  if (dur == 0) return -1;
  return dur / 58;
}
long distanceCM() {                 // median of 3 pings
  long v[3]; int m = 0;
  for (int i = 0; i < 3; i++) { long d = pingCM(); if (d > 0) v[m++] = d; delay(6); }
  if (m == 0) return -1;
  for (int i = 1; i < m; i++) { long k=v[i]; int j=i-1; while(j>=0&&v[j]>k){v[j+1]=v[j];j--;} v[j+1]=k; }
  return v[m/2];
}

// =====================================================
//  SERVOS
// =====================================================
int legPos[4] = {0, 0, 0, 0};   // current forward offset of each leg

// forward > 0 swings the leg toward the front, < 0 toward the back, 0 = center
void setLeg(int ch, int forward) {
  legPos[ch] = forward;
  pwm.setPWM(ch, 0, CENTER + S.trim[ch] + LEG_DIR[ch] * forward);
}
void centerAll() { for (int c = 0; c < 4; c++) setLeg(c, 0); }

// =====================================================
//  GAIT STATE MACHINE (non-blocking, so the web page stays responsive)
// =====================================================
const int CRAWL_ORDER[4] = { LEG_BL, LEG_FL, LEG_BR, LEG_FR };

bool walking = false;      // set from the page
bool blocked = false;      // obstacle in front
int  gaitStep = 0;         // crawl: 0..3 = one leg forward, 4 = push; trot: 0/1
bool stepStarted = false;
unsigned long stepT0 = 0;
int  pushFrom[4];

void resetGait() { gaitStep = 0; stepStarted = false; }

void updateGait() {
  unsigned long now = millis();
  if (S.crawl) {
    if (gaitStep < 4) {
      if (!stepStarted) { setLeg(CRAWL_ORDER[gaitStep], S.swing); stepT0 = now; stepStarted = true; }
      if (now - stepT0 >= (unsigned long)S.legStepMs) { gaitStep++; stepStarted = false; }
    } else {
      if (!stepStarted) {
        for (int c = 0; c < 4; c++) pushFrom[c] = legPos[c];
        stepT0 = now; stepStarted = true;
      }
      unsigned long t = now - stepT0;
      if (t > (unsigned long)S.pushMs) t = S.pushMs;
      for (int c = 0; c < 4; c++)
        setLeg(c, pushFrom[c] + (long)(-S.swing - pushFrom[c]) * (long)t / S.pushMs);
      if (t >= (unsigned long)S.pushMs) { gaitStep = 0; stepStarted = false; }
    }
  } else {
    if (!stepStarted) {
      int s = (gaitStep == 0) ? S.swing : -S.swing;
      setLeg(LEG_BL,  s); setLeg(LEG_FR,  s);
      setLeg(LEG_BR, -s); setLeg(LEG_FL, -s);
      stepT0 = now; stepStarted = true;
    }
    if (now - stepT0 >= (unsigned long)S.trotMs) { gaitStep ^= 1; stepStarted = false; }
  }
}

// =====================================================
//  SETTINGS IN FLASH
// =====================================================
Preferences prefs;

void loadSettings() {
  prefs.begin("littledog", true);
  if (prefs.getInt("ver", 0) == SETTINGS_VERSION &&
      prefs.getBytesLength("s") == sizeof(Settings)) {
    prefs.getBytes("s", &S, sizeof(Settings));
    Serial.println("Settings loaded from flash.");
  } else {
    Serial.println("No saved settings, using defaults.");
  }
  prefs.end();
}
void saveSettings() {
  prefs.begin("littledog", false);
  prefs.putInt("ver", SETTINGS_VERSION);
  prefs.putBytes("s", &S, sizeof(Settings));
  prefs.end();
  Serial.println("Settings saved.");
}

// =====================================================
//  WEB PAGE
// =====================================================
const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Little Dog</title>
<style>
 /* Soda Cap palette (lospec.com/palette-list/soda-cap):
    blue #2176cc  coral #ff7d6e  pink #fca6ac  cream #e8e7cb
    plus two mixes of those for readable text and soft cards:
    ink #174f88 (darker blue)  card #f2c7bc (pink + cream) */
 body{font-family:system-ui,sans-serif;margin:0;padding:14px;background:#e8e7cb;color:#174f88;max-width:480px}
 h1{font-size:20px;margin:0 0 4px;color:#2176cc;letter-spacing:.03em}
 .top{display:flex;justify-content:space-between;align-items:baseline}
 #dist{font-size:22px;font-weight:700;color:#2176cc}
 #status{font-size:14px;color:#174f88;margin-bottom:10px}
 button{font-size:17px;font-weight:600;padding:12px 0;border:0;border-radius:10px;background:#fca6ac;color:#174f88;flex:1}
 button.go{background:#2176cc;color:#e8e7cb} button.stop{background:#ff7d6e;color:#174f88}
 button.small{flex:0 0 46px;padding:8px 0;font-size:16px;background:#e8e7cb}
 button:active{filter:brightness(.92)}
 .row{display:flex;gap:8px;margin:8px 0;align-items:center}
 .card{background:#f2c7bc;border-radius:12px;padding:10px 12px;margin:12px 0}
 .card h2{font-size:14px;margin:0 0 6px;color:#2176cc;text-transform:uppercase;letter-spacing:.05em}
 label{flex:0 0 92px;font-size:15px}
 .hint{font-size:12px;color:#174f88;opacity:.8;margin:-4px 0 10px}
 input[type=range]{flex:1;accent-color:#2176cc}
 .val{flex:0 0 44px;text-align:right;font-weight:600;font-variant-numeric:tabular-nums}
 .chk{display:flex;align-items:center;gap:8px;margin:8px 0;font-size:15px}
 .chk input{width:22px;height:22px;accent-color:#2176cc}
 .seg button{background:#e8e7cb} .seg button.on{background:#2176cc;color:#e8e7cb}
 #msg{font-size:13px;color:#174f88;min-height:16px}
</style></head><body>
<div class="top"><h1>LITTLE DOG</h1><div id="dist">--</div></div>
<div id="status">connecting...</div>
<div class="row"><button class="go" onclick="cmd('walk')">WALK</button>
<button class="stop" onclick="cmd('stop')">STOP</button>
<button onclick="cmd('center')">CENTER</button></div>

<div class="card"><h2>Gait</h2>
 <div class="row seg"><button id="g1" onclick="set('crawl',1)">crawl</button>
 <button id="g0" onclick="set('crawl',0)">trot</button></div>
 <div class="hint">Crawl walks forward: each leg swings forward one at a time, then all four push back together.
 Trot swings diagonal legs together (rocks in place).</div>
 <div class="row"><label>Step size</label><input type="range" id="swing" min="10" max="100"><span class="val" id="swing_v"></span></div>
 <div class="hint">How far each leg moves from center. Bigger = longer steps.</div>
 <div id="crawlOnly">
 <div class="row"><label>Single-leg swing pause</label><input type="range" id="legStepMs" min="60" max="1000" step="10"><span class="val" id="legStepMs_v"></span></div>
 <div class="hint">ms between the four single-leg swings. Lower = quicker steps.</div>
 <div class="row"><label>Push back duration</label><input type="range" id="pushMs" min="200" max="3000" step="50"><span class="val" id="pushMs_v"></span></div>
 <div class="hint">ms for all four legs to push back (this moves the body). Lower = faster, but feet may slip.</div>
 </div>
 <div id="trotOnly">
 <div class="row"><label>Trot timing</label><input type="range" id="trotMs" min="100" max="1000" step="10"><span class="val" id="trotMs_v"></span></div>
 <div class="hint">ms between diagonal swings.</div>
 </div>
</div>

<div class="card"><h2>Legs: trim + test</h2>
 <div id="legs"></div>
 <div class="hint" style="margin:4px 0 0">&#9664; back &middot; &#9679; center &middot; &#9654; forward (stops walking)</div>
</div>

<div class="card"><h2>Behavior</h2>
 <div class="chk"><input type="checkbox" id="obstacle"><span>Stop at obstacle (&lt;10 cm)</span></div>
 <div class="chk"><input type="checkbox" id="voice"><span>Modem voice on stop</span></div>
 <div class="row"><label>Volume</label><input type="range" id="volume" min="0" max="100"><span class="val" id="volume_v"></span></div>
</div>

<div class="row"><button onclick="cmd('save')">SAVE</button><button onclick="if(confirm('Back to defaults?'))cmd('reset')">RESET</button></div>
<div id="msg"></div>

<script>
const $=id=>document.getElementById(id);
const LEGS=[["FL",2],["FR",3],["BL",0],["BR",1]];
let dragging=null,lastSend=0,timer=null;
$('legs').innerHTML=LEGS.map(([n,c])=>
 `<div class="row"><label>${n} trim</label><input type="range" id="trim${c}" min="-40" max="40"><span class="val" id="trim${c}_v"></span></div>
  <div class="row" style="justify-content:flex-end;margin-top:-4px">
  <button class="small" onclick="leg(${c},-1)">&#9664;</button><button class="small" onclick="leg(${c},0)">&#9679;</button><button class="small" onclick="leg(${c},1)">&#9654;</button></div>`).join('');
function render(s){
 $('dist').textContent=s.dist<0?'clear':s.dist+' cm';
 $('status').textContent=s.blocked?'stopped: obstacle':(s.walking?'walking':'standing');
 for(const k of ['swing','legStepMs','pushMs','trotMs','volume',...[0,1,2,3].map(i=>'trim'+i)]){
  const v=k.startsWith('trim')?s.trim[+k[4]]:s[k];
  if(dragging!==k)$(k).value=v; $(k+'_v').textContent=v;}
 $('obstacle').checked=s.obstacle; $('voice').checked=s.voice;
 $('g1').className=s.crawl?'on':''; $('g0').className=s.crawl?'':'on';
 $('crawlOnly').style.display=s.crawl?'':'none'; $('trotOnly').style.display=s.crawl?'none':'';
}
async function api(u){
 try{const r=await fetch(u);render(await r.json());}
 catch(e){$('status').textContent='no connection to robot';}
}
function set(k,v){api(`/set?k=${k}&v=${v}`);}
function cmd(c){api('/cmd?c='+c); if(c==='save')flash('saved to robot'); if(c==='reset')flash('defaults restored');}
function leg(c,p){api(`/leg?ch=${c}&pos=${p}`);}
function flash(t){$('msg').textContent=t;setTimeout(()=>$('msg').textContent='',2500);}
document.querySelectorAll('input[type=range]').forEach(el=>{
 el.addEventListener('input',()=>{dragging=el.id;$(el.id+'_v').textContent=el.value;
  const now=Date.now(); if(now-lastSend>150){lastSend=now;set(el.id,el.value);}});
 el.addEventListener('change',()=>{set(el.id,el.value);dragging=null;});
});
['obstacle','voice'].forEach(k=>$(k).addEventListener('change',e=>set(k,e.target.checked?1:0)));
api('/state'); setInterval(()=>api('/state'),1000);
</script></body></html>)HTML";

// =====================================================
//  WEB SERVER
// =====================================================
WebServer server(80);
long lastDist = -1;

String stateJson() {
  String j = "{";
  j += "\"walking\":" + String(walking ? "true" : "false");
  j += ",\"blocked\":" + String(blocked ? "true" : "false");
  j += ",\"dist\":" + String(lastDist);
  j += ",\"swing\":" + String(S.swing);
  j += ",\"legStepMs\":" + String(S.legStepMs);
  j += ",\"pushMs\":" + String(S.pushMs);
  j += ",\"trotMs\":" + String(S.trotMs);
  j += ",\"trim\":[" + String(S.trim[0]) + "," + String(S.trim[1]) + "," +
       String(S.trim[2]) + "," + String(S.trim[3]) + "]";
  j += ",\"crawl\":" + String(S.crawl ? "true" : "false");
  j += ",\"obstacle\":" + String(S.obstacle ? "true" : "false");
  j += ",\"voice\":" + String(S.voice ? "true" : "false");
  j += ",\"volume\":" + String(S.volume);
  j += "}";
  return j;
}
void sendState() { server.send(200, "application/json", stateJson()); }

void applyVolume() { g_volume = S.volume / 100.0f; }

void handleSet() {
  String k = server.arg("k");
  int v = server.arg("v").toInt();
  if      (k == "swing")     S.swing     = constrain(v, 10, SWING_MAX);
  else if (k == "legStepMs") S.legStepMs = constrain(v, 60, 1000);
  else if (k == "pushMs")    S.pushMs    = constrain(v, 200, 3000);
  else if (k == "trotMs")    S.trotMs    = constrain(v, 100, 1000);
  else if (k == "crawl")     { S.crawl = (v != 0); resetGait(); }
  else if (k == "obstacle")  S.obstacle  = (v != 0);
  else if (k == "voice")     S.voice     = (v != 0);
  else if (k == "volume")    { S.volume = constrain(v, 0, 100); applyVolume(); }
  else if (k.startsWith("trim") && k.length() == 5) {
    int ch = k.charAt(4) - '0';
    if (ch >= 0 && ch < 4) {
      S.trim[ch] = constrain(v, -TRIM_MAX, TRIM_MAX);
      setLeg(ch, legPos[ch]);            // show the new trim right away
    }
  }
  sendState();
}

void handleCmd() {
  String c = server.arg("c");
  if      (c == "walk")   { walking = true; resetGait(); }
  else if (c == "stop")   { walking = false; blocked = false; centerAll(); resetGait(); }
  else if (c == "center") { walking = false; blocked = false; centerAll(); resetGait(); }
  else if (c == "save")   saveSettings();
  else if (c == "reset")  { S = DEFAULTS; applyVolume(); centerAll(); resetGait(); }
  sendState();
}

void handleLeg() {
  int ch  = server.arg("ch").toInt();
  int pos = server.arg("pos").toInt();
  if (ch >= 0 && ch < 4) {
    walking = false; resetGait();
    setLeg(ch, constrain(pos, -1, 1) * S.swing);
  }
  sendState();
}

// =====================================================
void setup() {
  Serial.begin(115200);
  delay(1200);
  Serial.println("\n=== LITTLE DOG TUNER ===");

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  loadSettings();
  applyVolume();

  Wire.begin(PIN_SDA, PIN_SCL);
  pwm.begin();
  pwm.setPWMFreq(SERVO_FREQ);
  centerAll();

  setupI2S();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  // Many ESP32-C3 SuperMini boards have a weak antenna match: full TX power
  // makes the network unstable or invisible. Lower power fixes it.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  server.on("/",      []() { server.send_P(200, "text/html", PAGE); });
  server.on("/state", sendState);
  server.on("/set",   handleSet);
  server.on("/cmd",   handleCmd);
  server.on("/leg",   handleLeg);
  server.begin();

  Serial.print("WiFi: join \""); Serial.print(AP_SSID);
  Serial.print("\" (password "); Serial.print(AP_PASS);
  Serial.print("), then open http://"); Serial.println(WiFi.softAPIP());
}

unsigned long lastPing = 0;

void loop() {
  server.handleClient();

  // distance every 150 ms (one reading blocks up to ~100 ms)
  if (millis() - lastPing >= 150) {
    lastPing = millis();
    lastDist = distanceCM();
  }

  bool obstacleNow = S.obstacle && lastDist > 0 && lastDist <= STOP_CM;

  if (walking && obstacleNow) {
    if (!blocked) {
      blocked = true;
      centerAll();
      resetGait();
      Serial.println("obstacle -> STOP");
      if (S.voice) modemHandshake();   // blocks a few seconds while it plays
    }
    return;
  }
  if (blocked && !obstacleNow) { blocked = false; Serial.println("clear -> resume"); }

  if (walking) updateGait();
}
