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
#include "EclipseCardDelegate.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QIcon>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

#include "BaseInstance.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/themes/EclipseDarkTheme.h"

namespace {
constexpr int Radius = 12;

struct CachedBanner {
    QPixmap pixmap;
    QDateTime checked;
};

QCache<QString, CachedBanner>& bannerCache()
{
    static QCache<QString, CachedBanner> cache(64);
    return cache;
}

QColor loaderColor(const QString& loader)
{
    if (loader == "Fabric")
        return QColor(0xDB, 0xB8, 0x8C);
    if (loader == "Quilt")
        return QColor(0xC0, 0x84, 0xFC);
    if (loader == "NeoForge")
        return QColor(0xF9, 0x73, 0x16);
    if (loader == "Forge")
        return QColor(0x60, 0xA5, 0xFA);
    if (loader == "LiteLoader")
        return QColor(0x34, 0xD3, 0x99);
    return Eclipse::Muted;
}

void drawPill(QPainter* p, const QRect& r, const QString& text, const QColor& fg, const QColor& bg, const QFont& font)
{
    p->save();
    p->setPen(Qt::NoPen);
    p->setBrush(bg);
    p->drawRoundedRect(r, r.height() / 2.0, r.height() / 2.0);
    p->setPen(fg);
    p->setFont(font);
    p->drawText(r, Qt::AlignCenter, text);
    p->restore();
}

int pillWidth(const QFont& font, const QString& text)
{
    return QFontMetrics(font).horizontalAdvance(text) + 16;
}

void drawCircleButton(QPainter* p, const QRect& r, const QIcon& icon, bool primary, bool hot)
{
    p->save();
    p->setPen(primary ? Qt::NoPen : QPen(QColor(255, 255, 255, 40), 1));
    QColor bg = primary ? (hot ? Eclipse::CoronaHover : Eclipse::Corona) : QColor(11, 13, 18, hot ? 235 : 190);
    p->setBrush(bg);
    p->drawEllipse(r);
    const int pad = primary ? r.width() / 4 : r.width() / 4;
    QRect ir = r.adjusted(pad, pad, -pad, -pad);
    if (primary) {
        // solid play triangle in obsidian on amber
        QPainterPath tri;
        const QRectF t = QRectF(ir).adjusted(ir.width() * 0.12, 0, 0, 0);
        tri.moveTo(t.left(), t.top());
        tri.lineTo(t.right(), t.center().y());
        tri.lineTo(t.left(), t.bottom());
        tri.closeSubpath();
        p->setRenderHint(QPainter::Antialiasing);
        p->fillPath(tri, Eclipse::Void);
    } else {
        icon.paint(p, ir);
    }
    p->restore();
}
}  // namespace

EclipseCardDelegate::EclipseCardDelegate(QObject* parent) : ListViewDelegate(parent) {}

QSize EclipseCardDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const
{
    return { m_cardWidth, bannerHeightFor(m_cardWidth) + FooterHeight };
}

QRect EclipseCardDelegate::bannerRect(const QRect& card)
{
    return { card.left(), card.top(), card.width(), bannerHeightFor(card.width()) };
}

QRect EclipseCardDelegate::launchButtonRect(const QRect& card)
{
    const int s = 52;
    const QRect b = bannerRect(card);
    return { b.center().x() - s / 2 + 1, b.center().y() - s / 2 + 1, s, s };
}

QRect EclipseCardDelegate::editButtonRect(const QRect& card)
{
    const int s = 30;
    return { card.right() - 2 * s - 12, card.top() + 10, s, s };
}

QRect EclipseCardDelegate::folderButtonRect(const QRect& card)
{
    const int s = 30;
    return { card.right() - s - 8, card.top() + 10, s, s };
}

EclipseCardDelegate::CardAction EclipseCardDelegate::actionAt(const QRect& cardRect, const QPoint& pos)
{
    if (launchButtonRect(cardRect).contains(pos))
        return CardAction::Launch;
    if (editButtonRect(cardRect).contains(pos))
        return CardAction::Edit;
    if (folderButtonRect(cardRect).contains(pos))
        return CardAction::Folder;
    return CardAction::None;
}

namespace {
struct PackInfo {
    QString version;
    QString loader;
    QDateTime modified;
    qint64 size = 0;
};

/// Reads Minecraft version + mod loader from the instance's mmc-pack.json (cached by mtime),
/// so cards work without loading each instance's full PackProfile.
PackInfo packInfo(BaseInstance* instance)
{
    static QHash<QString, PackInfo> cache;
    if (cache.size() > 512)
        cache.clear();
    if (!dynamic_cast<MinecraftInstance*>(instance))
        return {};
    const QString path = QDir(instance->instanceRoot()).filePath("mmc-pack.json");
    const QFileInfo fi(path);
    if (!fi.exists())
        return {};
    auto it = cache.find(path);
    if (it != cache.end() && it->modified == fi.lastModified() && it->size == fi.size())
        return *it;

    PackInfo info;
    info.modified = fi.lastModified();
    info.size = fi.size();
    info.loader = "Vanilla";
    QFile f(path);
    if (fi.size() <= 512 * 1024 && f.open(QIODevice::ReadOnly)) {
        const auto components = QJsonDocument::fromJson(f.readAll()).object().value("components").toArray();
        static const QList<QPair<QString, QString>> loaders{ { "net.neoforged", "NeoForge" },
                                                            { "net.minecraftforge", "Forge" },
                                                            { "org.quiltmc.quilt-loader", "Quilt" },
                                                            { "net.fabricmc.fabric-loader", "Fabric" },
                                                            { "com.mumfrey.liteloader", "LiteLoader" } };
        QString found;
        for (const auto& c : components) {
            const auto obj = c.toObject();
            const QString uid = obj.value("uid").toString();
            const QString version = obj.value("version").toString(obj.value("cachedVersion").toString());
            if (uid == "net.minecraft")
                info.version = version.left(24);
            for (const auto& [loaderUid, name] : loaders) {
                if (uid == loaderUid && found.isEmpty())
                    found = name;
            }
        }
        if (!found.isEmpty())
            info.loader = found;
    }
    cache.insert(path, info);
    return info;
}
}  // namespace

QString EclipseCardDelegate::loaderName(BaseInstance* instance)
{
    return packInfo(instance).loader;
}

QString EclipseCardDelegate::minecraftVersion(BaseInstance* instance)
{
    return packInfo(instance).version;
}

QPixmap EclipseCardDelegate::bannerFor(BaseInstance* instance)
{
    if (!instance)
        return {};
    const QString key = instance->id();
    const auto now = QDateTime::currentDateTimeUtc();
    if (auto* hit = bannerCache().object(key); hit && hit->checked.secsTo(now) < 30)
        return hit->pixmap;

    QString path;
    const QDir root(instance->instanceRoot());
    for (const auto& name : { "banner.png", "banner.jpg", "banner.jpeg", "banner.webp" }) {
        if (root.exists(name)) {
            path = root.filePath(name);
            break;
        }
    }
    if (path.isEmpty()) {
        const QDir shots(QDir(instance->gameRoot()).filePath("screenshots"));
        const auto files = shots.entryInfoList({ "*.png", "*.jpg" }, QDir::Files, QDir::Time);
        if (!files.isEmpty())
            path = files.first().absoluteFilePath();
    }

    auto* entry = new CachedBanner{ {}, now };
    if (!path.isEmpty()) {
        // decode at a bounded size; skip absurd images (e.g. a huge or malformed file dropped in the folder)
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const QSize src = reader.size();
        constexpr qint64 maxPixels = 8192LL * 8192LL;
        if (src.isValid() && qint64(src.width()) * src.height() <= maxPixels) {
            const QSize target = src.scaled(QSize(CardWidth * 3, bannerHeightFor(CardWidth * 3)), Qt::KeepAspectRatioByExpanding)
                                     .boundedTo(QSize(2048, 2048));
            reader.setScaledSize(target);
            const QImage img = reader.read();
            if (!img.isNull())
                entry->pixmap = QPixmap::fromImage(img);
        }
    }
    QPixmap result = entry->pixmap;
    bannerCache().insert(key, entry);
    return result;
}

void EclipseCardDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    auto* instance = static_cast<BaseInstance*>(index.data(InstanceList::InstancePointerRole).value<void*>());
    const QRect card = opt.rect.adjusted(0, 0, -1, -1);
    const QRect banner = bannerRect(card);
    const bool selected = opt.state & QStyle::State_Selected;
    const bool hover = opt.state & QStyle::State_MouseOver;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);

    QPainterPath cardPath;
    cardPath.addRoundedRect(card, Radius, Radius);

    // card body
    painter->fillPath(cardPath, hover || selected ? Eclipse::Penumbra : Eclipse::Umbra);

    // banner
    painter->save();
    QPainterPath bannerPath;
    bannerPath.addRoundedRect(banner.adjusted(0, 0, 0, Radius), Radius, Radius);
    painter->setClipPath(bannerPath.intersected(cardPath));

    const QPixmap px = bannerFor(instance);
    if (!px.isNull()) {
        const QSize scaled = px.size().scaled(banner.size(), Qt::KeepAspectRatioByExpanding);
        QRect target(QPoint(), scaled);
        target.moveCenter(banner.center());
        painter->drawPixmap(target, px);
    } else {
        // generated "eclipse" banner: obsidian with a tinted corona glow seeded by the instance name
        painter->fillRect(banner, QColor(0x10, 0x13, 0x1C));
        const uint seed = qHash(opt.text);
        const QColor tint = (seed % 3 == 0) ? Eclipse::Violet : (seed % 3 == 1 ? Eclipse::Corona : QColor(0xDC, 0x26, 0x26));
        QRadialGradient glow(banner.center() + QPoint(int(seed % 60) - 30, 6), banner.width() * 0.55);
        QColor t1 = tint;
        t1.setAlpha(110);
        QColor t2 = tint;
        t2.setAlpha(0);
        glow.setColorAt(0.0, t1);
        glow.setColorAt(1.0, t2);
        painter->fillRect(banner, glow);
        // large instance icon
        const int iconSide = 64;
        QRect iconRect(0, 0, iconSide, iconSide);
        iconRect.moveCenter(banner.center());
        opt.icon.paint(painter, iconRect, Qt::AlignCenter);
    }

    // dark gradient overlay for legibility
    QLinearGradient shade(banner.topLeft(), banner.bottomLeft());
    shade.setColorAt(0.0, QColor(11, 13, 18, 30));
    shade.setColorAt(0.55, QColor(11, 13, 18, 40));
    shade.setColorAt(1.0, QColor(20, 24, 34, hover || selected ? 235 : 225));
    painter->fillRect(banner, shade);

    if (instance && instance->isRunning()) {
        drawPill(painter, QRect(banner.left() + 10, banner.top() + 10, 74, 22), QObject::tr("Running"), Eclipse::Void, Eclipse::Corona,
                 [&] {
                     QFont f = opt.font;
                     f.setPointSizeF(f.pointSizeF() * 0.82);
                     f.setBold(true);
                     return f;
                 }());
    } else if (instance && (instance->hasCrashed() || instance->hasVersionBroken())) {
        drawPill(painter, QRect(banner.left() + 10, banner.top() + 10, 64, 22), QObject::tr("Error"), Eclipse::Text,
                 QColor(0xB9, 0x1C, 0x1C), opt.font);
    }

    // hover action bar
    if (hover) {
        const QPoint cursor = opt.widget ? opt.widget->mapFromGlobal(QCursor::pos()) : QPoint();
        drawCircleButton(painter, launchButtonRect(card), {}, true, launchButtonRect(card).contains(cursor));
        drawCircleButton(painter, editButtonRect(card), QIcon::fromTheme("instance-settings"), false, editButtonRect(card).contains(cursor));
        drawCircleButton(painter, folderButtonRect(card), QIcon::fromTheme("viewfolder"), false, folderButtonRect(card).contains(cursor));
    }
    painter->restore();

    // footer: name + badges
    const QRect footer(card.left() + 14, banner.bottom() + 8, card.width() - 28, FooterHeight - 14);
    QFont nameFont = opt.font;
    nameFont.setBold(true);
    nameFont.setPointSizeF(nameFont.pointSizeF() * 1.08);
    painter->setFont(nameFont);
    painter->setPen(Eclipse::Text);
    const QRect nameRect(footer.left(), footer.top(), footer.width(), QFontMetrics(nameFont).height());
    painter->drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter,
                      QFontMetrics(nameFont).elidedText(opt.text, Qt::ElideRight, nameRect.width()));

    QFont pillFont = opt.font;
    pillFont.setPointSizeF(pillFont.pointSizeF() * 0.82);
    pillFont.setBold(true);
    int x = footer.left();
    const int pillY = nameRect.bottom() + 6;
    const int pillH = 20;
    const QString version = minecraftVersion(instance);
    if (!version.isEmpty()) {
        const int w = pillWidth(pillFont, version);
        drawPill(painter, QRect(x, pillY, w, pillH), version, Eclipse::Text, Eclipse::Border, pillFont);
        x += w + 6;
    }
    const QString loader = loaderName(instance);
    if (!loader.isEmpty()) {
        const QColor c = loaderColor(loader);
        QColor bg = c;
        bg.setAlpha(40);
        const int w = pillWidth(pillFont, loader);
        drawPill(painter, QRect(x, pillY, w, pillH), loader, c, bg, pillFont);
    }

    // outline / selection ring
    painter->setBrush(Qt::NoBrush);
    if (selected) {
        painter->setPen(QPen(Eclipse::Corona, 2));
        painter->drawRoundedRect(QRectF(card).adjusted(1, 1, -1, -1), Radius - 1, Radius - 1);
    } else {
        painter->setPen(QPen(hover ? QColor(0x34, 0x3D, 0x52) : Eclipse::Border, 1));
        painter->drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), Radius, Radius);
    }
    painter->restore();
}

void EclipseCardDelegate::updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option, const QModelIndex&) const
{
    const QRect card = option.rect;
    editor->setGeometry(card.left() + 10, card.top() + bannerHeightFor(card.width()) + 4, card.width() - 20, 30);
}
