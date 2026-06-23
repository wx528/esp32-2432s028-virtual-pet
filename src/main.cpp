#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

// 屏幕与颜色
const uint16_t bgColor = TFT_BLACK;
const uint16_t titleColor = TFT_CYAN;

// 宠物状态
enum PetState {
  STATE_NORMAL,
  STATE_SLEEPING,
  STATE_EATING,
  STATE_JUMPING
};

// 宠物属性
struct Pet {
  float x = 95;
  float y = 135;
  float vx = 1.5;
  float vy = 1.2;
  int size = 50;
  uint16_t color = TFT_PINK;
  PetState state = STATE_NORMAL;
  unsigned long stateTimer = 0;
  bool eyesOpen = true;
  unsigned long nextBlink = 0;
  int jumpOffset = 0;

  // 上一帧实际绘制位置（用于擦除）
  int lastDrawX = -1;
  int lastDrawY = -1;
};

Pet pet;

// 食物
struct Food {
  float x = 0;
  float y = 0;
  bool active = false;
  bool wasActive = false;
  unsigned long spawnTime = 0;
};

Food food;

// 串口
String inputBuffer = "";
const size_t MAX_CMD_LENGTH = 128;

// 宠物 sprite：在内存中绘制，然后一次性推送到屏幕，避免闪烁和撕裂
// sprite 大小需要覆盖身体、跳跃高度、阴影
const int SPRITE_W = 80;
const int SPRITE_H = 110;
TFT_eSprite petSprite = TFT_eSprite(&tft);

// 绘制宠物到 sprite（sprite 坐标系）
// sprite 中心为 (SPRITE_W/2, SPRITE_H/2 + 20)，给跳跃留出上方空间
void drawPetToSprite(uint16_t color, bool eyesOpen, int jumpOffset, PetState state) {
  int cx = SPRITE_W / 2;
  int cy = SPRITE_H / 2 + 20 - jumpOffset;  // 身体中心

  petSprite.fillSprite(bgColor);

  // 阴影（落地时）
  if (jumpOffset == 0 && state != STATE_SLEEPING) {
    petSprite.fillEllipse(cx, cy + pet.size / 2 + 4, pet.size / 3, 4, TFT_DARKGREY);
  }

  // 身体
  petSprite.fillCircle(cx, cy, pet.size / 2, color);

  // 眼睛
  if (state == STATE_SLEEPING) {
    petSprite.drawFastHLine(cx - 10, cy - 4, 8, TFT_BLACK);
    petSprite.drawFastHLine(cx + 2, cy - 4, 8, TFT_BLACK);
  } else if (eyesOpen) {
    petSprite.fillCircle(cx - 6, cy - 5, 5, TFT_WHITE);
    petSprite.fillCircle(cx + 6, cy - 5, 5, TFT_WHITE);
    petSprite.fillCircle(cx - 6, cy - 5, 2, TFT_BLACK);
    petSprite.fillCircle(cx + 6, cy - 5, 2, TFT_BLACK);
  } else {
    petSprite.fillEllipse(cx - 6, cy - 5, 6, 2, TFT_WHITE);
    petSprite.fillEllipse(cx + 6, cy - 5, 6, 2, TFT_WHITE);
  }

  // 嘴巴
  if (state == STATE_EATING) {
    petSprite.fillCircle(cx, cy + 6, 4, TFT_BLACK);
  } else if (state == STATE_SLEEPING) {
    petSprite.drawArc(cx, cy + 6, 4, 2, 0, 180, TFT_BLACK, bgColor, false);
  } else {
    petSprite.fillEllipse(cx, cy + 8, 4, 3, TFT_BLACK);
  }

  // 睡眠 Zzz
  if (state == STATE_SLEEPING) {
    petSprite.setTextColor(TFT_WHITE, bgColor);
    petSprite.setTextDatum(TL_DATUM);
    petSprite.drawString("Z", cx + pet.size / 2 + 8, cy - pet.size / 2 - 8, 2);
  }
}

// 擦除上一帧宠物区域
void clearPetArea(int x, int y) {
  if (x < 0 || y < 0) return;
  tft.fillRect(x - SPRITE_W / 2, y - SPRITE_H / 2, SPRITE_W, SPRITE_H, bgColor);
}

// 推送宠物 sprite 到屏幕
void pushPetSprite(int x, int y) {
  petSprite.pushSprite(x - SPRITE_W / 2, y - SPRITE_H / 2);
}

// 绘制食物
void drawFood() {
  if (food.active) {
    tft.fillCircle(food.x, food.y, 5, TFT_GREEN);
    tft.drawCircle(food.x, food.y, 7, TFT_LIGHTGREY);
  }
}

// 擦除食物区域
void clearFoodArea() {
  tft.fillRect(food.x - 10, food.y - 10, 20, 20, bgColor);
}

// 绘制标题
void drawTitle() {
  tft.setTextColor(titleColor, bgColor);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Virtual Pet", tft.width() / 2, 18, 4);
}

// 处理命令
void handleCommand(const String& cmd, const String& value) {
  if (cmd == "JUMP") {
    if (pet.state != STATE_JUMPING) {
      pet.state = STATE_JUMPING;
      pet.stateTimer = millis();
      pet.jumpOffset = 0;
      Serial.println("OK:JUMP");
    }
  }
  else if (cmd == "FEED") {
    pet.state = STATE_EATING;
    pet.stateTimer = millis();
    food.x = random(20, tft.width() - 20);
    food.y = random(60, tft.height() - 40);
    food.active = true;
    food.wasActive = true;
    food.spawnTime = millis();
    Serial.println("OK:FEED");
  }
  else if (cmd == "SLEEP") {
    pet.state = STATE_SLEEPING;
    pet.stateTimer = millis();
    Serial.println("OK:SLEEP");
  }
  else if (cmd == "WAKE") {
    pet.state = STATE_NORMAL;
    food.active = false;
    Serial.println("OK:WAKE");
  }
  else if (cmd == "COLOR") {
    long colorValue = strtol(value.c_str(), NULL, 16);
    if (colorValue > 0) {
      pet.color = (uint16_t)colorValue;
      Serial.println("OK:COLOR");
    } else {
      Serial.println("ERR:BAD_COLOR");
    }
  }
  else if (cmd == "SPEED") {
    int speed = value.toInt();
    if (speed >= 1 && speed <= 10) {
      float f = speed / 2.0;
      pet.vx = (pet.vx > 0 ? 1 : -1) * f;
      pet.vy = (pet.vy > 0 ? 1 : -1) * f;
      Serial.println("OK:SPEED");
    } else {
      Serial.println("ERR:SPEED_RANGE");
    }
  }
  else {
    Serial.println("ERR:UNKNOWN_CMD");
  }
}

void processSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      inputBuffer.trim();
      if (inputBuffer.length() > 0) {
        int sep = inputBuffer.indexOf(':');
        if (sep > 0) {
          handleCommand(inputBuffer.substring(0, sep), inputBuffer.substring(sep + 1));
        } else {
          handleCommand(inputBuffer, "");
        }
      }
      inputBuffer = "";
    } else if (c != '\r') {
      inputBuffer += c;
      if (inputBuffer.length() > MAX_CMD_LENGTH) {
        inputBuffer = "";
        Serial.println("ERR:TOO_LONG");
      }
    }
  }
}

// 更新宠物状态和位置
void updatePet() {
  unsigned long now = millis();

  // 眨眼
  if (now > pet.nextBlink) {
    pet.eyesOpen = !pet.eyesOpen;
    pet.nextBlink = now + (pet.eyesOpen ? random(2000, 5000) : 150);
  }

  // 跳跃动画
  if (pet.state == STATE_JUMPING) {
    unsigned long elapsed = now - pet.stateTimer;
    if (elapsed < 500) {
      float t = elapsed / 250.0;
      pet.jumpOffset = (int)(30 * t - 7.5 * t * t);
      if (pet.jumpOffset < 0) pet.jumpOffset = 0;
    } else {
      pet.state = STATE_NORMAL;
      pet.jumpOffset = 0;
    }
  }

  // 进食状态超时
  if (pet.state == STATE_EATING && now - pet.stateTimer > 3000) {
    pet.state = STATE_NORMAL;
    food.active = false;
  }

  // 移动
  if (pet.state != STATE_SLEEPING && pet.state != STATE_JUMPING) {
    pet.x += pet.vx;
    pet.y += pet.vy;

    // 边界反弹
    int radius = pet.size / 2;
    if (pet.x < radius) { pet.x = radius; pet.vx = -pet.vx; }
    if (pet.x > tft.width() - radius) { pet.x = tft.width() - radius; pet.vx = -pet.vx; }
    if (pet.y < 50 + radius) { pet.y = 50 + radius; pet.vy = -pet.vy; }
    if (pet.y > tft.height() - radius - 10) { pet.y = tft.height() - radius - 10; pet.vy = -pet.vy; }

    // 吃食物：靠近食物时吃掉
    if (food.active) {
      float dx = food.x - pet.x;
      float dy = food.y - pet.y;
      float dist = sqrt(dx * dx + dy * dy);
      if (dist > 5) {
        pet.vx = (dx / dist) * abs(pet.vx);
        pet.vy = (dy / dist) * abs(pet.vy);
      }
      if (dist < 10) {
        food.active = false;
        pet.state = STATE_NORMAL;
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("ESP32-2432S028 Virtual Pet Ready");

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(bgColor);
  tft.setSwapBytes(true);

  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // 创建宠物 sprite（使用 16 位色）
  petSprite.createSprite(SPRITE_W, SPRITE_H);
  petSprite.fillSprite(bgColor);

  drawTitle();

  randomSeed(analogRead(0));
  pet.nextBlink = millis() + random(1000, 3000);

  // 初始化上一帧位置
  pet.lastDrawX = (int)pet.x;
  pet.lastDrawY = (int)pet.y;

  // 初始绘制
  drawPetToSprite(pet.color, pet.eyesOpen, pet.jumpOffset, pet.state);
  pushPetSprite(pet.lastDrawX, pet.lastDrawY);
}

void loop() {
  processSerial();

  int oldDrawX = pet.lastDrawX;
  int oldDrawY = pet.lastDrawY;

  updatePet();

  int newDrawX = (int)pet.x;
  int newDrawY = (int)pet.y;

  // 1. 擦除上一帧宠物区域
  clearPetArea(oldDrawX, oldDrawY);

  // 2. 如果食物之前存在但现在消失，擦除食物
  if (food.wasActive && !food.active) {
    clearFoodArea();
    food.wasActive = false;
  }

  // 3. 在 sprite 中绘制当前宠物（原子操作，不会有中间状态显示在屏幕上）
  drawPetToSprite(pet.color, pet.eyesOpen, pet.jumpOffset, pet.state);

  // 4. 一次性推送 sprite 到屏幕
  pushPetSprite(newDrawX, newDrawY);

  // 5. 绘制食物（食物不放进 sprite，因为它在独立位置）
  if (food.active) {
    drawFood();
    food.wasActive = true;
  }

  // 6. 记录当前绘制位置
  pet.lastDrawX = newDrawX;
  pet.lastDrawY = newDrawY;

  delay(25);  // 约 40 FPS
}
