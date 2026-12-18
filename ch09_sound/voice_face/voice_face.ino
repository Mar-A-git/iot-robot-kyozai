//===================================================================
/* voice_face.ino  ﾀｯﾁした場所で表情を切り替えて、表情に合った声を再生する
*
*   IoTﾛﾎﾞｯﾄ開発教材
*   @MarA_Elec
*
*   ▼改版履歴
*     2026-12-03  新規作成（07章 face_stackchan に悲しい顔と声を追加）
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

// 声の再生
const int VOLUME  = 64;                             // 音量（0〜255）
const int WAV_MAX = 100000;                         // 読み込めるﾌｧｲﾙの大きさ（100000ﾊﾞｲﾄ = 約100KB）

unsigned char gWavData[WAV_MAX];                    // 読み込んだ声のﾌｧｲﾙを入れる配列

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

// 怒る：目の上を三角形で斜めに隠す（内側を下げる） --
void angryEye(int x, int y, bool isLeftSide) {

  int x0 = x - EYE_R;                               // 左上
  int y0 = y - EYE_R;
  int x1 = x + EYE_R;                               // 右上
  int x2 = 0;

  M5.Display.fillCircle(x, y, EYE_R, WHITE);
  if (isLeftSide) {
    x2 = x1;                                        // 画面左側の目：三角形の下の角を右（内側）に
  }
  else {
    x2 = x0;                                        // 画面右側の目：三角形の下の角を左（内側）に
  }
  M5.Display.fillTriangle(x0, y0, x1, y0, x2, y, BLACK);  // 3つの角の座標と色
}

// 怒る表情 ------------------------------
void faceAngry() {

  M5.Display.fillScreen(BLACK);
  angryEye(EYE_LX, EYE_LY, true);
  angryEye(EYE_RX, EYE_RY, false);
  drawMouth();
}

// 悲しい：目の上を三角形で斜めに隠す（外側を下げる） --
void sadEye(int x, int y, bool isLeftSide) {

  int x0 = x - EYE_R;                               // 左上
  int y0 = y - EYE_R;
  int x1 = x + EYE_R;                               // 右上
  int x2 = 0;

  M5.Display.fillCircle(x, y, EYE_R, WHITE);
  if (isLeftSide) {
    x2 = x0;                                        // 画面左側の目：三角形の下の角を左（外側）に
  }
  else {
    x2 = x1;                                        // 画面右側の目：三角形の下の角を右（外側）に
  }
  M5.Display.fillTriangle(x0, y0, x1, y0, x2, y, BLACK);
}

// 悲しい表情 ----------------------------
void faceSad() {

  M5.Display.fillScreen(BLACK);
  sadEye(EYE_LX, EYE_LY, true);
  sadEye(EYE_RX, EYE_RY, false);
  drawMouth();
}

// 眠い：目の上半分を黒で隠す --------------
void sleepyEye(int x, int y) {

  M5.Display.fillCircle(x, y, EYE_R, WHITE);
  M5.Display.fillRect(x - EYE_R, y - EYE_R, EYE_R * 2 + 4, EYE_R + 2, BLACK);
}

// 眠い表情 ------------------------------
void faceSleepy() {

  M5.Display.fillScreen(BLACK);
  sleepyEye(EYE_LX, EYE_LY);
  sleepyEye(EYE_RX, EYE_RY);
  drawMouth();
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

  int x = 0;                                        // ﾀｯﾁした場所のX座標
  int y = 0;                                        // ﾀｯﾁした場所のY座標

  M5StackChan.update();                             // ﾀｯﾁ状態を読み出す

  // 画面がﾀｯﾁされたか？
  if (M5.Touch.getDetail().wasPressed()) {
    x = M5.Touch.getDetail().x;
    y = M5.Touch.getDetail().y;

    // どこを押したか判定して、表情を変えて、声を出す
    if (x < 160 && y < 120) {
      faceHappy();                                  // 左上：笑う
      playVoice("/voice/happy.wav");
    }
    else if (x >= 160 && y < 120) {
      faceAngry();                                  // 右上：怒る
      playVoice("/voice/angry.wav");
    }
    else if (x < 160 && y >= 120) {
      faceSad();                                    // 左下：悲しい
      playVoice("/voice/sad.wav");
    }
    else if (x >= 160 && y >= 120) {
      faceSleepy();                                 // 右下：眠い
      playVoice("/voice/sleepy.wav");
    }
  }
}
