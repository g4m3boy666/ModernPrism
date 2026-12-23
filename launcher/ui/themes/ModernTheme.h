// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#pragma once

#include "FusionTheme.h"

/**
 * A dark, rounded, card-based theme inspired by modern launchers
 * (Modrinth App / CurseForge App). It only changes how widgets look:
 * every widget, button and action of Prism keeps working the same way.
 */
class ModernTheme : public FusionTheme {
   public:
    ~ModernTheme() override = default;

    QString id() override;
    QString name() override;
    QString tooltip() override;
    bool hasStyleSheet() override;
    QString appStyleSheet() override;
    QPalette colorScheme() override;
    double fadeAmount() override;
    QColor fadeColor() override;
    LogColors logColorScheme() override;

    // Shared colour tokens, also used by the custom painted widgets (instance cards, group headers...)
    struct Tokens {
        static constexpr QRgb bg = 0xff16181c;        // window background
        static constexpr QRgb surface = 0xff1e2127;   // panels, lists, inputs
        static constexpr QRgb surfaceAlt = 0xff23262d;
        static constexpr QRgb raised = 0xff2a2e36;    // buttons, cards
        static constexpr QRgb raisedHover = 0xff333843;
        static constexpr QRgb border = 0xff30343c;
        static constexpr QRgb text = 0xffe6e8eb;
        static constexpr QRgb textMuted = 0xff9aa0a8;
        static constexpr QRgb accent = 0xff1bd96a;
        static constexpr QRgb accentHover = 0xff3be282;
        static constexpr QRgb onAccent = 0xff0b0d10;
        static constexpr QRgb danger = 0xffff496e;
        static constexpr QRgb warning = 0xffffa347;
    };
};
