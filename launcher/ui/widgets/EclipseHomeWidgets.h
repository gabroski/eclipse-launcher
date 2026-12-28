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

#include <QAbstractButton>
#include <QIcon>
#include <QList>
#include <QPixmap>
#include <QUrl>
#include <QWidget>
#include <functional>

class BaseInstance;

/// Window backdrop: a picture behind the home page, fading into the page colour elsewhere.
class EclipseBackdrop : public QWidget {
   public:
    explicit EclipseBackdrop(QWidget* parent);
    void setPicture(const QString& path);
    void setFullArt(bool full);

    std::function<void()> onResized;
    std::function<void(QList<QUrl>)> onDropped;

   protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void dragEnterEvent(QDragEnterEvent*) override;
    void dropEvent(QDropEvent*) override;

   private:
    void compose();

    QString m_path;
    QPixmap m_art;
    QPixmap m_composed;
    bool m_fullArt = true;
};

/// Large art card in the home page's "recent" row. Without an instance it is the "all versions" tile.
class EclipseRecentCard : public QAbstractButton {
   public:
    EclipseRecentCard(BaseInstance* instance, const QIcon& icon, QWidget* parent);
    void setCurrent(bool current);
    std::function<void()> onDoubleClicked;

   protected:
    void paintEvent(QPaintEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;

   private:
    QString m_caption;
    QIcon m_icon;
    QPixmap m_art;
    bool m_isTile = false;
    bool m_current = false;
};
