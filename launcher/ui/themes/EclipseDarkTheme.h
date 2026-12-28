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

#include <QColor>

#include "FusionTheme.h"

/// Eclipse Launcher's signature dark theme (palette after OneClient's PolyGlass Dark).
class EclipseDarkTheme : public FusionTheme {
   public:
    virtual ~EclipseDarkTheme() {}

    QString id() override;
    QString name() override;
    QString tooltip() override;
    bool hasStyleSheet() override;
    QString appStyleSheet() override;
    QPalette colorScheme() override;
    double fadeAmount() override;
    QColor fadeColor() override;
    LogColors logColorScheme() override;
};

/// Design tokens shared by the theme and custom-painted widgets.
namespace Eclipse {
inline const QColor Void{ 0x11, 0x17, 0x1C };       // primary background
inline const QColor Umbra{ 0x1A, 0x22, 0x29 };      // elevated surface / cards
inline const QColor Penumbra{ 0x23, 0x2D, 0x36 };   // hover / active surface
inline const QColor Corona{ 0x2B, 0x4B, 0xFF };     // primary accent
inline const QColor CoronaHover{ 0x47, 0x63, 0xFF };
inline const QColor Violet{ 0x5B, 0x6B, 0xFF };     // secondary accent
inline const QColor Text{ 0xE6, 0xE9, 0xFF };
inline const QColor Muted{ 0x8E, 0x94, 0xA6 };
inline const QColor Border{ 0x2A, 0x34, 0x3D };
}  // namespace Eclipse
