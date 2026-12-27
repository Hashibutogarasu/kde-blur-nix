#pragma once

#include <QList>
#include <QMatrix4x4>
#include <QRect>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <optional>
#include <span>

namespace KWin::BlurLogic
{

struct OffsetStruct
{
    float minOffset;
    float maxOffset;
    int expandSize;
};

struct BlurValuesStruct
{
    int iteration;
    float offset;
};

QList<OffsetStruct> blurOffsets();
QList<BlurValuesStruct> blurStrengthValues(const QList<OffsetStruct> &offsets, int numOfBlurSteps = 15);

int strengthIndex(int strength, int count);

bool forcesBlur(bool isDock, bool blurDocks, bool matchesClass, bool whitelist);

bool isPanelSized(int width, int height);

int taskbarStrength(bool separateSettings, int generalStrength, int taskbarStrength);

QMatrix4x4 colorMatrix(float brightness, float saturation, float contrast);

float interpolateOpacity(float start, float target, float progress);

QString unescapeWindowClass(const QString &line);
QStringList parseWindowClasses(const QString &text);
QStringList parseExcludedClasses(const QString &text);

struct X11BlurRegion
{
    bool wholeWindow = false;
    QList<QRect> rects;
};

std::optional<X11BlurRegion> parseX11BlurRegion(std::span<const uint32_t> cardinals);

}
