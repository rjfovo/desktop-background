/*
 * Copyright (C) 2021 CutefishOS Team.
 *
 * Author:     revenmartin <revenmartin@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "desktopview.h"

#include <QQmlEngine>
#include <QQmlContext>

#include <QDebug>
#include <QGuiApplication>
#include <QScreen>
#include <QWindow>
#include <QIcon>
#include <QDir>
#include <QTimer>

#include <KWindowSystem>

// KF6: KX11Extras 用于 X11 平台设置窗口类型
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <KF6/KWindowSystem/KX11Extras>
#else
#include <KX11Extras>
#endif

DesktopView::DesktopView(QScreen *screen, QQuickView *parent)
    : QQuickView(parent)
    , m_screen(screen)
{
    m_screenRect = m_screen->geometry().adjusted(0, 0, 1, 1);
    this->setFlag(Qt::FramelessWindowHint);
    // Qt6 透明窗口必须显式请求 alpha 通道（与 cutefish-desktop 保持一致，
    // 确保 RHI 渲染器输出 alpha，壁纸层透明区域正确合成）
    QSurfaceFormat fmt = format();
    fmt.setAlphaBufferSize(8);
    setFormat(fmt);
    this->setColor(QColor(Qt::transparent));

    // 设置窗口类型为桌面，确保窗口管理器正确处理
    // 在Qt6中，我们需要使用正确的窗口类型设置方法
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // Qt6中设置桌面窗口类型的正确方法
    setProperty("_NET_WM_WINDOW_TYPE", "_NET_WM_WINDOW_TYPE_DESKTOP");
    // 同时设置Qt内部属性
    setProperty("_q_platform_WindowType", "desktop");
    // 对于Wayland，可能需要不同的处理
    if (QGuiApplication::platformName().contains("wayland", Qt::CaseInsensitive)) {
        // Wayland下可能需要不同的属性
        setProperty("_q_platform_WindowType", "desktop");
    }
#else
    // Qt5兼容代码
    setProperty("_q_platform_WindowType", "desktop");
    setProperty("_NET_WM_WINDOW_TYPE", "_NET_WM_WINDOW_TYPE_DESKTOP");
#endif

    // 确保窗口不会获得焦点
    setProperty("_q_NoFocus", true);

    // 设置窗口标志
    // 分层桌面：本窗口是纯壁纸层，设置为透明输入（WindowTransparentForInput），
    // 鼠标点击穿透到上层的 cutefish-filemanager（桌面图标 + 右键菜单层）。
    setFlags(flags() | Qt::FramelessWindowHint | Qt::WindowStaysOnBottomHint | Qt::WindowDoesNotAcceptFocus | Qt::WindowTransparentForInput);

    // 设置图标主题
    QStringList iconThemePaths;
    iconThemePaths << "/usr/share/icons";
    iconThemePaths << QDir::homePath() + "/.local/share/icons";
    iconThemePaths << "/usr/local/share/icons";
    QIcon::setThemeSearchPaths(iconThemePaths);

    // 尝试按优先级设置图标主题
    QStringList preferredThemes = {"cutefish", "Crule", "Crule-dark", "breeze", "Adwaita", "hicolor"};
    QString themeSet = "hicolor"; // 默认回退

    for (const QString &theme : preferredThemes) {
        QString themePath = QString("/usr/share/icons/%1").arg(theme);
        if (QDir(themePath).exists()) {
            themeSet = theme;
            break;
        }
    }

    QIcon::setThemeName(themeSet);
    qDebug() << "DesktopView: Icon theme set to:" << QIcon::themeName();

    engine()->rootContext()->setContextProperty("desktopView", this);
    engine()->rootContext()->setContextProperty("screenRect", m_screenRect);

    setTitle(tr("Desktop Background"));
    setScreen(m_screen);
    setResizeMode(QQuickView::SizeRootObjectToView);

    // 加载壁纸 QML（此前排查 exec 退出问题时被临时注释，导致壁纸层不渲染壁纸）
    // QuitLock 问题已通过 setQuitLockEnabled(false) 解决（见 main.cpp），可安全启用
    setSource(QUrl(QStringLiteral("qrc:/qml/Wallpaper.qml")));

    onGeometryChanged();

    // 主屏改变
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, &DesktopView::onPrimaryScreenChanged);

    connect(m_screen, &QScreen::virtualGeometryChanged, this, &DesktopView::onGeometryChanged);
    connect(m_screen, &QScreen::geometryChanged, this, &DesktopView::onGeometryChanged);

    // 使用 KX11Extras 正确设置桌面窗口类型
    QTimer::singleShot(0, this, [this]() {
        if (QGuiApplication::platformName() == "xcb") {
            KX11Extras::setType(winId(), NET::Desktop);
            KX11Extras::setOnAllDesktops(winId(), true);
        }
    });

    // 软件渲染后端（QT_QUICK_BACKEND=software）依赖 expose 事件开始渲染；
    // 壁纸层被上层图标层完全遮挡（X11 按矩形判遮挡，不看 alpha）时收不到 expose，
    // 壁纸内容会一直不渲染（窗口保持 X 初始黑色）。定期强制 update() 驱动渲染。
    // （实测：会话启动/重启后桌面窗口常收不到 expose，此定时器是壁纸能显示的关键。）
    QTimer *renderTimer = new QTimer(this);
    renderTimer->setInterval(500);
    connect(renderTimer, &QTimer::timeout, this, [this]() {
        update();
    });
    renderTimer->start();
}

DesktopView::~DesktopView()
{
}

QRect DesktopView::screenRect()
{
    return m_screenRect;
}

void DesktopView::onPrimaryScreenChanged(QScreen *screen)
{
    onGeometryChanged();
}

void DesktopView::onGeometryChanged()
{
    m_screenRect = m_screen->geometry().adjusted(0, 0, 1, 1);
    setGeometry(m_screenRect);
    emit screenRectChanged();
}