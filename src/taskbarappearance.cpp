#include "taskbarappearance.h"

#include <KConfigGroup>

namespace KWin::TaskbarAppearance
{

QString plasmaStyleName(int appearance)
{
    switch (appearance) {
    case Dark:
        return QStringLiteral("breeze-dark");
    case Light:
        return QStringLiteral("breeze-light");
    default:
        return QString();
    }
}

void apply(const KSharedConfig::Ptr &plasmarc, int appearance)
{
    KConfigGroup theme(plasmarc, QStringLiteral("Theme"));
    const QString wanted = plasmaStyleName(appearance);
    if (!wanted.isEmpty()) {
        theme.writeEntry("name", wanted, KConfigBase::Notify);
    } else {
        const QString current = theme.readEntry("name", QString());
        if (current == plasmaStyleName(Dark) || current == plasmaStyleName(Light)) {
            theme.deleteEntry("name", KConfigBase::Notify);
        }
    }
    plasmarc->sync();
}

}
