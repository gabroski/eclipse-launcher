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
#pragma once

#include <QIcon>
#include <QPixmap>
#include <QWidget>
#include <functional>

class BaseInstance;

/// 16:9 banner for an instance (custom banner / newest screenshot / generated corona glow).
class EclipseBannerWidget : public QWidget {
   public:
    explicit EclipseBannerWidget(QWidget* parent);
    void setInstance(BaseInstance* instance, const QIcon& icon);
    std::function<void()> onClicked;

   protected:
    QSize sizeHint() const override { return { 280, 158 }; }
    void resizeEvent(QResizeEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void paintEvent(QPaintEvent*) override;

   private:
    BaseInstance* m_instance = nullptr;
    QIcon m_icon;
    QPixmap m_pixmap;
};
