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

// The Eclipse Launcher main-window shell, laid out after OneClient's launcher (Polyfrost, GPL-3.0):
// a top bar, a home page over the selected instance's art, and a versions page with a side panel.
// It only re-hosts MainWindow's existing QActions, so every signal/slot keeps working unchanged.

#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QApplication>
#include <QActionGroup>
#include <QDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>

#include "Application.h"
#include "BuildConfig.h"
#include "InstanceList.h"
#include "MMCTime.h"
#include "ui/InstanceWindow.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/instanceview/EclipseCardDelegate.h"
#include "ui/instanceview/InstanceProxyModel.h"
#include "ui/instanceview/InstanceView.h"
#include "ui/widgets/EclipseBannerWidget.h"
#include "ui/widgets/EclipseHomeWidgets.h"
#include "ui/widgets/EditableLabel.h"

namespace {
constexpr int HomePadding = 48;
constexpr int RecentGap = 20;

QToolButton* makeNavLink(QWidget* parent, const QString& label, bool checkable)
{
    auto* b = new QToolButton(parent);
    b->setText(label);
    b->setProperty("eclipseNav", true);
    b->setCheckable(checkable);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::TabFocus);
    return b;
}

QToolButton* makeIconButton(QWidget* parent, const QString& icon, const QString& tooltip, int iconSize = 20)
{
    auto* b = new QToolButton(parent);
    b->setIcon(QIcon::fromTheme(icon));
    b->setIconSize({ iconSize, iconSize });
    b->setToolTip(tooltip);
    b->setAccessibleName(tooltip);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::TabFocus);
    return b;
}

/// Square icon button that follows an existing action (enabled state, menu, tooltip).
QToolButton* makeActionButton(QWidget* parent, QAction* action)
{
    auto* b = new QToolButton(parent);
    b->setObjectName("EclipseSideIcon");
    b->setDefaultAction(action);
    b->setToolButtonStyle(Qt::ToolButtonIconOnly);
    b->setIconSize({ 18, 18 });
    b->setMinimumSize(34, 40);
    b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    b->setCursor(Qt::PointingHandCursor);
    b->setPopupMode(action->menu() ? QToolButton::InstantPopup : QToolButton::DelayedPopup);
    return b;
}

QPushButton* makeLaunchButton(QWidget* parent)
{
    auto* b = new QPushButton(QObject::tr("Launch"), parent);
    b->setProperty("eclipseRole", "primary");
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(44);
    return b;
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

    for (const char* weight : { "Regular", "Medium", "SemiBold", "Bold" })
        QFontDatabase::addApplicationFont(QString(":/eclipse/fonts/Poppins-%1.ttf").arg(weight));
    QFont appFont = QApplication::font();
    appFont.setFamilies({ "Poppins", appFont.family() });  // Poppins has no Georgian/CJK: keep the system font behind it
    QApplication::setFont(appFont);
    for (const char* widget : { "QToolButton", "QMenu" })  // desktop themes set these separately
        QApplication::setFont(appFont, widget);

    m_eclipseBackdrop = new EclipseBackdrop(ui->centralWidget);
    m_eclipseBackdrop->onDropped = [this](const QList<QUrl>& urls) {
        QTimer::singleShot(0, this, [this, urls] { processURLs(urls); });
    };
    ui->horizontalLayout->addWidget(m_eclipseBackdrop);
    auto* root = new QVBoxLayout(m_eclipseBackdrop);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_eclipsePages = new QStackedWidget(m_eclipseBackdrop);
    m_eclipsePages->setObjectName("EclipsePages");
    root->addWidget(setupEclipseNavbar());
    root->addWidget(m_eclipsePages, 1);
    m_eclipsePages->addWidget(setupEclipseHome());
    m_eclipsePages->addWidget(setupEclipseVersions());

    auto launchOrStop = [this] {
        if (m_selectedInstance && m_selectedInstance->isRunning())
            ui->actionKillInstance->trigger();
        else
            ui->actionLaunchInstance->trigger();
    };
    connect(m_eclipseLaunchButton, &QPushButton::clicked, this, launchOrStop);
    connect(m_eclipseHeroLaunch, &QPushButton::clicked, this, [this, launchOrStop] {
        if (m_selectedInstance)
            launchOrStop();
        else
            ui->actionAddInstance->trigger();
    });
    connect(view, &InstanceView::cardActionRequested, this, &MainWindow::onCardActionRequested);
    m_eclipseBackdrop->onResized = [this] { updateEclipseHome(); };

    // keep running-state / counts fresh
    m_eclipseRefreshTimer = new QTimer(this);
    m_eclipseRefreshTimer->setInterval(1500);
    connect(m_eclipseRefreshTimer, &QTimer::timeout, this, [this] {
        updateEclipseHeader();
        updateEclipseSidePanel();
        view->viewport()->update();
    });
    m_eclipseRefreshTimer->start();

    setMinimumSize(900, 600);
    resize(qMax(width(), 1280), qMax(height(), 760));

    // open on something playable: the last selection, else the most recently played instance
    if (!m_selectedInstance) {
        const auto recent = eclipseRecentInstances();
        if (!recent.isEmpty())
            setSelectedInstanceById(recent.first()->id());
    }
    showEclipsePage(EclipsePage::Home);
    updateEclipseHeader();
    updateEclipseSidePanel();
}

QWidget* MainWindow::setupEclipseNavbar()
{
    auto* bar = new QWidget(m_eclipseBackdrop);
    bar->setObjectName("EclipseNavbar");
    bar->setFixedHeight(80);
    auto* layout = new QHBoxLayout(bar);
    layout->setContentsMargins(40, 0, 32, 0);
    layout->setSpacing(4);

    // left and right get equal stretch so the links stay centred
    auto* left = new QHBoxLayout();
    left->setSpacing(12);
    auto* logo = new QLabel(bar);
    logo->setPixmap(APPLICATION->logo().pixmap(34, 34));
    auto* wordmark = new QLabel("Eclipse", bar);
    wordmark->setObjectName("EclipseWordmark");
    left->addWidget(logo);
    left->addWidget(wordmark);
    left->addStretch(1);
    layout->addLayout(left, 1);

    m_eclipseHomeLink = makeNavLink(bar, tr("Home"), true);
    m_eclipseVersionsLink = makeNavLink(bar, tr("Versions"), true);
    m_eclipseBrowseLink = makeNavLink(bar, tr("Browse"), true);
    m_eclipseBrowseLink->setToolTip(tr("Browse and install modpacks"));
    connect(m_eclipseHomeLink, &QToolButton::clicked, this, [this] { showEclipsePage(EclipsePage::Home); });
    connect(m_eclipseVersionsLink, &QToolButton::clicked, this, [this] { showEclipsePage(EclipsePage::Versions); });
    connect(m_eclipseBrowseLink, &QToolButton::clicked, this, [this] { addInstance({}, { { "page", "modrinth" } }); });
    for (auto* link : { m_eclipseHomeLink, m_eclipseVersionsLink, m_eclipseBrowseLink })
        layout->addWidget(link);

    auto* right = new QHBoxLayout();
    right->setSpacing(4);
    right->addStretch(1);
    auto* background = makeIconButton(bar, "screenshots", tr("Change background"));
    background->setMenu(makeBackgroundMenu());
    background->setPopupMode(QToolButton::InstantPopup);
    auto* folders = makeIconButton(bar, "viewfolder", tr("Folders"));
    folders->setMenu(ui->foldersMenu);
    folders->setPopupMode(QToolButton::InstantPopup);
    auto* help = makeIconButton(bar, "help", tr("Help"));
    help->setMenu(ui->actionHelpButton->menu());
    help->setPopupMode(QToolButton::InstantPopup);
    auto* settings = makeIconButton(bar, "settings", tr("Settings"));
    connect(settings, &QToolButton::clicked, ui->actionSettings, &QAction::trigger);
    auto* account = new QToolButton(bar);
    account->setDefaultAction(ui->actionAccountsButton);
    account->setPopupMode(QToolButton::InstantPopup);
    account->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    account->setIconSize({ 24, 24 });
    account->setMaximumWidth(190);
    account->setCursor(Qt::PointingHandCursor);
    for (auto* button : { background, folders, help, settings, account })
        right->addWidget(button);
    layout->addLayout(right, 1);
    return bar;
}

QWidget* MainWindow::setupEclipseHome()
{
    auto* home = new QWidget(m_eclipsePages);
    home->setObjectName("EclipseHome");
    auto* layout = new QVBoxLayout(home);
    layout->setContentsMargins(HomePadding, 0, HomePadding, HomePadding);
    layout->setSpacing(0);
    layout->addStretch(1);

    m_eclipseHeroTitle = new QLabel(home);
    m_eclipseHeroTitle->setObjectName("EclipseHeroTitle");
    m_eclipseHeroSubtitle = new QLabel(home);
    m_eclipseHeroSubtitle->setObjectName("EclipseHeroSubtitle");
    for (auto* label : { m_eclipseHeroTitle, m_eclipseHeroSubtitle }) {
        label->setTextFormat(Qt::PlainText);  // names come from instance files
        label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        layout->addWidget(label);
    }
    layout->addSpacing(16);

    auto* row = new QHBoxLayout();
    row->setSpacing(8);
    m_eclipseHeroLaunch = makeLaunchButton(home);
    m_eclipseHeroLaunch->setObjectName("EclipseHeroLaunch");
    row->addWidget(m_eclipseHeroLaunch);

    m_eclipseHeroOptions = new QWidget(home);
    auto* options = new QHBoxLayout(m_eclipseHeroOptions);
    options->setContentsMargins(0, 0, 0, 0);
    options->setSpacing(4);
    auto* edit = makeIconButton(m_eclipseHeroOptions, "instance-settings", tr("Mods and settings"));
    connect(edit, &QToolButton::clicked, ui->actionEditInstance, &QAction::trigger);
    auto* folder = makeIconButton(m_eclipseHeroOptions, "viewfolder", tr("Open folder"));
    connect(folder, &QToolButton::clicked, ui->actionViewSelectedInstFolder, &QAction::trigger);
    options->addWidget(edit);
    options->addWidget(folder);
    row->addWidget(m_eclipseHeroOptions);
    row->addStretch(1);
    layout->addLayout(row);
    layout->addStretch(1);

    m_eclipseRecentRow = new QHBoxLayout();
    m_eclipseRecentRow->setSpacing(RecentGap);
    layout->addLayout(m_eclipseRecentRow);
    return home;
}

QWidget* MainWindow::setupEclipseVersions()
{
    auto* page = new QWidget(m_eclipsePages);
    auto* columns = new QHBoxLayout(page);
    columns->setContentsMargins(28, 4, 28, 28);
    columns->setSpacing(24);

    // --- instances: toolbar + cards ---
    auto* main = new QVBoxLayout();
    main->setSpacing(12);
    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);
    auto* title = new QLabel(tr("Versions"), page);
    title->setObjectName("EclipseHeaderTitle");
    m_eclipseHeaderSubtitle = new QLabel(page);
    m_eclipseHeaderSubtitle->setObjectName("EclipseMuted");
    m_eclipseStatusPill = new QLabel(page);
    m_eclipseStatusPill->setObjectName("EclipseStatusPill");

    m_eclipseSearch = new QLineEdit(page);
    m_eclipseSearch->setObjectName("EclipseSearch");
    m_eclipseSearch->setPlaceholderText(tr("Search versions…"));
    m_eclipseSearch->setClearButtonEnabled(true);
    m_eclipseSearch->addAction(QIcon::fromTheme("search"), QLineEdit::LeadingPosition);
    proxymodel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    connect(m_eclipseSearch, &QLineEdit::textChanged, this, [this](const QString& text) {
        proxymodel->setFilterFixedString(text);
        updateEclipseHeader();
    });
    auto* add = new QPushButton(QIcon::fromTheme("new"), tr("New"), page);
    add->setMinimumHeight(24);
    add->setToolTip(ui->actionAddInstance->toolTip());
    add->setCursor(Qt::PointingHandCursor);
    connect(add, &QPushButton::clicked, ui->actionAddInstance, &QAction::trigger);

    toolbar->addWidget(title);
    toolbar->addWidget(m_eclipseHeaderSubtitle);
    toolbar->addWidget(m_eclipseStatusPill);
    toolbar->addStretch(1);
    m_eclipseSearch->setMaximumWidth(280);
    toolbar->addWidget(m_eclipseSearch, 4);
    toolbar->addWidget(add);
    main->addLayout(toolbar);

    view->setItemWidth(EclipseCardDelegate::CardWidth);
    view->setSpacing(12);
    view->setSideMargins(2);
    view->setStyleSheet("InstanceView { background: transparent; border: none; }");
    view->viewport()->setAutoFillBackground(false);
    main->addWidget(view, 1);
    columns->addLayout(main, 1);

    // --- selected instance ---
    m_eclipseSidePanel = new QFrame(page);
    m_eclipseSidePanel->setObjectName("EclipseSidePanel");
    m_eclipseSidePanel->setFixedWidth(330);
    auto* side = new QVBoxLayout(m_eclipseSidePanel);
    side->setContentsMargins(20, 20, 20, 20);
    side->setSpacing(10);

    m_eclipseBanner = new EclipseBannerWidget(m_eclipseSidePanel);
    m_eclipseBanner->onClicked = [this] { on_actionChangeInstIcon_triggered(); };
    side->addWidget(m_eclipseBanner);

    // reuse the existing editable name label (keeps inline rename behaviour)
    m_nameLabel->setParent(m_eclipseSidePanel);
    m_nameLabel->setObjectName("EclipseSideTitle");
    side->addWidget(m_nameLabel);

    // the classic status labels are replaced by the rows below
    statusBar()->removeWidget(m_statusLeft);
    statusBar()->removeWidget(m_statusCenter);
    m_statusLeft->hide();
    m_statusCenter->hide();

    // scrolls when the window is short, so Launch is always reachable
    auto* scroll = new QScrollArea(m_eclipseSidePanel);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* list = new QWidget(scroll);
    auto* details = new QVBoxLayout(list);
    details->setContentsMargins(0, 0, 10, 0);  // room for the scrollbar
    details->setSpacing(0);
    for (const auto& [key, label] : { std::pair{ "version", tr("Minecraft") }, std::pair{ "loader", tr("Loader") },
                                      std::pair{ "last", tr("Last played") }, std::pair{ "time", tr("Playtime") } }) {
        auto* row = new QFrame(list);
        row->setObjectName("EclipseMetaRow");
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 6, 0, 6);
        auto* name = new QLabel(label, row);
        name->setObjectName("EclipseMuted");
        auto* value = new QLabel(row);
        value->setTextFormat(Qt::PlainText);  // values come from instance files
        rowLayout->addWidget(name);
        rowLayout->addStretch(1);
        rowLayout->addWidget(value);
        details->addWidget(row);
        m_eclipseMeta.insert(key, value);
    }
    details->addSpacing(14);

    auto* tiles = new QGridLayout();
    tiles->setSpacing(8);
    int tile = 0;
    for (const auto& [page, icon, label] :
         { std::tuple{ "mods", "loadermods", tr("Mods") }, std::tuple{ "resourcepacks", "resourcepacks", tr("Packs") },
           std::tuple{ "shaderpacks", "shaderpacks", tr("Shaders") }, std::tuple{ "worlds", "worlds", tr("Worlds") } }) {
        auto* b = new QPushButton(QIcon::fromTheme(icon), label, list);
        b->setProperty("eclipseTile", true);
        b->setIconSize({ 18, 18 });
        b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);  // both columns the same width
        b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, this, [this, id = QString(page)] { openInstancePage(id); });
        tiles->addWidget(b, tile / 2, tile % 2);
        ++tile;
    }
    details->addLayout(tiles);
    details->addSpacing(8);

    auto* actions = new QHBoxLayout();
    actions->setSpacing(6);
    for (auto* action : { ui->actionEditInstance, ui->actionViewSelectedInstFolder, ui->actionCopyInstance, ui->actionExportInstance,
                          ui->actionChangeInstGroup, ui->actionDeleteInstance })
        actions->addWidget(makeActionButton(list, action));
    details->addLayout(actions);
    details->addStretch(1);
    scroll->setWidget(list);
    side->addWidget(scroll, 1);

    auto* launchRow = new QHBoxLayout();
    launchRow->setSpacing(8);
    m_eclipseLaunchButton = makeLaunchButton(m_eclipseSidePanel);
    m_eclipseLaunchMenuButton = makeIconButton(m_eclipseSidePanel, "settings", tr("More launch options"), 18);
    m_eclipseLaunchMenuButton->setObjectName("EclipseSideIcon");
    m_eclipseLaunchMenuButton->setPopupMode(QToolButton::InstantPopup);
    m_eclipseLaunchMenuButton->setFixedSize(44, 44);
    launchRow->addWidget(m_eclipseLaunchButton, 1);
    launchRow->addWidget(m_eclipseLaunchMenuButton);
    side->addLayout(launchRow);

    columns->addWidget(m_eclipseSidePanel);
    return page;
}

void MainWindow::setEclipseNav(EclipseNav nav)
{
    m_eclipseHomeLink->setChecked(nav == EclipseNav::Home);
    m_eclipseVersionsLink->setChecked(nav == EclipseNav::Versions);
    m_eclipseBrowseLink->setChecked(nav == EclipseNav::Browse);
}

void MainWindow::showEclipsePage(EclipsePage page)
{
    if (!leaveHostedPage()) {
        setEclipseNav(EclipseNav::None);
        return;
    }
    m_eclipsePage = page;
    const bool home = page == EclipsePage::Home;
    if (home)
        m_eclipseSearch->clear();  // a filtered-out instance can't be selected from the recent row
    m_eclipsePages->setCurrentIndex(home ? 0 : 1);
    setEclipseNav(home ? EclipseNav::Home : EclipseNav::Versions);
    m_eclipseBackdrop->setFullArt(home);
    if (home)
        m_eclipseHeroLaunch->setFocus();
    else
        view->setFocus();
}

bool MainWindow::canHostPage() const
{
    return m_eclipsePages && isVisible() && !isMinimized() && !qobject_cast<QDialog*>(m_eclipseHosted);
}

bool MainWindow::hostPage(QWidget* page, EclipseNav nav, std::function<bool()> leave)
{
    if (!isVisible() || isMinimized() || !leaveHostedPage())
        return false;
    m_eclipseHosted = page;
    m_eclipseLeave = std::move(leave);
    if (auto* dialog = qobject_cast<QDialog*>(page))
        connect(dialog, &QDialog::finished, this, [this, page] { hostedPageGone(page); });
    if (auto* window = qobject_cast<InstanceWindow*>(page))
        connect(window, &InstanceWindow::isClosing, this, [this, page] { hostedPageGone(page); });
    page->setParent(m_eclipsePages, Qt::Widget);
    m_eclipsePages->addWidget(page);
    m_eclipsePages->setCurrentWidget(page);
    page->show();
    page->setFocus();
    // row heights were measured before the stylesheet applied to the page
    if (auto* sidebar = page->findChild<QFrame*>("EclipsePageSidebar"))
        for (auto* list : sidebar->findChildren<QAbstractItemView*>())
            QTimer::singleShot(0, list, [list] { list->doItemsLayout(); });
    setEclipseNav(nav);
    m_eclipseBackdrop->setFullArt(false);
    return true;
}

bool MainWindow::leaveHostedPage()
{
    if (!m_eclipseHosted)
        return true;
    const auto leave = m_eclipseLeave;  // hostedPageGone() clears the member while it runs
    return leave();
}

void MainWindow::hostedPageGone(QWidget* page)
{
    if (m_eclipseHosted != page)
        return;
    m_eclipseHosted = nullptr;
    m_eclipseLeave = nullptr;
    m_eclipsePages->removeWidget(page);
    showEclipsePage(m_eclipsePage);
}

void MainWindow::openInstancePage(const QString& page)
{
    if (m_selectedInstance && m_selectedInstance->canEdit())
        APPLICATION->showInstanceWindow(m_selectedInstance, page);
}

void MainWindow::updateEclipseBackground()
{
    const QString choice = APPLICATION->settings()->get("EclipseBackground").toString();
    QString path = choice;
    if (choice == "screenshot")
        path = EclipseCardDelegate::bannerPathFor(m_selectedInstance);
    else if (!QFileInfo(choice).isAbsolute())
        path = QString(":/eclipse/scenes/%1.jpg").arg(choice);
    m_eclipseBackdrop->setPicture(path);
}

QMenu* MainWindow::makeBackgroundMenu()
{
    auto* menu = new QMenu(this);
    auto* group = new QActionGroup(menu);
    auto choose = [this](const QString& value) {
        APPLICATION->settings()->set("EclipseBackground", value);
        updateEclipseBackground();
    };
    for (const auto& [id, label] : { std::pair{ "eclipse", tr("Eclipse") }, std::pair{ "sunset", tr("Sunset") },
                                     std::pair{ "aurora", tr("Aurora") }, std::pair{ "daylight", tr("Daylight") },
                                     std::pair{ "screenshot", tr("Newest screenshot") } }) {
        auto* action = group->addAction(label);
        action->setCheckable(true);
        action->setData(QString(id));
        if (action->data() == "screenshot")
            menu->addSeparator();
        menu->addAction(action);
        connect(action, &QAction::triggered, this, [choose, id = QString(id)] { choose(id); });
    }
    auto* own = group->addAction(tr("Choose picture…"));
    own->setCheckable(true);
    menu->addAction(own);
    connect(own, &QAction::triggered, this, [this, choose] {
        const QString file = QFileDialog::getOpenFileName(this, tr("Choose background"), {}, tr("Pictures (*.png *.jpg *.jpeg *.webp)"));
        if (!file.isEmpty())
            choose(file);
    });
    connect(menu, &QMenu::aboutToShow, this, [group, own] {
        const QString current = APPLICATION->settings()->get("EclipseBackground").toString();
        own->setChecked(true);
        for (auto* action : group->actions())
            if (action->data().toString() == current)
                action->setChecked(true);
    });
    return menu;
}

QList<BaseInstance*> MainWindow::eclipseRecentInstances() const
{
    QList<BaseInstance*> result;
    auto* instances = APPLICATION->instances();
    for (int i = 0; i < instances->count(); ++i)
        result.append(instances->at(i));
    std::stable_sort(result.begin(), result.end(), [](auto* a, auto* b) { return a->lastLaunch() > b->lastLaunch(); });
    return result;
}

void MainWindow::updateEclipseHome()
{
    if (!m_eclipseHeroTitle)
        return;
    auto* inst = m_selectedInstance;
    updateEclipseBackground();

    const int width = m_eclipseBackdrop->width() - 2 * HomePadding;
    m_eclipseHeroTitle->ensurePolished();
    m_eclipseHeroTitle->setText(
        m_eclipseHeroTitle->fontMetrics().elidedText(inst ? inst->name() : tr("Ready to play?"), Qt::ElideRight, qMax(100, width)));
    m_eclipseHeroSubtitle->setText(inst ? EclipseCardDelegate::captionFor(inst) : tr("Create your first instance to get started."));
    m_eclipseHeroOptions->setVisible(inst);

    // --- recent row: rebuilt only when its contents change ---
    const auto recent = eclipseRecentInstances();
    const int slots_ = qMax(1, (width - 96) / (300 + RecentGap));
    QStringList signature;
    for (auto* i : recent.mid(0, slots_))
        signature << i->id() << i->name() << EclipseCardDelegate::captionFor(i) << EclipseCardDelegate::bannerPathFor(i);
    if (signature != m_eclipseRecentSignature) {
        m_eclipseRecentSignature = signature;
        while (auto* item = m_eclipseRecentRow->takeAt(0)) {
            if (auto* w = item->widget()) {
                w->hide();
                w->deleteLater();  // may be the card whose click got us here
            }
            delete item;
        }
        m_eclipseRecentCards.clear();
        auto* home = m_eclipsePages->widget(0);
        for (auto* i : recent.mid(0, slots_)) {
            const QString id = i->id();
            auto* card = new EclipseRecentCard(i, APPLICATION->icons()->getIcon(i->iconKey()), home);
            connect(card, &QAbstractButton::clicked, this, [this, id] { setSelectedInstanceById(id); });
            card->onDoubleClicked = [this] {
                if (m_selectedInstance && !m_selectedInstance->isRunning())
                    ui->actionLaunchInstance->trigger();
            };
            m_eclipseRecentRow->addWidget(card, 1);
            m_eclipseRecentCards.insert(id, card);
        }
        if (!recent.isEmpty()) {
            auto* all = new EclipseRecentCard(nullptr, QIcon::fromTheme("instances"), home);
            connect(all, &QAbstractButton::clicked, this, [this] { showEclipsePage(EclipsePage::Versions); });
            m_eclipseRecentRow->addWidget(all);
        }
        m_eclipseRecentRow->addStretch(0);
    }
    for (auto it = m_eclipseRecentCards.cbegin(); it != m_eclipseRecentCards.cend(); ++it)
        it.value()->setCurrent(inst && it.key() == inst->id());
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
    m_eclipseHeaderSubtitle->setText(m_eclipseSearch->text().isEmpty() ? (total == 1 ? tr("1 instance") : tr("%1 instances").arg(total))
                                                                       : tr("%1 of %2 instances").arg(shown).arg(total));
    m_eclipseStatusPill->setVisible(running > 0);
    m_eclipseStatusPill->setText(tr("● %n running", nullptr, running));
}

void MainWindow::updateEclipseSidePanel()
{
    if (!m_eclipseSidePanel)
        return;
    auto* inst = m_selectedInstance;
    m_eclipseBanner->setInstance(inst, inst ? APPLICATION->icons()->getIcon(inst->iconKey()) : QIcon());

    const bool running = inst && inst->isRunning();
    const bool enabled = inst && (running ? ui->actionKillInstance->isEnabled() : ui->actionLaunchInstance->isEnabled());
    m_eclipseLaunchButton->setText(running ? tr("Stop") : tr("Launch"));
    m_eclipseLaunchButton->setEnabled(enabled);
    m_eclipseHeroLaunch->setText(!inst ? tr("Create instance") : running ? tr("Stop") : tr("Launch"));
    m_eclipseHeroLaunch->setEnabled(!inst || enabled);
    m_eclipseLaunchMenuButton->setMenu(ui->actionLaunchInstance->menu());
    m_eclipseLaunchMenuButton->setEnabled(inst && !running);

    const QString none = QStringLiteral("—");
    m_eclipseMeta["version"]->setText(inst ? EclipseCardDelegate::minecraftVersion(inst) : none);
    m_eclipseMeta["loader"]->setText(inst ? EclipseCardDelegate::loaderName(inst) : none);
    m_eclipseMeta["last"]->setText(inst && inst->lastLaunch() > 0
                                       ? QLocale().toString(QDateTime::fromMSecsSinceEpoch(inst->lastLaunch()).date(), QLocale::ShortFormat)
                                       : tr("Never"));
    m_eclipseMeta["time"]->setText(inst && inst->totalTimePlayed() > 0 ? Time::prettifyDuration(inst->totalTimePlayed()) : none);
    updateEclipseHome();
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
