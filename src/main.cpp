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
  float x = 95;           // 位置
  float y = 135;
  float vx = 1.5;         // 速度
  float vy = 1.2;
  int size = 50;          // 身体直径
  uint16_t color = TFT_PINK;
  PetState state = STATE_NORMAL;
  unsigned long stateTimer = 0;
  bool eyesOpen = true;
  unsigned long nextBlink = 0;
  int jumpOffset = 0;
};

Pet pet;

// 食物
struct Food {
  float x = 0;
  float y = 0;
  bool active = false;
  unsigned long spawnTime = 0;
};

Food food;

// 串口
String inputBuffer = "";
const size_t MAX_CMD_LENGTH = 128;

// 绘制宠物
void drawPet(int x, int y, uint16_t color, bool eyesOpen, int jumpOffset, PetState state) {
  int drawY = y - jumpOffset;

  // 身体
  tft.fillCircle(x, drawY, pet.size / 2, color);

  // 阴影（落地时）
  if (jumpOffset == 0 && state != STATE_SLEEPING) {
    tft.fillEllipse(x, drawY + pet.size / 2 + 3, pet.size / 3, 4, TFT_DARKGREY);
  }

  // 眼睛
  if (state == STATE_SLEEPING) {
    // 闭眼：两条横线
    tft.drawFastHLine(x - 10, drawY - 4, 8, TFT_BLACK);
    tft.drawFastHLine(x + 2, drawY - 4, 8, TFT_BLACK);
  } else if (eyesOpen) {
    // 睁眼
    tft.fillCircle(x - 6, drawY - 5, 5, TFT_WHITE);
    tft.fillCircle(x + 6, drawY - 5, 5, TFT_WHITE);
    tft.fillCircle(x - 6, drawY - 5, 2, TFT_BLACK);
    tft.fillCircle(x + 6, drawY - 5, 2, TFT_BLACK);
  } else {
    // 眨眼：扁椭圆
    tft.fillEllipse(x - 6, drawY - 5, 6, 2, TFT_WHITE);
    tft.fillEllipse(x + 6, drawY - 5, 6, 2, TFT_WHITE);
  }

  // 嘴巴
  if (state == STATE_EATING) {
    tft.fillCircle(x, drawY + 6, 4, TFT_BLACK);
  } else if (state == STATE_SLEEPING) {
    tft.drawArc(x, drawY + 6, 4, 2, 0, 180, TFT_BLACK, bgColor, false);
  } else {
    tft.fillEllipse(x, drawY + 8, 4, 3, TFT_BLACK);
  }
}

// 擦除宠物区域
void clearPetArea(int x, int y) {
  int clearSize = pet.size + 12;  // 包含阴影和跳跃空间
  tft.fillRect(x - clearSize / 2, y - clearSize / 2 - 40, clearSize, clearSize + 50, bgColor);
}

// 绘制食物
void drawFood() {
  if (food.active) {
    tft.fillCircle(food.x, food.y, 5, TFT_GREEN);
    tft.drawCircle(food.x, food.y, 7, TFT_LIGHTGREY);
  }
}

// 绘制 Zzz（睡眠时）
void drawZzz(int x, int y) {
  static unsigned long lastZ = 0;
  static int zOffset = 0;

  if (millis() - lastZ > 800) {
    lastZ = millis();
    zOffset = (zOffset + 1) % 3;
  }

  int zx = x + pet.size / 2 + 5 + zOffset * 8;
  int zy = y - pet.size / 2 - 10 - zOffset * 10;

  tft.setTextColor(TFT_WHITE, bgColor);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("Z", zx, zy, 2);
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
      // 抛物线跳跃
      float t = elapsed / 250.0;  // 0 ~ 2
      pet.jumpOffset = (int)(30 * t - 7.5 * t * t);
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

  drawTitle();

  randomSeed(analogRead(0));
  pet.nextBlink = millis() + random(1000, 3000);
}

void loop() {
  processSerial();

  // 保存旧位置用于擦除
  int oldX = (int)pet.x;
  int oldY = (int)pet.y;

  updatePet();

  int newX = (int)pet.x;
  int newY = (int)pet.y;

  // 只有位置或状态变化时才重绘
  if (oldX != newX || oldY != newY || pet.state != STATE_NORMAL || pet.jumpOffset > 0 || !pet.eyesOpen) {
    clearPetArea(oldX, oldY);
    drawFood();
    drawPet(newX, newY, pet.color, pet.eyesOpen, pet.jumpOffset, pet.state);

    if (pet.state == STATE_SLEEPING) {
      drawZzz(newX, newY);
    }
  }

  delay(30);  // 约 30 FPS
}
