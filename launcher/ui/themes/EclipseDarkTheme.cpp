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
#include "EclipseDarkTheme.h"

#include <QFile>
#include <QObject>

QString EclipseDarkTheme::id()
{
    return "eclipse_dark";
}

QString EclipseDarkTheme::name()
{
    return QObject::tr("Eclipse Dark");
}

QString EclipseDarkTheme::tooltip()
{
    return QObject::tr("Eclipse Launcher's default dark theme");
}

QPalette EclipseDarkTheme::colorScheme()
{
    using namespace Eclipse;
    QPalette p;
    p.setColor(QPalette::Window, Void);
    p.setColor(QPalette::WindowText, Text);
    p.setColor(QPalette::Base, Umbra);
    p.setColor(QPalette::AlternateBase, QColor(0x1D, 0x26, 0x2E));
    p.setColor(QPalette::ToolTipBase, Penumbra);
    p.setColor(QPalette::ToolTipText, Text);
    p.setColor(QPalette::Text, Text);
    p.setColor(QPalette::Button, Umbra);
    p.setColor(QPalette::ButtonText, Text);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Light, Penumbra);
    p.setColor(QPalette::Midlight, Penumbra);
    p.setColor(QPalette::Mid, Border);
    p.setColor(QPalette::Dark, QColor(0x0B, 0x10, 0x14));
    p.setColor(QPalette::Shadow, Qt::black);
    p.setColor(QPalette::Link, QColor(0x9A, 0xA9, 0xFF));
    p.setColor(QPalette::LinkVisited, QColor(0xA7, 0x8B, 0xFA));
    p.setColor(QPalette::Highlight, Corona);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::PlaceholderText, QColor(0x75, 0x7B, 0x8C));
    p.setColor(QPalette::Accent, Corona);
    return fadeInactive(p, fadeAmount(), fadeColor());
}

double EclipseDarkTheme::fadeAmount()
{
    return 0.55;
}

QColor EclipseDarkTheme::fadeColor()
{
    return Eclipse::Void;
}

bool EclipseDarkTheme::hasStyleSheet()
{
    return true;
}

QString EclipseDarkTheme::appStyleSheet()
{
    QFile f(":/eclipse/eclipse_dark.qss");
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.readAll());
}

LogColors EclipseDarkTheme::logColorScheme()
{
    LogColors c = defaultLogColors(colorScheme());
    c.foreground[MessageLevel::Launcher] = QColor(0xC4, 0xB5, 0xFD);
    c.foreground[MessageLevel::Debug] = Eclipse::Muted;
    c.foreground[MessageLevel::Info] = Eclipse::Text;
    c.foreground[MessageLevel::Warning] = QColor(0xFB, 0xBF, 0x24);
    c.foreground[MessageLevel::Error] = QColor(0xF8, 0x71, 0x71);
    c.foreground[MessageLevel::Fatal] = QColor(0xF8, 0x71, 0x71);
    return c;
}
