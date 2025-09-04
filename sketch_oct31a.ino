#include <M5StickCPlus.h>
#include <RTC.h>
#include <AXP192.h>
#include <MPU6886.h>
#include <Wire.h>

// グローバル変数
float accX = 0, accY = 0, accZ = 0;
int currentState = 0; // 0: ハッピー, 1: サッド, 2: サプライズ, 3: スリーピー, 4: ホット

RTC_TimeTypeDef TimeStruct;
RTC_DateTypeDef DateStruct;

// 状態遷移行列（マルコフ連鎖）
float transitionMatrix[5][5] = {
  {0.5, 0.2, 0.1, 0.1, 0.1}, // ハッピーからの遷移
  {0.3, 0.4, 0.1, 0.1, 0.1}, // サッドからの遷移
  {0.2, 0.2, 0.4, 0.1, 0.1}, // サプライズからの遷移
  {0.1, 0.1, 0.1, 0.6, 0.1}, // スリーピーからの遷移
  {0.1, 0.2, 0.1, 0.1, 0.5}  // ホットからの遷移
};

void setup() {
  M5.begin();
  M5.Lcd.setRotation(3); // 横向きに設定
  M5.MPU6886.Init();     // IMUセンサーの初期化
  M5.Axp.begin();        // 電源管理チップの初期化
  M5.Rtc.begin();        // RTCの初期化

  randomSeed(analogRead(0)); // 乱数シードの設定

  // 最初の表情を表示
  drawHappyFace();
}

void loop() {
  M5.update();

  // センサーの読み取り
  readSensors();

  // 状態の更新
  updateState();

  // 表情の表示
  displayExpression();

  // 2秒ごとに更新
  delay(2000);
}

void readSensors() {
  // 加速度データの取得
  M5.MPU6886.getAccelData(&accX, &accY, &accZ);

  // 温度データの取得（デバイスの内部温度）
  float temperature = M5.Axp.GetTempInAXP192();

  // 時刻の取得
  M5.Rtc.GetTime(&TimeStruct);
  int hour = TimeStruct.Hours;

  // 状態の更新（センサー値に基づく）
  if (abs(accX) > 1.5 || abs(accY) > 1.5 || abs(accZ) > 1.5) {
    currentState = 2; // サプライズ
  } else if (temperature > 35.0) {
    currentState = 4; // ホット
  } else if (hour >= 22 || hour < 6) {
    currentState = 3; // スリーピー
  } else {
    // マルコフ連鎖による状態遷移
    float randVal = random(100) / 100.0;
    float cumulativeProb = 0.0;

    for (int i = 0; i < 5; i++) {
      cumulativeProb += transitionMatrix[currentState][i];
      if (randVal < cumulativeProb) {
        currentState = i;
        break;
      }
    }
  }
}

void updateState() {
  // センサーによる直接的な状態更新はreadSensors内で行う
  // ここでは追加の状態更新が必要な場合に実装
}

void displayExpression() {
  switch (currentState) {
    case 0:
      drawHappyFace();
      break;
    case 1:
      drawSadFace();
      break;
    case 2:
      drawSurprisedFace();
      break;
    case 3:
      drawSleepyFace();
      break;
    case 4:
      drawHotFace();
      break;
    default:
      drawNeutralFace();
      break;
  }
}

void drawHappyFace() {
  M5.Lcd.fillScreen(BLACK);
  // 顔の輪郭
  M5.Lcd.fillCircle(80, 80, 60, YELLOW);
  // 目
  M5.Lcd.fillCircle(60, 60, 10, BLACK);
  M5.Lcd.fillCircle(100, 60, 10, BLACK);
  // 笑顔の口
  M5.Lcd.fillArc(80, 80, 30, 30, 20, 160, BLACK);
}

void drawSadFace() {
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.fillCircle(80, 80, 60, BLUE);
  M5.Lcd.fillCircle(60, 60, 10, BLACK);
  M5.Lcd.fillCircle(100, 60, 10, BLACK);
  // 悲しい口
  M5.Lcd.fillArc(80, 100, 30, 30, 200, 340, BLACK);
}

void drawSurprisedFace() {
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.fillCircle(80, 80, 60, ORANGE);
  M5.Lcd.fillCircle(60, 60, 5, BLACK);
  M5.Lcd.fillCircle(100, 60, 5, BLACK);
  // 驚いた口
  M5.Lcd.fillCircle(80, 100, 10, BLACK);
}

void drawSleepyFace() {
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.fillCircle(80, 80, 60, DARKCYAN);
  // 目（閉じた目）
  M5.Lcd.drawLine(50, 60, 70, 60, BLACK);
  M5.Lcd.drawLine(90, 60, 110, 60, BLACK);
  // 眠そうな口
  M5.Lcd.fillArc(80, 110, 20, 20, 200, 340, BLACK);
}

void drawHotFace() {
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.fillCircle(80, 80, 60, RED);
  M5.Lcd.fillCircle(60, 60, 10, BLACK);
  M5.Lcd.fillCircle(100, 60, 10, BLACK);
  // 開いた口
  M5.Lcd.fillCircle(80, 100, 15, BLACK);
  // 汗
  M5.Lcd.fillTriangle(110, 50, 115, 65, 105, 65, CYAN);
}

void drawNeutralFace() {
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.fillCircle(80, 80, 60, GREEN);
  M5.Lcd.fillCircle(60, 60, 10, BLACK);
  M5.Lcd.fillCircle(100, 60, 10, BLACK);
  // 口（直線）
  M5.Lcd.drawLine(60, 100, 100, 100, BLACK);
}
