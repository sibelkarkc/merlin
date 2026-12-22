#include <WiFi.h>
#include <WebServer.h>
#include "deneyap.h"

// Sağ arka tekerin F'de geri gitmesini düzeltmek için REAR_INVERT = false
const bool FRONT_INVERT = false;
const bool REAR_INVERT  = false;

// Deneyap Kart 1A (ESP32-S3) D* pin eşleşmeleri
const int PIN_D0 = D0;
const int PIN_D1 = D1;
const int PIN_D7 = D7;
const int PIN_D8 = D8;
const int PIN_D9 = D9;

// Ön çift (m1 Sol Ön, m2 Sağ Ön)
int m1_IN1 = PIN_D7;
int m1_IN2 = PIN_D8;
int m2_IN1 = PIN_D7;
int m2_IN2 = PIN_D8;
int pwmPin1 = PIN_D9;

// Arka çift (m3 Sol Arka, m4 Sağ Arka)
int m3_IN1 = PIN_D0;
int m3_IN2 = PIN_D1;
int m4_IN1 = PIN_D0;
int m4_IN2 = PIN_D1;
int pwmPin2 = PIN_D9;

const int STBY_PIN = -1;
const int pwmFreq = 5000;
const int pwmResolution = 8;

const char* apSsid = "ATOM2";
const char* apPass = "12345678";

WebServer server(80);
int baseSpeed = 160;

void setPWM(int dutyCycle) {
  dutyCycle = constrain(dutyCycle, 0, 255);
  ledcWrite(pwmPin1, dutyCycle);
  if (pwmPin2 != pwmPin1) ledcWrite(pwmPin2, dutyCycle);
}

void writePair(int in1, int in2, int val, bool invert) {
  if (invert) val = -val;
  if (val > 0) {
    digitalWrite(in1, LOW);  digitalWrite(in2, HIGH);
  } else if (val < 0) {
    digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  } else {
    digitalWrite(in1, LOW);  digitalWrite(in2, LOW);
  }
}

void applyDrive(int frontVal, int rearVal) {
  writePair(m1_IN1, m1_IN2, frontVal, FRONT_INVERT);
  writePair(m2_IN1, m2_IN2, frontVal, FRONT_INVERT);
  writePair(m3_IN1, m3_IN2, rearVal,  REAR_INVERT);
  writePair(m4_IN1, m4_IN2, rearVal,  REAR_INVERT);

  int duty = max(abs(frontVal), abs(rearVal));
  setPWM(constrain(duty, 0, 255));
}

void stopMotors() {
  applyDrive(0, 0);
}

void handleCommand(const String& cmd) {
  int s = baseSpeed;
  Serial.print("Komut: ");
  Serial.println(cmd);

  if (cmd == "F")      applyDrive( s,  s);   // Ön
  else if (cmd == "B") applyDrive(-s, -s);   // Arka
  else if (cmd == "L") applyDrive( s, -s);   // Sol
  else if (cmd == "R") applyDrive(-s,  s);   // Sağ
  else                 stopMotors();
}

const char PAGE_HTML[] PROGMEM = R"ATOM_HTML(
<!doctype html>
<html lang="tr">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
  <title>ATOM2 Yön Testi</title>
  <style>
    * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; user-select: none; }
    body {
      margin: 0; min-height: 100vh; display: flex; align-items: center; justify-content: center;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background: linear-gradient(135deg, #ffe4ec 0%, #ffc2d4 50%, #ff9ebb 100%);
      color: #6b1d3d; padding: 18px;
    }
    .panel {
      width: 100%; max-width: 340px; background: rgba(255, 255, 255, 0.78);
      backdrop-filter: blur(12px); border-radius: 30px; padding: 24px 18px;
      text-align: center; border: 1px solid rgba(255, 255, 255, 0.85);
      box-shadow: 0 18px 40px rgba(190, 50, 100, 0.2);
    }
    h1 { margin: 0 0 8px 0; font-size: 22px; color: #b5175c; }
    .status {
      display: inline-block; margin-bottom: 18px; padding: 6px 14px;
      border-radius: 999px; background: #ffe0ea; font-size: 13px; font-weight: 600;
    }
    .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 12px; align-items: center; }
    .btn {
      height: 76px; border: none; border-radius: 22px;
      background: linear-gradient(145deg, #ffffff, #ffd6e5); color: #b5175c;
      font-size: 16px; font-weight: 700; touch-action: none;
      box-shadow: 0 8px 16px rgba(181, 23, 92, 0.16);
    }
    .btn.active { transform: scale(0.94); background: linear-gradient(145deg, #ff5d9e, #e0317c); color: #fff; }
    .empty { height: 76px; }
    .speed-box { margin-top: 20px; text-align: left; font-size: 13px; font-weight: 600; }
    input[type="range"] { width: 100%; accent-color: #e0317c; margin-top: 6px; }
  </style>
</head>
<body>
  <div class="panel">
    <h1>ATOM2 YÖN TEST</h1>
    <div id="status" class="status">Durum • Duruyor</div>
    <div class="grid">
      <div class="empty"></div>
      <button class="btn" data-cmd="F" data-label="Ön">▲ ÖN</button>
      <div class="empty"></div>
      <button class="btn" data-cmd="L" data-label="Sol">◀ SOL</button>
      <div class="empty"></div>
      <button class="btn" data-cmd="R" data-label="Sağ">▶ SAĞ</button>
      <div class="empty"></div>
      <button class="btn" data-cmd="B" data-label="Arka">▼ ARKA</button>
      <div class="empty"></div>
    </div>
    <div class="speed-box">
      Hız (PWM): <span id="speedVal">160</span> / 255
      <input id="speedSlider" type="range" min="70" max="255" value="160">
    </div>
  </div>
  <script>
    const statusEl = document.getElementById('status');
    const slider = document.getElementById('speedSlider');
    const speedVal = document.getElementById('speedVal');
    let activeCmd = 'S';
    function sendCmd(cmd, label) {
      if (cmd !== 'S' && activeCmd === cmd) return;
      activeCmd = cmd;
      statusEl.textContent = 'Durum • ' + (label || 'Duruyor');
      fetch('/cmd?c=' + encodeURIComponent(cmd)).catch(() => {});
    }
    slider.addEventListener('input', () => {
      speedVal.textContent = slider.value;
      fetch('/speed?v=' + encodeURIComponent(slider.value)).catch(() => {});
    });
    document.querySelectorAll('.btn').forEach(btn => {
      const cmd = btn.dataset.cmd, label = btn.dataset.label;
      const start = (e) => { e.preventDefault(); btn.classList.add('active'); sendCmd(cmd, label); };
      const stop  = (e) => { e.preventDefault(); btn.classList.remove('active'); sendCmd('S', 'Duruyor'); };
      btn.addEventListener('pointerdown', start);
      btn.addEventListener('pointerup', stop);
      btn.addEventListener('pointerleave', stop);
      btn.addEventListener('pointercancel', stop);
      btn.addEventListener('contextmenu', e => e.preventDefault());
    });
    window.addEventListener('blur', () => sendCmd('S', 'Duruyor'));
  </script>
</body>
</html>
)ATOM_HTML";

void setup() {
  Serial.begin(115200);
  if (STBY_PIN >= 0) { pinMode(STBY_PIN, OUTPUT); digitalWrite(STBY_PIN, HIGH); }
  pinMode(m1_IN1, OUTPUT); pinMode(m1_IN2, OUTPUT);
  pinMode(m2_IN1, OUTPUT); pinMode(m2_IN2, OUTPUT);
  pinMode(m3_IN1, OUTPUT); pinMode(m3_IN2, OUTPUT);
  pinMode(m4_IN1, OUTPUT); pinMode(m4_IN2, OUTPUT);
  ledcAttach(pwmPin1, pwmFreq, pwmResolution);
  if (pwmPin2 != pwmPin1) ledcAttach(pwmPin2, pwmFreq, pwmResolution);
  stopMotors();

  WiFi.softAP(apSsid, apPass);
  Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());

  server.on("/", []() { server.send_P(200, "text/html", PAGE_HTML); });
  server.on("/cmd", []() {
    if (server.hasArg("c")) handleCommand(server.arg("c"));
    server.send(200, "text/plain", "OK");
  });
  server.on("/speed", []() {
    if (server.hasArg("v")) baseSpeed = constrain(server.arg("v").toInt(), 0, 255);
    server.send(200, "text/plain", "OK");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.length() > 0) handleCommand(s);
  }
}
