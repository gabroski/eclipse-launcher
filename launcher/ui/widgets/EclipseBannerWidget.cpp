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
#include "EclipseBannerWidget.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

#include "Application.h"
#include "BaseInstance.h"
#include "ui/instanceview/EclipseCardDelegate.h"
#include "ui/themes/EclipseDarkTheme.h"

EclipseBannerWidget::EclipseBannerWidget(QWidget* parent) : QWidget(parent)
    {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
        setToolTip(QObject::tr("Click to change the instance icon"));
    }
void EclipseBannerWidget::setInstance(BaseInstance* instance, const QIcon& icon)
    {
        m_instance = instance;
        m_icon = icon;
        m_pixmap = EclipseCardDelegate::bannerFor(instance);
        update();
    }
void EclipseBannerWidget::resizeEvent(QResizeEvent*)
{
    setFixedHeight(width() * 9 / 16);
}

void EclipseBannerWidget::mouseReleaseEvent(QMouseEvent*)
    {
        if (onClicked)
            onClicked();
    }
void EclipseBannerWidget::paintEvent(QPaintEvent*)
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        QPainterPath path;
        path.addRoundedRect(r, 14, 14);
        p.setClipPath(path);

        if (!m_pixmap.isNull()) {
            const QSize scaled = m_pixmap.size().scaled(size(), Qt::KeepAspectRatioByExpanding);
            QRect target(QPoint(), scaled);
            target.moveCenter(rect().center());
            p.drawPixmap(target, m_pixmap);
            QLinearGradient shade(rect().topLeft(), rect().bottomLeft());
            shade.setColorAt(0.5, QColor(11, 13, 18, 0));
            shade.setColorAt(1.0, QColor(11, 13, 18, 170));
            p.fillRect(rect(), shade);
        } else {
            p.fillRect(rect(), QColor(0x10, 0x13, 0x1C));
            QRadialGradient glow(QPointF(rect().center()), width() * 0.6);
            QColor a = m_instance ? Eclipse::Corona : Eclipse::Violet;
            a.setAlpha(120);
            QColor b = a;
            b.setAlpha(0);
            glow.setColorAt(0, a);
            glow.setColorAt(1, b);
            p.fillRect(rect(), glow);
            const int side = qMin(84, height() - 40);
            QRect ir(0, 0, side, side);
            ir.moveCenter(rect().center());
            (m_instance ? m_icon : APPLICATION->logo()).paint(&p, ir);
        }
        p.setClipping(false);
        p.setPen(QPen(Eclipse::Border, 1));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }


