#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite scrollSprite = TFT_eSprite(&tft);

// 滚动文字内容（默认内容，后续可通过串口更新）
String scrollText = ">>> Hello ESP32-2432S028!  Waiting for message...  <<< ";

// 滚动参数
int16_t textX = 240;          // 起始 X（屏幕右侧）
int16_t textY = 20;           // 在 sprite 内的垂直位置
int16_t scrollY = 135;        // sprite 在屏幕上的 Y 位置
int16_t speed = 2;            // 每次左移像素
uint16_t textColor = TFT_YELLOW;
uint16_t bgColor = TFT_BLACK;

// 串口命令相关
String inputBuffer = "";
const size_t MAX_CMD_LENGTH = 256;

// 处理串口命令
// 协议：CMD:VALUE\n
//   TEXT:hello world   -> 更新滚动文字
//   SPEED:3            -> 更新滚动速度
//   CLEAR              -> 清空滚动文字
//   LIST:item1|item2   -> （预留）后续用于列表更新
void handleCommand(const String& cmd, const String& value) {
  if (cmd == "TEXT") {
    scrollText = value;
    textX = tft.width();  // 新文字从右侧重新进入
    Serial.println("OK:TEXT");
  }
  else if (cmd == "SPEED") {
    int newSpeed = value.toInt();
    if (newSpeed > 0 && newSpeed <= 50) {
      speed = newSpeed;
      Serial.println("OK:SPEED");
    } else {
      Serial.println("ERR:SPEED_RANGE");
    }
  }
  else if (cmd == "CLEAR") {
    scrollText = "";
    Serial.println("OK:CLEAR");
  }
  else if (cmd == "LIST") {
    // 预留：后续项目用于在 ESP32 上显示列表
    Serial.println("OK:LIST_RESERVED");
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
        int sepIndex = inputBuffer.indexOf(':');

        if (sepIndex >= 0) {
          String cmd = inputBuffer.substring(0, sepIndex);
          String value = inputBuffer.substring(sepIndex + 1);
          handleCommand(cmd, value);
        } else {
          // 没有命令前缀时，默认当作 TEXT 处理
          handleCommand("TEXT", inputBuffer);
        }
      }

      inputBuffer = "";
    }
    else if (c != '\r') {
      inputBuffer += c;

      if (inputBuffer.length() > MAX_CMD_LENGTH) {
        inputBuffer = "";
        Serial.println("ERR:TOO_LONG");
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("ESP32-2432S028 Wired Message Ready");

  // 初始化显示屏
  tft.init();
  tft.setRotation(0);               // 0: 竖屏 240x320
  tft.fillScreen(bgColor);
  tft.setSwapBytes(true);

  // 开启背光
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // 创建滚动区域 sprite（宽=屏幕宽，高=40）
  scrollSprite.createSprite(tft.width(), 40);
  scrollSprite.fillSprite(bgColor);

  // 顶部固定标题
  tft.setTextColor(TFT_CYAN, bgColor);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("ESP32-2432S028", tft.width() / 2, 80, 4);
  tft.setTextColor(TFT_WHITE, bgColor);
  tft.drawString("Wired Message", tft.width() / 2, 115, 2);
}

void loop() {
  processSerial();

  // 清屏 sprite
  scrollSprite.fillSprite(bgColor);

  // 在 sprite 中绘制文字
  scrollSprite.setTextColor(textColor);
  scrollSprite.setTextDatum(ML_DATUM);  // 左中对齐
  scrollSprite.setTextSize(1);
  scrollSprite.drawString(scrollText.c_str(), textX, textY, 4);

  // 将 sprite 推到屏幕
  scrollSprite.pushSprite(0, scrollY);

  // 更新位置
  textX -= speed;

  // 获取文字宽度，完全移出左侧后回到右侧
  int16_t textWidth = scrollSprite.textWidth(scrollText.c_str(), 4);
  if (textX < -textWidth) {
    textX = tft.width();
  }

  delay(20);  // 控制刷新率
}
