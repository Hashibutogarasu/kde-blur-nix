#include "taskbarappearance.h"

#include <KConfigGroup>

namespace KWin::TaskbarAppearance
{

QString plasmaStyleName(int appearance)
{
    switch (appearance) {
    case Dark:
        return QStringLiteral("kde-blur-dark");
    case Light:
        return QStringLiteral("kde-blur-light");
    case SystemColors:
        return QStringLiteral("kde-blur");
    default:
        return QString();
    }
}

static bool isWrittenByThisEffect(const QString &style)
{
    return style == plasmaStyleName(Dark) || style == plasmaStyleName(Light) || style == plasmaStyleName(SystemColors)
        || style == QLatin1String("breeze-dark") || style == QLatin1String("breeze-light");
}

void apply(const KSharedConfig::Ptr &plasmarc, int appearance)
{
    KConfigGroup theme(plasmarc, QStringLiteral("Theme"));
    const QString wanted = plasmaStyleName(appearance);
    if (!wanted.isEmpty()) {
        theme.writeEntry("name", wanted, KConfigBase::Notify);
    } else if (isWrittenByThisEffect(theme.readEntry("name", QString()))) {
        theme.deleteEntry("name", KConfigBase::Notify);
    }
    plasmarc->sync();
}

}
