#include <Adafruit_GFX.h>
#include <Adafruit_NeoMatrix.h>
#include <Adafruit_NeoPixel.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <WiFi.h>
#include <WebServer.h>

// --- Hardware Pin Definitions ---
#define PIN_PANEL_TOP 5     // Top panel (GPIO 5)
#define PIN_PANEL_BOTTOM 23 // Bottom panel (GPIO 23)

#define PANEL_WIDTH 56
#define PANEL_HEIGHT 9     // 9 rows per panel (18 rows total)

// --- Wi-Fi Settings ---
const char* ap_ssid = "LED-Display-Control";
const char* ap_password = "ABCDEFG";

WebServer server(80);

// --- Matrix Setup ---
Adafruit_NeoMatrix topMatrix = Adafruit_NeoMatrix(
  PANEL_WIDTH, PANEL_HEIGHT, PIN_PANEL_TOP,
  NEO_MATRIX_TOP + NEO_MATRIX_LEFT + NEO_MATRIX_ROWS + NEO_MATRIX_ZIGZAG,
  NEO_GRB + NEO_KHZ800
);

Adafruit_NeoMatrix bottomMatrix = Adafruit_NeoMatrix(
  PANEL_WIDTH, PANEL_HEIGHT, PIN_PANEL_BOTTOM,
  NEO_MATRIX_TOP + NEO_MATRIX_RIGHT + NEO_MATRIX_ROWS + NEO_MATRIX_ZIGZAG,
  NEO_GRB + NEO_KHZ800
);

// --- Dynamic Control Variables ---
String displayText = "HELLO  SERVER  OFFLINE!";
int x = PANEL_WIDTH;
int textPixelWidth = 0;
bool displayPower = true; // Power State: true = ON, false = OFF

uint16_t colors[] = {
  topMatrix.Color(255, 0, 0),     // Red
  topMatrix.Color(255, 120, 0),   // Orange
  topMatrix.Color(255, 220, 0),   // Yellow
  topMatrix.Color(0, 255, 0),     // Green
  topMatrix.Color(0, 220, 255),   // Cyan
  topMatrix.Color(0, 80, 255),    // Blue
  topMatrix.Color(180, 0, 255)    // Purple
};
const int totalColors = 7;

// --- Calculate Total Text Width ---
void calculateTextWidth() {
  int currentX = 0;
  for (int i = 0; i < displayText.length(); i++) {
    char singleChar[2] = { displayText[i], '\0' };
    topMatrix.setCursor(currentX, 17);
    topMatrix.print(singleChar);
    currentX = topMatrix.getCursorX();
  }
  textPixelWidth = currentX;
}

// --- HTML Web Interface ---
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; text-align: center; background: #121212; color: #fff; padding: 20px; }";
  html += "h1 { color: #00E676; }";
  html += "div.container { max-width: 400px; margin: auto; background: #1E1E1E; padding: 20px; border-radius: 12px; }";
  html += "input[type='text'] { width: 90%; padding: 12px; margin: 10px 0; border-radius: 6px; border: 1px solid #333; font-size: 16px; background: #2A2A2A; color: #fff; }";
  html += "input[type='submit'] { background-color: #00E676; color: #000; font-weight: bold; padding: 12px 24px; border: none; border-radius: 6px; font-size: 16px; cursor: pointer; width: 100%; margin-top: 10px; }";
  html += ".btn-toggle { display: inline-block; padding: 14px 28px; font-size: 18px; font-weight: bold; border-radius: 6px; text-decoration: none; color: #fff; margin-bottom: 20px; }";
  html += ".btn-on { background-color: #E53935; }";   // Red button to TURN OFF
  html += ".btn-off { background-color: #43A047; }";  // Green button to TURN ON
  html += "</style></head><body>";
  
  html += "<div class='container'>";
  html += "<h1>Matrix Control</h1>";
  
  // Power Toggle Button
  if (displayPower) {
    html += "<a href='/toggle' class='btn-toggle btn-on'>TURN DISPLAY OFF</a>";
  } else {
    html += "<a href='/toggle' class='btn-toggle btn-off'>TURN DISPLAY ON</a>";
  }

  // Text Form
  html += "<form action='/update' method='POST'>";
  html += "<p>Enter Message to Scroll:</p>";
  html += "<input type='text' name='msg' value='" + displayText + "' placeholder='Type text here...'><br>";
  html += "<input type='submit' value='Update Matrix'>";
  html += "</form>";
  html += "</div></body></html>";

  server.send(200, "text/html", html);
}

// --- Handle Web Message Update ---
void handleUpdate() {
  if (server.hasArg("msg")) {
    displayText = server.arg("msg");
    calculateTextWidth();
    x = PANEL_WIDTH;
  }
  server.sendHeader("Location", "/");
  server.send(333, "text/plain", "Updated");
}

// --- Handle Power Toggle ---
void handleToggle() {
  displayPower = !displayPower; // Toggle state

  if (!displayPower) {
    // Clear screens immediately on turn off
    topMatrix.fillScreen(0);
    bottomMatrix.fillScreen(0);
    topMatrix.show();
    bottomMatrix.show();
  }

  server.sendHeader("Location", "/");
  server.send(333, "text/plain", "Toggled");
}

void drawMultiColorText(int cursorX, int cursorY) {
  int currentX = cursorX;

  for (int i = 0; i < displayText.length(); i++) {
    char singleChar[2] = { displayText[i], '\0' };
    uint16_t charColor = colors[i % totalColors];

    // Bottom panel print
    bottomMatrix.setTextColor(charColor);
    bottomMatrix.setCursor(currentX, cursorY - PANEL_HEIGHT);
    bottomMatrix.print(singleChar);

    // Top panel print
    topMatrix.setTextColor(charColor);
    topMatrix.setCursor(currentX, cursorY);
    topMatrix.print(singleChar);

    // Advance X cursor
    currentX = topMatrix.getCursorX(); 
  }
}

void setup() {
  Serial.begin(115200);

  topMatrix.begin();
  topMatrix.setTextWrap(false);
  topMatrix.setBrightness(255);
  topMatrix.setFont(&FreeSansBold12pt7b);

  bottomMatrix.begin();
  bottomMatrix.setTextWrap(false);
  bottomMatrix.setBrightness(255);
  bottomMatrix.setFont(&FreeSansBold12pt7b);

  // Setup Wi-Fi Access Point
  WiFi.softAP(ap_ssid, ap_password);
  Serial.print("Access Point Started. IP Address: ");
  Serial.println(WiFi.softAPIP());

  // Web Server Routes
  server.on("/", handleRoot);
  server.on("/update", HTTP_POST, handleUpdate);
  server.on("/toggle", handleToggle);
  server.begin();

  calculateTextWidth();
}

void loop() {
  server.handleClient();

  if (displayPower) {
    topMatrix.fillScreen(0);
    bottomMatrix.fillScreen(0);

    drawMultiColorText(x, 17);

    if (--x < -textPixelWidth) {
      x = PANEL_WIDTH;
    }

    topMatrix.show();
    bottomMatrix.show();
  }

  delay(80);
}
