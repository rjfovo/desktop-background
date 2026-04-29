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
    qputenv("QT_QUICK_CONTROLS_STYLE", "FishUI");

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
        QTimer::singleShot(1000, view, [view]() {
            view->show();
        });
    }

    int result = app.exec();

    // 清理
    qDeleteAll(desktopViews);

    return result;
}
