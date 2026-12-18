//===================================================================
/* voice_pat.ino  頭をなでると笑顔になってﾊｰﾄを出し、声でしゃべる
*
*   IoTﾛﾎﾞｯﾄ開発教材
*   @MarA_Elec
*
*   ▼改版履歴
*     2026-12-03  新規作成（07章 head_pat に声を追加）
*
*   表情の形は、ｽﾀｯｸﾁｬﾝの顔のﾗｲﾌﾞﾗﾘ「M5Stack-Avatar」
*   （Shinya Ishikawa, MIT License）の描き方を参考にしています。
*/
//===================================================================
#include <SD.h>                                     // microSDｶｰﾄﾞを使うためのﾗｲﾌﾞﾗﾘ（M5StackChan.hより先に書く）
#include <M5StackChan.h>
//===================================================================

// 顔のﾊﾟｰﾂの位置と大きさ（M5Stack-Avatarと同じ値）
const int EYE_R  = 8;                               // 目の半径
const int EYE_IN = 5;                               // 笑う目の、内側の黒い円の半径
const int EYE_LX = 90;                              // 画面左側の目の中心X
const int EYE_LY = 93;                              // 画面左側の目の中心Y
const int EYE_RX = 230;                             // 画面右側の目の中心X
const int EYE_RY = 96;                              // 画面右側の目の中心Y

// ﾊｰﾄの位置と色、笑顔を続ける時間
const int HEART_X = 275;                                    // ﾊｰﾄの中心X
const int HEART_Y = 40;                                     // ﾊｰﾄの中心Y
const int HEART_COLOR = M5.Display.color565(255, 60, 150);  // ﾊｰﾄの色（赤, 緑, 青）
const unsigned long HAPPY_TIME = 3000;                      // 笑顔を続ける時間（3000ms = 3秒）
const unsigned long FLOW_TIME  = 300;                       // 次のLEDを光らせるまでの時間（0.3秒）

// 声の再生
const int VOLUME  = 64;                                     // 音量（0〜255）
const int WAV_MAX = 100000;                                 // 読み込めるﾌｧｲﾙの大きさ（100000ﾊﾞｲﾄ = 約100KB）

unsigned long gHappyStart = 0;                              // 笑顔になった時間を記憶する
bool gIsHappy = false;                                      // 今、笑顔かどうか
unsigned char gWavData[WAV_MAX];                            // 読み込んだ声のﾌｧｲﾙを入れる配列

// 関数 ===============================================================

// 口（横長の四角） ------------------------
void drawMouth() {

  M5.Display.fillRect(118, 146, 90, 4, WHITE);      // 中心(163,148)、横90×縦4
}

// ふつう --------------------------------
void faceNormal() {

  M5.Display.fillScreen(BLACK);
  M5.Display.fillCircle(EYE_LX, EYE_LY, EYE_R, WHITE);
  M5.Display.fillCircle(EYE_RX, EYE_RY, EYE_R, WHITE);
  drawMouth();
}

// 笑う：目の内側と下半分を黒で隠して「∩」 --
void happyEye(int x, int y) {

  M5.Display.fillCircle(x, y, EYE_R, WHITE);
  M5.Display.fillCircle(x, y, EYE_IN, BLACK);
  M5.Display.fillRect(x - EYE_R, y, EYE_R * 2 + 4, EYE_R + 2, BLACK);
}

// 笑う表情 ------------------------------
void faceHappy() {

  M5.Display.fillScreen(BLACK);
  happyEye(EYE_LX, EYE_LY);
  happyEye(EYE_RX, EYE_RY);
  drawMouth();
}

// ﾊｰﾄ：円2つと三角形1つで描く ------------
void drawHeart(int x, int y) {

  M5.Display.fillCircle(x - 10, y, 12, HEART_COLOR);                              // 左の丸
  M5.Display.fillCircle(x + 10, y, 12, HEART_COLOR);                              // 右の丸
  M5.Display.fillTriangle(x - 21, y + 5, x + 21, y + 5, x, y + 30, HEART_COLOR);  // 下の三角
}

// microSDｶｰﾄﾞの声のﾌｧｲﾙを読み込んで、再生する --
void playVoice(String fileName) {

  File file;                                        // 開いたﾌｧｲﾙ
  int size = 0;                                     // ﾌｧｲﾙの大きさ（ﾊﾞｲﾄ）

  M5.Speaker.stop();                                // 再生中の声があれば止める（配列を上書きするため）

  file = SD.open(fileName);                         // ﾌｧｲﾙを開く
  if (!file) {
    return;                                         // ﾌｧｲﾙが見つからなければ、何もしない
  }
  size = file.size();                               // ﾌｧｲﾙの大きさを調べる
  if (size > WAV_MAX) {
    size = WAV_MAX;                                 // 配列に入りきらない分は読まない
  }
  file.read(gWavData, size);                        // 配列に読み込む
  file.close();                                     // ﾌｧｲﾙを閉じる

  M5.Speaker.playWav(gWavData, size);               // 再生する（終わるのを待たない）
}

// 初期設定 ============================================================
// 起動時、1回だけ実行する
void setup() {

  M5StackChan.begin();
  M5StackChan.showRgbColor(0, 0, 0);                // 起動時に光っているLEDを全部消灯
  SD.begin(GPIO_NUM_4, SPI, 25000000);              // microSDｶｰﾄﾞを使えるようにする（CS:GPIO4）
  M5.Speaker.setVolume(VOLUME);                     // 音量を決める
  faceNormal();                                     // 最初はふつうの顔
}

// ﾒｲﾝﾙｰﾌﾟ ============================================================
void loop() {

  unsigned long nowTime = 0;                            // 現在の時間

  M5StackChan.update();                                 // ﾀｯﾁ状態を読み出す（頭のｾﾝｻも）
  nowTime = millis();                                   // 現在の時間を取得する

  // 頭を前から後ろへなでたか？
  if (M5StackChan.TouchSensor.wasSwipedForward()) {
    faceHappy();                                        // 笑顔にして
    drawHeart(HEART_X, HEART_Y);                        // ﾊｰﾄを出す
    playVoice("/voice/pat.wav");                        // 声でしゃべる
    M5StackChan.showRgbColor(0, 0, 0);                  // LEDを一度消して、前から流し直す
    gHappyStart = nowTime;                              // 笑顔になった時間を記憶する
    gIsHappy = true;
  }
  // 笑顔になってから3秒たったか？
  else if (gIsHappy && nowTime - gHappyStart >= HAPPY_TIME) {
    faceNormal();                                       // ふつうの顔に戻す
    M5StackChan.showRgbColor(0, 0, 0);                  // LEDを消す
    gIsHappy = false;
  }

  // 笑顔の間は、ﾋﾟﾝｸのLEDを前から順に0.3秒ずつ光らせる
  if (gIsHappy) {
    for (int i = 0; i < 6; i++) {
      // 笑顔になってから i × 0.3秒 たったか？
      if (nowTime - gHappyStart >= i * FLOW_TIME) {
        M5StackChan.setRgbColor(i, 168, 40, 100);       // 左側（i番）
        M5StackChan.setRgbColor(11 - i, 168, 40, 100);  // 右側（11 - i番）
      }
    }
    M5StackChan.refreshRgb();                           // LEDに反映する
  }
}
