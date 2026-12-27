#pragma once

#include <KSharedConfig>

#include <QString>

namespace KWin::TaskbarAppearance
{

enum Appearance
{
    PlasmaDefault = 0,
    Dark = 1,
    Light = 2,
    SystemColors = 3,
};

QString plasmaStyleName(int appearance);

void apply(const KSharedConfig::Ptr &plasmarc, int appearance);

}
