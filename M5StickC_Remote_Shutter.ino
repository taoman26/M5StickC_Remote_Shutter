#include <M5StickC.h>
#include <BleCombo.h>
#include <BLEDevice.h>

BleComboKeyboard keyboard("M5StickC Shutter", "M5Stack", 100);

const int LONG_PRESS_MS = 500;
unsigned long pressStart = 0;
bool isLongPressing = false;
bool wasConnected = false;
unsigned long bothButtonsStart = 0;
bool bothButtonsLongPress = false;

int getBatteryPercentage() {
  float vbat = M5.Axp.GetVbatData() * 1.1 / 1000.0;
  int pct = (int)(100.0 * ((vbat - 3.0) / (4.07 - 3.0)));
  return max(0, min(100, pct));
}

void drawStatusUI() {
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.setTextColor(WHITE);
  M5.Lcd.setTextSize(2);
  M5.Lcd.setCursor(10, 10);
  
  if (keyboard.isConnected()) {
    M5.Lcd.fillCircle(145, 10, 5, GREEN);
    M5.Lcd.print("READY");
  } else {
    M5.Lcd.fillCircle(145, 10, 5, RED);
    M5.Lcd.print("PAIR");
  }
  
  M5.Lcd.setCursor(10, 35);
  M5.Lcd.printf("BAT:%d%%", getBatteryPercentage());
}

void resetPairing() {
  // ペアリング情報をリセット
  M5.Lcd.fillScreen(BLUE);
  M5.Lcd.setTextColor(WHITE);
  M5.Lcd.setTextSize(2);
  M5.Lcd.setCursor(10, 20);
  M5.Lcd.println("RESET...");
  
  keyboard.end();
  delay(500);
  BLEDevice::deinit(true);  // ペアリング情報削除
  delay(1000);
  BLEDevice::init("M5StickC Shutter");
  delay(500);
  keyboard.begin();
  delay(500);
  BLEDevice::getAdvertising()->start();  // アドバタイジング明示的開始
  
  M5.Lcd.fillScreen(BLUE);
  M5.Lcd.setCursor(10, 20);
  M5.Lcd.println("DONE!");
  delay(2000);
}

void setup() {
  M5.begin();
  M5.Lcd.setRotation(1);
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.setTextColor(WHITE);
  M5.Lcd.setTextSize(2);
  M5.Lcd.println("BLE Shutter");
  M5.Lcd.println("Connecting...");
  
  keyboard.begin();
}

void loop() {
  M5.update();

  drawStatusUI();

  // 接続状態の変化を検知
  bool isConnected = keyboard.isConnected();
  
  if (wasConnected && !isConnected) {
    // 接続が切れた → 強力なリセット＆アドバタイジング再開
    delay(500);
    keyboard.end();
    delay(500);
    keyboard.begin();
    delay(500);
    BLEDevice::getAdvertising()->start();
    delay(500);
  }
  
  wasConnected = isConnected;

  // BtnA + BtnB 同時押しでペアリングリセット
  if (M5.BtnA.isPressed() && M5.BtnB.isPressed()) {
    if (!bothButtonsLongPress && bothButtonsStart == 0) {
      bothButtonsStart = millis();
    }
    
    if (!bothButtonsLongPress && millis() - bothButtonsStart > 2000) {
      bothButtonsLongPress = true;
      resetPairing();
    }
  } else {
    bothButtonsStart = 0;
    bothButtonsLongPress = false;
  }

  if (!isConnected) {
    delay(500);
    return;
  }

  // ボタンA（ボリュームアップ）
  if (M5.BtnA.wasPressed()) {
    pressStart = millis();
    isLongPressing = false;
  }

  if (M5.BtnA.isPressed()) {
    if (!isLongPressing && millis() - pressStart > LONG_PRESS_MS) {
      isLongPressing = true;
      M5.Lcd.fillScreen(RED);
      drawStatusUI();
    }

    if (isLongPressing) {
      keyboard.write(KEY_MEDIA_VOLUME_UP);
      delay(150);
    }
  }

  if (M5.BtnA.wasReleased()) {
    if (!isLongPressing) {
      keyboard.write(KEY_MEDIA_VOLUME_UP);
    }
    isLongPressing = false;
  }

  // ボタンB（ボリュームダウン）
  if (M5.BtnB.wasPressed()) {
    keyboard.write(KEY_MEDIA_VOLUME_DOWN);
  }

  delay(50);
}
