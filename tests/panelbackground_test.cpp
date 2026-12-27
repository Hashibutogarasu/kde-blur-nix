#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QTest>

class PanelBackgroundTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void fillsAreTransparent_data();
    void fillsAreTransparent();
    void blurMasksAreKept_data();
    void blurMasksAreKept();
    void layoutHintsAreKept_data();
    void layoutHintsAreKept();
};

static const QStringList s_files{
    QStringLiteral("widgets/panel-background.svg"),
    QStringLiteral("translucent/widgets/panel-background.svg"),
    QStringLiteral("opaque/widgets/panel-background.svg"),
};

static bool hasVisiblePixel(QSvgRenderer &renderer, const QString &element)
{
    const QRectF bounds = renderer.boundsOnElement(element);
    QImage image(qCeil(bounds.width()) + 2, qCeil(bounds.height()) + 2, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    renderer.render(&painter, element, QRectF(0, 0, bounds.width(), bounds.height()));
    painter.end();
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) != 0) {
                return true;
            }
        }
    }
    return false;
}

static void addRows(const QStringList &elements)
{
    QTest::addColumn<QString>("file");
    QTest::addColumn<QString>("element");
    for (const QString &file : s_files) {
        for (const QString &element : elements) {
            QTest::newRow(qPrintable(file + QLatin1Char(':') + element)) << file << element;
        }
    }
}

static QSvgRenderer load(const QString &file)
{
    return QSvgRenderer(QStringLiteral(THEME_DIR "/") + file);
}

void PanelBackgroundTest::fillsAreTransparent_data()
{
    addRows({QStringLiteral("top"),
             QStringLiteral("bottom"),
             QStringLiteral("left"),
             QStringLiteral("right"),
             QStringLiteral("topleft"),
             QStringLiteral("topright"),
             QStringLiteral("bottomleft"),
             QStringLiteral("bottomright"),
             QStringLiteral("center"),
             QStringLiteral("shadow-top"),
             QStringLiteral("shadow-bottom"),
             QStringLiteral("shadow-left"),
             QStringLiteral("shadow-right")});
}

void PanelBackgroundTest::fillsAreTransparent()
{
    QFETCH(QString, file);
    QFETCH(QString, element);
    QSvgRenderer renderer = load(file);
    QVERIFY(renderer.isValid());
    if (element.startsWith(QLatin1String("shadow-")) && !renderer.elementExists(element)) {
        return;
    }
    QVERIFY(renderer.elementExists(element));
    QVERIFY(!hasVisiblePixel(renderer, element));
}

void PanelBackgroundTest::blurMasksAreKept_data()
{
    addRows({QStringLiteral("mask-top"), QStringLiteral("mask-bottom"), QStringLiteral("mask-left"), QStringLiteral("mask-right"), QStringLiteral("mask-center")});
}

void PanelBackgroundTest::blurMasksAreKept()
{
    QFETCH(QString, file);
    QFETCH(QString, element);
    QSvgRenderer renderer = load(file);
    QVERIFY(renderer.isValid());
    QVERIFY(renderer.elementExists(element));
    QVERIFY(hasVisiblePixel(renderer, element));
}

void PanelBackgroundTest::layoutHintsAreKept_data()
{
    addRows({QStringLiteral("hint-top-margin"), QStringLiteral("hint-bottom-margin"), QStringLiteral("hint-left-margin"), QStringLiteral("hint-right-margin")});
}

void PanelBackgroundTest::layoutHintsAreKept()
{
    QFETCH(QString, file);
    QFETCH(QString, element);
    QSvgRenderer renderer = load(file);
    QVERIFY(renderer.isValid());
    QVERIFY(renderer.elementExists(element));
    QVERIFY(!renderer.boundsOnElement(element).isEmpty());
}

QTEST_GUILESS_MAIN(PanelBackgroundTest)

#include "panelbackground_test.moc"
