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

// The Eclipse Launcher main-window shell: left navigation rail, top header bar and
// a selected-instance side panel. It only re-hosts MainWindow's existing QActions,
// so every Prism Launcher signal/slot keeps working unchanged.

#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QApplication>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadialGradient>
#include <QScrollArea>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/instanceview/EclipseCardDelegate.h"
#include "ui/instanceview/InstanceProxyModel.h"
#include "ui/instanceview/InstanceView.h"
#include "ui/themes/EclipseDarkTheme.h"
#include "ui/widgets/EclipseBannerWidget.h"
#include "ui/widgets/EditableLabel.h"

namespace {
QToolButton* makeRailButton(QWidget* parent, const QIcon& icon, const QString& label, const QString& tooltip)
{
    auto* b = new QToolButton(parent);
    b->setIcon(icon);
    b->setText(label);
    b->setToolTip(tooltip);
    b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    b->setIconSize({ 24, 24 });
    b->setFixedWidth(68);
    b->setMinimumHeight(60);
    b->setFocusPolicy(Qt::NoFocus);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QToolButton* makeSideAction(QWidget* parent, QAction* action)
{
    auto* b = new QToolButton(parent);
    b->setDefaultAction(action);
    b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    b->setIconSize({ 18, 18 });
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    b->setCursor(Qt::PointingHandCursor);
    if (action->menu())
        b->setPopupMode(QToolButton::InstantPopup);
    return b;
}

void setPill(QLabel* pill, const QString& text, const QColor& fg, const QColor& bg)
{
    pill->setVisible(!text.isEmpty());
    pill->setText(text);
    pill->setStyleSheet(QString("QLabel { color: %1; background: rgba(%2,%3,%4,%5); border-radius: 10px; padding: 3px 10px; "
                                "font-weight: 600; }")
                            .arg(fg.name())
                            .arg(bg.red())
                            .arg(bg.green())
                            .arg(bg.blue())
                            .arg(bg.alpha()));
}
}  // namespace

void MainWindow::setupEclipseShell()
{
    // --- retire the classic chrome (actions stay alive and wired) ---
    for (QToolBar* bar : { static_cast<QToolBar*>(ui->mainToolBar), static_cast<QToolBar*>(ui->instanceToolBar),
                           static_cast<QToolBar*>(ui->newsToolBar) }) {
        removeToolBar(bar);  // out of the dock layout for good; also hides it
        bar->hide();
    }
    ui->menuBar->hide();
    statusBar()->hide();
    ui->actionToggleStatusBar->setVisible(false);
    ui->actionLockToolbars->setVisible(false);

    auto* central = ui->centralWidget;
    auto* rootLayout = ui->horizontalLayout;

    // ===================== Left navigation rail =====================
    auto* rail = new QFrame(central);
    rail->setObjectName("EclipseNavRail");
    rail->setFixedWidth(84);
    auto* railLayout = new QVBoxLayout(rail);
    railLayout->setContentsMargins(8, 14, 8, 14);
    railLayout->setSpacing(6);

    auto* logo = new QLabel(rail);
    logo->setObjectName("EclipseNavLogo");
    logo->setAlignment(Qt::AlignCenter);
    logo->setPixmap(APPLICATION->logo().pixmap(44, 44));
    logo->setToolTip(BuildConfig.LAUNCHER_DISPLAYNAME);
    railLayout->addWidget(logo, 0, Qt::AlignHCenter);
    railLayout->addSpacing(12);

    auto* navGroup = new QButtonGroup(rail);
    auto* libraryBtn = makeRailButton(rail, QIcon::fromTheme("instances"), tr("Library"), tr("Your instances"));
    libraryBtn->setCheckable(true);
    libraryBtn->setChecked(true);
    navGroup->addButton(libraryBtn);
    connect(libraryBtn, &QToolButton::clicked, this, [this] {
        m_eclipseSearch->clear();
        view->setFocus();
    });

    auto* newBtn = makeRailButton(rail, QIcon::fromTheme("new"), tr("New"), ui->actionAddInstance->toolTip());
    connect(newBtn, &QToolButton::clicked, ui->actionAddInstance, &QAction::trigger);

    auto* modpacksBtn = makeRailButton(rail, QIcon::fromTheme("modpacks"), tr("Modpacks"), tr("Browse and install modpacks"));
    connect(modpacksBtn, &QToolButton::clicked, ui->actionAddInstance, &QAction::trigger);

    auto* accountsBtn = makeRailButton(rail, QIcon::fromTheme("accounts"), tr("Accounts"), ui->actionManageAccounts->toolTip());
    connect(accountsBtn, &QToolButton::clicked, ui->actionManageAccounts, &QAction::trigger);

    auto* foldersBtn = makeRailButton(rail, QIcon::fromTheme("viewfolder"), tr("Folders"), ui->actionFoldersButton->toolTip());
    foldersBtn->setMenu(ui->foldersMenu);
    foldersBtn->setPopupMode(QToolButton::InstantPopup);

    for (auto* b : { libraryBtn, newBtn, modpacksBtn, accountsBtn, foldersBtn })
        railLayout->addWidget(b, 0, Qt::AlignHCenter);
    railLayout->addStretch(1);

    auto* helpBtn = makeRailButton(rail, QIcon::fromTheme("help"), tr("Help"), tr("Help, logs and about"));
    helpBtn->setMenu(ui->actionHelpButton->menu());
    helpBtn->setPopupMode(QToolButton::InstantPopup);
    auto* settingsBtn = makeRailButton(rail, QIcon::fromTheme("settings"), tr("Settings"), ui->actionSettings->toolTip());
    connect(settingsBtn, &QToolButton::clicked, ui->actionSettings, &QAction::trigger);
    railLayout->addWidget(helpBtn, 0, Qt::AlignHCenter);
    railLayout->addWidget(settingsBtn, 0, Qt::AlignHCenter);

    // ===================== Right column: header + content =====================
    auto* column = new QWidget(central);
    auto* columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->setSpacing(0);

    // --- header bar ---
    auto* header = new QFrame(column);
    header->setObjectName("EclipseHeader");
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(24, 14, 20, 14);
    headerLayout->setSpacing(12);

    auto* titleBox = new QVBoxLayout();
    titleBox->setSpacing(0);
    auto* title = new QLabel(tr("Library"), header);
    title->setObjectName("EclipseHeaderTitle");
    m_eclipseHeaderSubtitle = new QLabel(header);
    m_eclipseHeaderSubtitle->setStyleSheet("color: #9CA3AF;");
    titleBox->addWidget(title);
    titleBox->addWidget(m_eclipseHeaderSubtitle);
    headerLayout->addLayout(titleBox);
    headerLayout->addStretch(1);

    m_eclipseSearch = new QLineEdit(header);
    m_eclipseSearch->setObjectName("EclipseSearch");
    m_eclipseSearch->setPlaceholderText(tr("Search instances…"));
    m_eclipseSearch->setClearButtonEnabled(true);
    m_eclipseSearch->addAction(QIcon::fromTheme("search"), QLineEdit::LeadingPosition);
    m_eclipseSearch->setStyleSheet("QLineEdit#EclipseSearch { padding-left: 6px; }");
    proxymodel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    connect(m_eclipseSearch, &QLineEdit::textChanged, this, [this](const QString& text) {
        proxymodel->setFilterFixedString(text);
        updateEclipseHeader();
    });
    headerLayout->addWidget(m_eclipseSearch);

    m_eclipseStatusPill = new QLabel(header);
    m_eclipseStatusPill->setObjectName("EclipseStatusPill");
    headerLayout->addWidget(m_eclipseStatusPill);

    auto* accountButton = new QToolButton(header);
    accountButton->setDefaultAction(ui->actionAccountsButton);
    accountButton->setPopupMode(QToolButton::InstantPopup);
    accountButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    accountButton->setIconSize({ 22, 22 });
    accountButton->setCursor(Qt::PointingHandCursor);
    accountButton->setStyleSheet(
        "QToolButton { background: #141822; border: 1px solid #262D3D; border-radius: 10px; padding: 5px 10px; }"
        "QToolButton:hover { background: #1E2433; }");
    headerLayout->addWidget(accountButton);

    columnLayout->addWidget(header);

    // --- content: instance cards + side panel ---
    auto* content = new QWidget(column);
    auto* contentLayout = new QHBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    view->setItemWidth(EclipseCardDelegate::CardWidth);
    view->setSpacing(20);
    view->setSideMargins(20);
    view->setStyleSheet("InstanceView { background: #0B0D12; border: none; }");
    contentLayout->addWidget(view, 1);

    // --- side panel ---
    m_eclipseSidePanel = new QFrame(content);
    m_eclipseSidePanel->setObjectName("EclipseSidePanel");
    m_eclipseSidePanel->setFixedWidth(320);
    auto* side = new QVBoxLayout(m_eclipseSidePanel);
    side->setContentsMargins(20, 20, 20, 20);
    side->setSpacing(12);

    m_eclipseBanner = new EclipseBannerWidget(m_eclipseSidePanel);
    m_eclipseBanner->onClicked = [this] { on_actionChangeInstIcon_triggered(); };
    side->addWidget(m_eclipseBanner);

    // reuse the existing editable name label (keeps inline rename behaviour)
    m_nameLabel->setParent(m_eclipseSidePanel);
    m_nameLabel->setObjectName("EclipseSideTitle");
    {
        QFont f = m_nameLabel->font();
        f.setPointSizeF(f.pointSizeF() * 1.3);
        f.setBold(true);
        m_nameLabel->setFont(f);
    }
    side->addWidget(m_nameLabel);

    auto* pills = new QHBoxLayout();
    pills->setSpacing(6);
    m_eclipseVersionPill = new QLabel(m_eclipseSidePanel);
    m_eclipseLoaderPill = new QLabel(m_eclipseSidePanel);
    m_eclipseVersionPill->setTextFormat(Qt::PlainText);  // values come from instance files
    m_eclipseLoaderPill->setTextFormat(Qt::PlainText);
    pills->addWidget(m_eclipseVersionPill);
    pills->addWidget(m_eclipseLoaderPill);
    pills->addStretch(1);
    side->addLayout(pills);

    // reuse the status labels (instance description + total playtime)
    statusBar()->removeWidget(m_statusLeft);
    statusBar()->removeWidget(m_statusCenter);
    m_statusLeft->setParent(m_eclipseSidePanel);
    m_statusLeft->setObjectName("EclipseSideMeta");
    m_statusLeft->setWordWrap(true);
    m_statusLeft->setTextFormat(Qt::PlainText);
    m_statusLeft->show();
    side->addWidget(m_statusLeft);

    // primary Launch CTA + launch-options menu
    auto* launchRow = new QHBoxLayout();
    launchRow->setSpacing(8);
    m_eclipseLaunchButton = new QPushButton(tr("Launch"), m_eclipseSidePanel);
    m_eclipseLaunchButton->setProperty("eclipseRole", "primary");
    m_eclipseLaunchButton->setIcon(QIcon::fromTheme("launch"));
    m_eclipseLaunchButton->setMinimumHeight(46);
    m_eclipseLaunchButton->setCursor(Qt::PointingHandCursor);
    {
        QFont f = m_eclipseLaunchButton->font();
        f.setPointSizeF(f.pointSizeF() * 1.15);
        f.setBold(true);
        m_eclipseLaunchButton->setFont(f);
    }
    connect(m_eclipseLaunchButton, &QPushButton::clicked, this, [this] {
        if (m_selectedInstance && m_selectedInstance->isRunning())
            ui->actionKillInstance->trigger();
        else
            ui->actionLaunchInstance->trigger();
    });
    m_eclipseLaunchMenuButton = new QToolButton(m_eclipseSidePanel);
    m_eclipseLaunchMenuButton->setIcon(QIcon::fromTheme("settings"));
    m_eclipseLaunchMenuButton->setToolTip(tr("More launch options"));
    m_eclipseLaunchMenuButton->setPopupMode(QToolButton::InstantPopup);
    m_eclipseLaunchMenuButton->setMinimumSize(46, 46);
    m_eclipseLaunchMenuButton->setStyleSheet(
        "QToolButton { background: #141822; border: 1px solid #262D3D; border-radius: 10px; }"
        "QToolButton:hover { background: #1E2433; } QToolButton::menu-indicator { image: none; }");
    launchRow->addWidget(m_eclipseLaunchButton, 1);
    launchRow->addWidget(m_eclipseLaunchMenuButton);
    side->addLayout(launchRow);

    auto* sep = new QFrame(m_eclipseSidePanel);
    sep->setFrameShape(QFrame::HLine);
    side->addWidget(sep);

    auto* actionsLabel = new QLabel(tr("MANAGE"), m_eclipseSidePanel);
    actionsLabel->setStyleSheet("color: #6B7280; font-weight: 700; letter-spacing: 1px;");
    side->addWidget(actionsLabel);
    auto* actionList = new QVBoxLayout();
    actionList->setSpacing(2);
    for (auto* action : { ui->actionEditInstance, ui->actionViewSelectedInstFolder, ui->actionChangeInstGroup, ui->actionExportInstance,
                          ui->actionCopyInstance, ui->actionCreateInstanceShortcut, ui->actionDeleteInstance })
        actionList->addWidget(makeSideAction(m_eclipseSidePanel, action));
    side->addLayout(actionList);
    side->addStretch(1);

    m_statusCenter->setParent(m_eclipseSidePanel);
    m_statusCenter->setStyleSheet("color: #6B7280;");
    side->addWidget(m_statusCenter);

    contentLayout->addWidget(m_eclipseSidePanel);
    columnLayout->addWidget(content, 1);

    rootLayout->addWidget(rail);
    rootLayout->addWidget(column, 1);

    // card hover actions
    connect(view, &InstanceView::cardActionRequested, this, &MainWindow::onCardActionRequested);

    // keep running-state / counts fresh
    m_eclipseRefreshTimer = new QTimer(this);
    m_eclipseRefreshTimer->setInterval(1500);
    connect(m_eclipseRefreshTimer, &QTimer::timeout, this, [this] {
        updateEclipseHeader();
        if (m_selectedInstance)
            updateEclipseSidePanel();
        view->viewport()->update();
    });
    m_eclipseRefreshTimer->start();

    resize(qMax(width(), 1180), qMax(height(), 720));
    updateEclipseHeader();
    updateEclipseSidePanel();
}

void MainWindow::updateEclipseHeader()
{
    if (!m_eclipseHeaderSubtitle)
        return;
    auto* instances = APPLICATION->instances();
    const int total = instances->count();
    int running = 0;
    for (int i = 0; i < total; ++i)
        if (instances->at(i)->isRunning())
            ++running;
    const int shown = proxymodel->rowCount();
    m_eclipseHeaderSubtitle->setText(m_eclipseSearch && !m_eclipseSearch->text().isEmpty()
                                         ? tr("%1 of %2 instances").arg(shown).arg(total)
                                         : tr("%n instance(s)", nullptr, total));
    m_eclipseStatusPill->setText(running > 0 ? tr("● %n running", nullptr, running) : tr("● Ready"));
    m_eclipseStatusPill->setStyleSheet(running > 0 ? "color: #F59E0B;" : "color: #9CA3AF;");
}

void MainWindow::updateEclipseSidePanel()
{
    if (!m_eclipseSidePanel)
        return;
    auto* inst = m_selectedInstance;
    m_eclipseBanner->setInstance(inst, inst ? APPLICATION->icons()->getIcon(inst->iconKey()) : QIcon());

    const QString version = EclipseCardDelegate::minecraftVersion(inst);
    setPill(m_eclipseVersionPill, version, Eclipse::Text, QColor(0x26, 0x2D, 0x3D, 255));
    const QString loader = EclipseCardDelegate::loaderName(inst);
    setPill(m_eclipseLoaderPill, loader, Eclipse::Corona, QColor(0xF5, 0x9E, 0x0B, 40));

    const bool running = inst && inst->isRunning();
    m_eclipseLaunchButton->setText(running ? tr("Stop") : tr("Launch"));
    m_eclipseLaunchButton->setIcon(QIcon::fromTheme(running ? "status-bad" : "launch"));
    m_eclipseLaunchButton->setEnabled(inst && (running ? ui->actionKillInstance->isEnabled() : ui->actionLaunchInstance->isEnabled()));
    m_eclipseLaunchMenuButton->setMenu(ui->actionLaunchInstance->menu());
    m_eclipseLaunchMenuButton->setEnabled(inst && !running);
}

void MainWindow::onCardActionRequested(const QModelIndex& index, int action)
{
    if (!index.isValid())
        return;
    view->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect);
    switch (static_cast<EclipseCardDelegate::CardAction>(action)) {
        case EclipseCardDelegate::CardAction::Launch:
            if (m_selectedInstance && m_selectedInstance->isRunning())
                ui->actionKillInstance->trigger();
            else
                ui->actionLaunchInstance->trigger();
            break;
        case EclipseCardDelegate::CardAction::Edit:
            ui->actionEditInstance->trigger();
            break;
        case EclipseCardDelegate::CardAction::Folder:
            ui->actionViewSelectedInstFolder->trigger();
            break;
        default:
            break;
    }
}
