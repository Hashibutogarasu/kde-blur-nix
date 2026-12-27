#pragma once

#include <KSharedConfig>

#include <QString>

namespace KWin::TaskbarAppearance
{

enum Appearance
{
    FollowSystem = 0,
    Dark = 1,
    Light = 2,
};

QString plasmaStyleName(int appearance);

void apply(const KSharedConfig::Ptr &plasmarc, int appearance);

}
