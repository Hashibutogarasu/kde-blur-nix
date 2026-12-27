/*
    SPDX-FileCopyrightText: 2010 Fredrik Höglund <fredrik@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "blur_config.h"

//#include <config-kwin.h>

// KConfigSkeleton
#include "blurconfig.h"

#include "taskbarappearance.h"

#include <KPluginFactory>
#include "kwineffects_interface.h"

#include <QFileDialog>
#include <QPushButton>

namespace KWin
{

K_PLUGIN_CLASS(BlurEffectConfig)

BlurEffectConfig::BlurEffectConfig(QObject *parent, const KPluginMetaData &data)
    : KCModule(parent, data)
{
    ui.setupUi(widget());
    BlurConfig::instance("kwinrc");
    addConfig(BlurConfig::self(), widget());

    connect(ui.staticBlurImagePicker, &QPushButton::clicked, this, &BlurEffectConfig::slotStaticBlurImagePickerClicked);

    const auto updateSeparateSettings = [this](bool separate) {
        ui.kcfg_DockBlurStrength->setEnabled(separate);
        ui.kcfg_DockBrightness->setEnabled(separate);
        ui.kcfg_DockSaturation->setEnabled(separate);
        ui.kcfg_DockContrast->setEnabled(separate);
    };
    connect(ui.kcfg_DockSeparateSettings, &QCheckBox::toggled, this, updateSeparateSettings);
    updateSeparateSettings(ui.kcfg_DockSeparateSettings->isChecked());

    QFile about(":/effects/forceblur/kcm/about.html");
    if (about.open(QIODevice::ReadOnly)) {
        const auto html = about.readAll()
            .replace("${version}", ABOUT_VERSION_STRING)
            .replace("${repo}", "https://github.com/taj-ny/kwin-effects-forceblur");
        ui.aboutText->setHtml(html);
    }

    setupContextualHelp();
}

BlurEffectConfig::~BlurEffectConfig()
{
}

void BlurEffectConfig::slotStaticBlurImagePickerClicked()
{
    const auto imagePath = QFileDialog::getOpenFileName(widget(), "Select image", {}, "Images (*.png *.jpg *.jpeg *.bmp)");
    if (imagePath.isNull()) {
        return;
    }

    ui.kcfg_FakeBlurImage->setText(imagePath);
}

void BlurEffectConfig::setContextualHelp(
    KContextualHelpButton *const contextualHelpButton,
    const QString &text,
    QWidget *const heightHintWidget
)
{
    contextualHelpButton->setContextualHelpText(text);
    if (heightHintWidget) {
        const auto ownHeightHint = contextualHelpButton->sizeHint().height();
        const auto otherHeightHint = heightHintWidget->sizeHint().height();
        if (ownHeightHint >= otherHeightHint) {
            contextualHelpButton->setHeightHintWidget(heightHintWidget);
        }
    }
}

void BlurEffectConfig::setupContextualHelp()
{
    setContextualHelp(
        ui.windowClassesContextualHelp,
        QStringLiteral("<p>Specify one window class per line.</p>") +
        QStringLiteral("<p>Use <code>$blank</code> to match empty window classes.<br/>") +
        QStringLiteral("Use <code>$$</code> for literal dollar sign.</p>"),
        ui.windowClassesBriefDescription
    );
}

void BlurEffectConfig::save()
{
    KCModule::save();

    TaskbarAppearance::apply(KSharedConfig::openConfig(QStringLiteral("plasmarc")), BlurConfig::dockAppearance());

    OrgKdeKwinEffectsInterface interface(QStringLiteral("org.kde.KWin"),
                                         QStringLiteral("/Effects"),
                                         QDBusConnection::sessionBus());

    const QString effectName = QGuiApplication::platformName() == QStringLiteral("xcb")
        ? QStringLiteral("forceblur_x11")
        : QStringLiteral("forceblur");

    interface.reconfigureEffect(effectName).waitForFinished();
}

} // namespace KWin

#include "blur_config.moc"

#include "moc_blur_config.cpp"
