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

void drawCircleButton(QPainter* p, const QRect& r, const QIcon& icon, bool primary, bool hot)
{
    p->save();
    p->setPen(primary ? Qt::NoPen : QPen(QColor(255, 255, 255, 40), 1));
    QColor bg = primary ? (hot ? Eclipse::CoronaHover : Eclipse::Corona) : QColor(17, 23, 28, hot ? 235 : 190);
    p->setBrush(bg);
    p->drawEllipse(r);
    const int pad = primary ? r.width() / 4 : r.width() / 4;
    QRect ir = r.adjusted(pad, pad, -pad, -pad);
    if (primary) {
        // solid white play triangle on the accent colour
        QPainterPath tri;
        const QRectF t = QRectF(ir).adjusted(ir.width() * 0.12, 0, 0, 0);
        tri.moveTo(t.left(), t.top());
        tri.lineTo(t.right(), t.center().y());
        tri.lineTo(t.left(), t.bottom());
        tri.closeSubpath();
        p->setRenderHint(QPainter::Antialiasing);
        p->fillPath(tri, Qt::white);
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

QString EclipseCardDelegate::captionFor(BaseInstance* instance)
{
    return QString("%1 %2").arg(minecraftVersion(instance), loaderName(instance)).trimmed();
}

QString EclipseCardDelegate::bannerPathFor(BaseInstance* instance)
{
    if (!instance)
        return {};
    const QDir root(instance->instanceRoot());
    for (const auto& name : { "banner.png", "banner.jpg", "banner.jpeg", "banner.webp" }) {
        if (root.exists(name))
            return root.filePath(name);
    }
    const QDir shots(QDir(instance->gameRoot()).filePath("screenshots"));
    const auto files = shots.entryInfoList({ "*.png", "*.jpg" }, QDir::Files, QDir::Time);
    return files.isEmpty() ? QString() : files.first().absoluteFilePath();
}

QPixmap EclipseCardDelegate::loadBanner(const QString& path, const QSize& cover)
{
    if (path.isEmpty())
        return {};
    // decode at a bounded size; skip absurd images (e.g. a huge or malformed file dropped in the folder)
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize src = reader.size();
    constexpr qint64 maxPixels = 8192LL * 8192LL;
    if (!src.isValid() || qint64(src.width()) * src.height() > maxPixels)
        return {};
    reader.setScaledSize(src.scaled(cover, Qt::KeepAspectRatioByExpanding).boundedTo(QSize(2048, 2048)));
    return QPixmap::fromImage(reader.read());
}

QPixmap EclipseCardDelegate::bannerFor(BaseInstance* instance)
{
    if (!instance)
        return {};
    const QString key = instance->id();
    const auto now = QDateTime::currentDateTimeUtc();
    if (auto* hit = bannerCache().object(key); hit && hit->checked.secsTo(now) < 30)
        return hit->pixmap;
    const QSize cover(CardWidth * 3, bannerHeightFor(CardWidth * 3));
    QPixmap result = loadBanner(bannerPathFor(instance), cover);
    if (result.isNull()) {  // no picture yet: one of the bundled scenes, always the same one for an instance
        static const char* const scenes[] = { "eclipse", "sunset", "aurora", "daylight" };
        result = loadBanner(QString(":/eclipse/scenes/%1.jpg").arg(scenes[qHash(key, 0) % 4]), cover);
    }
    bannerCache().insert(key, new CachedBanner{ result, now });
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
    bannerPath.addRoundedRect(banner, Radius, Radius);
    painter->setClipPath(bannerPath.intersected(cardPath));

    const QPixmap px = bannerFor(instance);
    const QSize scaled = px.size().scaled(banner.size(), Qt::KeepAspectRatioByExpanding);
    QRect target(QPoint(), scaled);
    target.moveCenter(banner.center());
    painter->drawPixmap(target, px);

    // dark gradient overlay for legibility
    QLinearGradient shade(banner.topLeft(), banner.bottomLeft());
    shade.setColorAt(0.0, QColor(17, 23, 28, 30));
    shade.setColorAt(0.45, QColor(17, 23, 28, hover ? 20 : 50));
    shade.setColorAt(1.0, QColor(17, 23, 28, 240));
    painter->fillRect(banner, shade);

    if (instance && instance->isRunning()) {
        drawPill(painter, QRect(banner.left() + 10, banner.top() + 10, 74, 22), QObject::tr("Running"), Qt::white, Eclipse::Corona,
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

    // name + version over the art
    const QRect textArea = card.adjusted(14, 0, -14, -12);
    QFont captionFont = opt.font;
    captionFont.setPointSizeF(captionFont.pointSizeF() * 0.92);
    QFont nameFont = opt.font;
    nameFont.setWeight(QFont::DemiBold);
    nameFont.setPointSizeF(nameFont.pointSizeF() * 1.12);
    painter->setFont(captionFont);
    painter->setPen(QColor(0xC5, 0xCB, 0xE8));
    painter->drawText(textArea, Qt::AlignLeft | Qt::AlignBottom, captionFor(instance));
    painter->setFont(nameFont);
    painter->setPen(Qt::white);
    painter->drawText(textArea.adjusted(0, 0, 0, -QFontMetrics(captionFont).height()), Qt::AlignLeft | Qt::AlignBottom,
                      QFontMetrics(nameFont).elidedText(opt.text, Qt::ElideRight, textArea.width()));

    // outline / selection ring
    painter->setBrush(Qt::NoBrush);
    if (selected) {
        painter->setPen(QPen(Eclipse::CoronaHover, 2));
        painter->drawRoundedRect(QRectF(card).adjusted(1, 1, -1, -1), Radius - 1, Radius - 1);
    } else {
        painter->setPen(QPen(hover ? QColor(0x4A, 0x58, 0x64) : Eclipse::Border, 1));
        painter->drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), Radius, Radius);
    }
    painter->restore();
}

void EclipseCardDelegate::updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option, const QModelIndex&) const
{
    const QRect card = option.rect;
    editor->setGeometry(card.left() + 10, card.bottom() - 40, card.width() - 20, 30);
}
