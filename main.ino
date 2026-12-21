#include <WiFi.h>
#include <WebServer.h>
#include "deneyap.h"

// Notlarındaki D* etiketlerinin Deneyap Kart 1A (ESP32-S3) GPIO karşılıkları
const int PIN_D0 = D0;
const int PIN_D1 = D1;
const int PIN_D7 = D7;
const int PIN_D8 = D8;
const int PIN_D9 = D9;

// 1. TB6612FNG (Ön motorlar)
int m1_IN1 = PIN_D7;
int m1_IN2 = PIN_D8;
int m2_IN1 = PIN_D7;
int m2_IN2 = PIN_D8;
int pwmPin1 = PIN_D9;

// 2. TB6612FNG (Arka motorlar)
int m3_IN1 = PIN_D1;
int m3_IN2 = PIN_D0;
int m4_IN1 = PIN_D1;
int m4_IN2 = PIN_D0;
int pwmPin2 = PIN_D9;

const int STBY_PIN = -1; // Donanımda beslemeye bağlıysa -1

// ESP32 v3 ledc ayarları
const int pwmFreq = 5000;
const int pwmResolution = 8;

const char* apSsid = "ATOM2";
const char* apPass = "12345678";

WebServer server(80);

void setPWM(int dutyCycle) {
  dutyCycle = constrain(dutyCycle, 0, 255);
  ledcWrite(pwmPin1, dutyCycle);
  if (pwmPin2 != pwmPin1) {
    ledcWrite(pwmPin2, dutyCycle);
  }
}

void forward() {
  digitalWrite(m1_IN1, LOW);  digitalWrite(m1_IN2, HIGH);
  digitalWrite(m2_IN1, LOW);  digitalWrite(m2_IN2, HIGH);
  digitalWrite(m3_IN1, LOW);  digitalWrite(m3_IN2, HIGH);
  digitalWrite(m4_IN1, LOW);  digitalWrite(m4_IN2, HIGH);
  setPWM(255);
}

void backward() {
  digitalWrite(m1_IN1, HIGH); digitalWrite(m1_IN2, LOW);
  digitalWrite(m2_IN1, HIGH); digitalWrite(m2_IN2, LOW);
  digitalWrite(m3_IN1, HIGH); digitalWrite(m3_IN2, LOW);
  digitalWrite(m4_IN1, HIGH); digitalWrite(m4_IN2, LOW);
  setPWM(155);
}

void right() {
  digitalWrite(m1_IN1, HIGH); digitalWrite(m1_IN2, LOW);
  digitalWrite(m2_IN1, LOW);  digitalWrite(m2_IN2, HIGH);
  digitalWrite(m3_IN1, LOW);  digitalWrite(m3_IN2, HIGH);
  digitalWrite(m4_IN1, HIGH); digitalWrite(m4_IN2, LOW);
  setPWM(155);
}

void left() {
  digitalWrite(m1_IN1, LOW);  digitalWrite(m1_IN2, HIGH);
  digitalWrite(m2_IN1, HIGH); digitalWrite(m2_IN2, LOW);
  digitalWrite(m3_IN1, HIGH); digitalWrite(m3_IN2, LOW);
  digitalWrite(m4_IN1, LOW);  digitalWrite(m4_IN2, HIGH);
  setPWM(155);
}

void stopMotors() {
  digitalWrite(m1_IN1, LOW); digitalWrite(m1_IN2, LOW);
  digitalWrite(m2_IN1, LOW); digitalWrite(m2_IN2, LOW);
  digitalWrite(m3_IN1, LOW); digitalWrite(m3_IN2, LOW);
  digitalWrite(m4_IN1, LOW); digitalWrite(m4_IN2, LOW);
  setPWM(0);
}

void handleCommand(char command) {
  Serial.print("Gelen komut: ");
  Serial.println(command);

  switch (command) {
    case 'F': forward();    break;
    case 'B': backward();   break;
    case 'L': left();       break;
    case 'R': right();      break;
    case 'S': stopMotors(); break;
    default:  stopMotors(); break;
  }
}

const char PAGE_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="tr">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
  <title>ATOM2 Kontrol</title>
  <style>
    * {
      box-sizing: border-box;
      -webkit-tap-highlight-color: transparent;
      user-select: none;
      -webkit-user-select: none;
    }
    body {
      margin: 0;
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background: linear-gradient(135deg, #ffe4ec 0%, #ffc2d4 50%, #ff9ebb 100%);
      color: #6b1d3d;
      padding: 20px;
    }
    .panel {
      width: 100%;
      max-width: 340px;
      background: rgba(255, 255, 255, 0.72);
      backdrop-filter: blur(12px);
      -webkit-backdrop-filter: blur(12px);
      border-radius: 32px;
      padding: 28px 20px;
      box-shadow: 0 18px 40px rgba(190, 50, 100, 0.18),
                  inset 0 1px 0 rgba(255, 255, 255, 0.9);
      text-align: center;
      border: 1px solid rgba(255, 255, 255, 0.8);
    }
    h1 {
      margin: 0 0 8px 0;
      font-size: 26px;
      letter-spacing: 2px;
      color: #b5175c;
    }
    .status {
      display: inline-block;
      margin-bottom: 24px;
      padding: 6px 16px;
      border-radius: 999px;
      background: #ffe0ea;
      color: #9e1b54;
      font-size: 13px;
      font-weight: 600;
      box-shadow: inset 0 1px 3px rgba(181, 23, 92, 0.12);
    }
    .pad {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 14px;
      justify-items: center;
      align-items: center;
    }
    .btn {
      width: 84px;
      height: 84px;
      border: none;
      border-radius: 26px;
      background: linear-gradient(145deg, #ffffff, #ffd6e5);
      color: #b5175c;
      font-size: 28px;
      font-weight: 700;
      box-shadow: 0 8px 18px rgba(181, 23, 92, 0.18),
                  inset 0 1px 0 rgba(255, 255, 255, 0.9);
      cursor: pointer;
      touch-action: none;
      transition: transform 0.08s ease, box-shadow 0.08s ease, background 0.08s ease;
    }
    .btn:active, .btn.active {
      transform: scale(0.92);
      background: linear-gradient(145deg, #ff5d9e, #e0317c);
      color: #ffffff;
      box-shadow: 0 4px 10px rgba(181, 23, 92, 0.35);
    }
    .btn-stop {
      font-size: 16px;
      letter-spacing: 1px;
      background: linear-gradient(145deg, #ff85b3, #e6397b);
      color: #ffffff;
    }
    .hint {
      margin-top: 22px;
      font-size: 12px;
      color: #9e4b6c;
      opacity: 0.9;
    }
  </style>
</head>
<body>
  <div class="panel">
    <h1>ATOM2</h1>
    <div id="status" class="status">Hazır • Duruyor</div>

    <div class="pad">
      <div></div>
      <button class="btn" data-cmd="F" data-label="İleri">▲</button>
      <div></div>

      <button class="btn" data-cmd="L" data-label="Sol">◀</button>
      <button class="btn btn-stop" data-cmd="S" data-label="Duruyor">DUR</button>
      <button class="btn" data-cmd="R" data-label="Sağ">▶</button>

      <div></div>
      <button class="btn" data-cmd="B" data-label="Geri">▼</button>
      <div></div>
    </div>

    <div class="hint">Hareket için butona basılı tut, bırakınca durur ✨</div>
  </div>

  <script>
    const statusEl = document.getElementById('status');
    let currentCmd = 'S';

    function sendCmd(c, label) {
      if (currentCmd === c && c !== 'S') return;
      currentCmd = c;
      statusEl.textContent = label ? ('Durum • ' + label) : 'Hazır • Duruyor';
      fetch('/cmd?c=' + c).catch(() => {});
    }

    document.querySelectorAll('.btn').forEach(btn => {
      const cmd = btn.dataset.cmd;
      const label = btn.dataset.label;

      const start = (e) => {
        e.preventDefault();
        btn.classList.add('active');
        sendCmd(cmd, label);
      };

      const stop = (e) => {
        e.preventDefault();
        btn.classList.remove('active');
        if (cmd !== 'S') {
          sendCmd('S', 'Duruyor');
        }
      };

      btn.addEventListener('pointerdown', start);
      btn.addEventListener('pointerup', stop);
      btn.addEventListener('pointerleave', stop);
      btn.addEventListener('pointercancel', stop);
      btn.addEventListener('contextmenu', e => e.preventDefault());
    });

    // Sayfadan çıkılırsa güvenlik için durdur
    window.addEventListener('blur', () => sendCmd('S', 'Duruyor'));
  </script>
</body>
</html>
)HTML";

void setup() {
  Serial.begin(115200);

  if (STBY_PIN >= 0) {
    pinMode(STBY_PIN, OUTPUT);
    digitalWrite(STBY_PIN, HIGH);
  }

  pinMode(m1_IN1, OUTPUT); pinMode(m1_IN2, OUTPUT);
  pinMode(m2_IN1, OUTPUT); pinMode(m2_IN2, OUTPUT);
  pinMode(m3_IN1, OUTPUT); pinMode(m3_IN2, OUTPUT);
  pinMode(m4_IN1, OUTPUT); pinMode(m4_IN2, OUTPUT);

  ledcAttach(pwmPin1, pwmFreq, pwmResolution);
  if (pwmPin2 != pwmPin1) {
    ledcAttach(pwmPin2, pwmFreq, pwmResolution);
  }

  stopMotors();
  setPWM(60);

  WiFi.softAP(apSsid, apPass);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", []() { server.send_P(200, "text/html", PAGE_HTML); });
  server.on("/cmd", []() {
    if (server.hasArg("c") && server.arg("c").length() > 0) {
      handleCommand(server.arg("c")[0]);
    }
    server.send(200, "text/plain", "OK");
  });
  server.begin();
}

void loop() {
  server.handleClient();

  if (Serial.available()) {
    handleCommand(Serial.read());
  }
}
