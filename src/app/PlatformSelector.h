#pragma once

#include <QString>
#include <QStringList>

// Qt の描画先 (QPA プラットフォーム) を起動環境から自動で選ぶ。
// QGuiApplication を生成する「前」に呼ぶこと (環境変数 QT_QPA_PLATFORM を設定するため)。
//
// 優先順位:
//   1. コマンドラインの -platform / 環境変数 QT_QPA_PLATFORM (ユーザー指定を尊重)
//   2. --display <mode> / 環境変数 CLUSTER_DISPLAY  (auto / desktop / eglfs / linuxfb)
//   3. auto: Linux のみ判定する
//        Wayland セッションがある         → wayland (失敗時 xcb)
//        X11 セッションがある             → xcb
//        SSH 等で環境変数が無いが、同じユーザーのデスクトップが動いている → そのデスクトップに表示
//        デスクトップが無い (コンソール / systemd サービス)
//          DRM デバイスあり               → eglfs (KMS で画面に直接描画)
//          フレームバッファのみ           → linuxfb (ソフトウェア描画)
//   Windows / macOS では何もしない (OS 標準)。
namespace PlatformSelector {

struct Result {
    QString platform;    // 設定した QT_QPA_PLATFORM (空なら Qt の既定)
    QString reason;      // ログ用の説明
    QStringList warnings;
};

Result apply(int argc, char *argv[]);

// 実際に使われたプラットフォームが、ウィンドウマネージャーなしで全画面専有するものか
bool isFullscreenOnly(const QString &platformName);

} // namespace PlatformSelector
