#include <LCDWIKI_GUI.h>   // Core GUI functions for TFT display
#include <LCDWIKI_KBV.h>   // Hardware-specific driver for ILI9341
#include <TouchScreen.h>   // Library to handle touchscreen input
#include <math.h>          // For math functions like sin, cos, sqrt
#include <string.h>        // For string manipulation

// ------------------- Colors -------------------
#define WHITE 0xFFFF
#define BLACK 0x0000
#define LIGHT_BLUE 0x7D7C
#define DARK_BLUE 0x001F
#define ORANGE 0xFD20
#define LIGHT_GREEN 0x07E0
#define RED 0xF800
#define GRAY 0x8410
#define BLUE 0x001F
#define GREEN 0x07E0
#define MAGENTA 0xF81F

// ------------------- Touchscreen Pins -------------------
#define YP A3
#define XM A2
#define YM 9
#define XP 8

#define TS_MINX 124
#define TS_MAXX 906
#define TS_MINY 83
#define TS_MAXY 893

#define MINPRESSURE 1
#define MAXPRESSURE 1000

// Initialize touchscreen object
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 150);

// ------------------- LCD Display -------------------
// Initialize ILI9341 TFT LCD
LCDWIKI_KBV my_lcd(240, 320, A3, A2, A1, A0, A4);

// ------------------- Keyboard Layout -------------------
#define BUTTON_W 45
#define BUTTON_H 30
#define BUTTON_ROWS 7
#define BUTTON_COLS 4

// Labels for calculator buttons
String buttonLabels[BUTTON_ROWS][BUTTON_COLS] = {
  {"7", "8", "9", "+"},
  {"4", "5", "6", "-"},
  {"1", "2", "3", "/"},
  {"0", "(", ")", "^"},
  {"r", "log", "|", "x"},
  {"C", "y", "sin", "cos"},
  {"=", "GO", "", ""}
};

// ------------------- Button Position Helpers -------------------
int buttonX(int col) { return 5 + col * (BUTTON_W + 5); } // X-coordinate for button
int buttonY(int row) { return 70 + row * (BUTTON_H + 5); } // Y-coordinate for button

String input = "";     // Stores current input string
bool graphMode = false; // Flag to check if graph is displayed

// ------------------- Preprocess Equation -------------------
// Handles implicit multiplication and special symbols like sqrt or abs
String preprocessEquation(const String &src) {
  String s = src;
  if (s.startsWith("y=") || s.startsWith("Y=")) s = s.substring(2); // Remove "y=" prefix
  String out = "";
  for (int i = 0; i < s.length(); i++) {
    char c = s[i];
    out += c;
    if (i + 1 < s.length()) {
      char n = s[i + 1];
      bool cIsDigit = (c >= '0' && c <= '9') || c == '.';
      bool cIsVarOrClose = (c == 'x' || c == 'X' || c == ')');
      bool nIsOpen = (n == '(');
      bool nIsVar = (n == 'x' || n == 'X');
      bool nIsAlpha = ((n >= 'a' && n <= 'z') || (n >= 'A' && n <= 'Z'));
      bool nIsSqrt = (n == '√' || n == 'r'); // 'r' is sqrt

      // Insert multiplication if necessary (excluding absolute value bars)
      if ((cIsDigit || cIsVarOrClose) && (nIsVar || nIsOpen || nIsAlpha || nIsSqrt)) {
        out += '*';
      }
    }
  }
  return out;
}

// ------------------- Recursive Parser -------------------
const char* exprPtr; // Pointer to current position in expression

void skipSpaces() { while (exprPtr && *exprPtr == ' ') exprPtr++; }

float parseExpression(); // Forward declaration

// Parse a number from the expression
float parseNumber() {
  skipSpaces();
  char buf[32];
  int i = 0;
  while (*exprPtr && ((*exprPtr >= '0' && *exprPtr <= '9') || *exprPtr == '.')) {
    if (i < (int)sizeof(buf)-1) buf[i++] = *exprPtr;
    exprPtr++;
  }
  buf[i] = 0;
  if (i == 0) return 0.0;
  return atof(buf);
}

// Parse factors like numbers, parentheses, variables, functions
float parseFactor() {
  skipSpaces();
  if (!exprPtr || *exprPtr == '\0') return 0.0;

  // Unary plus or minus
  if (*exprPtr == '+') { exprPtr++; return parseFactor(); }
  if (*exprPtr == '-') { exprPtr++; return -parseFactor(); }

  // Parentheses
  if (*exprPtr == '(') {
    exprPtr++;
    float v = parseExpression();
    if (*exprPtr == ')') exprPtr++;
    return v;
  }

  // Functions: sin, cos, log, sqrt
  if (strncmp(exprPtr, "sin", 3) == 0) { exprPtr += 3; return sin(parseFactor()); }
  if (strncmp(exprPtr, "cos", 3) == 0) { exprPtr += 3; return cos(parseFactor()); }
  if (strncmp(exprPtr, "log", 3) == 0) { exprPtr += 3; return log(parseFactor()); }
  if (strncmp(exprPtr, "sqrt", 4) == 0) { exprPtr += 4; return sqrt(parseFactor()); }

  // Support 'r' or '√' as sqrt
  if (*exprPtr == 'r' || *exprPtr == '√') { exprPtr++; return sqrt(parseFactor()); }

  // Absolute value - CORRECTED HANDLING
  if (*exprPtr == '|') {
    exprPtr++;
    float v = parseExpression();
    skipSpaces();
    if (*exprPtr == '|') exprPtr++;
    return fabs(v);
  }

  // Variable 'x'
  if (*exprPtr == 'x' || *exprPtr == 'X') {
    exprPtr++;
    extern float varX_global;
    return varX_global;
  }

  // Otherwise, parse number
  return parseNumber();
}

// Parse power operator
float parsePower() {
  float base = parseFactor();
  skipSpaces();
  while (*exprPtr == '^') {
    exprPtr++;
    float exp = parseFactor();
    base = pow(base, exp);
    skipSpaces();
  }
  return base;
}

// Parse term with * or /
float parseTerm() {
  float val = parsePower();
  skipSpaces();
  while (*exprPtr == '*' || *exprPtr == '/') {
    char op = *exprPtr++;
    float rhs = parsePower();
    if (op == '*') val *= rhs;
    else if (op == '/') val /= rhs;
    skipSpaces();
  }
  return val;
}

// Parse full expression with + or -
float parseExpression() {
  float val = parseTerm();
  skipSpaces();
  while (*exprPtr == '+' || *exprPtr == '-') {
    char op = *exprPtr++;
    float rhs = parseTerm();
    if (op == '+') val += rhs;
    else val -= rhs;
    skipSpaces();
  }
  return val;
}

// ------------------- Global Variable for x -------------------
float varX_global = 0.0;

// Evaluate the equation at a given x value
float calculateY(float x, String equation) {
  if (equation.length() == 0) return 0.0;
  String pre = preprocessEquation(equation);
  varX_global = x;
  exprPtr = pre.c_str();
  float v = parseExpression();
  if (!isfinite(v)) return NAN; // Skip invalid values
  return v;
}

// ------------------- UI Functions -------------------

// Draw thick rectangle with border
void drawThickRectangle(int x1, int y1, int x2, int y2, uint16_t color, int thickness) {
  for (int i = 0; i < thickness; i++) {
    my_lcd.Set_Draw_color(color);
    my_lcd.Draw_Rectangle(x1 + i, y1 + i, x2 - i, y2 - i);
  }
}

// Draw calculator keyboard
void drawKeyboard() {
  for (int r = 0; r < BUTTON_ROWS; r++) {
    for (int c = 0; c < BUTTON_COLS; c++) {
      String label = buttonLabels[r][c];
      if (label != "") {
        int x = buttonX(c);
        int y = buttonY(r);
        my_lcd.Set_Draw_color(LIGHT_GREEN);
        my_lcd.Fill_Rectangle(x + 15, y, x + BUTTON_W + 15, y + BUTTON_H);
        my_lcd.Set_Draw_color(BLACK);
        my_lcd.Draw_Rectangle(x + 15, y, x + BUTTON_W + 15, y + BUTTON_H);
        my_lcd.Set_Text_colour(BLACK);
        my_lcd.Set_Text_Back_colour(LIGHT_GREEN);
        my_lcd.Set_Text_Size(2);

        if (label == "r") { // Custom sqrt button
          int cx = x + 30;
          int cy = y + 15;
          my_lcd.Draw_Line(cx - 2, cy, cx, cy + 6);
          my_lcd.Draw_Line(cx, cy + 6, cx + 3, cy - 4);
          my_lcd.Draw_Line(cx + 3, cy - 4, cx + 12, cy - 4);
        } else {
          int text_x = x + 15 + (BUTTON_W - label.length() * 12) / 2;
          int text_y = y + (BUTTON_H - 16) / 2;
          my_lcd.Print_String(label, text_x, text_y);
        }
      }
    }
  }
}

// Draw window frame and header
void drawWindow() {
  my_lcd.Fill_Screen(WHITE);
  drawThickRectangle(5, 5, 235, 315, DARK_BLUE, 3);
  my_lcd.Set_Draw_color(ORANGE);
  my_lcd.Fill_Rectangle(5, 5, 235, 30);
  my_lcd.Set_Text_colour(WHITE);
  my_lcd.Set_Text_Back_colour(ORANGE);
  my_lcd.Set_Text_Size(2);
  my_lcd.Print_String("Graph Plotter", 10, 8);
}

// Draw input box for equation
void drawInputBox(bool isGraphMode = false) {
  int yPosition = isGraphMode ? 35 : 35; // Keep same Y position for both modes
  int height = 30;
  
  my_lcd.Set_Draw_color(GRAY);
  my_lcd.Fill_Rectangle(10, yPosition, 230, yPosition + height);
  my_lcd.Set_Text_Back_colour(GRAY);
  my_lcd.Set_Text_colour(BLACK);
  my_lcd.Set_Text_Size(2);
  int centerY = yPosition + (height - 16) / 2;
  my_lcd.Print_String(input, 15, centerY);
}

// Backspace function handling full functions like sin, cos, log
void smartBackspace() {
  if (input.length() == 0) return;
  if (input.endsWith("sin") || input.endsWith("cos") || input.endsWith("log")) {
    input.remove(input.length() - 3);
  } else if (input.endsWith("|")) {
    input.remove(input.length() - 1);
  } else if (input.endsWith("sqrt(")) {
    input.remove(input.length() - 5);
  } else {
    input.remove(input.length() - 1);
  }
}

// Draw graph of the input function
void drawGraph() {
  my_lcd.Fill_Screen(WHITE);

  // Draw title bar
  my_lcd.Set_Draw_color(ORANGE);
  my_lcd.Fill_Rectangle(5, 5, 235, 30);
  my_lcd.Set_Text_colour(WHITE);
  my_lcd.Set_Text_Back_colour(ORANGE);
  my_lcd.Set_Text_Size(2);
  my_lcd.Print_String("Graph Plotter", 10, 8);

  // Draw input box at the top
  drawInputBox(true);

  // Draw axes
  my_lcd.Set_Draw_color(BLACK);
  my_lcd.Draw_Line(20, 160, 220, 160); // x-axis
  my_lcd.Draw_Line(120, 20, 120, 300); // y-axis

  // Draw tick marks and numbers
  for (int i = 40; i < 220; i += 20) {
    my_lcd.Draw_Line(i, 158, i, 162);
    my_lcd.Set_Text_Size(1);
    my_lcd.Set_Text_Back_colour(WHITE);
    my_lcd.Set_Text_colour(BLACK);
    my_lcd.Print_Number_Int((i - 120) / 20, i - 5, 165, 0, ' ', 10);
  }
  for (int i = 40; i < 300; i += 20) {
    my_lcd.Draw_Line(118, i, 122, i);
    my_lcd.Set_Text_Size(1);
    my_lcd.Set_Text_Back_colour(WHITE);
    my_lcd.Set_Text_colour(BLACK);
    my_lcd.Print_Number_Int((160 - i) / 20, 105, i - 5, 0, ' ', 10);
  }

  // Draw function curve
  my_lcd.Set_Draw_color(BLUE);
  float scale = 20.0; // Pixels per unit
  float step = 0.05;  // Step size
  float prevX = -6.0;
  float prevY = calculateY(prevX, input);

  for (float x = -5.95; x <= 6.0; x += step) {
    float y = calculateY(x, input);
    if (isnan(y) || !isfinite(y) || isnan(prevY) || !isfinite(prevY)) {
      prevX = x;
      prevY = y;
      continue;
    }

    int screenX = 120 + round(x * scale);
    int screenY = 160 - round(y * scale);
    int prevScreenX = 120 + round(prevX * scale);
    int prevScreenY = 160 - round(prevY * scale);

    if (prevScreenY >= 20 && prevScreenY <= 300 && screenY >= 20 && screenY <= 300) {
      my_lcd.Draw_Line(prevScreenX, prevScreenY, screenX, screenY);
    }

    prevX = x;
    prevY = y;
  }

  // Draw back button to return to calculator
  my_lcd.Set_Draw_color(RED);
  my_lcd.Fill_Round_Rectangle(10, 280, 40, 310, 5);
  my_lcd.Set_Text_Size(1);
  my_lcd.Set_Text_Back_colour(RED);
  my_lcd.Set_Text_colour(WHITE);
  my_lcd.Print_String("Back", 15, 296);
}

// ------------------- Arduino Setup -------------------
void setup() {
  my_lcd.Init_LCD();  // Initialize LCD
  my_lcd.Set_Rotation(0); // Set rotation
  drawWindow();       // Draw main window
  drawInputBox();     // Draw input box
  drawKeyboard();     // Draw calculator buttons
}

// ------------------- Main Loop -------------------
void loop() {
  TSPoint p = ts.getPoint(); // Get touchscreen input
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);

  if (p.z > MINPRESSURE && p.z < MAXPRESSURE) { // Check valid touch
    int x = map(p.x, TS_MINX, TS_MAXX, my_lcd.Get_Display_Width(), 0);
    int y = map(p.y, TS_MINY, TS_MAXY, 0, my_lcd.Get_Display_Height());

    if (graphMode) {
      // Check back button press
      if (x > 10 && x < 40 && y > 280 && y < 310) {
        graphMode = false;  // Exit graph mode
        drawWindow();
        drawInputBox();
        drawKeyboard();
      }
    } else {
      // Check calculator button presses
      for (int r = 0; r < BUTTON_ROWS; r++) {
        for (int c = 0; c < BUTTON_COLS; c++) {
          String label = buttonLabels[r][c];
          if (label != "") {
            int bx = buttonX(c) + 15;
            int by = buttonY(r);
            if (x > bx && x < bx + BUTTON_W && y > by && y < by + BUTTON_H) {
              if (label == "C") smartBackspace(); // Delete last input
              else if (label == "GO") {           // Enter graph mode
                graphMode = true;
                drawGraph();
              }
              else if (label == "r") input += "sqrt("; // Add sqrt
              else input += label;                     // Add label to input
              drawInputBox(); // Update input box
              delay(200);
            }
          }
        }
      }
    }
  }

}
