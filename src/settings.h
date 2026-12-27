#pragma once

#include <QImage>
#include <QStringList>
#include <QVector4D>

namespace KWin
{

enum class StaticBlurImageSource
{
    Custom,
    DesktopWallpaper
};

enum class WindowClassMatchingMode
{
    Blacklist,
    Whitelist
};


struct GeneralSettings
{
    int blurStrength;
    int noiseStrength;
    bool windowOpacityAffectsBlur;
    float brightness;
    float saturation;
    float contrast;
    int blurOpacity;
};

struct DockSettings
{
    bool separateSettings;
    int blurStrength;
    float brightness;
    float saturation;
    float contrast;
    int opacity;
    QVector4D backgroundColor;
};

struct InactiveSettings
{
    bool enable;
    float blurStrengthMultiplier;
    float brightnessMultiplier;
    float saturationMultiplier;
    float contrastMultiplier;
    float opacityMultiplier;
    int animationDuration;
    bool windowTranslucency;
    int windowOpacity;
    int moveOpacity;
    int resizeOpacity;
    QStringList excludedClasses;
};

struct ForceBlurSettings
{
    QStringList windowClasses;
    WindowClassMatchingMode windowClassMatchingMode;
    bool blurDecorations;
    bool blurMenus;
    bool blurDocks;
    bool blurPlasmaWidgets;
};

struct RoundedCornersSettings
{
    float windowTopRadius;
    float windowBottomRadius;
    float menuRadius;
    float dockRadius;
    float antialiasing;
    bool roundMaximized;
};

struct StaticBlurSettings
{
    bool enable;
    bool disableWhenWindowBehind;
    StaticBlurImageSource imageSource;
    QImage customImage;
    bool blurCustomImage;
};

struct RefractionSettings
{
    float edgeSizePixels;
    float refractionStrength;
    float refractionNormalPow;
    float refractionRGBFringing;
    int refractionTextureRepeatMode;
};

class BlurSettings
{
public:
    GeneralSettings general{};
    DockSettings dock{};
    InactiveSettings inactive{};
    ForceBlurSettings forceBlur{};
    RoundedCornersSettings roundedCorners{};
    StaticBlurSettings staticBlur{};
    RefractionSettings refraction{};

    void read();
};

}
