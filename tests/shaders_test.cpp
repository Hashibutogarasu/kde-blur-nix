#include <QFile>
#include <QTest>

class ShadersTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void shadersUseCoreProfile_data();
    void shadersUseCoreProfile();
};

void ShadersTest::shadersUseCoreProfile_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("vertex") << QStringLiteral("vertex.vert");
    QTest::newRow("downsample") << QStringLiteral("downsample.frag");
    QTest::newRow("texture") << QStringLiteral("texture.frag");
    QTest::newRow("upsample") << QStringLiteral("upsample.frag");
}

void ShadersTest::shadersUseCoreProfile()
{
    QFETCH(QString, name);
    QFile file(QStringLiteral(SHADER_DIR "/") + name);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QVERIFY(file.readAll().startsWith("#version 140"));
}

QTEST_APPLESS_MAIN(ShadersTest)

#include "shaders_test.moc"
