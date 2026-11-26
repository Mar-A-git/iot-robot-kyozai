//===================================================================
/* head_pat_spin.ino  頭をなでると困った顔で汗を出し、水色のLEDを流してくるっと1回転する
*
*   IoTﾛﾎﾞｯﾄ開発教材
*   @MarA_Elec
*
*   ▼改版履歴
*     2026-11-20  新規作成（head_pat_swing を元に、困った顔と1回転に変更）
*
*   表情の形は、ｽﾀｯｸﾁｬﾝの顔のﾗｲﾌﾞﾗﾘ「M5Stack-Avatar」
*   （Shinya Ishikawa, MIT License）の描き方を参考にしています。
*/
//===================================================================
#include <M5StackChan.h>
//===================================================================

// 顔のﾊﾟｰﾂの位置と大きさ（M5Stack-Avatarと同じ値）
const int EYE_R  = 8;                               // 目の半径
const int EYE_LX = 90;                              // 画面左側の目の中心X
const int EYE_LY = 93;                              // 画面左側の目の中心Y
const int EYE_RX = 230;                             // 画面右側の目の中心X
const int EYE_RY = 96;                              // 画面右側の目の中心Y

// 汗の位置と色、困った顔を続ける時間
const int SWEAT_X = 275;                                    // 汗の中心X
const int SWEAT_Y = 40;                                     // 汗の中心Y
const int SWEAT_COLOR = M5.Display.color565(80, 200, 255);  // 汗の色（赤, 緑, 青）
const unsigned long DOUBT_TIME = 3000;                      // 困った顔を続ける時間（3000ms = 3秒）
const unsigned long FLOW_TIME  = 300;                       // 次のLEDを光らせるまでの時間（0.3秒）

// 回転の速さと、回す時間
const int SPIN_SPEED = 300;                                 // 回る速さ（0〜1000）
const unsigned long SPIN_TIME = 3000;                       // 回す時間（1回転にかかる時間に合わせる）

unsigned long gDoubtStart = 0;                              // 困った顔になった時間を記憶する
bool gIsDoubt = false;                                      // 今、困った顔かどうか

bool gIsSpinning = false;                                   // 今、回っているかどうか
int gSpinDir = 1;                                           // 回る向き（1か-1。回るたびに入れかえる）

// 関数 ===============================================================

// 口（横長の四角） ------------------------
void drawMouth() {

  M5.Display.fillRect(118, 146, 90, 4, WHITE);              // 中心(163,148)、横90×縦4
}

// 開いた口（縦長の四角） -----------------
void drawOpenMouth() {

  M5.Display.fillRect(138, 118, 50, 60, WHITE);             // 中心(163,148)、横50×縦60
}

// ふつう --------------------------------
void faceNormal() {

  M5.Display.fillScreen(BLACK);
  M5.Display.fillCircle(EYE_LX, EYE_LY, EYE_R, WHITE);
  M5.Display.fillCircle(EYE_RX, EYE_RY, EYE_R, WHITE);
  drawMouth();
}

// 困る：目の上を少し黒で隠して、じとっとした目にする --
void doubtEye(int x, int y) {

  M5.Display.fillCircle(x, y, EYE_R, WHITE);
  M5.Display.fillRect(x - EYE_R, y - EYE_R, EYE_R * 2 + 1, EYE_R / 2, BLACK);
}

// 困った表情 ----------------------------
void faceDoubt() {

  M5.Display.fillScreen(BLACK);
  doubtEye(EYE_LX, EYE_LY);
  doubtEye(EYE_RX, EYE_RY);
  drawOpenMouth();                                          // 口を開ける
}

// 汗：円1つと三角形1つで描く（しずくの形） --
void drawSweat(int x, int y) {

  M5.Display.fillCircle(x, y + 10, 12, SWEAT_COLOR);                              // 下の丸
  M5.Display.fillTriangle(x, y - 16, x - 11, y + 5, x + 11, y + 5, SWEAT_COLOR);  // 上のとがった所
}

// 初期設定 ============================================================
// 起動時、1回だけ実行する
void setup() {

  M5StackChan.begin();
  M5StackChan.showRgbColor(0, 0, 0);                    // 起動時に光っているLEDを全部消灯
  M5StackChan.Motion.move(0, 50, 500);                  // 正面（左右0°、上下5°）に戻す
  faceNormal();                                         // 最初はふつうの顔
}

// ﾒｲﾝﾙｰﾌﾟ ============================================================
void loop() {

  unsigned long nowTime = 0;                            // 現在の時間

  M5StackChan.update();                                 // ﾀｯﾁ状態を読み出す（頭のｾﾝｻも）
  nowTime = millis();                                   // 現在の時間を取得する

  // ふつうの顔のときに、頭を前から後ろへなでたか？
  if (!gIsDoubt && M5StackChan.TouchSensor.wasSwipedForward()) {
    faceDoubt();                                        // 困った顔にして
    drawSweat(SWEAT_X, SWEAT_Y);                        // 汗を出す
    M5StackChan.showRgbColor(0, 0, 0);                  // LEDを一度消して、前から流し直す
    M5StackChan.Motion.rotateX(SPIN_SPEED * gSpinDir);  // 首を回し始める（終わるのを待たない）
    gDoubtStart = nowTime;                              // 困った顔になった時間を記憶する
    gIsDoubt = true;
    gIsSpinning = true;
  }
  // 困った顔になってから3秒たったか？
  else if (gIsDoubt && nowTime - gDoubtStart >= DOUBT_TIME) {
    faceNormal();                                       // ふつうの顔に戻す
    M5StackChan.showRgbColor(0, 0, 0);                  // LEDを消す
    gIsDoubt = false;
  }

  // 回し始めてから、1回転分の時間がたったか？
  if (gIsSpinning && nowTime - gDoubtStart >= SPIN_TIME) {
    M5StackChan.Motion.move(0, 50, 1000);               // 回転をやめて、すばやく正面に戻す
    gSpinDir = -gSpinDir;                               // 次は逆向きに回す
    gIsSpinning = false;
  }

  // 困った顔の間は、水色のLEDを前から順に0.3秒ずつ光らせる
  if (gIsDoubt) {
    for (int i = 0; i < 6; i++) {
      // 困った顔になってから i × 0.3秒 たったか？
      if (nowTime - gDoubtStart >= i * FLOW_TIME) {
        M5StackChan.setRgbColor(i, 30, 130, 168);       // 左側（i番）
        M5StackChan.setRgbColor(11 - i, 30, 130, 168);  // 右側（11 - i番）
      }
    }
    M5StackChan.refreshRgb();                           // LEDに反映する
  }
}
