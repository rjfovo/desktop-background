cmake_minimum_required(VERSION 3.21)
project(cutefish-desktop-background LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找Qt6包
find_package(Qt6 REQUIRED COMPONENTS Widgets Core DBus Quick)

# 查找KF6包
find_package(KF6WindowSystem REQUIRED)
find_package(KF6Config REQUIRED)

add_executable(cutefish-desktop-background
  main.cpp
  desktopview.cpp
  desktopsettings.cpp
  qml.qrc
)

target_link_libraries(cutefish-desktop-background
  PRIVATE
  Qt6::Core
  Qt6::DBus
  Qt6::Quick
  Qt6::Widgets
  KF6::WindowSystem
  KF6::ConfigCore
  KF6::ConfigGui
)

install(TARGETS cutefish-desktop-background RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES cutefish-desktop-background.desktop DESTINATION "/usr/share/applications")

# 安装 autostart 桌面文件，确保开机自启动
install(FILES cutefish-desktop-background.desktop DESTINATION "/etc/xdg/autostart")
