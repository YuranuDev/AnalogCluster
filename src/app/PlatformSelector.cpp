#include "PlatformSelector.h"

#include <QDir>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QStringList>
#include <cstring>

#ifdef Q_OS_LINUX
#include <unistd.h>
#endif

namespace PlatformSelector {

namespace {

QString argValue(int argc, char *argv[], const char *name)
{
    // "--name value" と "--name=value" の両方を受け付ける
    const size_t len = std::strlen(name);
    for (int i = 1; i < argc; ++i) {
        const char *a = argv[i];
        if (std::strcmp(a, name) == 0 && i + 1 < argc)
            return QString::fromLocal8Bit(argv[i + 1]);
        if (std::strncmp(a, name, len) == 0 && a[len] == '=')
            return QString::fromLocal8Bit(a + len + 1);
    }
    return {};
}

bool hasArg(int argc, char *argv[], const char *name)
{
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], name) == 0)
            return true;
    return false;
}

void setDefaultEnv(const char *name, const QByteArray &value)
{
    if (!qEnvironmentVariableIsSet(name))
        qputenv(name, value);
}

#ifdef Q_OS_LINUX

// プラットフォームプラグインが入っているか。判定できない場合 (静的ビルドなど) は「ある」とみなす。
bool hasPlugin(const QString &namePart)
{
    QStringList dirs{QLibraryInfo::path(QLibraryInfo::PluginsPath) + QStringLiteral("/platforms")};
    const QString extra = qEnvironmentVariable("QT_PLUGIN_PATH");
    for (const QString &d : extra.split(QLatin1Char(':'), Qt::SkipEmptyParts))
        dirs << d + QStringLiteral("/platforms");

    bool anyDirFound = false;
    for (const QString &d : std::as_const(dirs)) {
        QDir dir(d);
        if (!dir.exists())
            continue;
        anyDirFound = true;
        if (!dir.entryList({QStringLiteral("*%1*").arg(namePart)}, QDir::Files).isEmpty())
            return true;
    }
    return !anyDirFound;
}

QString runtimeDir()
{
    QString dir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (dir.isEmpty())
        dir = QStringLiteral("/run/user/%1").arg(getuid());
    return dir;
}

// 環境変数は無いが、同じユーザーの Wayland コンポジターが動いている (SSH から起動した場合など)
QString findWaylandSocket()
{
    QDir dir(runtimeDir());
    if (!dir.exists())
        return {};
    const QStringList sockets = dir.entryList({QStringLiteral("wayland-[0-9]")}, QDir::System);
    return sockets.isEmpty() ? QString() : sockets.first();
}

// X サーバーが動いていて、自分が接続できそうか
QString findXDisplay()
{
    QDir dir(QStringLiteral("/tmp/.X11-unix"));
    const QStringList sockets = dir.entryList({QStringLiteral("X[0-9]*")}, QDir::System);
    for (const QString &s : sockets) {
        const QFileInfo fi(dir.filePath(s));
        if (fi.ownerId() == getuid() || QFileInfo::exists(QDir::homePath() + QStringLiteral("/.Xauthority")))
            return QStringLiteral(":") + s.mid(1);
    }
    return {};
}

QString firstDrmCard()
{
    QDir dir(QStringLiteral("/dev/dri"));
    const QStringList cards = dir.entryList({QStringLiteral("card*")}, QDir::System, QDir::Name);
    return cards.isEmpty() ? QString() : dir.filePath(cards.first());
}

Result chooseDesktop(bool allowAttach)
{
    Result r;
    const bool hasWayland = qEnvironmentVariableIsSet("WAYLAND_DISPLAY")
                         || qEnvironmentVariable("XDG_SESSION_TYPE") == QLatin1String("wayland");
    const bool hasX = qEnvironmentVariableIsSet("DISPLAY");

    if (hasWayland && hasPlugin(QStringLiteral("qwayland"))) {
        r.platform = hasX ? QStringLiteral("wayland;xcb") : QStringLiteral("wayland");
        r.reason = QStringLiteral("Wayland デスクトップ");
        return r;
    }
    if (hasX) {
        r.platform = QStringLiteral("xcb");
        r.reason = QStringLiteral("X11 デスクトップ (DISPLAY=%1)").arg(qEnvironmentVariable("DISPLAY"));
        return r;
    }
    if (!allowAttach)
        return r;

    // セッション外から起動されたが、デスクトップ自体は動いている → そこに表示する
    const QString wl = findWaylandSocket();
    if (!wl.isEmpty() && hasPlugin(QStringLiteral("qwayland"))) {
        qputenv("WAYLAND_DISPLAY", wl.toLocal8Bit());
        setDefaultEnv("XDG_RUNTIME_DIR", runtimeDir().toLocal8Bit());
        r.platform = QStringLiteral("wayland");
        r.reason = QStringLiteral("起動中の Wayland デスクトップ (%1) に接続").arg(wl);
        return r;
    }
    const QString x = findXDisplay();
    if (!x.isEmpty()) {
        qputenv("DISPLAY", x.toLocal8Bit());
        r.platform = QStringLiteral("xcb");
        r.reason = QStringLiteral("起動中の X11 デスクトップ (%1) に接続").arg(x);
        return r;
    }
    return r;
}

Result chooseEglfs()
{
    Result r;
    const QString card = firstDrmCard();
    r.platform = QStringLiteral("eglfs");
    r.reason = card.isEmpty() ? QStringLiteral("EGLFS (指定)") : QStringLiteral("EGLFS / KMS (%1)").arg(card);

    setDefaultEnv("QT_QPA_EGLFS_HIDECURSOR", "1");   // メーター画面にカーソルは不要
    setDefaultEnv("QT_QPA_EGLFS_ALWAYS_SET_MODE", "1");

    if (!card.isEmpty() && access(card.toLocal8Bit().constData(), R_OK | W_OK) != 0)
        r.warnings << QStringLiteral("%1 にアクセスできません。ユーザーを video / render グループに追加してください "
                                     "(sudo usermod -aG video,render,input $USER)").arg(card);
    if (!hasPlugin(QStringLiteral("qeglfs")))
        r.warnings << QStringLiteral("eglfs プラグインが見つかりません。Qt を EGLFS 対応でビルド/インストールしてください");
    return r;
}

Result chooseLinuxFb()
{
    Result r;
    r.platform = QStringLiteral("linuxfb");
    r.reason = QStringLiteral("linuxfb (GPU なし・ソフトウェア描画)");
    // OpenGL が使えないため Qt Quick をソフトウェアレンダラーで動かす
    setDefaultEnv("QT_QUICK_BACKEND", "software");
    if (access("/dev/fb0", R_OK | W_OK) != 0)
        r.warnings << QStringLiteral("/dev/fb0 にアクセスできません。ユーザーを video グループに追加してください");
    return r;
}

#endif // Q_OS_LINUX

} // namespace

Result apply(int argc, char *argv[])
{
    Result r;

    // ユーザーが明示した場合は一切触らない
    if (hasArg(argc, argv, "-platform") || qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) {
        r.platform = qEnvironmentVariable("QT_QPA_PLATFORM");
        r.reason = QStringLiteral("ユーザー指定");
        return r;
    }

    QString mode = argValue(argc, argv, "--display").toLower();
    if (mode.isEmpty())
        mode = qEnvironmentVariable("CLUSTER_DISPLAY").toLower();
    if (mode.isEmpty())
        mode = QStringLiteral("auto");

#ifdef Q_OS_LINUX
    if (mode == QLatin1String("desktop")) {
        r = chooseDesktop(true);
        if (r.platform.isEmpty())
            r.warnings << QStringLiteral("デスクトップが見つかりません。Qt の既定で起動します");
    } else if (mode == QLatin1String("eglfs")) {
        r = chooseEglfs();
    } else if (mode == QLatin1String("linuxfb")) {
        r = chooseLinuxFb();
    } else {
        if (mode != QLatin1String("auto"))
            r.warnings << QStringLiteral("不明な --display '%1' (auto / desktop / eglfs / linuxfb)。auto で判定します").arg(mode);
        const QStringList pending = r.warnings;
        r = chooseDesktop(true);
        if (r.platform.isEmpty()) {
            if (!firstDrmCard().isEmpty() && hasPlugin(QStringLiteral("qeglfs")))
                r = chooseEglfs();
            else if (QFileInfo::exists(QStringLiteral("/dev/fb0")) && hasPlugin(QStringLiteral("qlinuxfb")))
                r = chooseLinuxFb();
            else
                r.reason = QStringLiteral("表示デバイスを判定できません。Qt の既定で起動します");
        }
        r.warnings = pending + r.warnings;
    }
    if (!r.platform.isEmpty())
        qputenv("QT_QPA_PLATFORM", r.platform.toLocal8Bit());
#else
    Q_UNUSED(mode)
    r.reason = QStringLiteral("OS 標準");
#endif
    return r;
}

bool isFullscreenOnly(const QString &platformName)
{
    return platformName.startsWith(QLatin1String("eglfs")) || platformName == QLatin1String("linuxfb")
        || platformName == QLatin1String("vkkhrdisplay") || platformName == QLatin1String("directfb");
}

} // namespace PlatformSelector
