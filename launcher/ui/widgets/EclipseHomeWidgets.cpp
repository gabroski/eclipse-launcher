// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Eclipse Launcher - Minecraft Launcher (a fork of Prism Launcher)
 *  Copyright (C) 2026 Eclipse Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "EclipseHomeWidgets.h"

#include <QDragEnterEvent>
#include <QLinearGradient>
#include <QMimeData>
#include <QPainter>
#include <QPainterPath>

#include "BaseInstance.h"
#include "ui/instanceview/EclipseCardDelegate.h"
#include "ui/themes/EclipseDarkTheme.h"

namespace {
QColor withAlpha(QColor c, int alpha)
{
    c.setAlpha(alpha);
    return c;
}

void drawCover(QPainter& p, const QRect& area, const QPixmap& art)
{
    QRect target(QPoint(), art.size().scaled(area.size(), Qt::KeepAspectRatioByExpanding));
    target.moveCenter(area.center());
    p.drawPixmap(target, art);
}

}  // namespace

// ---------------------------------------------------------------- backdrop

EclipseBackdrop::EclipseBackdrop(QWidget* parent) : QWidget(parent)
{
    setAcceptDrops(true);
}

void EclipseBackdrop::setPicture(const QString& path)
{
    if (path == m_path)
        return;
    m_path = path;
    m_art = EclipseCardDelegate::loadBanner(path, QSize(1920, 1080));
    if (m_art.isNull())
        m_art = EclipseCardDelegate::loadBanner(":/eclipse/scenes/eclipse.jpg", QSize(1920, 1080));
    m_composed = {};
    update();
}

void EclipseBackdrop::setFullArt(bool full)
{
    if (m_fullArt == full)
        return;
    m_fullArt = full;
    m_composed = {};
    update();
}

void EclipseBackdrop::compose()
{
    const qreal dpr = devicePixelRatioF();
    m_composed = QPixmap(size() * dpr);
    m_composed.setDevicePixelRatio(dpr);
    QPainter p(&m_composed);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QRect r = rect();
    drawCover(p, r, m_art);

    QLinearGradient vertical(r.topLeft(), r.bottomLeft());
    if (!m_fullArt) {
        // other pages: only a hint of the art behind the top bar
        vertical.setColorAt(0.0, withAlpha(Eclipse::Void, 150));
        vertical.setColorAt(0.2, Eclipse::Void);
        p.fillRect(r, vertical);
        return;
    }
    // keep the title (left), top bar and recent row (bottom) readable on any picture
    QLinearGradient left(r.topLeft(), r.topRight());
    left.setColorAt(0.0, withAlpha(Eclipse::Void, 190));
    left.setColorAt(0.45, withAlpha(Eclipse::Void, 70));
    left.setColorAt(0.8, withAlpha(Eclipse::Void, 0));
    p.fillRect(r, left);
    vertical.setColorAt(0.0, withAlpha(Eclipse::Void, 150));
    vertical.setColorAt(0.2, withAlpha(Eclipse::Void, 10));
    vertical.setColorAt(0.5, withAlpha(Eclipse::Void, 10));
    vertical.setColorAt(1.0, withAlpha(Eclipse::Void, 235));
    p.fillRect(r, vertical);
}

void EclipseBackdrop::paintEvent(QPaintEvent*)
{
    if (m_composed.isNull() || m_composed.devicePixelRatio() != devicePixelRatioF())
        compose();
    QPainter(this).drawPixmap(0, 0, m_composed);
}

void EclipseBackdrop::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    m_composed = {};
    if (onResized)
        onResized();
}

void EclipseBackdrop::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void EclipseBackdrop::dropEvent(QDropEvent* event)
{
    if (!event->mimeData()->hasUrls())
        return;
    event->acceptProposedAction();
    if (onDropped)
        onDropped(event->mimeData()->urls());
}

// ---------------------------------------------------------------- recent card

EclipseRecentCard::EclipseRecentCard(BaseInstance* instance, const QIcon& icon, QWidget* parent)
    : QAbstractButton(parent), m_icon(icon), m_isTile(!instance)
{
    setFixedHeight(208);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);
    if (m_isTile) {
        setFixedWidth(96);
        setText(QObject::tr("See all"));
        return;
    }
    setMinimumWidth(200);
    setMaximumWidth(480);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setText(instance->name());
    setAccessibleName(instance->name());
    m_caption = EclipseCardDelegate::captionFor(instance);
    m_art = EclipseCardDelegate::bannerFor(instance);
}

void EclipseRecentCard::setCurrent(bool current)
{
    if (m_current == current)
        return;
    m_current = current;
    update();
}

void EclipseRecentCard::mouseDoubleClickEvent(QMouseEvent* event)
{
    QAbstractButton::mouseDoubleClickEvent(event);
    if (event->button() == Qt::LeftButton && onDoubleClicked)
        onDoubleClicked();
}

void EclipseRecentCard::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    const bool hot = underMouse();
    QPainterPath shape;
    shape.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 12, 12);
    p.save();
    p.setClipPath(shape);

    if (m_isTile) {
        p.fillRect(rect(), withAlpha(hot ? Eclipse::Penumbra : Eclipse::Umbra, 225));
        QRect iconRect(0, 0, 24, 24);
        iconRect.moveCenter(rect().center() - QPoint(0, 14));
        m_icon.paint(&p, iconRect);
        p.setPen(hot ? QColor(Qt::white) : Eclipse::Text);
        p.drawText(rect().adjusted(4, 34, -4, 0), Qt::AlignCenter, text());
    } else {
        drawCover(p, rect(), m_art);
        QLinearGradient shade(rect().topLeft(), rect().bottomLeft());
        shade.setColorAt(0.35, withAlpha(Eclipse::Void, hot ? 0 : 40));
        shade.setColorAt(1.0, withAlpha(Eclipse::Void, 235));
        p.fillRect(rect(), shade);

        const QRect textArea = rect().adjusted(16, 0, -16, -14);
        QFont captionFont = font();
        const int captionHeight = QFontMetrics(captionFont).height();
        QFont nameFont = font();
        nameFont.setPointSizeF(nameFont.pointSizeF() * 1.25);
        nameFont.setWeight(QFont::DemiBold);
        p.setFont(captionFont);
        p.setPen(QColor(0xC5, 0xCB, 0xE8));
        p.drawText(textArea, Qt::AlignLeft | Qt::AlignBottom, m_caption);
        p.setFont(nameFont);
        p.setPen(Qt::white);
        p.drawText(textArea.adjusted(0, 0, 0, -captionHeight), Qt::AlignLeft | Qt::AlignBottom,
                   QFontMetrics(nameFont).elidedText(text(), Qt::ElideRight, textArea.width()));
    }
    p.restore();

    p.setBrush(Qt::NoBrush);
    if (m_current || hasFocus())
        p.setPen(QPen(Eclipse::CoronaHover, 2));
    else
        p.setPen(QPen(QColor(255, 255, 255, hot ? 70 : 26), 1));
    p.drawPath(shape);
}
