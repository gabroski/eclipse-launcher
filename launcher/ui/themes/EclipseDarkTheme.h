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

/// Eclipse Launcher's signature dark theme ("Solar Eclipse").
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
inline const QColor Void{ 0x0B, 0x0D, 0x12 };       // primary background
inline const QColor Umbra{ 0x14, 0x18, 0x22 };      // elevated surface / cards
inline const QColor Penumbra{ 0x1E, 0x24, 0x33 };   // hover / active surface
inline const QColor Corona{ 0xF5, 0x9E, 0x0B };     // primary accent
inline const QColor CoronaHover{ 0xFB, 0xBF, 0x24 };
inline const QColor Violet{ 0x7C, 0x3A, 0xED };     // secondary accent
inline const QColor Text{ 0xF3, 0xF4, 0xF6 };
inline const QColor Muted{ 0x9C, 0xA3, 0xAF };
inline const QColor Border{ 0x26, 0x2D, 0x3D };
}  // namespace Eclipse
