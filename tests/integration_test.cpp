#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusPendingCall>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

#include <csignal>
#include <fcntl.h>
#include <memory>
#include <unistd.h>

class IntegrationTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cleanup();

    void effectBecomesActive();
    void effectSurvivesReconfigure();
    void forcedWindowIsBlurred();
    void requestedWindowIsBlurred();
    void blurSmoothsTheBackground();
    void requestedBlurSmoothsTheBackground();
    void backgroundStaysSharpWithoutTheEffect();

private:
    void startKwin(const QByteArray &effectConfig, bool effectEnabled = true);
    void startClient(QProcess &process, const QString &name, const QStringList &arguments);
    bool effectIsActive() const;
    QString output() const;
    QImage screenshot();
    struct StripeStats
    {
        int contrast = -1;
        int mean = 0;
    };
    bool isReady(const QString &name) const;
    void startStripesScene(const QStringList &clientArguments = {});
    StripeStats stripeStats();
    bool backgroundIsSmooth();
    bool backgroundIsSharp();

    std::unique_ptr<QTemporaryDir> m_dir;
    QProcessEnvironment m_env;
    QProcess m_kwin;
    QProcess m_client;
    QProcess m_background;
};

QString IntegrationTest::output() const
{
    const auto read = [this](const QString &name) {
        QFile file(m_dir->filePath(name));
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    };
    QDBusInterface effects(QStringLiteral("org.kde.KWin"), QStringLiteral("/Effects"), QStringLiteral("org.kde.kwin.Effects"), QDBusConnection::sessionBus());
    return QStringLiteral("loadedEffects: %1\nclient output:\n%2\nkwin output:\n%3")
        .arg(effects.property("loadedEffects").toStringList().join(QLatin1Char(',')), read(QStringLiteral("client.log")), read(QStringLiteral("kwin.log")));
}

bool IntegrationTest::effectIsActive() const
{
    QDBusInterface effects(QStringLiteral("org.kde.KWin"), QStringLiteral("/Effects"), QStringLiteral("org.kde.kwin.Effects"), QDBusConnection::sessionBus());
    return effects.property("activeEffects").toStringList().contains(QStringLiteral("forceblur"));
}

void IntegrationTest::startKwin(const QByteArray &effectConfig, bool effectEnabled)
{
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());

    const QString plugins = m_dir->filePath(QStringLiteral("plugins/kwin/effects"));
    QVERIFY(QDir().mkpath(plugins + QStringLiteral("/plugins")));
    QVERIFY(QDir().mkpath(plugins + QStringLiteral("/configs")));
    QVERIFY(QFile::link(QStringLiteral(PLUGIN_FILE), plugins + QStringLiteral("/plugins/forceblur.so")));
    QVERIFY(QFile::link(QStringLiteral(CONFIG_FILE), plugins + QStringLiteral("/configs/kwin_better_blur_config.so")));

    const QString applications = m_dir->filePath(QStringLiteral("data/applications"));
    QVERIFY(QDir().mkpath(applications));
    QFile desktop(applications + QStringLiteral("/blur-integration-test.desktop"));
    QVERIFY(desktop.open(QIODevice::WriteOnly));
    desktop.write("[Desktop Entry]\nType=Application\nName=blur-integration-test\nExec=" + QCoreApplication::applicationFilePath().toUtf8()
                  + "\nX-KDE-DBUS-Restricted-Interfaces=org.kde.KWin.ScreenShot2\n");
    desktop.close();

    const QString config = m_dir->filePath(QStringLiteral("config"));
    QVERIFY(QDir().mkpath(config));
    QFile kwinrc(config + QStringLiteral("/kwinrc"));
    QVERIFY(kwinrc.open(QIODevice::WriteOnly));
    kwinrc.write(QByteArray("[Plugins]\nblurEnabled=false\nforceblurEnabled=") + (effectEnabled ? "true" : "false") + "\n\n[Effect-blurplus]\n" + effectConfig);
    kwinrc.close();

    m_env = QProcessEnvironment::systemEnvironment();
    m_env.insert(QStringLiteral("XDG_CONFIG_HOME"), config);
    m_env.insert(QStringLiteral("XDG_DATA_DIRS"), m_dir->filePath(QStringLiteral("data")) + QLatin1Char(':') + m_env.value(QStringLiteral("XDG_DATA_DIRS")));
    m_env.insert(QStringLiteral("QT_PLUGIN_PATH"), m_dir->filePath(QStringLiteral("plugins")) + QLatin1Char(':') + m_env.value(QStringLiteral("QT_PLUGIN_PATH")));
    m_env.insert(QStringLiteral("QT_LOGGING_RULES"), QStringLiteral("kwin_better_blur.info=true"));
    m_env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("wayland"));
    m_env.insert(QStringLiteral("QT_FORCE_STDERR_LOGGING"), QStringLiteral("1"));

    m_kwin.setProcessEnvironment(m_env);
    m_kwin.setProcessChannelMode(QProcess::MergedChannels);
    m_kwin.setStandardOutputFile(m_dir->filePath(QStringLiteral("kwin.log")));
    m_kwin.setStandardInputFile(QProcess::nullDevice());
    m_kwin.setChildProcessModifier([]() {
        setsid();
    });
    m_kwin.start(QStringLiteral("kwin_wayland"),
                 {QStringLiteral("--virtual"),
                  QStringLiteral("--socket"),
                  QStringLiteral("blur-integration-test"),
                  QStringLiteral("--no-lockscreen"),
                  QStringLiteral("--no-global-shortcuts")});
    QVERIFY(m_kwin.waitForStarted());

    QTRY_VERIFY2_WITH_TIMEOUT(QDBusConnection::sessionBus().interface()->isServiceRegistered(QStringLiteral("org.kde.KWin")), qPrintable(output()), 30000);
    if (effectEnabled) {
        QTRY_VERIFY2_WITH_TIMEOUT(effectIsActive(), qPrintable(output()), 30000);
    }
    m_env.insert(QStringLiteral("WAYLAND_DISPLAY"), QStringLiteral("blur-integration-test"));
}

void IntegrationTest::startClient(QProcess &process, const QString &name, const QStringList &arguments)
{
    process.setProcessEnvironment(m_env);
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.setStandardOutputFile(m_dir->filePath(name));
    process.start(QStringLiteral(CLIENT_FILE), arguments);
    QVERIFY(process.waitForStarted());
}

void IntegrationTest::cleanup()
{
    m_client.kill();
    m_client.waitForFinished();
    m_background.kill();
    m_background.waitForFinished();
    if (m_kwin.state() != QProcess::NotRunning) {
        ::kill(-static_cast<pid_t>(m_kwin.processId()), SIGKILL);
        m_kwin.waitForFinished();
    }
}

QImage IntegrationTest::screenshot()
{
    int fds[2];
    if (::pipe2(fds, O_CLOEXEC) != 0) {
        return {};
    }

    QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"), QStringLiteral("/org/kde/KWin/ScreenShot2"), QStringLiteral("org.kde.KWin.ScreenShot2"), QStringLiteral("CaptureWorkspace"));
    message << QVariantMap{{QStringLiteral("native-resolution"), true}} << QVariant::fromValue(QDBusUnixFileDescriptor(fds[1]));
    QDBusPendingCall call = QDBusConnection::sessionBus().asyncCall(message, 30000);
    ::close(fds[1]);

    ::fcntl(fds[0], F_SETFL, ::fcntl(fds[0], F_GETFL) | O_NONBLOCK);
    QByteArray data;
    char buffer[65536];
    for (int i = 0; i < 500; ++i) {
        const ssize_t size = ::read(fds[0], buffer, sizeof(buffer));
        if (size > 0) {
            data.append(buffer, size);
        } else if (size == 0) {
            break;
        } else {
            QTest::qWait(10);
        }
    }
    ::close(fds[0]);

    for (int i = 0; i < 50 && !call.isFinished(); ++i) {
        QTest::qWait(100);
    }
    const QDBusPendingReply<QVariantMap> reply = call;
    if (reply.isError()) {
        qWarning() << reply.error().message();
        return {};
    }
    const QVariantMap metadata = reply.value();
    return QImage(reinterpret_cast<const uchar *>(data.constData()),
                  metadata.value(QStringLiteral("width")).toInt(),
                  metadata.value(QStringLiteral("height")).toInt(),
                  metadata.value(QStringLiteral("stride")).toInt(),
                  QImage::Format(metadata.value(QStringLiteral("format")).toInt()))
        .copy();
}

bool IntegrationTest::isReady(const QString &name) const
{
    QFile file(m_dir->filePath(name));
    return file.open(QIODevice::ReadOnly) && file.readAll().contains("ready");
}

void IntegrationTest::startStripesScene(const QStringList &clientArguments)
{
    startClient(m_background, QStringLiteral("background.log"), {QStringLiteral("--stripes")});
    QTRY_VERIFY2_WITH_TIMEOUT(isReady(QStringLiteral("background.log")), qPrintable(output()), 20000);
    startClient(m_client, QStringLiteral("client.log"), QStringList{QStringLiteral("--maximized")} + clientArguments);
    QTRY_VERIFY2_WITH_TIMEOUT(isReady(QStringLiteral("client.log")), qPrintable(output()), 20000);
}

IntegrationTest::StripeStats IntegrationTest::stripeStats()
{
    const QImage image = screenshot();
    if (image.isNull()) {
        return {};
    }
    int lowest = 255;
    int highest = 0;
    qint64 sum = 0;
    int count = 0;
    const int y = image.height() / 2;
    for (int x = image.width() / 4; x < image.width() * 3 / 4; ++x) {
        const int value = qRed(image.pixel(x, y));
        lowest = std::min(lowest, value);
        highest = std::max(highest, value);
        sum += value;
        ++count;
    }
    return {highest - lowest, int(sum / count)};
}

void IntegrationTest::effectBecomesActive()
{
    startKwin("BlurMatching=false\n");
    QVERIFY2(effectIsActive(), qPrintable(output()));
}

void IntegrationTest::effectSurvivesReconfigure()
{
    startKwin("BlurMatching=false\n");

    QDBusInterface effects(QStringLiteral("org.kde.KWin"), QStringLiteral("/Effects"), QStringLiteral("org.kde.kwin.Effects"), QDBusConnection::sessionBus());
    const QDBusMessage reply = effects.call(QStringLiteral("reconfigureEffect"), QStringLiteral("forceblur"));
    QCOMPARE(reply.type(), QDBusMessage::ReplyMessage);

    QVERIFY2(effectIsActive(), qPrintable(output()));
    QCOMPARE(m_kwin.state(), QProcess::Running);
}

void IntegrationTest::forcedWindowIsBlurred()
{
    startKwin("BlurMatching=false\n");
    startClient(m_client, QStringLiteral("client.log"), {});
    QTRY_VERIFY2_WITH_TIMEOUT(output().contains(QStringLiteral("blurred \"blur-test-client\"")), qPrintable(output()), 20000);
}

void IntegrationTest::requestedWindowIsBlurred()
{
    startKwin("BlurMatching=true\n");
    startClient(m_client, QStringLiteral("client.log"), {QStringLiteral("--request-blur")});
    QTRY_VERIFY2_WITH_TIMEOUT(output().contains(QStringLiteral("blurred \"blur-test-client\"")), qPrintable(output()), 20000);
}

void IntegrationTest::blurSmoothsTheBackground()
{
    startKwin("BlurMatching=false\n");
    startStripesScene();
    QTRY_VERIFY2_WITH_TIMEOUT(backgroundIsSmooth(), qPrintable(output()), 20000);
}

void IntegrationTest::requestedBlurSmoothsTheBackground()
{
    startKwin("BlurMatching=true\n");
    startStripesScene({QStringLiteral("--request-blur")});
    QTRY_VERIFY2_WITH_TIMEOUT(backgroundIsSmooth(), qPrintable(output()), 20000);
}

void IntegrationTest::backgroundStaysSharpWithoutTheEffect()
{
    startKwin("BlurMatching=false\n", false);
    startStripesScene();
    QTRY_VERIFY2_WITH_TIMEOUT(backgroundIsSharp(), qPrintable(output()), 20000);
}

bool IntegrationTest::backgroundIsSmooth()
{
    const StripeStats stats = stripeStats();
    return stats.contrast >= 0 && stats.contrast < 64 && stats.mean > 64;
}

bool IntegrationTest::backgroundIsSharp()
{
    return stripeStats().contrast > 200;
}

QTEST_GUILESS_MAIN(IntegrationTest)

#include "integration_test.moc"
