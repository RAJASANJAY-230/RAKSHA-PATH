#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ================= PIN DEFINITIONS =================
#define PIN_OLED_SDA  18   // Updated working OLED SDA pin
#define PIN_OLED_SCL  19   // Updated working OLED SCL pin

#define PIN_RAIN_AO   34   // Rain sensor Analog Output
#define PIN_MMWAVE    27   // mmWave radar Digital OUT pin
#define PIN_RED       25   // Traffic Light Red
#define PIN_YELLOW    33   // Traffic Light Yellow
#define PIN_GREEN     32   // Traffic Light Green

// ================= TUNING THRESHOLDS =================
const int RAIN_LIGHT_THRESHOLD = 3200; // Below this = GO SLOW (Yellow)
const int RAIN_HEAVY_THRESHOLD = 1800; // Below this = FLOOD! (Red)

// ================= OBJECTS & GLOBALS =================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

WebServer server(80);

int rainRaw = 4095;
int rainPercent = 0;
bool humanDetected = false;
int hazardScore = 0;
String statusText = "SAFE NOW";
String subReason  = "CLEAR ROAD";
String signalColor = "GREEN";
int alertLevel = 0; // 0=SAFE NOW, 1=GO SLOW, 2=FLOOD, 3=SOS

unsigned long lastSensorRead = 0;
unsigned long lastOledAnim   = 0;
unsigned long lastBlinkTime  = 0;
bool blinkState = false;
bool oledReady  = false;
int animFrame   = 0;

// ================= LIVE WEB DASHBOARD HTML =================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>MetroShield 2040</title>
  <style>
    body { font-family: Arial, sans-serif; background: #0f172a; color: #f8fafc; margin: 0; padding: 16px; text-align: center; }
    h1 { color: #38bdf8; margin-bottom: 4px; font-size: 24px; }
    .sub { color: #94a3b8; font-size: 13px; margin-bottom: 18px; }
    .banner { padding: 16px; border-radius: 12px; font-size: 22px; font-weight: bold; margin-bottom: 16px; transition: 0.3s; }
    .safe { background: #065f46; border: 2px solid #10b981; }
    .warn { background: #78350f; border: 2px solid #f59e0b; }
    .danger { background: #7f1d1d; border: 2px solid #ef4444; }
    .sos { background: #991b1b; border: 3px solid #fca5a5; animation: pulse 0.7s infinite; }
    @keyframes pulse { 0%{opacity:1;} 50%{opacity:0.5;} 100%{opacity:1;} }
    .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; max-width: 500px; margin: auto; }
    .card { background: #1e293b; padding: 16px; border-radius: 12px; border: 1px solid #334155; }
    .label { font-size: 12px; color: #94a3b8; text-transform: uppercase; }
    .val { font-size: 24px; font-weight: bold; margin-top: 6px; color: #e2e8f0; }
  </style>
</head>
<body>
  <h1>METROSHIELD 2040</h1>
  <div class="sub">Autonomous Underpass Flood & Rescue Guardian</div>
  <div id="banner" class="banner safe">SAFE NOW</div>
  <div class="grid">
    <div class="card"><div class="label">Rain / Flood</div><div id="rain" class="val">0%</div></div>
    <div class="card"><div class="label">mmWave Radar</div><div id="human" class="val">CLEAR</div></div>
    <div class="card"><div class="label">Traffic Signal</div><div id="sig" class="val">GREEN</div></div>
    <div class="card"><div class="label">Hazard Score</div><div id="score" class="val">0%</div></div>
  </div>
  <script>
    setInterval(() => {
      fetch('/data').then(r => r.json()).then(d => {
        document.getElementById('rain').innerText = d.rain + '%';
        document.getElementById('human').innerText = d.human ? 'DETECTED' : 'CLEAR';
        document.getElementById('human').style.color = d.human ? '#f87171' : '#34d399';
        document.getElementById('sig').innerText = d.signal;
        document.getElementById('score').innerText = d.score + '%';
        const b = document.getElementById('banner');
        b.innerText = d.status;
        b.className = 'banner ' + (d.level==0 ? 'safe' : d.level==1 ? 'warn' : d.level==2 ? 'danger' : 'sos');
      });
    }, 500);
  </script>
</body>
</html>
)rawliteral";

// ================= AUTO-DETECT I2C ADDRESS =================
byte detectOLEDAddress() {
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      return addr;
    }
  }
  return 0x3C; // Default fallback
}

// ================= SPLASH ANIMATION =================
void showBootSplash() {
  for (int w = 0; w <= 100; w += 10) {
    display.clearDisplay();
    display.drawRoundRect(2, 2, 124, 60, 6, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(16, 14);
    display.println("METROSHIELD 2040");
    display.setCursor(22, 27);
    display.println("SMART CITY NODE");
    display.drawRoundRect(14, 42, 100, 10, 3, SSD1306_WHITE);
    display.fillRoundRect(16, 44, (w * 96) / 100, 6, 2, SSD1306_WHITE);
    display.display();
    delay(60);
  }
}

// ================= INTERACTIVE OLED RENDERER =================
void drawInteractiveOLED() {
  if (!oledReady) return;

  animFrame = (animFrame + 1) % 24;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // ---- TOP HEADER BAR ----
  display.setTextSize(1);
  display.setCursor(2, 3);
  display.print("METROSHIELD");

  // Live scanning heartbeat dot
  if (animFrame % 4 < 2) {
    display.fillCircle(76, 6, 2, SSD1306_WHITE);
  } else {
    display.drawCircle(76, 6, 2, SSD1306_WHITE);
  }

  // Right side: Rain %
  display.setCursor(86, 3);
  display.printf("R:%3d%%", rainPercent);
  display.drawLine(0, 14, 128, 14, SSD1306_WHITE);

  // ---- MAIN INTERACTIVE BODY ----
  if (alertLevel == 0) {
    // === MODE 0: SAFE NOW ===
    display.invertDisplay(false);
    display.drawRoundRect(0, 17, 128, 47, 5, SSD1306_WHITE);

    // Checkmark badge
    display.fillCircle(15, 32, 8, SSD1306_WHITE);
    display.drawLine(11, 32, 14, 35, SSD1306_BLACK);
    display.drawLine(14, 35, 19, 29, SSD1306_BLACK);

    display.setTextSize(2);
    display.setCursor(28, 24);
    display.print("SAFE NOW");

    // Animated moving road lines
    display.drawLine(4, 48, 124, 48, SSD1306_WHITE);
    int offset = (animFrame * 4) % 20;
    for (int x = -20 + offset; x < 120; x += 20) {
      if (x > 4 && x < 116) {
        display.fillRect(x, 54, 10, 3, SSD1306_WHITE);
      }
    }
  }
  else if (alertLevel == 1) {
    // === MODE 1: GO SLOW ===
    display.invertDisplay(false);
    display.drawRoundRect(0, 17, 128, 47, 5, SSD1306_WHITE);

    // Flashing Warning Triangle
    if (animFrame % 6 < 4) {
      display.fillTriangle(15, 22, 5, 40, 25, 40, SSD1306_WHITE);
      display.drawLine(15, 27, 15, 34, SSD1306_BLACK);
      display.drawPixel(15, 37, SSD1306_BLACK);
    } else {
      display.drawTriangle(15, 22, 5, 40, 25, 40, SSD1306_WHITE);
    }

    display.setTextSize(2);
    display.setCursor(32, 23);
    display.print("GO SLOW");

    display.setTextSize(1);
    display.setCursor(8, 44);
    display.print(subReason);

    // Risk Progress Bar
    display.drawRect(8, 55, 112, 5, SSD1306_WHITE);
    display.fillRect(9, 56, map(hazardScore, 0, 100, 0, 110), 3, SSD1306_WHITE);

    // Animated falling raindrops
    if (rainPercent > 5) {
      int dropY = 19 + ((animFrame * 3) % 24);
      display.fillCircle(121, dropY, 1, SSD1306_WHITE);
      display.fillCircle(116, ((dropY + 10) % 24) + 19, 1, SSD1306_WHITE);
    }
  }
  else if (alertLevel == 2) {
    // === MODE 2: FLOOD! ===
    display.invertDisplay(false);

    display.fillRoundRect(2, 18, 124, 24, 4, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setTextSize(2);
    display.setCursor(28, 23);
    display.print("FLOOD!");

    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(16, 45);
    display.print("STOP - ROAD CLOSED");

    // Animated rolling water waves
    int phase = animFrame * 2;
    for (int x = 0; x < 128; x++) {
      int waveY = 58 + (int)(3.0 * sin((x + phase) * 0.25));
      display.drawLine(x, waveY, x, 63, SSD1306_WHITE);
    }
  }
  else if (alertLevel == 3) {
    // === MODE 3: SOS! HUMAN TRAPPED ===
    display.invertDisplay((animFrame % 4) < 2);

    display.drawRect(0, 17, 128, 47, SSD1306_WHITE);
    display.drawRect(2, 19, 124, 43, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(10, 24);
    display.print("SOS!");

    display.setTextSize(1);
    display.setCursor(10, 44);
    display.print("HUMAN TRAPPED");
    display.setCursor(10, 53);
    display.print("RESCUE ALERT SENT");

    // Animated expanding mmWave radar rings
    int r1 = (animFrame % 12) + 2;
    int r2 = ((animFrame + 6) % 12) + 2;
    display.fillCircle(104, 34, 2, SSD1306_WHITE);
    display.drawCircle(104, 34, r1, SSD1306_WHITE);
    display.drawCircle(104, 34, r2, SSD1306_WHITE);
  }

  display.display();
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL); // SDA=18, SCL=19

  pinMode(PIN_RAIN_AO, INPUT);
  pinMode(PIN_MMWAVE, INPUT);
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);

  byte oledAddr = detectOLEDAddress();
  Serial.printf("Detected OLED Address: 0x%02X\n", oledAddr);

  if (!display.begin(SSD1306_SWITCHCAPVCC, oledAddr)) {
    Serial.println("OLED initialization failed!");
    oledReady = false;
  } else {
    oledReady = true;
    showBootSplash();
  }

  WiFi.softAP("MetroShield_2040", "12345678");
  Serial.print("Dashboard Ready! Connect WiFi 'MetroShield_2040' -> http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", []() {
    server.send(200, "text/html", index_html);
  });

  server.on("/data", []() {
    String json = "{";
    json += "\"rain\":" + String(rainPercent) + ",";
    json += "\"human\":" + String(humanDetected ? "true" : "false") + ",";
    json += "\"signal\":\"" + signalColor + "\",";
    json += "\"score\":" + String(hazardScore) + ",";
    json += "\"status\":\"" + statusText + "\",";
    json += "\"level\":" + String(alertLevel);
    json += "}";
    server.send(200, "application/json", json);
  });

  server.begin();
}

// ================= SENSOR LOGIC =================
void updateSensors() {
  rainRaw = analogRead(PIN_RAIN_AO);
  rainPercent = map(constrain(rainRaw, 1000, 4095), 4095, 1000, 0, 100);
  humanDetected = (digitalRead(PIN_MMWAVE) == HIGH);

  hazardScore = constrain((int)(rainPercent * 0.85) + (humanDetected ? 15 : 0), 0, 100);

  bool heavyRain = (rainRaw < RAIN_HEAVY_THRESHOLD);
  bool lightRain = (rainRaw < RAIN_LIGHT_THRESHOLD);

  if (heavyRain && humanDetected) {
    alertLevel  = 3;
    signalColor = "SOS RED";
    statusText  = "SOS: HUMAN TRAPPED!";
    subReason   = "FLOOD + RADAR LOCK";
  } else if (heavyRain) {
    alertLevel  = 2;
    signalColor = "RED";
    statusText  = "FLOOD! ROAD CLOSED";
    subReason   = "WATER CRITICAL";
  } else if (lightRain) {
    alertLevel  = 1;
    signalColor = "YELLOW";
    statusText  = "GO SLOW";
    subReason   = humanDetected ? "RAIN + PEDESTRIAN" : "RAIN DETECTED";
  } else if (humanDetected) {
    alertLevel  = 1;
    signalColor = "YELLOW";
    statusText  = "GO SLOW";
    subReason   = "PEDESTRIAN IN ZONE";
  } else {
    alertLevel  = 0;
    signalColor = "GREEN";
    statusText  = "SAFE NOW";
    subReason   = "CLEAR ROAD";
  }

  Serial.printf("RainRaw:%d (%d%%) | Radar:%d | Signal:%s | %s\n",
                rainRaw, rainPercent, humanDetected, signalColor.c_str(), statusText.c_str());
}

void updateTrafficLights() {
  if (alertLevel == 0) {
    digitalWrite(PIN_GREEN, HIGH);
    digitalWrite(PIN_YELLOW, LOW);
    digitalWrite(PIN_RED, LOW);
  } else if (alertLevel == 1) {
    digitalWrite(PIN_GREEN, LOW);
    digitalWrite(PIN_YELLOW, HIGH);
    digitalWrite(PIN_RED, LOW);
  } else if (alertLevel == 2) {
    digitalWrite(PIN_GREEN, LOW);
    digitalWrite(PIN_YELLOW, LOW);
    digitalWrite(PIN_RED, HIGH);
  } else if (alertLevel == 3) {
    digitalWrite(PIN_GREEN, LOW);
    digitalWrite(PIN_YELLOW, LOW);
    if (millis() - lastBlinkTime >= 300) {
      lastBlinkTime = millis();
      blinkState = !blinkState;
      digitalWrite(PIN_RED, blinkState);
    }
  }
}

// ================= MAIN LOOP =================
void loop() {
  server.handleClient();

  if (millis() - lastSensorRead >= 250) {
    lastSensorRead = millis();
    updateSensors();
  }

  if (millis() - lastOledAnim >= 120) {
    lastOledAnim = millis();
    drawInteractiveOLED();
  }

  updateTrafficLights();
}