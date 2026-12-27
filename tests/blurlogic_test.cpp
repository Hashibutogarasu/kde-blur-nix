#include "blurlogic.h"

#include <QTest>

#include <vector>

using namespace KWin::BlurLogic;

class BlurLogicTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void blurStrengthValuesHaveOneEntryPerSlider();
    void blurStrengthIterationsAreMonotonic();
    void blurStrengthOffsetsStayWithinBounds();
    void blurStrengthMaxUsesLargestIteration();

    void dockIgnoresClassMatching();
    void windowsFollowClassMatching();
    void onlyThinDocksAreTaskbars();
    void taskbarFollowsGeneralSettingsUnlessSeparated();
    void strengthIndexStaysWithinBounds();
    void dockDefaultIsWeakerThanWindowDefault();

    void colorMatrixIsIdentityByDefault();
    void colorMatrixBrightnessScalesRgb();
    void colorMatrixZeroSaturationProducesLuma();
    void colorMatrixContrastTranslates();

    void interpolateOpacityEndpoints();
    void interpolateOpacityMidpoint();
    void interpolateOpacityClamps();
    void interpolateOpacityFadesOutAndIn();

    void unescapeWindowClassPlain();
    void unescapeWindowClassBlank();
    void unescapeWindowClassTrailingDollar();
    void unescapeWindowClassKeepsLiteralDollar();
    void parseWindowClassesSkipsEmptyLines();
    void parseExcludedClassesTrims();

    void x11BlurRegionEmptyMeansWholeWindow();
    void x11BlurRegionSingleCardinalMeansWholeWindow();
    void x11BlurRegionParsesRects();
    void x11BlurRegionRejectsMalformed();
};

void BlurLogicTest::blurStrengthValuesHaveOneEntryPerSlider()
{
    const auto values = blurStrengthValues(blurOffsets());
    QCOMPARE(values.size(), 15);
}

void BlurLogicTest::blurStrengthIterationsAreMonotonic()
{
    const auto values = blurStrengthValues(blurOffsets());
    for (int i = 1; i < values.size(); ++i) {
        QVERIFY(values[i].iteration >= values[i - 1].iteration);
    }
    QCOMPARE(values.first().iteration, 1);
    QCOMPARE(values.last().iteration, int(blurOffsets().size()));
}

void BlurLogicTest::blurStrengthOffsetsStayWithinBounds()
{
    const auto offsets = blurOffsets();
    const auto values = blurStrengthValues(offsets);
    for (const auto &value : values) {
        const auto &bounds = offsets[value.iteration - 1];
        QVERIFY(value.offset > bounds.minOffset);
        QVERIFY(value.offset <= bounds.maxOffset);
    }
}

void BlurLogicTest::blurStrengthMaxUsesLargestIteration()
{
    const auto offsets = blurOffsets();
    const auto values = blurStrengthValues(offsets);
    QCOMPARE(values.last().offset, offsets.last().maxOffset);
    QCOMPARE(offsets[values.last().iteration - 1].expandSize, 150);
}

void BlurLogicTest::dockIgnoresClassMatching()
{
    QVERIFY(forcesBlur(true, true, false, true));
    QVERIFY(forcesBlur(true, true, true, false));
    QVERIFY(!forcesBlur(true, false, true, true));
}

void BlurLogicTest::windowsFollowClassMatching()
{
    QVERIFY(forcesBlur(false, false, true, true));
    QVERIFY(!forcesBlur(false, false, false, true));
    QVERIFY(forcesBlur(false, false, false, false));
    QVERIFY(!forcesBlur(false, false, true, false));
}

void BlurLogicTest::onlyThinDocksAreTaskbars()
{
    QVERIFY(isPanelSized(1920, 48));
    QVERIFY(isPanelSized(56, 1080));
    QVERIFY(!isPanelSized(700, 800));
}

void BlurLogicTest::taskbarFollowsGeneralSettingsUnlessSeparated()
{
    QCOMPARE(taskbarStrength(false, 14, 4), 14);
    QCOMPARE(taskbarStrength(true, 14, 4), 4);
}

void BlurLogicTest::strengthIndexStaysWithinBounds()
{
    QCOMPARE(strengthIndex(-1, 15), 0);
    QCOMPARE(strengthIndex(7, 15), 7);
    QCOMPARE(strengthIndex(40, 15), 14);
}

void BlurLogicTest::dockDefaultIsWeakerThanWindowDefault()
{
    const auto values = blurStrengthValues(blurOffsets());
    const auto &window = values[strengthIndex(15 - 1, values.size())];
    const auto &dock = values[strengthIndex(5 - 1, values.size())];
    QVERIFY(dock.iteration < window.iteration);
}

void BlurLogicTest::colorMatrixIsIdentityByDefault()
{
    QVERIFY(colorMatrix(1.0f, 1.0f, 1.0f).isIdentity());
}

void BlurLogicTest::colorMatrixBrightnessScalesRgb()
{
    const QMatrix4x4 matrix = colorMatrix(0.5f, 1.0f, 1.0f);
    const QVector4D result = QVector4D(1.0f, 0.5f, 0.25f, 1.0f) * matrix;
    QCOMPARE(result.x(), 0.5f);
    QCOMPARE(result.y(), 0.25f);
    QCOMPARE(result.z(), 0.125f);
    QCOMPARE(result.w(), 1.0f);
}

void BlurLogicTest::colorMatrixZeroSaturationProducesLuma()
{
    const QMatrix4x4 matrix = colorMatrix(1.0f, 0.0f, 1.0f);
    const QVector4D result = QVector4D(1.0f, 0.0f, 0.0f, 1.0f) * matrix;
    QVERIFY(qFuzzyCompare(result.x(), 0.2126f));
    QVERIFY(qFuzzyCompare(result.y(), 0.2126f));
    QVERIFY(qFuzzyCompare(result.z(), 0.2126f));
}

void BlurLogicTest::colorMatrixContrastTranslates()
{
    const QMatrix4x4 matrix = colorMatrix(1.0f, 1.0f, 2.0f);
    const QVector4D result = QVector4D(0.5f, 0.5f, 0.5f, 1.0f) * matrix;
    QVERIFY(qAbs(result.x() - 0.5f) < 1e-6f);
    const QVector4D darker = QVector4D(0.25f, 0.25f, 0.25f, 1.0f) * matrix;
    QVERIFY(darker.x() < 0.25f);
    const QVector4D brighter = QVector4D(0.75f, 0.75f, 0.75f, 1.0f) * matrix;
    QVERIFY(brighter.x() > 0.75f);
}

void BlurLogicTest::interpolateOpacityEndpoints()
{
    QCOMPARE(interpolateOpacity(1.0f, 0.5f, 0.0f), 1.0f);
    QCOMPARE(interpolateOpacity(1.0f, 0.5f, 1.0f), 0.5f);
}

void BlurLogicTest::interpolateOpacityMidpoint()
{
    QCOMPARE(interpolateOpacity(0.0f, 1.0f, 0.5f), 0.5f);
}

void BlurLogicTest::interpolateOpacityClamps()
{
    QCOMPARE(interpolateOpacity(0.5f, 2.0f, 1.0f), 1.0f);
    QCOMPARE(interpolateOpacity(0.5f, -1.0f, 1.0f), 0.0f);
}

void BlurLogicTest::interpolateOpacityFadesOutAndIn()
{
    float previous = 1.0f;
    for (int step = 1; step <= 10; ++step) {
        const float value = interpolateOpacity(1.0f, 0.6f, step / 10.0f);
        QVERIFY(value <= previous);
        previous = value;
    }
    QCOMPARE(previous, 0.6f);

    for (int step = 1; step <= 10; ++step) {
        const float value = interpolateOpacity(0.6f, 1.0f, step / 10.0f);
        QVERIFY(value >= previous);
        previous = value;
    }
    QCOMPARE(previous, 1.0f);
}

void BlurLogicTest::unescapeWindowClassPlain()
{
    QCOMPARE(unescapeWindowClass(QStringLiteral("firefox")), QStringLiteral("firefox"));
}

void BlurLogicTest::unescapeWindowClassBlank()
{
    QCOMPARE(unescapeWindowClass(QStringLiteral("$blank")), QString());
    QCOMPARE(unescapeWindowClass(QStringLiteral("$blankfoo")), QStringLiteral("foo"));
}

void BlurLogicTest::unescapeWindowClassTrailingDollar()
{
    QCOMPARE(unescapeWindowClass(QStringLiteral("foo$")), QStringLiteral("foo$"));
}

void BlurLogicTest::unescapeWindowClassKeepsLiteralDollar()
{
    QCOMPARE(unescapeWindowClass(QStringLiteral("$$")), QStringLiteral("$"));
}

void BlurLogicTest::parseWindowClassesSkipsEmptyLines()
{
    const QStringList classes = parseWindowClasses(QStringLiteral("konsole\n\nkate\n$blank\n"));
    QCOMPARE(classes, (QStringList{QStringLiteral("konsole"), QStringLiteral("kate"), QString()}));
}

void BlurLogicTest::parseExcludedClassesTrims()
{
    const QStringList classes = parseExcludedClasses(QStringLiteral("  konsole \n\n\tkate\n"));
    QCOMPARE(classes, (QStringList{QStringLiteral("konsole"), QStringLiteral("kate")}));
}

void BlurLogicTest::x11BlurRegionEmptyMeansWholeWindow()
{
    const auto region = parseX11BlurRegion({});
    QVERIFY(region.has_value());
    QVERIFY(region->wholeWindow);
    QVERIFY(region->rects.isEmpty());
}

void BlurLogicTest::x11BlurRegionSingleCardinalMeansWholeWindow()
{
    const std::vector<uint32_t> cardinals{0};
    const auto region = parseX11BlurRegion(cardinals);
    QVERIFY(region.has_value());
    QVERIFY(region->wholeWindow);
}

void BlurLogicTest::x11BlurRegionParsesRects()
{
    const std::vector<uint32_t> cardinals{1, 2, 30, 40, 5, 6, 70, 80};
    const auto region = parseX11BlurRegion(cardinals);
    QVERIFY(region.has_value());
    QVERIFY(!region->wholeWindow);
    QCOMPARE(region->rects.size(), 2);
    QCOMPARE(region->rects[0], QRect(1, 2, 30, 40));
    QCOMPARE(region->rects[1], QRect(5, 6, 70, 80));
}

void BlurLogicTest::x11BlurRegionRejectsMalformed()
{
    const std::vector<uint32_t> cardinals{1, 2, 3, 4, 5};
    QVERIFY(!parseX11BlurRegion(cardinals).has_value());
}

QTEST_APPLESS_MAIN(BlurLogicTest)

#include "blurlogic_test.moc"
