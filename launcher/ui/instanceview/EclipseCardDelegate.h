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

#include <QCache>
#include <QDateTime>
#include <QPixmap>

#include "InstanceDelegate.h"

class BaseInstance;

/// Paints instances as wide 16:9 cards (art, name, version and loader, hover actions).
/// Inherits ListViewDelegate so inline renaming keeps working.
class EclipseCardDelegate : public ListViewDelegate {
    Q_OBJECT
   public:
    enum class CardAction { None, Launch, Edit, Folder };

    explicit EclipseCardDelegate(QObject* parent = nullptr);

    static constexpr int CardWidth = 264;     // default / minimum card width
    static constexpr int FooterHeight = 0;

    /// The view stretches cards to fill each row; banner stays 16:9.
    void setCardWidth(int width) { m_cardWidth = width; }
    int cardWidth() const { return m_cardWidth; }
    static int bannerHeightFor(int width) { return width * 9 / 16; }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    void updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    /// Which hover action (if any) sits under \p pos for a card drawn in \p cardRect.
    static CardAction actionAt(const QRect& cardRect, const QPoint& pos);

    /// Loader name for an instance ("Fabric", "NeoForge", "Forge", "Quilt", "LiteLoader", "Vanilla").
    static QString loaderName(BaseInstance* instance);
    /// Minecraft version string for an instance, or empty.
    static QString minecraftVersion(BaseInstance* instance);
    /// Banner pixmap for an instance: banner.png/jpg in the instance folder, else newest screenshot. Null if none.
    static QPixmap bannerFor(BaseInstance* instance);
    /// Path of the image bannerFor() uses, or empty.
    static QString bannerPathFor(BaseInstance* instance);
    /// Decodes an image scaled to cover \p cover. Null if it is missing, broken or absurdly large.
    static QPixmap loadBanner(const QString& path, const QSize& cover);
    /// "1.21.11 Fabric"
    static QString captionFor(BaseInstance* instance);

   private:
    int m_cardWidth = CardWidth;
    static QRect bannerRect(const QRect& card);
    static QRect launchButtonRect(const QRect& card);
    static QRect editButtonRect(const QRect& card);
    static QRect folderButtonRect(const QRect& card);
};
