# Cutefish Desktop Background

## 概述

Cutefish Desktop Background 是 Cutefish 桌面环境的一个独立组件，负责提供桌面背景（壁纸）显示功能。

## 功能

- 显示桌面壁纸和背景颜色
- 支持多屏幕显示
- 与 Cutefish 设置系统集成，支持壁纸切换和背景设置
- 作为独立服务运行，不依赖文件管理器

## 背景

在 Cutefish 桌面环境中，桌面背景最初是由文件管理器（cutefish-filemanager）的桌面模式提供的。但是当用户禁用文件管理器时，桌面背景会消失，导致屏幕变黑。

为了解决这个问题，Cutefish Desktop Background 作为一个独立的系统服务，提供桌面背景显示功能，确保桌面环境始终有背景显示。

## 安装

此组件作为 Cutefish 桌面环境的一部分自动安装。

## 运行

该服务由系统会话管理器自动启动，无需手动干预。

## 依赖

- Qt6
- KF6 (KConfig, KWindowSystem)
- Cutefish 库 (libcutefish)

## 许可证

此项目采用 GNU General Public License v3.0 或更高版本。