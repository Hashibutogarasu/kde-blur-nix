#pragma once

#include "blurlogic.h"
#include "window.h"

#include <QRect>
#include <QRegion>

#include <cmath>

namespace KWin
{

inline bool isMenu(const EffectWindow *w)
{
    return w->isMenu() || w->isDropdownMenu() || w->isPopupMenu() || w->isPopupWindow();
}

inline bool isTaskbar(const EffectWindow *w)
{
    return w->isDock() && !w->isFullScreen() && BlurLogic::isPanelSized(w->width(), w->height());
}

inline bool isDockFloating(const EffectWindow *dock, const QRegion blurRegion)
{
    // If the pixel at (0, height / 2) for horizontal panels and (width / 2, 0) for vertical panels doesn't belong to
    // the blur region, the dock is most likely floating. The (0,0) pixel may be outside the blur region if the dock
    // can float but isn't at the moment.
    return !blurRegion.intersects(QRect(0, dock->height() / 2, 1, 1)) && !blurRegion.intersects(QRect(dock->width() / 2, 0, 1, 1));
}

inline QRectF scaledRect(const QRectF &rect, qreal scale)
{
    return QRectF(rect.x() * scale, rect.y() * scale, rect.width() * scale, rect.height() * scale);
}

inline QRectF snapToPixelGridF(const QRectF &rect)
{
    return QRectF(QPointF(std::round(rect.left()), std::round(rect.top())),
                  QPointF(std::round(rect.right()), std::round(rect.bottom())));
}

inline QRect snapToPixelGrid(const QRectF &rect)
{
    const QRectF snapped = snapToPixelGridF(rect);
    return QRect(QPoint(snapped.left(), snapped.top()), QPoint(snapped.right() - 1, snapped.bottom() - 1));
}

inline bool isPlasmaWidget(const EffectWindow *w)
{
    return w->window()->resourceClass() == QStringLiteral("plasmashell") && !w->isDock() && !w->isDesktop();
}

}