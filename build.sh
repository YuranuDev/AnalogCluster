#!/usr/bin/env bash
# AnalogCluster ビルドスクリプト (Linux / WSL / MSYS2)
# CMake + Ninja でビルドする。並列ジョブ数は nproc。
#
#   ./build.sh                    Release ビルド
#   ./build.sh --debug            Debug ビルド
#   ./build.sh --clean            ビルドディレクトリを作り直してからビルド
#   ./build.sh --qt ~/Qt/6.8.0/gcc_64    Qt の場所を指定 (環境変数 QT_DIR でも可)
#   ./build.sh --run -- --source net     ビルド後に起動 (-- 以降は起動オプション)
#   ./build.sh --install /opt/analog-cluster   ビルド後にインストール
set -euo pipefail

cd "$(dirname "$(readlink -f "$0")")"

BUILD_TYPE=Release
CLEAN=0
RUN=0
INSTALL_PREFIX=""
QT_PREFIX="${QT_DIR:-}"
APP_ARGS=()

usage() {
    sed -n '2,11p' "$0" | sed 's/^# \{0,1\}//'
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --debug)   BUILD_TYPE=Debug ;;
        --release) BUILD_TYPE=Release ;;
        --relwithdebinfo) BUILD_TYPE=RelWithDebInfo ;;
        --clean)   CLEAN=1 ;;
        --run)     RUN=1 ;;
        --qt)      QT_PREFIX="$2"; shift ;;
        --install) INSTALL_PREFIX="$2"; shift ;;
        -h|--help) usage; exit 0 ;;
        --)        shift; APP_ARGS=("$@"); break ;;
        *) echo "不明なオプション: $1" >&2; usage; exit 1 ;;
    esac
    shift
done

for tool in cmake ninja nproc; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "エラー: $tool が見つかりません。" >&2
        [[ "$tool" == ninja ]] && echo "  例: sudo apt install ninja-build" >&2
        exit 1
    fi
done

JOBS="$(nproc)"
BUILD_DIR="build/${BUILD_TYPE,,}"

if [[ $CLEAN -eq 1 && -d "$BUILD_DIR" ]]; then
    echo "==> $BUILD_DIR を削除"
    rm -rf "$BUILD_DIR"
fi

CMAKE_ARGS=(-S . -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE="$BUILD_TYPE" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON)
[[ -n "$QT_PREFIX" ]] && CMAKE_ARGS+=(-DCMAKE_PREFIX_PATH="$QT_PREFIX")
[[ -n "$INSTALL_PREFIX" ]] && CMAKE_ARGS+=(-DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX")

# ジェネレーターが Ninja 以外で構成済みなら作り直す
if [[ -f "$BUILD_DIR/CMakeCache.txt" ]] && ! grep -q '^CMAKE_GENERATOR:INTERNAL=Ninja$' "$BUILD_DIR/CMakeCache.txt"; then
    echo "==> 既存のビルドディレクトリが Ninja 以外で構成されているため作り直します"
    rm -rf "$BUILD_DIR"
fi

echo "==> 構成: $BUILD_TYPE  (ninja, jobs=$JOBS)"
cmake "${CMAKE_ARGS[@]}"

echo "==> ビルド"
cmake --build "$BUILD_DIR" --parallel "$JOBS"

if [[ -n "$INSTALL_PREFIX" ]]; then
    echo "==> インストール: $INSTALL_PREFIX"
    cmake --install "$BUILD_DIR"
fi

EXE="$BUILD_DIR/analog-cluster"
echo "==> 完了: $EXE"

if [[ $RUN -eq 1 ]]; then
    exec "$EXE" "${APP_ARGS[@]}"
fi
