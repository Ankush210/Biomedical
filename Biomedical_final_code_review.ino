#include <ESP8266WiFi.h>
#include "MAX30102_PulseOximeter.h"
#include <DHT.h>
#include <Wire.h>

// DHT22 Sensor Configuration
#define DHTPIN D5
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// Web Server Configuration
#include <ESP8266WebServer.h>
ESP8266WebServer server(80);

#define REPORTING_PERIOD_MS 1000

// WiFi Credentials
const char* ssid = "Galaxy S20 FE 5G 6D4E";  // Replace with your SSID
const char* password = "bngy2980";    // Replace with your password

// Sensor Objects
PulseOximeter pox;
float temperature, humidity, BPM, SpO2;
uint32_t tsLastReport = 0;
String ipAddress = "";

// CSS for the dashboard layout with enhanced styling
const char* css = R"rawliteral(
* {
    box-sizing: border-box;
    margin: 0;
    padding: 0;
    font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
}
body {
    background: linear-gradient(135deg, #e0f7fa, #b2ebf2, #80deea);
    min-height: 100vh;
    padding: 20px;
    color: #1e1e1e;
    overflow-x: hidden;
}
.header {
    text-align: center;
    margin-bottom: 40px;
}
.header img {
    width: 150px;
    height: auto;
    margin-bottom: 10px;
    filter: drop-shadow(0 4px 6px rgba(0, 0, 0, 0.1));
}
h1 {
    font-size: 2.5em;
    font-weight: 700;
    color: #0288d1;
    text-transform: uppercase;
    letter-spacing: 2px;
    text-shadow: 0 2px 4px rgba(2, 136, 209, 0.3);
}
.container {
    max-width: 1200px;
    margin: 0 auto;
    background: linear-gradient(180deg, #ffffff, #f0f4f8);
    border-radius: 20px;
    padding: 40px;
    box-shadow: 0 8px 30px rgba(0, 0, 0, 0.1), 0 0 15px rgba(79, 195, 247, 0.1);
    border: 1px solid rgba(79, 195, 247, 0.2);
    position: relative;
    overflow: hidden;
}
.container::before {
    content: '';
    position: absolute;
    top: -50%;
    left: -50%;
    width: 200%;
    height: 200%;
    background: radial-gradient(circle, rgba(2, 136, 209, 0.05) 0%, transparent 70%);
    opacity: 0.3;
    pointer-events: none;
    animation: ripple 10s infinite linear;
}
.wifi-status {
    position: absolute;
    top: 15px;
    right: 15px;
    padding: 8px 15px;
    background: #4caf50;
    color: white;
    border-radius: 10px;
    font-size: 0.9em;
    box-shadow: 0 2px 5px rgba(0, 0, 0, 0.1);
    transition: background 0.3s ease, transform 0.3s ease;
}
.wifi-status.error {
    background: #f44336;
}
.wifi-status:hover {
    transform: scale(1.05);
}
.dashboard {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
    gap: 30px;
    margin-top: 20px;
}
.reading {
    background: linear-gradient(145deg, #ffffff, #e3f2fd);
    border-radius: 15px;
    padding: 25px;
    text-align: center;
    box-shadow: 0 6px 15px rgba(0, 0, 0, 0.05);
    border: 1px solid rgba(2, 136, 209, 0.1);
    transition: transform 0.3s ease, box-shadow 0.3s ease;
    position: relative;
    overflow: hidden;
}
.reading:hover {
    transform: translateY(-5px);
    box-shadow: 0 10px 20px rgba(0, 0, 0, 0.1);
}
.reading .logo {
    width: 50px;
    height: 50px;
    margin-bottom: 15px;
    transition: transform 0.5s ease, filter 0.5s ease;
}
.reading:hover .logo {
    transform: rotate(10deg) scale(1.1);
    filter: drop-shadow(0 4px 8px rgba(0, 0, 0, 0.2));
}
.reading h2 {
    color: #424242;
    font-size: 1.2em;
    margin-bottom: 10px;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 1px;
}
.reading span {
    font-size: 2.3em;
    color: #0288d1;
    font-weight: 700;
    transition: color 0.3s ease;
}
.reading:hover span {
    color: #01579b;
}
.reading .unit {
    font-size: 1em;
    color: #757575;
    margin-left: 5px;
}
#last-update {
    font-size: 0.85em;
    color: #757575;
    text-align: center;
    margin-top: 20px;
    font-style: italic;
}
.footer {
    background: linear-gradient(90deg, #0288d1, #0277bd);
    padding: 30px;
    text-align: center;
    color: #ffffff;
    border-radius: 0 0 20px 20px;
    margin-top: 40px;
    box-shadow: 0 -5px 15px rgba(0, 0, 0, 0.1);
}
.footer .credits {
    font-size: 1.1em;
    font-weight: 500;
    letter-spacing: 1px;
}
.footer .team {
    margin-top: 10px;
}
.footer .team span {
    background: rgba(255, 255, 255, 0.1);
    padding: 8px 15px;
    border-radius: 20px;
    margin: 5px;
    display: inline-block;
    transition: background 0.3s ease, transform 0.3s ease;
}
.footer .team span:hover {
    background: rgba(255, 255, 255, 0.2);
    transform: scale(1.05);
}
@keyframes ripple {
    0% { transform: scale(1); }
    100% { transform: scale(1.2); opacity: 0; }
}
@keyframes glow {
    0% { filter: brightness(1); }
    50% { filter: brightness(1.2); }
    100% { filter: brightness(1); }
}
@media (max-width: 768px) {
    .container { padding: 30px; }
    h1 { font-size: 2em; }
    .dashboard { grid-template-columns: 1fr; }
    .reading { padding: 20px; }
}
@media (max-width: 480px) {
    h1 { font-size: 1.8em; }
    .reading span { font-size: 2em; }
    .reading .logo { width: 40px; height: 40px; }
}
)rawliteral";

// JavaScript for live updates
const char* js = R"rawliteral(
<script>
function updateReadings() {
    fetch('/data')
        .then(response => response.json())
        .then(data => {
            document.getElementById('temp').innerText = data.temperature;
            document.getElementById('hum').innerText = data.humidity;
            document.getElementById('bpm').innerText = data.BPM;
            document.getElementById('spo2').innerText = data.SpO2;
            document.getElementById('last-update').innerText = 'Last Updated: ' + new Date().toLocaleTimeString();
        })
        .catch(error => console.error('Error:', error));
}
setInterval(updateReadings, 5000); // Update every 5 seconds
</script>
)rawliteral";

// Beautiful SVG Logos with Gradients and Animations
const char* tempLogoSvg = R"rawliteral(
<svg class="logo" viewBox="0 0 24 24" fill="none">
    <defs>
        <linearGradient id="tempGradient" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" style="stop-color:#ff6f61;stop-opacity:1" />
            <stop offset="33%" style="stop-color:#ff8a65;stop-opacity:1" />
            <stop offset="66%" style="stop-color:#ffab91;stop-opacity:1" />
            <stop offset="100%" style="stop-color:#ffccbc;stop-opacity:1" />
        </linearGradient>
        <radialGradient id="tempGlow" cx="50%" cy="50%" r="50%" fx="50%" fy="50%">
            <stop offset="0%" style="stop-color:#ffccbc;stop-opacity:0.8" />
            <stop offset="100%" style="stop-color:#ffccbc;stop-opacity:0" />
        </radialGradient>
    </defs>
    <path d="M12 6v8h2v4h-2v2H8v-2H6v-4h2V6h4zm-2 8h-2V6h2v8z" stroke="url(#tempGradient)" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" />
    <circle cx="12" cy="6" r="4" fill="url(#tempGlow)" style="animation: glow 2s infinite ease-in-out;" />
</svg>
)rawliteral";

const char* humLogoSvg = R"rawliteral(
<svg class="logo" viewBox="0 0 24 24" fill="none">
    <defs>
        <linearGradient id="humGradient" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" style="stop-color:#4fc3f7;stop-opacity:1" />
            <stop offset="33%" style="stop-color:#29b6f6;stop-opacity:1" />
            <stop offset="66%" style="stop-color:#03a9f4;stop-opacity:1" />
            <stop offset="100%" style="stop-color:#0288d1;stop-opacity:1" />
        </linearGradient>
        <radialGradient id="humGlow" cx="50%" cy="50%" r="50%" fx="50%" fy="50%">
            <stop offset="0%" style="stop-color:#03a9f4;stop-opacity:0.7" />
            <stop offset="100%" style="stop-color:#03a9f4;stop-opacity:0" />
        </radialGradient>
    </defs>
    <path d="M12 3c-3.5 0-6.5 2.5-6.5 6s2.5 6 6.5 6 6.5-2.5 6.5-6-2.5-6-6.5-6zm0 10c-2.2 0-4-1.8-4-4s1.8-4 4-4 4 1.8 4 4-1.8 4-4 4z" stroke="url(#humGradient)" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" />
    <path d="M12 12v4" stroke="url(#humGradient)" stroke-width="2" stroke-linecap="round" />
    <circle cx="12" cy="7" r="2" fill="url(#humGlow)" style="animation: glow 2.5s infinite ease-in-out;" />
</svg>
)rawliteral";

const char* bpmLogoSvg = R"rawliteral(
<svg class="logo" viewBox="0 0 24 24" fill="none">
    <defs>
        <linearGradient id="bpmGradient" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" style="stop-color:#ab47bc;stop-opacity:1" />
            <stop offset="33%" style="stop-color:#ba68c8;stop-opacity:1" />
            <stop offset="66%" style="stop-color:#ce93d8;stop-opacity:1" />
            <stop offset="100%" style="stop-color:#e1bee7;stop-opacity:1" />
        </linearGradient>
        <radialGradient id="bpmGlow" cx="50%" cy="50%" r="50%" fx="50%" fy="50%">
            <stop offset="0%" style="stop-color:#e1bee7;stop-opacity:0.8" />
            <stop offset="100%" style="stop-color:#e1bee7;stop-opacity:0" />
        </radialGradient>
    </defs>
    <path d="M12 21.35l-1.45-1.32C5.4 15.36 2 12.28 2 8.5 2 5.42 4.42 3 7.5 3c1.74 0 3.41.81 4.5 2.09C13.09 3.81 14.76 3 16.5 3 19.58 3 22 5.42 22 8.5c0 3.78-3.4 6.86-8.55 11.54L12 21.35z" stroke="url(#bpmGradient)" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" />
    <path d="M12 6v6" stroke="url(#bpmGradient)" stroke-width="2" stroke-linecap="round" style="animation: pulse 1.5s infinite;" />
    <circle cx="12" cy="12" r="1" fill="url(#bpmGlow)" />
</svg>
)rawliteral";

// New SpO2 Logo inspired by the provided image
const char* spo2LogoSvg = R"rawliteral(
<svg class="logo" viewBox="0 0 24 24" fill="none">
    <defs>
        <linearGradient id="spo2Gradient" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" style="stop-color:#d32f2f;stop-opacity:1" />
            <stop offset="33%" style="stop-color:#f44336;stop-opacity:1" />
            <stop offset="66%" style="stop-color:#ef5350;stop-opacity:1" />
            <stop offset="100%" style="stop-color:#e57373;stop-opacity:1" />
        </linearGradient>
        <radialGradient id="spo2Glow" cx="50%" cy="50%" r="50%" fx="50%" fy="50%">
            <stop offset="0%" style="stop-color:#e57373;stop-opacity:0.7" />
            <stop offset="100%" style="stop-color:#e57373;stop-opacity:0" />
        </radialGradient>
    </defs>
    <!-- Blood Drop Base -->
    <path d="M12 4c-2.5 0-4.5 2-4.5 4.5v7c0 2.5 2 4.5 4.5 4.5s4.5-2 4.5-4.5v-7C16.5 6 14.5 4 12 4zm0 11c-1.1 0-2-0.9-2-2s0.9-2 2-2 2 0.9 2 2-0.9 2-2 2z" fill="url(#spo2Gradient)" />
    <!-- O₂ Annotations -->
    <text x="10" y="8" font-size="2.5" fill="#ffffff" text-anchor="middle">O₂</text>
    <text x="14" y="10" font-size="2" fill="#ffffff" text-anchor="middle">O₂</text>
    <text x="10" y="12" font-size="2" fill="#ffffff" text-anchor="middle">O₂</text>
    <text x="14" y="14" font-size="2" fill="#ffffff" text-anchor="middle">O₂</text>
    <!-- Oxygen Bubbles -->
    <circle cx="8" cy="6" r="1" fill="url(#spo2Glow)" style="animation: glow 2s infinite ease-in-out;" />
    <circle cx="16" cy="8" r="1" fill="url(#spo2Glow)" style="animation: glow 2.5s infinite ease-in-out;" />
    <circle cx="10" cy="10" r="1" fill="url(#spo2Glow)" style="animation: glow 2s infinite ease-in-out;" />
    <circle cx="14" cy="12" r="1" fill="url(#spo2Glow)" style="animation: glow 2.5s infinite ease-in-out;" />
    <!-- Inner Glow -->
    <circle cx="12" cy="9" r="3" fill="url(#spo2Glow)" opacity="0.3" />
</svg>
)rawliteral";

// Helper function to generate HTML for each sensor reading with specific logo
String getReadingHTML(String title, String id, String unit, const char* logo) {
    String html = "<div class='reading'>";
    html += logo;
    html += "<h2>" + title + "</h2><div>";
    html += "<span id='" + id + "'>0</span><span class='unit'>" + unit + "</span>";
    html += "</div></div>";
    return html;
}

void onBeatDetected() {
    Serial.println("Beat!");
}

void handleRoot() {
    String html = "<!DOCTYPE html><html><head><title>IoT Health Monitor</title>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<style>";
    html += css;
    html += "</style>";
    html += js;
    html += "</head><body>";
    html += "<div class='header'><img src='https://via.placeholder.com/150' alt='Health Monitor Logo'><h1>IoT Health Monitoring System</h1></div>";
    html += "<div class='container'>";
    if (ipAddress == "Not Connected") {
        html += "<div class='wifi-status error'>WiFi: Disconnected</div>";
    } else {
        html += "<div class='wifi-status'>WiFi: Connected (IP: " + ipAddress + ")</div>";
    }
    html += "<div class='dashboard'>";

    // Add sensor readings with unique logos
    html += getReadingHTML("Temperature", "temp", "°C", tempLogoSvg);
    html += getReadingHTML("Humidity", "hum", "%", humLogoSvg);
    html += getReadingHTML("Heart Rate", "bpm", "bpm", bpmLogoSvg);
    html += getReadingHTML("SpO2", "spo2", "%", spo2LogoSvg);

    html += "</div>";
    html += "<div id='last-update'></div>";
    html += "<div class='footer'><div class='credits'>Project Created By</div><div class='team'><span>Ankush Ray (23BEI0028)</span><span>Himangi Khanduri (23BEI0012)</span><span>Sudeshna Das (23BEI0002)</span></div></div>";
    html += "</div></body></html>";

    server.send(200, "text/html", html);
}

void handleData() {
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
    BPM = pox.getHeartRate();
    SpO2 = pox.getSpO2();

    char json[128];
    snprintf(json, sizeof(json),
             "{\"temperature\":\"%s\",\"humidity\":\"%s\",\"BPM\":\"%s\",\"SpO2\":\"%s\"}",
             isnan(temperature) ? "Error" : String(temperature).c_str(),
             isnan(humidity) ? "Error" : String(humidity).c_str(),
             (BPM >= 0) ? String(BPM).c_str() : "Error",
             (SpO2 >= 0) ? String(SpO2).c_str() : "Error");
    server.send(200, "application/json", json);
}

void setup() {
    Serial.begin(115200);
    delay(100);

    // Initialize DHT22 Sensor
    Serial.println("Initializing DHT22...");
    dht.begin();

    // Connect to WiFi
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    uint8_t attempt = 0;
    while (WiFi.status() != WL_CONNECTED && attempt < 10) {
        delay(1000);
        Serial.print(".");
        attempt++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi connected!");
        ipAddress = WiFi.localIP().toString();
        Serial.print("IP Address: ");
        Serial.println(ipAddress);
    } else {
        Serial.println("\nWiFi connection failed.");
        ipAddress = "Not Connected";
    }

    // Initialize MAX30102 Pulse Oximeter
    Serial.println("Initializing pulse oximeter...");
    Wire.begin();
    if (!pox.begin()) {
        Serial.println("FAILED");
        while (1);
    } else {
        Serial.println("SUCCESS");
        pox.setOnBeatDetectedCallback(onBeatDetected);
    }

    // Start Web Server
    server.on("/", handleRoot);
    server.on("/data", handleData);
    server.begin();
    Serial.println("Web server started");
}

void loop() {
    pox.update();
    server.handleClient();

    if (millis() - tsLastReport > REPORTING_PERIOD_MS) {
        temperature = dht.readTemperature();
        humidity = dht.readHumidity();
        BPM = pox.getHeartRate();
        SpO2 = pox.getSpO2();

        Serial.print("IP Address: ");
        Serial.println(ipAddress);
        Serial.print("Room Temperature: ");
        Serial.print(temperature);
        Serial.println("°C");
        Serial.print("Room Humidity: ");
        Serial.print(humidity);
        Serial.println("%");
        Serial.print("Heart Rate: ");
        Serial.print(BPM);
        Serial.println(" bpm");
        Serial.print("SpO2: ");
        Serial.print(SpO2);
        Serial.println("%");
        Serial.println("*");
        Serial.println();
        tsLastReport = millis();
    }
}