#pragma once

#include <QtGlobal>

// アプリ全体で共有する単調増加クロック (ミリ秒)。
// 壁時計(QDateTime)の変更に影響されないため、データ鮮度判定に使用する。
// どのスレッドから呼んでもよい。
namespace Clock {
qint64 monoMs();
}
