#include <M5Unified.h>

LGFX_Sprite canvas(&M5.Display);

// Размеры экрана и параметры игры
int screenW = 0;
int screenH = 0;

float birdY = 0;
float birdVy = 0;
const int birdX = 36;
const int birdR = 7;

const float gravity = 0.32f;
const float jumpImpulse = -5.2f;

const int pipeW = 24;
const int pipeGap = 54;
const float pipeSpeed = 1.8f;

int pipeX = 0;
int gapTop = 0;
int score = 0;
bool scoredThisPipe = false;

enum GameState { STATE_READY, STATE_PLAYING, STATE_GAMEOVER };
GameState state = STATE_READY;

void resetPipe() {
  pipeX = screenW + 10;
  int minTop = 18;
  int maxTop = screenH - pipeGap - 28;
  if (maxTop < minTop + 10) maxTop = minTop + 10;
  gapTop = random(minTop, maxTop);
  scoredThisPipe = false;
}

void resetGame() {
  birdY = screenH * 0.45f;
  birdVy = 0;
  score = 0;
  resetPipe();
  state = STATE_READY;
}

bool checkCollision() {
  int groundY = screenH - 12;
  if (birdY - birdR <= 0 || birdY + birdR >= groundY) {
    return true;
  }

  // Проверка пересечения круга (птички) с верхней и нижней трубой
  bool inPipeX = (birdX + birdR > pipeX) && (birdX - birdR < pipeX + pipeW);
  if (inPipeX) {
    if (birdY - birdR < gapTop || birdY + birdR > gapTop + pipeGap) {
      return true;
    }
  }
  return false;
}

void drawFrame() {
  canvas.fillScreen(TFT_CYAN);

  // Трубы
  canvas.fillRect(pipeX, 0, pipeW, gapTop, TFT_DARKGREEN);
  canvas.fillRect(pipeX - 2, gapTop - 8, pipeW + 4, 8, TFT_GREEN);

  int bottomPipeY = gapTop + pipeGap;
  int groundY = screenH - 12;
  canvas.fillRect(pipeX, bottomPipeY, pipeW, groundY - bottomPipeY, TFT_DARKGREEN);
  canvas.fillRect(pipeX - 2, bottomPipeY, pipeW + 4, 8, TFT_GREEN);

  // Земля
  canvas.fillRect(0, groundY, screenW, 12, TFT_ORANGE);
  canvas.drawFastHLine(0, groundY, screenW, TFT_BROWN);

  // Птичка
  canvas.fillCircle(birdX, (int)birdY, birdR, TFT_YELLOW);
  canvas.drawCircle(birdX, (int)birdY, birdR, TFT_BLACK);
  canvas.fillCircle(birdX + 3, (int)birdY - 2, 2, TFT_BLACK);

  // Счёт
  canvas.setTextColor(TFT_WHITE, TFT_CYAN);
  canvas.setTextSize(2);
  canvas.setCursor(6, 6);
  canvas.printf("%d", score);

  if (state == STATE_READY) {
    canvas.setTextSize(1);
    canvas.setCursor(screenW / 2 - 42, screenH / 2 - 10);
    canvas.print("BtnA: Jump");
  } else if (state == STATE_GAMEOVER) {
    canvas.fillRect(10, screenH / 2 - 22, screenW - 20, 44, TFT_BLACK);
    canvas.drawRect(10, screenH / 2 - 22, screenW - 20, 44, TFT_WHITE);
    canvas.setTextColor(TFT_RED, TFT_BLACK);
    canvas.setTextSize(2);
    canvas.setCursor(18, screenH / 2 - 16);
    canvas.print("GAME OVER");
    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.setTextSize(1);
    canvas.setCursor(18, screenH / 2 + 8);
    canvas.print("BtnA: Restart");
  }

  canvas.pushSprite(0, 0);
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);

  M5.Display.setRotation(1); // Горизонтальная ориентация
  screenW = M5.Display.width();
  screenH = M5.Display.height();

  canvas.createSprite(screenW, screenH);
  randomSeed(esp_random());
  resetGame();
}

void loop() {
  M5.update();

  bool jumpPressed = M5.BtnA.wasPressed();

  if (state == STATE_READY) {
    if (jumpPressed) {
      state = STATE_PLAYING;
      birdVy = jumpImpulse;
    }
  } else if (state == STATE_PLAYING) {
    if (jumpPressed) {
      birdVy = jumpImpulse;
    }

    birdVy += gravity;
    birdY += birdVy;

    pipeX -= (int)pipeSpeed;
    if (pipeX + pipeW < 0) {
      resetPipe();
    }

    if (!scoredThisPipe && pipeX + pipeW < birdX) {
      score++;
      scoredThisPipe = true;
      M5.Speaker.tone(1200, 40);
    }

    if (checkCollision()) {
      state = STATE_GAMEOVER;
      M5.Speaker.tone(240, 180);
    }
  } else if (state == STATE_GAMEOVER) {
    if (jumpPressed) {
      resetGame();
    }
  }

  drawFrame();
  delay(16); // ~60 FPS потолок
}
