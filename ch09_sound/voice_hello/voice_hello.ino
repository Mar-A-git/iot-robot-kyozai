//===================================================================
/* voice_hello.ino  画面を押すと、microSDｶｰﾄﾞの声（WAV）を再生する
*
*   IoTﾛﾎﾞｯﾄ開発教材
*   @MarA_Elec
*
*   ▼改版履歴
*     2026-12-03  新規作成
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
  faceNormal();                                     // ふつうの顔
}

// ﾒｲﾝﾙｰﾌﾟ ============================================================
void loop() {

  M5StackChan.update();                             // ﾀｯﾁ状態を読み出す

  // 画面が押されたら、あいさつを再生する
  if (M5.Touch.getDetail().wasPressed()) {
    playVoice("/voice/hello.wav");
  }
}
