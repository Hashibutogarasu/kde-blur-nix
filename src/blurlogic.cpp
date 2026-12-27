#include "blurlogic.h"

#include <algorithm>
#include <cmath>

namespace KWin::BlurLogic
{

QList<OffsetStruct> blurOffsets()
{
    return {
        {1.0, 2.0, 10},
        {2.0, 3.0, 20},
        {2.0, 5.0, 50},
        {3.0, 8.0, 150},
    };
}

QList<BlurValuesStruct> blurStrengthValues(const QList<OffsetStruct> &offsets, int numOfBlurSteps)
{
    QList<BlurValuesStruct> values;
    int remainingSteps = numOfBlurSteps;

    float offsetSum = 0;
    for (const auto &offset : offsets) {
        offsetSum += offset.maxOffset - offset.minOffset;
    }

    for (int i = 0; i < offsets.size(); i++) {
        int iterationNumber = std::ceil((offsets[i].maxOffset - offsets[i].minOffset) / offsetSum * numOfBlurSteps);
        remainingSteps -= iterationNumber;

        if (remainingSteps < 0) {
            iterationNumber += remainingSteps;
        }

        const float offsetDifference = offsets[i].maxOffset - offsets[i].minOffset;

        for (int j = 1; j <= iterationNumber; j++) {
            values.append({i + 1, offsets[i].minOffset + (offsetDifference / iterationNumber) * j});
        }
    }

    return values;
}

int strengthIndex(int strength, int count)
{
    return std::clamp(strength, 0, count - 1);
}

bool forcesBlur(bool isDock, bool blurDocks, bool matchesClass, bool whitelist)
{
    if (isDock) {
        return blurDocks;
    }
    return matchesClass == whitelist;
}

bool isPanelSized(int width, int height)
{
    return std::min(width, height) <= 160;
}

int taskbarStrength(bool separateSettings, int generalStrength, int taskbarStrength)
{
    return separateSettings ? taskbarStrength : generalStrength;
}

QMatrix4x4 colorMatrix(float brightness, float saturation, float contrast)
{
    QMatrix4x4 saturationMatrix;
    if (saturation != 1.0) {
        const qreal r = (1.0 - saturation) * .2126;
        const qreal g = (1.0 - saturation) * .7152;
        const qreal b = (1.0 - saturation) * .0722;

        saturationMatrix = QMatrix4x4(r + saturation, r, r, 0.0,
                                      g, g + saturation, g, 0.0,
                                      b, b, b + saturation, 0.0,
                                      0, 0, 0, 1.0);
    }

    QMatrix4x4 brightnessMatrix;
    if (brightness != 1.0) {
        brightnessMatrix.scale(brightness, brightness, brightness);
    }

    QMatrix4x4 contrastMatrix;
    if (contrast != 1.0) {
        const float transl = (1.0 - contrast) / 2.0;

        contrastMatrix = QMatrix4x4(contrast, 0, 0, 0.0,
                                    0, contrast, 0, 0.0,
                                    0, 0, contrast, 0.0,
                                    transl, transl, transl, 1.0);
    }

    return contrastMatrix * saturationMatrix * brightnessMatrix;
}

float interpolateOpacity(float start, float target, float progress)
{
    return std::clamp(start + (target - start) * progress, 0.0f, 1.0f);
}

QString unescapeWindowClass(const QString &line)
{
    const auto blank = QStringLiteral("blank");
    QString unescaped;
    bool consumed = false;
    for (qsizetype i = 0; i < line.size(); i++) {
        const auto character = line[i];
        if (character == QChar('$') && !consumed) {
            consumed = true;
            continue;
        }
        if (consumed) {
            const qsizetype skips = blank.size();
            if (line.mid(i, skips) == blank) {
                consumed = false;
                i += skips - 1;
                continue;
            }
        }
        consumed = false;
        unescaped += character;
    }
    if (consumed) {
        unescaped += QChar('$');
    }
    return unescaped;
}

QStringList parseWindowClasses(const QString &text)
{
    QStringList classes;
    for (const auto &line : text.split("\n", Qt::SkipEmptyParts)) {
        classes << unescapeWindowClass(line);
    }
    return classes;
}

QStringList parseExcludedClasses(const QString &text)
{
    QStringList classes;
    for (const auto &line : text.split("\n", Qt::SkipEmptyParts)) {
        classes << line.trimmed();
    }
    return classes;
}

std::optional<X11BlurRegion> parseX11BlurRegion(std::span<const uint32_t> cardinals)
{
    X11BlurRegion result;
    if (cardinals.size() == 0 || cardinals.size() == 1) {
        result.wholeWindow = true;
        return result;
    }
    if (cardinals.size() % 4 != 0) {
        return std::nullopt;
    }
    for (size_t i = 0; i < cardinals.size(); i += 4) {
        result.rects.append(QRect(cardinals[i], cardinals[i + 1], cardinals[i + 2], cardinals[i + 3]));
    }
    return result;
}

}
