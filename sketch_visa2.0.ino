#include <Keyboard.h>
#include <Mouse.h>

const int safetyPin = 2; 

void setup() {
  pinMode(safetyPin, INPUT_PULLUP);
  delay(3000);

  if (digitalRead(safetyPin) == LOW) return;

  Keyboard.begin();
  Mouse.begin();

  openPaintWin11();
  
  // 1. Configurar Azul VISA (#1A1F71)
  setPaintWin11Color("1A1F71");
  drawBlueLetters();

  // 2. Configurar Amarillo VISA (#F9A519)
  setPaintWin11Color("F9A519");
  drawYellowAccent();

  Mouse.end();
  Keyboard.end();
}

void loop() {}

// --- CONTROL DE TECLADO Y RATÓN ---

void typeText(const char* txt) {
  Keyboard.print(txt);
  delay(50);
}

void pressKey(uint8_t k) {
  Keyboard.write(k);
  delay(80);
}

void resetMouseOrigin() {
  for (int i = 0; i < 45; i++) {
    Mouse.move(-100, -100, 0);
    delay(4);
  }
}

void moveTo(int targetX, int targetY, int &curX, int &curY) {
  int dx = targetX - curX;
  int dy = targetY - curY;
  int steps = max(abs(dx), abs(dy)) / 4;
  if (steps < 1) steps = 1;

  float stepX = (float)dx / steps;
  float stepY = (float)dy / steps;

  for (int i = 1; i <= steps; i++) {
    int nextX = curX + round(stepX * i);
    int nextY = curY + round(stepY * i);
    int moveX = nextX - (curX + round(stepX * (i - 1)));
    int moveY = nextY - (curY + round(stepY * (i - 1)));
    Mouse.move(moveX, moveY, 0);
    delay(3);
  }
  curX = targetX;
  curY = targetY;
}

// Aumentamos nodes[20] para soportar polígonos curvos de alta resolución sin cortes
void drawFilledPoly(int pts[][2], int n, int &curX, int &curY) {
  // 1. Trazar contorno suave
  moveTo(pts[0][0], pts[0][1], curX, curY);
  Mouse.press(MOUSE_LEFT);
  for (int i = 1; i < n; i++) {
    moveTo(pts[i][0], pts[i][1], curX, curY);
  }
  moveTo(pts[0][0], pts[0][1], curX, curY);
  Mouse.release(MOUSE_LEFT);
  delay(40);

  // 2. Rellenar interior (scanline)
  int minY = 1000, maxY = 0;
  for (int i = 0; i < n; i++) {
    if (pts[i][1] < minY) minY = pts[i][1];
    if (pts[i][1] > maxY) maxY = pts[i][1];
  }

  for (int y = minY + 1; y < maxY; y += 2) {
    int nodes[20], nodeCount = 0;
    int j = n - 1;
    for (int i = 0; i < n; i++) {
      if ((pts[i][1] < y && pts[j][1] >= y) || (pts[j][1] < y && pts[i][1] >= y)) {
        if (nodeCount < 20) {
          nodes[nodeCount++] = pts[i][0] + (float)(y - pts[i][1]) / (pts[j][1] - pts[i][1]) * (pts[j][0] - pts[i][0]);
        }
      }
      j = i;
    }
    for (int i = 0; i < nodeCount - 1; i++) {
      for (int k = i + 1; k < nodeCount; k++) {
        if (nodes[i] > nodes[k]) {
          int tmp = nodes[i]; nodes[i] = nodes[k]; nodes[k] = tmp;
        }
      }
    }
    for (int i = 0; i < nodeCount; i += 2) {
      if (i + 1 < nodeCount && nodes[i + 1] - nodes[i] > 1) {
        moveTo(nodes[i], y, curX, curY);
        Mouse.press(MOUSE_LEFT);
        moveTo(nodes[i + 1], y, curX, curY);
        Mouse.release(MOUSE_LEFT);
      }
    }
  }
}

// Función auxiliar para agregar puntos de una curva Bézier cúbica al polígono
void addBezier(int poly[][2], int &idx, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, int segments) {
  for (int i = 1; i <= segments; i++) {
    float t = (float)i / segments;
    float u = 1.0 - t;
    float tt = t * t;
    float uu = u * u;
    float uuu = uu * u;
    float ttt = tt * t;

    poly[idx][0] = round(uuu * x0 + 3 * uu * t * x1 + 3 * u * tt * x2 + ttt * x3);
    poly[idx][1] = round(uuu * y0 + 3 * uu * t * y1 + 3 * u * tt * y2 + ttt * y3);
    idx++;
  }
}

void drawSmoothS(int &curX, int &curY) {
  int polyS[46][2];
  int idx = 0;

  // Punto inicial: extremo superior derecho de la S
  polyS[idx][0] = 594; polyS[idx][1] = 285; idx++;

  // 1. Arco superior exterior (de derecha a izquierda hasta la panza izquierda)
  addBezier(polyS, idx, 594, 285,  550, 273,  482, 276,  475, 324, 10);

  // 2. Diagonal central exterior hacia la panza inferior derecha
  addBezier(polyS, idx, 475, 324,  472, 355,  545, 368,  543, 392, 8);

  // 3. Base inferior exterior (curva hacia la cola inferior izquierda)
  addBezier(polyS, idx, 543, 392,  540, 412,  492, 410,  462, 398, 6);

  // 4. Corte recto diagonal de la cola inferior
  polyS[idx][0] = 452; polyS[idx][1] = 434; idx++;

  // 5. Arco inferior exterior (de izquierda a derecha)
  addBezier(polyS, idx, 452, 434,  495, 451,  582, 450,  592, 396, 10);

  // 6. Diagonal central interior subiendo hacia la curva superior
  addBezier(polyS, idx, 592, 396,  598, 354,  522, 342,  525, 321, 8);

  // 7. Techo interior superior hasta el corte superior derecho
  addBezier(polyS, idx, 525, 321,  528, 305,  566, 307,  585, 316, 3);

  drawFilledPoly(polyS, idx, curX, curY);
}

// --- INTEGRACIÓN CON PAINT ---

void openPaintWin11() {
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press('r');
  delay(150);
  Keyboard.releaseAll();
  delay(600);

  typeText("mspaint");
  pressKey(KEY_RETURN);
  delay(2200); // Esperar que cargue

  // Maximizar ventana con Win + Flecha Arriba
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press(KEY_UP_ARROW);
  delay(150);
  Keyboard.releaseAll();
  delay(600);

  // Aumentar grosor del pincel (Ctrl + '+')
  for (int i = 0; i < 3; i++) {
    Keyboard.press(KEY_LEFT_CTRL);
    Keyboard.press(KEY_KP_PLUS);
    delay(60);
    Keyboard.releaseAll();
  }
}

void setPaintWin11Color(const char* hexCode) {
  int curX = 0, curY = 0;
  resetMouseOrigin();

  // 1. Hacer clic en el círculo arcoíris "Edit colors"
  moveTo(1047, 105, curX, curY);
  Mouse.click(MOUSE_LEFT);
  delay(800); // Esperar a que abra el cuadro flotante de edición de colores

  // 2. Navegar hasta el campo Hexadecimal (#)
  for (int i = 0; i < 2; i++) {
    Keyboard.press(KEY_TAB);
    delay(60);
    Keyboard.releaseAll();
    delay(80);
  }

  // Seleccionar todo el contenido de la caja Hex (Ctrl + A) y escribir el nuevo código
  Keyboard.press(KEY_LEFT_CTRL);
  Keyboard.press('a');
  delay(60);
  Keyboard.releaseAll();
  delay(80);

  typeText(hexCode); // Escribe "1A1F71" o "F9A519"
  delay(150);

  // 3. Confirmar y cerrar con ENTER
  Keyboard.write(KEY_RETURN);
  delay(500);
}

// --- TRAZADO EN PANTALLA ---

void drawBlueLetters() {
  int curX = 0, curY = 0;
  resetMouseOrigin();

  // 1. LETRA V
  int polyV[7][2] = {
    {220, 280}, {265, 280}, {298, 395}, {345, 280},
    {392, 280}, {318, 445}, {270, 445}
  };
  drawFilledPoly(polyV, 7, curX, curY);

  // 2. LETRA I
  int polyI[4][2] = {
    {412, 280}, {456, 280}, {428, 445}, {384, 445}
  };
  drawFilledPoly(polyI, 4, curX, curY);

  // 3. LETRA S 
  drawSmoothS(curX, curY);

  // 4. LETRA A
  int polyALeft[4][2] = {
    {662, 280}, {702, 280}, {638, 445}, {592, 445}
  };
  drawFilledPoly(polyALeft, 4, curX, curY);

  int polyARight[4][2] = {
    {662, 280}, {702, 280}, {738, 445}, {694, 445}
  };
  drawFilledPoly(polyARight, 4, curX, curY);

  int polyABar[4][2] = {
    {640, 385}, {705, 385}, {712, 412}, {632, 412}
  };
  drawFilledPoly(polyABar, 4, curX, curY);
}

void drawYellowAccent() {
  int curX = 0, curY = 0;
  resetMouseOrigin();

  // 5. ACENTO SUPERIOR DE LA V (#F9A519)
  int polyAccent[7][2] = {
    {175, 280}, {265, 280}, {291, 360}, {272, 346}, {260, 327}, {244, 312}, {230, 310}
  };
  drawFilledPoly(polyAccent, 7, curX, curY);
}