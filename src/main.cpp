#include "ClusterApp.h"
#include "PlatformSelector.h"
#include "SignalId.h"

#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSurfaceFormat>

namespace {

// 実行ファイル横の fonts/ (または CLUSTER_FONT_DIR) にあるフォントを読み込む。
// 文字盤用に Barlow Semi Condensed、デジタル表示用に DSEG7 Classic などを置くと見た目が良くなる。
void loadFonts()
{
    QStringList dirs{QCoreApplication::applicationDirPath() + QStringLiteral("/fonts")};
    const QString env = qEnvironmentVariable("CLUSTER_FONT_DIR");
    if (!env.isEmpty())
        dirs.prepend(env);
    for (const QString &path : std::as_const(dirs)) {
        QDir dir(path);
        if (!dir.exists())
            continue;
        const QStringList files = dir.entryList({QStringLiteral("*.ttf"), QStringLiteral("*.otf")}, QDir::Files);
        for (const QString &f : files)
            QFontDatabase::addApplicationFont(dir.absoluteFilePath(f));
    }
}

} // namespace

int main(int argc, char *argv[])
{
    // 描画先 (デスクトップ / EGLFS / linuxfb) を自動判定。QGuiApplication より前に行う必要がある。
    const PlatformSelector::Result display = PlatformSelector::apply(argc, argv);

    // MSAA (針・目盛りのアンチエイリアス)。CLUSTER_MSAA=0 で無効化できる。
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    bool ok = false;
    const int samples = qEnvironmentVariableIntValue("CLUSTER_MSAA", &ok);
    format.setSamples(ok ? samples : 4);
    format.setSwapInterval(1); // 垂直同期 (60 FPS)
    QSurfaceFormat::setDefaultFormat(format);

    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("AnalogCluster"));
    app.setApplicationName(QStringLiteral("AnalogCluster"));
    app.setApplicationVersion(QStringLiteral(APP_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Analog-style digital instrument cluster"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption fullscreenOpt(QStringLiteral("fullscreen"), QStringLiteral("全画面で起動する"));
    QCommandLineOption noStartupOpt(QStringLiteral("no-startup"), QStringLiteral("起動アニメーションを再生しない"));
    QCommandLineOption sourceOpt(QStringLiteral("source"),
                                 QStringLiteral("データソース: sim / net / ac-udp (省略時は前回の設定)"), QStringLiteral("type"));
    QCommandLineOption portOpt(QStringLiteral("port"), QStringLiteral("net: 受信する UDP ポート (既定 47610)"), QStringLiteral("port"));
    QCommandLineOption acHostOpt(QStringLiteral("ac-host"), QStringLiteral("ac-udp: ゲームPCのアドレス"), QStringLiteral("host"));
    QCommandLineOption acPortOpt(QStringLiteral("ac-port"), QStringLiteral("ac-udp: ゲーム側ポート (既定 9996)"), QStringLiteral("port"));
    parser.addOption(fullscreenOpt);
    parser.addOption(noStartupOpt);
    parser.addOption(sourceOpt);
    parser.addOption(portOpt);
    parser.addOption(acHostOpt);
    parser.addOption(acPortOpt);
    QCommandLineOption displayOpt(QStringLiteral("display"),
                                  QStringLiteral("描画先: auto (既定) / desktop / eglfs / linuxfb"), QStringLiteral("mode"));
    parser.addOption(displayOpt); // 実際の処理は PlatformSelector::apply() で済んでいる
    parser.process(app);

    qInfo().noquote() << "[display]" << QGuiApplication::platformName() << "-" << display.reason;
    for (const QString &w : display.warnings)
        qWarning().noquote() << "[display]" << w;

    if (parser.isSet(noStartupOpt))
        qputenv("CLUSTER_NO_STARTUP", "1");

    qRegisterMetaType<Vehicle::SignalId>("Vehicle::SignalId");
    loadFonts();

    // ClusterApp はエンジンより先に生成し、後に破棄する
    ClusterApp cluster(nullptr);
    ClusterApp::setInstance(&cluster);
    {
        ClusterApp::SourceType type = cluster.sourceType();
        const QString src = parser.value(sourceOpt).toLower();
        if (src == QLatin1String("sim") || src == QLatin1String("simulation"))
            type = ClusterApp::Simulation;
        else if (src == QLatin1String("net") || src == QLatin1String("network"))
            type = ClusterApp::Network;
        else if (src == QLatin1String("ac-udp") || src == QLatin1String("acudp"))
            type = ClusterApp::AcUdp;
        else if (!src.isEmpty())
            qWarning("unknown --source '%s' (sim / net / ac-udp)", qPrintable(src));
        cluster.overrideSource(type, parser.value(portOpt).toInt(), parser.value(acHostOpt), parser.value(acPortOpt).toInt());
    }

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("AnalogCluster"), QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty())
        return EXIT_FAILURE;

    // EGLFS / linuxfb では常に全画面。デスクトップでは --fullscreen 指定時のみ。
    if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst())) {
        if (PlatformSelector::isFullscreenOnly(QGuiApplication::platformName()) || parser.isSet(fullscreenOpt))
            window->showFullScreen();
    }

    cluster.startDataSource();
    return app.exec();
}
