#include <WiFi.h>
#include <WebServer.h>

// ==========================================
// ⚙️ WiFi Settings
// ==========================================
const char* ssid = "wifi name";             // ⚠️ Replace with your WiFi Network Name
const char* password = "password";       // ⚠️ Replace with your WiFi Password

WebServer server(80); // Creates an HTTP web server on port 80

// ==========================================
// 🔌 Sensor & Calibration Settings
// ==========================================
#define SOIL_MOISTURE_PIN 34 

const int DRY_VAL = 4095; // Typical completely dry value 
const int WET_VAL = 1500; // Typical completely wet value 

// Variables to store current readings
int currentRaw = 0;
int currentPct = 0;

// ==========================================
// 🎨 HTML, CSS & JavaScript (The Web UI)
// ==========================================
// We use PROGMEM to save RAM, storing the giant HTML string in Flash memory
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-width=1.0">
<title>Smart Soil Monitor</title>
<link href="https://fonts.googleapis.com/css2?family=Poppins:wght@300;400;600;700&display=swap" rel="stylesheet">
<style>
  :root {
    --bg-color: #0b0f19;
    --card-bg: rgba(255, 255, 255, 0.03);
    --card-border: rgba(255, 255, 255, 0.08);
    --text-primary: #ffffff;
    --text-secondary: #94a3b8;
  }
  
  body {
    margin: 0; padding: 0;
    font-family: 'Poppins', sans-serif;
    background: var(--bg-color);
    color: var(--text-primary);
    display: flex; justify-content: center; align-items: center;
    min-height: 100vh;
    overflow: hidden;
  }

  /* Animated Background Orbs */
  .orb {
    position: absolute;
    border-radius: 50%;
    filter: blur(80px);
    z-index: -1;
    animation: float 20s infinite ease-in-out;
  }
  .orb-1 {
    width: 400px; height: 400px;
    background: rgba(16, 185, 129, 0.25);
    top: -100px; left: -100px;
  }
  .orb-2 {
    width: 500px; height: 500px;
    background: rgba(56, 189, 248, 0.15);
    bottom: -150px; right: -100px;
    animation-delay: -5s;
  }

  @keyframes float {
    0%, 100% { transform: translate(0, 0); }
    50% { transform: translate(30px, 50px); }
  }

  .glass-card {
    background: var(--card-bg);
    backdrop-filter: blur(24px);
    -webkit-backdrop-filter: blur(24px);
    border: 1px solid var(--card-border);
    border-radius: 32px;
    padding: 40px;
    box-shadow: 0 25px 50px -12px rgba(0, 0, 0, 0.5);
    width: 100%;
    max-width: 320px;
    text-align: center;
    position: relative;
    overflow: hidden;
  }
  
  /* Top info */
  .badge {
    display: inline-flex;
    align-items: center;
    gap: 8px;
    background: rgba(0,0,0,0.3);
    padding: 6px 16px;
    border-radius: 100px;
    font-size: 13px;
    font-weight: 600;
    letter-spacing: 1px;
    text-transform: uppercase;
    margin-bottom: 25px;
    color: var(--text-primary);
  }
  .badge .dot {
    width: 8px; height: 8px;
    background: #10b981;
    border-radius: 50%;
    box-shadow: 0 0 10px #10b981;
  }

  h1 { margin: 0; font-size: 22px; font-weight: 500; color: var(--text-secondary); letter-spacing: 0.5px; }

  /* Circular SVG Progress */
  .progress-container {
    position: relative;
    width: 240px; height: 240px;
    margin: 30px auto;
  }
  .progress-svg {
    transform: rotate(-90deg);
    width: 100%; height: 100%;
    filter: drop-shadow(0 0 15px rgba(0,0,0,0.4));
  }
  .progress-bg {
    fill: none;
    stroke: rgba(255,255,255,0.05);
    stroke-width: 16;
  }
  .progress-bar {
    fill: none;
    stroke: #10b981; /* Green */
    stroke-width: 16;
    stroke-linecap: round;
    stroke-dasharray: 628;  /* 2 * pi * r (approx 628 for radius 100) */
    stroke-dashoffset: 628; /* Starts empty */
    transition: stroke-dashoffset 1.5s cubic-bezier(0.4, 0, 0.2, 1), stroke 1s ease;
  }
  
  /* Inner Data */
  .data-content {
    position: absolute;
    top: 50%; left: 50%;
    transform: translate(-50%, -50%);
    display: flex; flex-direction: column; align-items: center;
  }
  .percentage {
    font-size: 64px;
    font-weight: 700;
    line-height: 1;
    margin-bottom: 4px;
    background: linear-gradient(180deg, #ffffff 0%, #cbd5e1 100%);
    -webkit-background-clip: text;
    -webkit-text-fill-color: transparent;
  }
  .percentage span {
    font-size: 24px;
    background: none;
    -webkit-text-fill-color: var(--text-secondary);
  }
  .status-text {
    font-size: 14px;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 1.5px;
    color: #10b981;
    transition: color 1s ease;
  }

  /* Bottom Details */
  .sub-info {
    margin-top: 10px;
    background: rgba(0,0,0,0.2);
    border-radius: 16px;
    padding: 15px 20px;
    display: flex;
    justify-content: space-between;
    font-size: 12px;
    color: var(--text-secondary);
  }
  .sub-info div {
    display: flex; flex-direction: column; 
  }
  .sub-info span {
    font-size: 16px; font-weight: 600; color: var(--text-primary); margin-top: 4px;
  }

  /* Error Toast */
  #toast {
    position: absolute; bottom: 20px; left: 50%; transform: translateX(-50%) translateY(100px);
    background: #ef4444; padding: 10px 20px; border-radius: 100px;
    font-size: 13px; font-weight: 600; color: #fff;
    box-shadow: 0 10px 20px rgba(239, 68, 68, 0.3);
    transition: transform 0.4s cubic-bezier(0.175, 0.885, 0.32, 1.275);
  }
  #toast.show { transform: translateX(-50%) translateY(0); }
</style>
</head>
<body>

<div class="orb orb-1"></div>
<div class="orb orb-2"></div>

<div class="glass-card">
  <div class="badge">
    <div class="dot" id="live-dot"></div>
    <span id="live-text">Live Server</span>
  </div>
  
  <h1>Soil Condition</h1>
  
  <div class="progress-container">
    <svg class="progress-svg" viewBox="0 0 240 240">
      <circle class="progress-bg" cx="120" cy="120" r="100"></circle>
      <circle class="progress-bar" id="ring" cx="120" cy="120" r="100"></circle>
    </svg>
    <div class="data-content">
      <div class="percentage" id="pct">--<span>%</span></div>
      <div class="status-text" id="status">Updating</div>
    </div>
  </div>

  <div class="sub-info">
    <div style="text-align: left;">
      RAW ADC
      <span id="raw">----</span>
    </div>
    <div style="text-align: right;">
      DEVICE
      <span>ESP32</span>
    </div>
  </div>
  
  <div id="toast">⚠️ Connection Lost. Retrying...</div>
</div>

<script>
  const ring = document.getElementById('ring');
  const pctEl = document.getElementById('pct');
  const rawEl = document.getElementById('raw');
  const statusEl = document.getElementById('status');
  const toast = document.getElementById('toast');
  const liveDot = document.getElementById('live-dot');
  const liveText = document.getElementById('live-text');
  
  // Mathematical circle circumference for R=100
  const circumference = 628;
  ring.style.strokeDasharray = `${circumference}`;
  
  function updateUI(pct, raw) {
    pctEl.innerHTML = `${pct}<span>%</span>`;
    rawEl.innerText = raw;
    
    // Animate the stroke backward (offset) based on percentage
    const offset = circumference - (pct / 100) * circumference;
    ring.style.strokeDashoffset = offset;
    
    // Dynamic color coding based on thresholds
    let color = "#10b981"; // Emerald Green
    let statusText = "OPTIMAL";
    
    if (pct < 30) {
      color = "#ef4444"; // Red for dry
      statusText = "TOO DRY";
    } else if (pct > 75) {
      color = "#3b82f6"; // Blue for overwatered
      statusText = "DRENCHED";
    }
    
    // Apply colors to UI elements
    ring.style.stroke = color;
    statusEl.style.color = color;
    statusEl.innerText = statusText;
    
    // Glowing effect matches the color
    ring.style.filter = `drop-shadow(0 0 12px ${color})`;
  }

  function fetchData() {
    fetch('/data', { cache: "no-store" })
      .then(res => {
        if(!res.ok) throw new Error("HTTP error");
        return res.json();
      })
      .then(data => {
        // Successful connection feedback
        toast.classList.remove('show');
        liveDot.style.background = "#10b981";
        liveDot.style.boxShadow = "0 0 10px #10b981";
        liveText.innerText = "Live Server";
        
        // Update dashboard values
        updateUI(data.moisture, data.raw);
      })
      .catch(err => {
        // Disconnection feedback
        toast.classList.add('show');
        pctEl.innerHTML = `--<span>%</span>`;
        rawEl.innerText = "----";
        statusEl.innerText = "OFFLINE";
        statusEl.style.color = "#ef4444";
        liveDot.style.background = "#ef4444";
        liveDot.style.boxShadow = "0 0 10px #ef4444";
        liveText.innerText = "Reconnecting";
      });
  }

  // Poll ESP32 every 1.5 seconds automatically
  setInterval(fetchData, 1500);
  fetchData();
</script>
</body>
</html>
)rawliteral";

// ==========================================
// 📡 Web Server Endpoints
// ==========================================

// When someone types the IP in their browser, send them the HTML Website
void handleRoot() {
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.send(200, "text/html", index_html);
}

// When the Javascript calls /data, send the JSON sensor data
void handleData() {
  String json = "{\"moisture\":";
  json += String(currentPct);
  json += ",\"raw\":";
  json += String(currentRaw);
  json += "}";
  
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-cache");
  server.send(200, "application/json", json);
}

// ==========================================
// 🚀 Main Setup & Loop
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n--- ESP32 Next-Gen Interface Starting ---");

  pinMode(SOIL_MOISTURE_PIN, INPUT);

  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  // Give WiFi up to 10 seconds to connect
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected!");
    Serial.print("🌐 Open Chrome/Safari and enter EXACTLY this IP address: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n❌ WiFi Failed to Connect! Please check your SSID/Password.");
  }

  // Bind server endpoints
  server.on("/", HTTP_GET, handleRoot);
  server.on("/data", HTTP_GET, handleData);
  server.begin();
  
  Serial.println("📡 HTTP Web Server started.");
}

void loop() {
  // Check if a client is trying to connect or fetching data
  server.handleClient();
  
  // We periodically update the sensor data exactly twice a second
  // This prevents loop blocking and keeps the WebServer extremely fast!
  static unsigned long lastReading = 0;
  if(millis() - lastReading > 500) { 
    lastReading = millis();
    
    currentRaw = analogRead(SOIL_MOISTURE_PIN);
    currentPct = map(currentRaw, DRY_VAL, WET_VAL, 0, 100);
    currentPct = constrain(currentPct, 0, 100);
  }
}
