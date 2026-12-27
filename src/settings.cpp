#include "settings.h"
#include "blurconfig.h"
#include "blurlogic.h"

namespace KWin
{

void BlurSettings::read()
{
    BlurConfig::self()->read();

    general.blurStrength = BlurConfig::blurStrength() - 1;
    general.noiseStrength = BlurConfig::noiseStrength();
    general.windowOpacityAffectsBlur = BlurConfig::transparentBlur();
    general.brightness = BlurConfig::brightness();
    general.saturation = BlurConfig::saturation();
    general.contrast = BlurConfig::contrast();
    general.blurOpacity = BlurConfig::blurOpacity();

    dock.separateSettings = BlurConfig::dockSeparateSettings();
    dock.blurStrength = BlurConfig::dockBlurStrength() - 1;
    dock.brightness = BlurConfig::dockBrightness();
    dock.saturation = BlurConfig::dockSaturation();
    dock.contrast = BlurConfig::dockContrast();
    dock.opacity = BlurConfig::dockOpacity();
    const QColor dockColor = BlurConfig::dockBackgroundColor();
    dock.backgroundColor = QVector4D(dockColor.redF(), dockColor.greenF(), dockColor.blueF(), static_cast<float>(BlurConfig::dockBackgroundColorStrength()));

    inactive.enable = BlurConfig::inactiveBlur();
    inactive.blurStrengthMultiplier = BlurConfig::inactiveBlurStrengthMultiplier();
    inactive.brightnessMultiplier = BlurConfig::inactiveBrightnessMultiplier();
    inactive.saturationMultiplier = BlurConfig::inactiveSaturationMultiplier();
    inactive.contrastMultiplier = BlurConfig::inactiveContrastMultiplier();
    inactive.opacityMultiplier = BlurConfig::inactiveOpacityMultiplier();
    inactive.animationDuration = BlurConfig::inactiveAnimationDuration();
    inactive.windowTranslucency = BlurConfig::inactiveWindowTranslucency();
    inactive.windowOpacity = BlurConfig::inactiveWindowOpacity();
    inactive.moveOpacity = BlurConfig::inactiveMoveOpacity();
    inactive.resizeOpacity = BlurConfig::inactiveResizeOpacity();
    inactive.excludedClasses = BlurLogic::parseExcludedClasses(BlurConfig::inactiveExcludedClasses());

    forceBlur.windowClasses = BlurLogic::parseWindowClasses(BlurConfig::windowClasses());
    forceBlur.windowClassMatchingMode = BlurConfig::blurMatching() ? WindowClassMatchingMode::Whitelist : WindowClassMatchingMode::Blacklist;
    forceBlur.blurDecorations = BlurConfig::blurDecorations();
    forceBlur.blurMenus = BlurConfig::blurMenus();
    forceBlur.blurDocks = BlurConfig::blurDocks();
    forceBlur.blurPlasmaWidgets = BlurConfig::blurPlasmaWidgets();

    roundedCorners.windowTopRadius = BlurConfig::topCornerRadius();
    roundedCorners.windowBottomRadius = BlurConfig::bottomCornerRadius();
    roundedCorners.menuRadius = BlurConfig::menuCornerRadius();
    roundedCorners.dockRadius = BlurConfig::dockCornerRadius();
    roundedCorners.antialiasing = BlurConfig::roundedCornersAntialiasing();
    roundedCorners.roundMaximized = BlurConfig::roundCornersOfMaximizedWindows();

    staticBlur.enable = BlurConfig::fakeBlur();
    staticBlur.disableWhenWindowBehind = BlurConfig::fakeBlurDisableWhenWindowBehind();
    staticBlur.customImage = QImage(BlurConfig::fakeBlurImage());
    if (BlurConfig::fakeBlurImageSourceDesktopWallpaper()) {
        staticBlur.imageSource = StaticBlurImageSource::DesktopWallpaper;
    } else {
        staticBlur.imageSource = StaticBlurImageSource::Custom;
    }
    staticBlur.blurCustomImage = BlurConfig::fakeBlurCustomImageBlur();

    refraction.edgeSizePixels = BlurConfig::refractionEdgeSize() * 10;
    refraction.refractionStrength = BlurConfig::refractionStrength() / 20.0;
    refraction.refractionNormalPow = BlurConfig::refractionNormalPow() / 2.0;
    refraction.refractionRGBFringing = BlurConfig::refractionRGBFringing() / 20.0;
    refraction.refractionTextureRepeatMode = BlurConfig::refractionTextureRepeatMode();
}

}