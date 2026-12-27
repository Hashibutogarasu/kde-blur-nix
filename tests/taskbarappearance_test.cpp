#include "taskbarappearance.h"

#include <KConfigGroup>

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace KWin;

class TaskbarAppearanceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void styleNames();
    void styleNamesMatchTheShippedThemes();
    void darkAndLightWriteThePlasmaStyle();
    void followRemovesOnlyTheStylesItWrote();
};

static QString themeName(const QString &path)
{
    KConfigGroup theme(KSharedConfig::openConfig(path, KConfig::SimpleConfig), QStringLiteral("Theme"));
    return theme.readEntry("name", QString());
}

void TaskbarAppearanceTest::styleNames()
{
    QCOMPARE(TaskbarAppearance::plasmaStyleName(TaskbarAppearance::PlasmaDefault), QString());
    QCOMPARE(TaskbarAppearance::plasmaStyleName(TaskbarAppearance::Dark), QStringLiteral("kde-blur-dark"));
    QCOMPARE(TaskbarAppearance::plasmaStyleName(TaskbarAppearance::Light), QStringLiteral("kde-blur-light"));
    QCOMPARE(TaskbarAppearance::plasmaStyleName(TaskbarAppearance::SystemColors), QStringLiteral("kde-blur"));
}

void TaskbarAppearanceTest::styleNamesMatchTheShippedThemes()
{
    for (const int appearance : {TaskbarAppearance::Dark, TaskbarAppearance::Light, TaskbarAppearance::SystemColors}) {
        const QString name = TaskbarAppearance::plasmaStyleName(appearance);
        QFile metadata(QStringLiteral(THEME_DIR "/") + name + QStringLiteral("/metadata.json"));
        QVERIFY2(metadata.open(QIODevice::ReadOnly), qPrintable(name));
        const QJsonObject plugin = QJsonDocument::fromJson(metadata.readAll()).object().value(QStringLiteral("KPlugin")).toObject();
        QCOMPARE(plugin.value(QStringLiteral("Id")).toString(), name);
    }
}

void TaskbarAppearanceTest::darkAndLightWriteThePlasmaStyle()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("plasmarc"));
    const KSharedConfig::Ptr config = KSharedConfig::openConfig(path, KConfig::SimpleConfig);

    TaskbarAppearance::apply(config, TaskbarAppearance::Dark);
    QCOMPARE(themeName(path), QStringLiteral("kde-blur-dark"));

    TaskbarAppearance::apply(config, TaskbarAppearance::Light);
    QCOMPARE(themeName(path), QStringLiteral("kde-blur-light"));

    TaskbarAppearance::apply(config, TaskbarAppearance::SystemColors);
    QCOMPARE(themeName(path), QStringLiteral("kde-blur"));
}

void TaskbarAppearanceTest::followRemovesOnlyTheStylesItWrote()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("plasmarc"));
    const KSharedConfig::Ptr config = KSharedConfig::openConfig(path, KConfig::SimpleConfig);

    TaskbarAppearance::apply(config, TaskbarAppearance::Dark);
    TaskbarAppearance::apply(config, TaskbarAppearance::PlasmaDefault);
    QCOMPARE(themeName(path), QString());

    KConfigGroup(config, QStringLiteral("Theme")).writeEntry("name", QStringLiteral("other-style"));
    config->sync();
    TaskbarAppearance::apply(config, TaskbarAppearance::PlasmaDefault);
    QCOMPARE(themeName(path), QStringLiteral("other-style"));
}

QTEST_GUILESS_MAIN(TaskbarAppearanceTest)

#include "taskbarappearance_test.moc"
