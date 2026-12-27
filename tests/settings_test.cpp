#include "blurconfig.h"
#include "settings.h"

#include <KSharedConfig>

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace KWin;

class SettingsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void changedValuesAreReadAfterReparsing();
};

static void writeConfig(const QString &path, const QByteArray &content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("[Effect-blurplus]\n" + content);
}

void SettingsTest::changedValuesAreReadAfterReparsing()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("kwinrc"));
    writeConfig(path, "");

    const KSharedConfigPtr config = KSharedConfig::openConfig(path);
    BlurConfig::instance(config);
    BlurSettings settings;
    settings.read();
    QCOMPARE(settings.dock.opacity, 100);
    QCOMPARE(settings.dock.backgroundColor.w(), 0.0f);

    writeConfig(path, "DockOpacity=40\nDockBackgroundColor=255,0,0\nDockBackgroundColorStrength=0.5\nDockBlurStrength=3\n");
    config->reparseConfiguration();
    settings.read();

    QCOMPARE(settings.dock.opacity, 40);
    QCOMPARE(settings.dock.blurStrength, 2);
    QCOMPARE(settings.dock.backgroundColor.x(), 1.0f);
    QCOMPARE(settings.dock.backgroundColor.y(), 0.0f);
    QCOMPARE(settings.dock.backgroundColor.w(), 0.5f);
}

QTEST_GUILESS_MAIN(SettingsTest)

#include "settings_test.moc"
