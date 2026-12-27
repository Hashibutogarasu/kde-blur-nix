#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusServiceWatcher>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

#include <csignal>
#include <memory>
#include <sys/prctl.h>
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

private:
    void startKwin(const QByteArray &effectConfig, const QString &scale = QStringLiteral("1"));
    void startClient(QProcess &process, QByteArray &buffer, const QStringList &arguments);
    bool waitForOutput(QProcess &process, QByteArray &buffer, const QByteArray &marker);
    bool effectIsActive() const;
    QString output() const;

    std::unique_ptr<QTemporaryDir> m_dir;
    QProcessEnvironment m_env;
    QProcess m_kwin;
    QProcess m_client;
    QProcess m_background;
    QByteArray m_kwinOutput;
    QByteArray m_clientOutput;
    QByteArray m_backgroundOutput;
};

QString IntegrationTest::output() const
{
    return QStringLiteral("client output:\n%1\nbackground output:\n%2\nkwin output:\n%3")
        .arg(QString::fromUtf8(m_clientOutput), QString::fromUtf8(m_backgroundOutput), QString::fromUtf8(m_kwinOutput));
}

bool IntegrationTest::effectIsActive() const
{
    QDBusInterface effects(QStringLiteral("org.kde.KWin"), QStringLiteral("/Effects"), QStringLiteral("org.kde.kwin.Effects"), QDBusConnection::sessionBus());
    return effects.property("activeEffects").toStringList().contains(QStringLiteral("forceblur"));
}

bool IntegrationTest::waitForOutput(QProcess &process, QByteArray &buffer, const QByteArray &marker)
{
    for (;;) {
        buffer += process.readAllStandardOutput();
        if (buffer.contains(marker)) {
            return true;
        }
        if (process.state() == QProcess::NotRunning) {
            return false;
        }
        QEventLoop loop;
        connect(&process, &QProcess::readyReadStandardOutput, &loop, &QEventLoop::quit);
        connect(&process, &QProcess::finished, &loop, &QEventLoop::quit);
        loop.exec();
    }
}

void IntegrationTest::startKwin(const QByteArray &effectConfig, const QString &scale)
{
    m_kwinOutput.clear();
    m_clientOutput.clear();
    m_backgroundOutput.clear();
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());

    const QString plugins = m_dir->filePath(QStringLiteral("plugins/kwin/effects"));
    QVERIFY(QDir().mkpath(plugins + QStringLiteral("/plugins")));
    QVERIFY(QDir().mkpath(plugins + QStringLiteral("/configs")));
    QVERIFY(QFile::link(QStringLiteral(PLUGIN_FILE), plugins + QStringLiteral("/plugins/forceblur.so")));
    QVERIFY(QFile::link(QStringLiteral(CONFIG_FILE), plugins + QStringLiteral("/configs/kwin_better_blur_config.so")));

    const QString config = m_dir->filePath(QStringLiteral("config"));
    QVERIFY(QDir().mkpath(config));
    QFile kwinrc(config + QStringLiteral("/kwinrc"));
    QVERIFY(kwinrc.open(QIODevice::WriteOnly));
    kwinrc.write("[Plugins]\nblurEnabled=false\nforceblurEnabled=true\n\n[Effect-blurplus]\n" + effectConfig);
    kwinrc.close();

    m_env = QProcessEnvironment::systemEnvironment();
    m_env.insert(QStringLiteral("XDG_CONFIG_HOME"), config);
    m_env.insert(QStringLiteral("QT_PLUGIN_PATH"), m_dir->filePath(QStringLiteral("plugins")) + QLatin1Char(':') + m_env.value(QStringLiteral("QT_PLUGIN_PATH")));
    m_env.insert(QStringLiteral("QT_LOGGING_RULES"), QStringLiteral("kwin_better_blur.info=true;kwin_core.debug=true"));
    m_env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("wayland"));
    m_env.insert(QStringLiteral("QT_FORCE_STDERR_LOGGING"), QStringLiteral("1"));

    QDBusServiceWatcher watcher(QStringLiteral("org.kde.KWin"), QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForRegistration);

    m_kwin.setProcessEnvironment(m_env);
    m_kwin.setProcessChannelMode(QProcess::MergedChannels);
    m_kwin.setStandardInputFile(QProcess::nullDevice());
    m_kwin.setChildProcessModifier([]() {
        setsid();
        prctl(PR_SET_PDEATHSIG, SIGKILL);
    });
    m_kwin.start(QStringLiteral("kwin_wayland"),
                 {QStringLiteral("--virtual"),
                  QStringLiteral("--socket"),
                  QStringLiteral("blur-integration-test"),
                  QStringLiteral("--scale"),
                  scale,
                  QStringLiteral("--no-lockscreen"),
                  QStringLiteral("--no-global-shortcuts")});
    QVERIFY(m_kwin.waitForStarted());

    QVERIFY2(waitForOutput(m_kwin, m_kwinOutput, "ready to blur"), qPrintable(output()));
    if (!QDBusConnection::sessionBus().interface()->isServiceRegistered(QStringLiteral("org.kde.KWin"))) {
        QEventLoop loop;
        connect(&watcher, &QDBusServiceWatcher::serviceRegistered, &loop, &QEventLoop::quit);
        loop.exec();
    }
    QVERIFY2(effectIsActive(), qPrintable(output()));
    m_env.insert(QStringLiteral("WAYLAND_DISPLAY"), QStringLiteral("blur-integration-test"));
}

void IntegrationTest::startClient(QProcess &process, QByteArray &buffer, const QStringList &arguments)
{
    buffer.clear();
    process.setProcessEnvironment(m_env);
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.setChildProcessModifier([]() {
        prctl(PR_SET_PDEATHSIG, SIGKILL);
    });
    process.start(QStringLiteral(CLIENT_FILE), arguments);
    QVERIFY(process.waitForStarted());
    QVERIFY2(waitForOutput(process, buffer, "ready"), qPrintable(output()));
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
    startClient(m_client, m_clientOutput, {});
    QVERIFY2(waitForOutput(m_kwin, m_kwinOutput, "blurred \"blur-test-client\""), qPrintable(output()));
}

void IntegrationTest::requestedWindowIsBlurred()
{
    startKwin("BlurMatching=true\n");
    startClient(m_client, m_clientOutput, {QStringLiteral("--request-blur")});
    QVERIFY2(waitForOutput(m_kwin, m_kwinOutput, "blurred \"blur-test-client\""), qPrintable(output()));
}

QTEST_GUILESS_MAIN(IntegrationTest)

#include "integration_test.moc"
