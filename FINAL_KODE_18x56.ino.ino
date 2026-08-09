#include <Adafruit_GFX.h>
#include <Adafruit_NeoMatrix.h>
#include <Adafruit_NeoPixel.h>
#include <Fonts/FreeSansBold12pt7b.h>

#define PIN_PANEL_TOP 5     // Top half (GPIO 5)
#define PIN_PANEL_BOTTOM 23 // Bottom half (GPIO 23)

#define PANEL_WIDTH 56
#define PANEL_HEIGHT 9     // 9 rows per panel (18 rows total)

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

const char text[] = "HELLO SERVER OFFLINE";
int x = PANEL_WIDTH;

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

void setup() {
  topMatrix.begin();
  topMatrix.setTextWrap(false);
  topMatrix.setBrightness(255);
  topMatrix.setFont(&FreeSansBold12pt7b);

  bottomMatrix.begin();
  bottomMatrix.setTextWrap(false);
  bottomMatrix.setBrightness(255);
  bottomMatrix.setFont(&FreeSansBold12pt7b);
}

void drawMultiColorText(int cursorX, int cursorY) {
  int currentX = cursorX;

  for (int i = 0; text[i] != '\0'; i++) {
    char singleChar[2] = { text[i], '\0' };
    uint16_t charColor = colors[i % totalColors];

    // Bottom panel print (position cursor before top panel moves currentX)
    bottomMatrix.setTextColor(charColor);
    bottomMatrix.setCursor(currentX, cursorY - PANEL_HEIGHT);
    bottomMatrix.print(singleChar);

    // Top panel print
    topMatrix.setTextColor(charColor);
    topMatrix.setCursor(currentX, cursorY);
    topMatrix.print(singleChar);

    // Advance X to the natural font character spacing
    currentX = topMatrix.getCursorX(); 
  }
}

void loop() {
  topMatrix.fillScreen(0);
  bottomMatrix.fillScreen(0);

  drawMultiColorText(x, 17);

  if (--x < -280) {
    x = PANEL_WIDTH;
  }

  topMatrix.show();
  bottomMatrix.show();
  delay(80);
}