// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#pragma once

#include <QPointer>
#include <QWidget>
#include <algorithm>
#include <functional>

class InstanceWindow;
class MinecraftInstance;
class QAction;
class QMenu;
class QToolButton;
class QVBoxLayout;
class InstanceHero;

/**
 * Full page of one instance, shown in the main window instead of the library
 * (CurseForge / Modrinth style): a big hero banner with the cover, the name, the
 * loader and the Play button, and Prism's own instance pages as tabs below it.
 *
 * The tabs are the instance's real InstanceWindow, embedded: everything Prism can do
 * with an instance stays available, and there is still only one editor per instance.
 */
class InstancePageView : public QWidget {
    Q_OBJECT
   public:
    explicit InstancePageView(QWidget* parent = nullptr);

    /// Host `window` (reparented into the page); nullptr detaches the current one.
    void setInstanceWindow(InstanceWindow* window);
    InstanceWindow* instanceWindow() const { return m_window; }
    MinecraftInstance* instance() const;

    /// Folder button: click = `action`, arrow = its menu.
    void setFolderAction(QAction* action);
    /// Fills the "more" menu each time it opens (all the instance actions of the main window).
    void setMoreMenuBuilder(std::function<void(QMenu*)> builder) { m_moreBuilder = std::move(builder); }

    /// The hero banner, in this widget's coordinates (where the launch animation starts).
    QRect heroRect() const;

    void retranslate();

   signals:
    void backRequested();
    void playRequested();

   protected:
    void changeEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

   private:
    void updatePlayButton();

    QPointer<InstanceWindow> m_window;
    InstanceHero* m_hero = nullptr;
    QWidget* m_body = nullptr;
    QVBoxLayout* m_bodyLayout = nullptr;
    QToolButton* m_back = nullptr;
    QToolButton* m_play = nullptr;
    QToolButton* m_settings = nullptr;
    QToolButton* m_folder = nullptr;
    QToolButton* m_more = nullptr;
    QMenu* m_moreMenu = nullptr;
    QMenu* m_launchMenu = nullptr;
    QAction* m_folderAction = nullptr;
    std::function<void(QMenu*)> m_moreBuilder;
    QList<QMetaObject::Connection> m_instanceConnections;
};
