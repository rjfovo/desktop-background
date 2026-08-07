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

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusServiceWatcher>
#include <QDebug>
#include <QDir>
#include <QIcon>
#include <QScreen>
#include <QTimer>

#include <KWindowSystem>

// KF6: KX11Extras 用于 X11 平台设置窗口类型
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <KF6/KWindowSystem/KX11Extras>
#else
#include <KX11Extras>
#endif

#include "desktopview.h"
#include "desktopsettings.h"

int main(int argc, char *argv[])
{
    // 设置Qt属性
    qputenv("QT_QPA_PLATFORMTHEME", "cutefish");
    // 注意：QT_QUICK_CONTROLS_STYLE 必须指向 QtQuick.Controls.fish-style（文件系统 style 模块），
    // 不能写 "FishUI" —— 那会让 QtQuick.Controls 的 primary style 解析到 FishUI 模块自身，
    // 与 FishUI.MenuItem 继承 T.MenuItem 形成循环依赖，导致类型解析失败。
    qputenv("QT_QUICK_CONTROLS_STYLE", "fish-style");

    // 禁用 QEventLoopLocker 自动退出锁（KIO/KJob 结束会投递 Quit 导致进程退出）
    QCoreApplication::setQuitLockEnabled(false);

    // 关键：Qt6 QQuickWindow 默认不启用 alpha 缓冲。
    // 壁纸层窗口需透明（壁纸 Image 之外区域 alpha=0，便于正确合成），
    // 必须在创建任何 QQuickView 之前显式开启。
    QQuickWindow::setDefaultAlphaBuffer(true);

    // 兜底：Qt6 RHI OpenGL 后端在 X11 下无法为 DESKTOP 类型窗口输出 alpha
    // （GLX 无 alpha 位，透明区域被渲染为不透明黑），软件渲染后端则正常。
    // 壁纸层 Image 之外的区域必须透明才能正确合成（与 cutefish-desktop 保持一致）。
    qputenv("QT_QUICK_BACKEND", "software");

    QApplication app(argc, argv);
    app.setApplicationName("cutefish-desktop-background");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("cutefishos");
    app.setApplicationDisplayName("Cutefish Desktop Background");

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Desktop Background"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app.arguments());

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
    qDebug() << "Desktop Background: Icon theme set to:" << QIcon::themeName();

    // 注册独立的 DesktopSettings 类型，不依赖 filemanager 的 QML 插件
    // 使用独立的 URI，避免与 Cutefish.FileManager 冲突
    const char *uri = "Cutefish.DesktopBackground";
    qmlRegisterType<DesktopSettings>(uri, 1, 0, "DesktopSettings");

    // 创建桌面视图为每个屏幕
    QList<DesktopView *> desktopViews;
    for (QScreen *screen : app.screens()) {
        DesktopView *view = new DesktopView(screen);
        desktopViews.append(view);

        // 延迟显示以确保窗口管理器正确设置窗口属性
        // 注意：不能调用 lower() —— 壁纸层在软件渲染后端（QT_QUICK_BACKEND=software）下
        // 依赖 expose 事件才开始渲染；show() 后立即 lower() 会被上层窗口遮挡，
        // X11 不再发送 Expose，壁纸永远渲染不出来（窗口保持黑色）。
        // KWin 会按 _NET_WM_WINDOW_TYPE_DESKTOP 自动把本窗口置于桌面层最底，
        // 无需手动 lower。
        QTimer::singleShot(1000, view, [view]() {
            view->show();
        });
    }

    int result = app.exec();

    // 清理
    qDeleteAll(desktopViews);

    return result;
}
