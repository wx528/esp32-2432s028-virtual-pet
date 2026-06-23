#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

// 屏幕配置
const uint16_t bgColor = TFT_BLACK;
const uint16_t titleColor = TFT_CYAN;
const uint16_t textColor = TFT_WHITE;
const uint16_t lineNumColor = TFT_YELLOW;

// 10 行消息显示
const uint8_t MAX_LINES = 10;
String lines[MAX_LINES];

// 显示布局
const int16_t lineStartY = 40;       // 第一行起始 Y
const int16_t lineHeight = 28;       // 每行高度
const int16_t lineNumX = 5;          // 行号 X 位置
const int16_t textStartX = 35;       // 文字起始 X
const uint8_t textFont = 2;          // 字体 2，约 16px，适合 10 行

// 串口命令相关
String inputBuffer = "";
const size_t MAX_CMD_LENGTH = 256;

// 清屏并绘制标题
void drawTitle() {
  tft.setTextColor(titleColor, bgColor);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("ESP32-2432S028", tft.width() / 2, 18, 4);
}

// 绘制单行
void drawLine(uint8_t index) {
  int16_t y = lineStartY + index * lineHeight;

  // 先擦除这一行区域
  tft.fillRect(0, y, tft.width(), lineHeight, bgColor);

  // 绘制行号（1-based）
  tft.setTextColor(lineNumColor, bgColor);
  tft.setTextDatum(TL_DATUM);
  char numStr[4];
  snprintf(numStr, sizeof(numStr), "%2d", index + 1);
  tft.drawString(numStr, lineNumX, y + 6, textFont);

  // 绘制文字内容
  tft.setTextColor(textColor, bgColor);
  tft.drawString(lines[index].c_str(), textStartX, y + 6, textFont);
}

// 重绘所有行
void redrawAllLines() {
  for (uint8_t i = 0; i < MAX_LINES; i++) {
    drawLine(i);
  }
}

// 解析并执行命令
// 协议：
//   TEXT:<line>:<content>   更新第 line 行文字（line 为 1~10）
//   CLEAR:<line>            清空第 line 行
//   CLEAR                   清空所有行
void handleCommand(const String& cmd, const String& lineStr, const String& value) {
  uint8_t lineIndex = lineStr.toInt();

  if (lineIndex < 1 || lineIndex > MAX_LINES) {
    Serial.println("ERR:LINE_RANGE:" + lineStr);
    return;
  }

  uint8_t idx = lineIndex - 1;  // 转为 0-based

  if (cmd == "TEXT") {
    lines[idx] = value;
    drawLine(idx);
    Serial.println("OK:TEXT:" + lineStr);
  }
  else if (cmd == "CLEAR") {
    lines[idx] = "";
    drawLine(idx);
    Serial.println("OK:CLEAR:" + lineStr);
  }
  else {
    Serial.println("ERR:UNKNOWN_CMD:" + cmd);
  }
}

void handleClearAll() {
  for (uint8_t i = 0; i < MAX_LINES; i++) {
    lines[i] = "";
  }
  redrawAllLines();
  Serial.println("OK:CLEAR_ALL");
}

void processSerial() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n') {
      inputBuffer.trim();

      if (inputBuffer.length() > 0) {
        // 处理 CLEAR（无参数）
        if (inputBuffer == "CLEAR") {
          handleClearAll();
          inputBuffer = "";
          continue;
        }

        // 分割命令、行号、内容
        int firstColon = inputBuffer.indexOf(':');

        if (firstColon > 0) {
          String cmd = inputBuffer.substring(0, firstColon);
          String rest = inputBuffer.substring(firstColon + 1);

          int secondColon = rest.indexOf(':');

          if (secondColon >= 0) {
            String lineStr = rest.substring(0, secondColon);
            String value = rest.substring(secondColon + 1);
            handleCommand(cmd, lineStr, value);
          } else {
            // 只有命令和行号，例如 CLEAR:3
            if (cmd == "CLEAR") {
              handleCommand("CLEAR", rest, "");
            } else {
              Serial.println("ERR:MISSING_VALUE:" + cmd);
            }
          }
        } else {
          Serial.println("ERR:BAD_FORMAT");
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
  Serial.println("ESP32-2432S028 List Display Ready");

  // 初始化显示屏
  tft.init();
  tft.setRotation(0);  // 竖屏 240x320
  tft.fillScreen(bgColor);
  tft.setSwapBytes(true);

  // 开启背光
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // 绘制标题
  drawTitle();

  // 初始化默认文字
  for (uint8_t i = 0; i < MAX_LINES; i++) {
    lines[i] = "Waiting...";
  }

  redrawAllLines();
}

void loop() {
  processSerial();
  delay(10);  // 小幅延时，减少 CPU 占用
}
