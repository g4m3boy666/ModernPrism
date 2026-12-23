// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "ModernTheme.h"

#include <QObject>

using T = ModernTheme::Tokens;

QString ModernTheme::id()
{
    return "modern";
}

QString ModernTheme::name()
{
    return QObject::tr("Modern (Dark)");
}

QString ModernTheme::tooltip()
{
    return QObject::tr("Rounded, card-based dark theme with animations");
}

QPalette ModernTheme::colorScheme()
{
    QPalette p;
    p.setColor(QPalette::Window, QColor(T::bg));
    p.setColor(QPalette::WindowText, QColor(T::text));
    p.setColor(QPalette::Base, QColor(T::surface));
    p.setColor(QPalette::AlternateBase, QColor(T::surfaceAlt));
    p.setColor(QPalette::ToolTipBase, QColor(T::raised));
    p.setColor(QPalette::ToolTipText, QColor(T::text));
    p.setColor(QPalette::Text, QColor(T::text));
    p.setColor(QPalette::Button, QColor(T::raised));
    p.setColor(QPalette::ButtonText, QColor(T::text));
    p.setColor(QPalette::BrightText, QColor(T::danger));
    p.setColor(QPalette::Link, QColor(T::accent));
    p.setColor(QPalette::LinkVisited, QColor(T::accentHover));
    p.setColor(QPalette::Highlight, QColor(T::accent));
    p.setColor(QPalette::HighlightedText, QColor(T::onAccent));
    p.setColor(QPalette::PlaceholderText, QColor(T::textMuted));
    p.setColor(QPalette::Light, QColor(T::raisedHover));
    p.setColor(QPalette::Midlight, QColor(T::raised));
    p.setColor(QPalette::Mid, QColor(T::border));
    p.setColor(QPalette::Dark, QColor(T::bg).darker(130));
    p.setColor(QPalette::Shadow, QColor(0, 0, 0));
    p.setColor(QPalette::Accent, QColor(T::accent));
    return fadeInactive(p, fadeAmount(), fadeColor());
}

double ModernTheme::fadeAmount()
{
    return 0.55;
}

QColor ModernTheme::fadeColor()
{
    return QColor(T::bg);
}

LogColors ModernTheme::logColorScheme()
{
    LogColors c = defaultLogColors(colorScheme());
    c.foreground[MessageLevel::Launcher] = QColor(0xc7, 0x8b, 0xff);
    c.foreground[MessageLevel::Debug] = QColor(0x7c, 0xd9, 0x9a);
    c.foreground[MessageLevel::Warning] = QColor(T::warning);
    c.foreground[MessageLevel::Error] = QColor(T::danger);
    c.foreground[MessageLevel::Fatal] = QColor(T::danger);
    return c;
}

bool ModernTheme::hasStyleSheet()
{
    return true;
}

QString ModernTheme::appStyleSheet()
{
    // Colour tokens are substituted below so the sheet stays readable.
    QString qss = QStringLiteral(R"QSS(
/* ───────────────────────── Base ───────────────────────── */
QWidget {
    selection-background-color: @accent;
    selection-color: @onAccent;
}
QMainWindow, QDialog {
    background: @bg;
}
QMainWindow::separator {
    background: @bg;
    width: 6px;
    height: 6px;
}

/* ───────────────────────── Tooltips ───────────────────────── */
QToolTip {
    background: @raised;
    color: @text;
    border: 1px solid @border;
    border-radius: 8px;
    padding: 6px 9px;
}

/* ───────────────────────── Tool bars ───────────────────────── */
QToolBar {
    background: @bg;
    border: none;
    padding: 6px;
    spacing: 4px;
}
QToolBar#mainToolBar {
    border-bottom: 1px solid @border;
    padding: 8px 10px;
}
QToolBar#newsToolBar {
    background: @surface;
    border-top: 1px solid @border;
    padding: 2px 10px;
}
QToolBar#instanceToolBar {
    background: @surface;
    border-left: 1px solid @border;
    padding: 10px 8px;
    spacing: 3px;
}
QToolBar::separator {
    background: @border;
    width: 1px;
    height: 1px;
    margin: 6px 6px;
}
QToolBar::handle {
    width: 0px;
    height: 0px;
}

QToolButton {
    background: transparent;
    color: @text;
    border: 1px solid transparent;
    border-radius: 10px;
    padding: 6px 10px;
}
QToolButton:hover {
    background: @raised;
    border-color: @border;
}
QToolButton:pressed, QToolButton:checked {
    background: @raisedHover;
}
QToolButton:disabled {
    color: @textMuted;
}
QToolButton[popupMode="MenuButtonPopup"] {
    padding-right: 22px;
}
QToolButton::menu-button {
    border: none;
    border-left: 1px solid @border;
    width: 18px;
    border-top-right-radius: 10px;
    border-bottom-right-radius: 10px;
}
QToolButton::menu-indicator, QToolButton::menu-arrow {
    image: url(:/modern/chevron-down.svg);
    width: 12px;
    height: 12px;
    subcontrol-origin: padding;
    subcontrol-position: center right;
    right: 4px;
}
QToolButton::menu-indicator:pressed, QToolButton::menu-indicator:open {
    top: 0px;
    left: 0px;
}

/* Main "Launch" call-to-action in the instance side bar */
QToolButton[actionName="actionLaunchInstance"] {
    background: @accent;
    color: @onAccent;
    font-weight: 700;
    border: none;
    padding: 9px 12px;
}
QToolButton[actionName="actionLaunchInstance"]:hover {
    background: @accentHover;
}
QToolButton[actionName="actionLaunchInstance"]:pressed {
    background: @accent;
    padding-top: 10px;
    padding-bottom: 8px;
}
QToolButton[actionName="actionLaunchInstance"]:disabled {
    background: @raised;
    color: @textMuted;
}
QToolButton[actionName="actionLaunchInstance"]::menu-button {
    border-left: 1px solid rgba(0, 0, 0, 60);
}
QToolButton[actionName="actionLaunchInstance"]::menu-arrow, QToolButton[actionName="actionLaunchInstance"]::menu-indicator {
    image: url(:/modern/chevron-down.svg);
}
QToolButton[actionName="actionKillInstance"]:enabled {
    color: @danger;
}
/* "Download mods / resource packs / shaders..." in the instance editor */
QToolButton[actionName="actionDownloadItem"] {
    background: rgba(27, 217, 106, 30);
    border: 1px solid rgba(27, 217, 106, 90);
    color: @accent;
    font-weight: 600;
}
QToolButton[actionName="actionDownloadItem"]:hover {
    background: rgba(27, 217, 106, 55);
}
QToolButton#changeIconButton {
    border-radius: 16px;
    padding: 8px;
}
QToolButton#changeIconButton:hover {
    background: @raised;
}

/* ───────────────────────── Push buttons ───────────────────────── */
QPushButton {
    background: @raised;
    color: @text;
    border: 1px solid @border;
    border-radius: 10px;
    padding: 7px 16px;
    min-height: 18px;
}
QPushButton:hover {
    background: @raisedHover;
    border-color: #3d424d;
}
QPushButton:pressed {
    background: @surfaceAlt;
}
QPushButton:checked {
    background: rgba(27, 217, 106, 40);
    border-color: @accent;
    color: @accent;
}
QPushButton:disabled {
    background: @surface;
    color: @textMuted;
    border-color: @surfaceAlt;
}
QPushButton:default {
    background: @accent;
    color: @onAccent;
    border: 1px solid @accent;
    font-weight: 600;
}
QPushButton:default:hover {
    background: @accentHover;
    border-color: @accentHover;
}
QPushButton:default:disabled {
    background: @raised;
    color: @textMuted;
    border-color: @border;
}
QPushButton::menu-indicator {
    image: url(:/modern/chevron-down.svg);
    subcontrol-origin: padding;
    subcontrol-position: center right;
    width: 12px;
    right: -6px;
}
QCommandLinkButton {
    border-radius: 12px;
    padding: 10px;
}

/* ───────────────────────── Inputs ───────────────────────── */
QLineEdit, QAbstractSpinBox, QComboBox, QPlainTextEdit, QTextEdit, QKeySequenceEdit {
    background: @surface;
    color: @text;
    border: 1px solid @border;
    border-radius: 10px;
    padding: 6px 10px;
}
QPlainTextEdit, QTextEdit {
    padding: 4px;
}
QLineEdit:hover, QAbstractSpinBox:hover, QComboBox:hover, QPlainTextEdit:hover, QTextEdit:hover {
    border-color: #3d424d;
}
QLineEdit:focus, QAbstractSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus {
    border-color: @accent;
}
QLineEdit:disabled, QAbstractSpinBox:disabled, QComboBox:disabled {
    color: @textMuted;
    background: @bg;
}
QLineEdit[readOnly="true"] {
    background: @bg;
}

QComboBox {
    padding-right: 28px;
}
QComboBox:editable {
    background: @surface;
}
QComboBox::drop-down {
    border: none;
    width: 26px;
    subcontrol-origin: padding;
    subcontrol-position: center right;
}
QComboBox::down-arrow {
    image: url(:/modern/chevron-down.svg);
    width: 14px;
    height: 14px;
}
QComboBox::down-arrow:on {
    image: url(:/modern/chevron-down-accent.svg);
}
QComboBox QAbstractItemView {
    background: @raised;
    border: 1px solid @border;
    border-radius: 10px;
    padding: 4px;
    outline: none;
}
QComboBox QAbstractItemView::item {
    min-height: 26px;
    padding: 0px 8px;
    border-radius: 6px;
}
QComboBox QAbstractItemView::item:hover {
    background: @raisedHover;
}
QComboBox QAbstractItemView::item:selected {
    background: @accent;
    color: @onAccent;
}

QAbstractSpinBox {
    padding-right: 24px;
}
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {
    subcontrol-origin: border;
    width: 22px;
    border: none;
    background: transparent;
}
QAbstractSpinBox::up-button {
    subcontrol-position: top right;
    border-top-right-radius: 10px;
}
QAbstractSpinBox::down-button {
    subcontrol-position: bottom right;
    border-bottom-right-radius: 10px;
}
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover {
    background: @raised;
}
QAbstractSpinBox::up-arrow {
    image: url(:/modern/chevron-up.svg);
    width: 11px;
    height: 11px;
}
QAbstractSpinBox::down-arrow {
    image: url(:/modern/chevron-down.svg);
    width: 11px;
    height: 11px;
}

/* ───────────────────────── Check boxes & radios ───────────────────────── */
QCheckBox, QRadioButton {
    spacing: 8px;
    color: @text;
}
QCheckBox:disabled, QRadioButton:disabled {
    color: @textMuted;
}
QCheckBox::indicator, QGroupBox::indicator, QAbstractItemView::indicator {
    width: 16px;
    height: 16px;
    border-radius: 5px;
    border: 1px solid #454a55;
    background: @surface;
}
QCheckBox::indicator:hover, QGroupBox::indicator:hover, QAbstractItemView::indicator:hover {
    border-color: @accent;
}
QCheckBox::indicator:checked, QGroupBox::indicator:checked, QAbstractItemView::indicator:checked {
    background: @accent;
    border-color: @accent;
    image: url(:/modern/check.svg);
}
QCheckBox::indicator:indeterminate, QAbstractItemView::indicator:indeterminate {
    background: @accent;
    border-color: @accent;
    image: url(:/modern/dash.svg);
}
QCheckBox::indicator:disabled, QAbstractItemView::indicator:disabled {
    background: @bg;
    border-color: @border;
}
QCheckBox::indicator:checked:disabled {
    background: #2f5a41;
}
QRadioButton::indicator {
    width: 16px;
    height: 16px;
    border-radius: 9px;
    border: 1px solid #454a55;
    background: @surface;
}
QRadioButton::indicator:hover {
    border-color: @accent;
}
QRadioButton::indicator:checked {
    background: @accent;
    border-color: @accent;
    image: url(:/modern/radio-dot.svg);
}

/* ───────────────────────── Group boxes ───────────────────────── */
QGroupBox {
    background: @surface;
    border: 1px solid @border;
    border-radius: 14px;
    margin-top: 22px;
    padding: 14px 10px 10px 10px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 6px;
    padding: 0px 4px 4px 4px;
    color: @text;
    font-weight: 600;
}
QGroupBox:flat {
    background: transparent;
    border: none;
    border-top: 1px solid @border;
    border-radius: 0px;
}

/* ───────────────────────── Tabs ───────────────────────── */
QTabWidget::pane {
    background: @surface;
    border: 1px solid @border;
    border-radius: 12px;
    top: -1px;
}
QTabWidget::tab-bar {
    left: 8px;
}
QTabBar {
    qproperty-drawBase: 0;
    background: transparent;
}
QTabBar::tab {
    background: transparent;
    color: @textMuted;
    border: 1px solid transparent;
    border-radius: 9px;
    padding: 6px 14px;
    margin: 0px 2px 6px 0px;
}
QTabBar::tab:hover {
    background: @raised;
    color: @text;
}
QTabBar::tab:selected {
    background: @raised;
    color: @text;
    border-color: @border;
}
QTabBar::tab:selected:focus {
    border-color: @accent;
}
QTabBar::close-button {
    subcontrol-position: right;
}

/* ───────────────────────── Item views ───────────────────────── */
QAbstractItemView {
    background: @surface;
    alternate-background-color: @surfaceAlt;
    color: @text;
    border: 1px solid @border;
    border-radius: 12px;
    outline: none;
}
QAbstractItemView:focus {
    border-color: #3d424d;
}
QListView::item {
    border-radius: 8px;
    padding: 4px 6px;
}
QListView::item:hover {
    background: @raised;
}
QListView::item:selected {
    background: rgba(27, 217, 106, 46);
    color: @text;
}
QListView::item:selected:active {
    background: rgba(27, 217, 106, 64);
}
QTreeView::item {
    padding: 3px 2px;
    border: none;
}
QTreeView::item:hover {
    background: @raised;
}
QTreeView::item:selected {
    background: rgba(27, 217, 106, 46);
    color: @text;
}
QTreeView::item:selected:active {
    background: rgba(27, 217, 106, 64);
}
QTreeView::branch {
    background: transparent;
}
QTreeView::branch:has-children:closed {
    image: url(:/modern/chevron-right.svg);
}
QTreeView::branch:has-children:open {
    image: url(:/modern/chevron-down.svg);
}
QTableView {
    gridline-color: @border;
}
QTableView QTableCornerButton::section {
    background: @surface;
    border: none;
}

/* Instance grid & instance view are painted by custom code; keep them frameless */
InstanceView {
    background: @bg;
    border: none;
    border-radius: 0px;
}

/* Side navigation of settings / instance editor */
QListView#pageList {
    background: @surface;
    border: 1px solid @border;
    border-radius: 14px;
    padding: 6px;
}
QListView#pageList::item {
    padding: 7px 10px;
    margin: 1px 0px;
    border-radius: 9px;
    color: @textMuted;
}
QListView#pageList::item:hover {
    background: @raised;
    color: @text;
}
QListView#pageList::item:selected {
    background: rgba(27, 217, 106, 40);
    color: @accent;
    font-weight: 600;
}
QLabel#pageHeader {
    font-size: 15pt;
    font-weight: 700;
    padding: 2px 0px 6px 2px;
}

QHeaderView {
    background: transparent;
    border: none;
}
QHeaderView::section {
    background: @surface;
    color: @textMuted;
    border: none;
    border-bottom: 1px solid @border;
    padding: 6px 8px;
    font-weight: 600;
}
QHeaderView::section:hover {
    color: @text;
}
QHeaderView::up-arrow {
    image: url(:/modern/chevron-up.svg);
    width: 10px;
}
QHeaderView::down-arrow {
    image: url(:/modern/chevron-down.svg);
    width: 10px;
}

/* ───────────────────────── Scroll bars ───────────────────────── */
QScrollBar:vertical {
    background: transparent;
    width: 12px;
    margin: 2px 2px 2px 0px;
}
QScrollBar:horizontal {
    background: transparent;
    height: 12px;
    margin: 0px 2px 2px 2px;
}
QScrollBar::handle {
    background: #3a3f49;
    border-radius: 4px;
    border: 2px solid transparent;
}
QScrollBar::handle:vertical {
    min-height: 32px;
    margin: 0px 2px;
}
QScrollBar::handle:horizontal {
    min-width: 32px;
    margin: 2px 0px;
}
QScrollBar::handle:hover {
    background: #4c5260;
}
QScrollBar::handle:pressed {
    background: @accent;
}
QScrollBar::add-line, QScrollBar::sub-line {
    width: 0px;
    height: 0px;
    border: none;
    background: none;
}
QScrollBar::add-page, QScrollBar::sub-page {
    background: none;
}
QAbstractScrollArea::corner {
    background: transparent;
}
QScrollArea {
    background: transparent;
    border: none;
}

/* ───────────────────────── Menus ───────────────────────── */
QMenuBar {
    background: @bg;
    border-bottom: 1px solid @border;
    padding: 2px;
}
QMenuBar::item {
    padding: 5px 10px;
    border-radius: 7px;
    background: transparent;
}
QMenuBar::item:selected {
    background: @raised;
}
QMenu {
    background: @raised;
    color: @text;
    border: 1px solid @border;
    border-radius: 10px;
    padding: 5px;
}
QMenu::item {
    padding: 6px 26px 6px 12px;
    border-radius: 7px;
    background: transparent;
}
QMenu::item:selected {
    background: @raisedHover;
}
QMenu::item:disabled {
    color: @textMuted;
}
QMenu::icon {
    padding-left: 8px;
}
QMenu::separator {
    height: 1px;
    background: @border;
    margin: 4px 6px;
}
QMenu::right-arrow {
    image: url(:/modern/chevron-right.svg);
    width: 12px;
    height: 12px;
}
QMenu::indicator {
    width: 14px;
    height: 14px;
    left: 6px;
}
QMenu::indicator:checked {
    image: url(:/modern/check-accent.svg);
}

/* ───────────────────────── Progress, sliders ───────────────────────── */
QProgressBar {
    background: @surfaceAlt;
    border: none;
    border-radius: 6px;
    text-align: center;
    color: @text;
    min-height: 12px;
    max-height: 18px;
}
QProgressBar::chunk {
    border-radius: 6px;
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #16b85a, stop:1 @accentHover);
}
QSlider::groove:horizontal {
    height: 6px;
    background: @surfaceAlt;
    border-radius: 3px;
}
QSlider::sub-page:horizontal {
    background: @accent;
    border-radius: 3px;
}
QSlider::handle:horizontal {
    background: @text;
    width: 16px;
    height: 16px;
    margin: -6px 0px;
    border-radius: 8px;
}
QSlider::handle:horizontal:hover {
    background: #ffffff;
    border: 3px solid @accent;
    width: 12px;
    height: 12px;
}

/* ───────────────────────── Misc ───────────────────────── */
QStatusBar {
    background: @bg;
    color: @textMuted;
    border-top: 1px solid @border;
}
QStatusBar::item {
    border: none;
}
QSplitter::handle {
    background: transparent;
}
QSplitter::handle:hover {
    background: @border;
}
QFrame[frameShape="HLine"], QFrame[frameShape="VLine"] {
    color: @border;
    background: @border;
    border: none;
    max-height: 1px;
}
QFrame[frameShape="VLine"] {
    max-width: 1px;
    max-height: 16777215px;
}
QDialogButtonBox {
    button-layout: 0;
}
QLabel:disabled {
    color: @textMuted;
}
QSizeGrip {
    width: 0px;
    height: 0px;
}

/* ───────────────────────── Side rail (main toolbar) ───────────────────────── */
QToolBar#mainToolBar {
    background: @surface;
    border: none;
    border-right: 1px solid @border;
    padding: 10px 8px;
    spacing: 6px;
}
QToolBar#mainToolBar QToolButton {
    min-width: 40px;
    min-height: 40px;
    max-width: 40px;
    padding: 0px;
    border-radius: 12px;
}
QToolBar#mainToolBar QToolButton:hover {
    background: @raised;
    border-color: transparent;
}
QToolBar#mainToolBar QToolButton:checked {
    background: rgba(27, 217, 106, 40);
}
QToolBar#mainToolBar QToolButton::menu-indicator {
    image: none;
    width: 0px;
}
QToolBar#mainToolBar QToolButton[popupMode="InstantPopup"] {
    padding-right: 0px;
}
QToolBar#mainToolBar::separator {
    margin: 4px 8px;
}
QLabel#railLogo {
    padding: 4px 0px 6px 0px;
}

/* ───────────────────────── Library (search bar) ───────────────────────── */
QWidget#libraryBar QLineEdit#librarySearch {
    padding: 7px 12px;
    border-radius: 12px;
}
QWidget#libraryBar QComboBox {
    border-radius: 12px;
    padding-top: 7px;
    padding-bottom: 7px;
}

/* ───────────────────────── Instance detail panel ───────────────────────── */
#nameLabel QTextEdit {
    background: transparent;
    border: 1px solid transparent;
    border-radius: 10px;
    font-size: 14pt;
    font-weight: 700;
    padding: 2px;
}
#nameLabel QTextEdit:hover {
    border-color: @border;
}
#nameLabel QTextEdit:focus {
    border-color: @accent;
    background: @bg;
}
QLabel#instanceMeta {
    color: @text;
    padding-top: 2px;
}
QLabel#instanceStats {
    color: @textMuted;
    padding-bottom: 4px;
}
QToolBar#instanceToolBar QToolButton {
    padding: 8px 12px;
    text-align: left;
}
QToolBar#instanceToolBar QToolButton[actionName="actionLaunchInstance"] {
    padding: 11px 14px;
    font-size: 11pt;
}

/* ───────────────────────── Instance page (hero banner + tabs) ───────────────────────── */
QWidget#instancePage, QWidget#instancePageBody, QScrollArea#instancePageScroll {
    background: @bg;
}
#instancePageBody QMainWindow {
    background: transparent;
}
QToolButton#heroBack {
    background: rgba(10, 11, 14, 110);
    color: #ffffff;
    border: 1px solid rgba(255, 255, 255, 40);
    border-radius: 16px;
    padding: 6px 14px 6px 10px;
    font-weight: 600;
}
QToolButton#heroBack:hover {
    background: rgba(10, 11, 14, 170);
    border-color: rgba(255, 255, 255, 90);
}
QToolButton#heroAction {
    background: rgba(10, 11, 14, 120);
    border: 1px solid rgba(255, 255, 255, 46);
    border-radius: 14px;
    padding: 0px;
}
QToolButton#heroAction:hover {
    background: rgba(40, 44, 52, 200);
    border-color: rgba(255, 255, 255, 100);
}
QToolButton#heroAction:pressed {
    background: rgba(10, 11, 14, 200);
}
QToolButton#heroAction[popupMode="MenuButtonPopup"] {
    padding-right: 18px;
}
QToolButton#heroAction::menu-button {
    border: none;
    border-left: 1px solid rgba(255, 255, 255, 40);
    width: 18px;
    border-top-right-radius: 14px;
    border-bottom-right-radius: 14px;
}
QToolButton#heroAction::menu-indicator {
    image: none;
    width: 0px;
}
QToolButton#heroPlay {
    background: @accent;
    color: @onAccent;
    border: none;
    border-radius: 14px;
    padding: 0px 34px 0px 22px;
    font-size: 13pt;
    font-weight: 800;
}
QToolButton#heroPlay:hover {
    background: @accentHover;
}
QToolButton#heroPlay:pressed {
    background: @accent;
    padding-top: 2px;
}
QToolButton#heroPlay:disabled {
    background: @raised;
    color: @textMuted;
}
QToolButton#heroPlay[running="true"] {
    background: @danger;
    color: #ffffff;
}
QToolButton#heroPlay[running="true"]:hover {
    background: #ff6a88;
}
QToolButton#heroPlay::menu-button {
    border: none;
    border-left: 1px solid rgba(0, 0, 0, 50);
    width: 26px;
    border-top-right-radius: 14px;
    border-bottom-right-radius: 14px;
}
QToolButton#heroPlay::menu-arrow {
    image: url(:/modern/chevron-down-dark.svg);
    width: 14px;
    height: 14px;
}
QToolButton#heroPlay[running="true"]::menu-arrow {
    image: url(:/modern/chevron-down.svg);
}

/* the instance's pages as tabs under the hero */
QListView#pageTabs {
    background: transparent;
    border: none;
    border-bottom: 1px solid @border;
    border-radius: 0px;
    padding: 0px 0px 6px 0px;
}
QListView#pageTabs::item {
    padding: 6px 12px;
    margin: 0px;
    border-radius: 10px;
    color: @textMuted;
}
QListView#pageTabs::item:hover {
    background: @raised;
    color: @text;
}
QListView#pageTabs::item:selected {
    background: rgba(27, 217, 106, 36);
    color: @accent;
    font-weight: 600;
}

/* ───────────────────────── In-window panels (settings, instance editor...) ───────────────────────── */
QFrame#overlayPanel {
    background: @bg;
    border: 1px solid @border;
    border-radius: 18px;
}
QLabel#overlayTitle {
    color: @text;
    padding-left: 4px;
}
QToolButton#overlayClose {
    background: transparent;
    color: @textMuted;
    border: 2px solid #454a55;
    border-radius: 17px;
    font-size: 13pt;
    font-weight: 700;
    padding: 0px;
}
QToolButton#overlayClose:hover {
    color: @text;
    border-color: @text;
    background: @raised;
}
QToolButton#overlayClose:pressed {
    background: @raisedHover;
}
QLabel#overlayEsc {
    color: @textMuted;
    font-size: 7pt;
    font-weight: 700;
}
#overlayPanel QMainWindow, #overlayPanel QDialog {
    background: transparent;
}
)QSS");

    const std::pair<const char*, QRgb> tokens[] = {
        { "@surfaceAlt", T::surfaceAlt }, { "@surface", T::surface },     { "@raisedHover", T::raisedHover },
        { "@raised", T::raised },         { "@border", T::border },       { "@textMuted", T::textMuted },
        { "@text", T::text },             { "@accentHover", T::accentHover }, { "@accent", T::accent },
        { "@onAccent", T::onAccent },     { "@danger", T::danger },       { "@bg", T::bg },
    };
    for (const auto& [name, rgb] : tokens) {
        qss.replace(QLatin1String(name), QColor(rgb).name());
    }
    return qss;
}
