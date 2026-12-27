#include "taskbarappearance.h"

#include <KConfigGroup>

#include <QTemporaryDir>
#include <QTest>

using namespace KWin;

class TaskbarAppearanceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void styleNames();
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
    QCOMPARE(TaskbarAppearance::plasmaStyleName(TaskbarAppearance::FollowSystem), QString());
    QCOMPARE(TaskbarAppearance::plasmaStyleName(TaskbarAppearance::Dark), QStringLiteral("breeze-dark"));
    QCOMPARE(TaskbarAppearance::plasmaStyleName(TaskbarAppearance::Light), QStringLiteral("breeze-light"));
}

void TaskbarAppearanceTest::darkAndLightWriteThePlasmaStyle()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("plasmarc"));
    const KSharedConfig::Ptr config = KSharedConfig::openConfig(path, KConfig::SimpleConfig);

    TaskbarAppearance::apply(config, TaskbarAppearance::Dark);
    QCOMPARE(themeName(path), QStringLiteral("breeze-dark"));

    TaskbarAppearance::apply(config, TaskbarAppearance::Light);
    QCOMPARE(themeName(path), QStringLiteral("breeze-light"));
}

void TaskbarAppearanceTest::followRemovesOnlyTheStylesItWrote()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("plasmarc"));
    const KSharedConfig::Ptr config = KSharedConfig::openConfig(path, KConfig::SimpleConfig);

    TaskbarAppearance::apply(config, TaskbarAppearance::Dark);
    TaskbarAppearance::apply(config, TaskbarAppearance::FollowSystem);
    QCOMPARE(themeName(path), QString());

    KConfigGroup(config, QStringLiteral("Theme")).writeEntry("name", QStringLiteral("other-style"));
    config->sync();
    TaskbarAppearance::apply(config, TaskbarAppearance::FollowSystem);
    QCOMPARE(themeName(path), QStringLiteral("other-style"));
}

QTEST_GUILESS_MAIN(TaskbarAppearanceTest)

#include "taskbarappearance_test.moc"
