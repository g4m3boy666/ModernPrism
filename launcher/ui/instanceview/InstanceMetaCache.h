// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#pragma once

#include <QColor>
#include <QHash>
#include <QImage>
#include <QObject>
#include <QPixmap>
#include <QSet>
#include <QString>

#include "minecraft/ModLoaderType.h"

class BaseInstance;

/// What the modern UI shows about an instance, besides what Prism already knows.
struct InstanceMeta {
    bool loaded = false;
    QString mcVersion;           ///< "1.21.1", empty if unknown
    ModLoaderType loader;        ///< invalid = vanilla
    QString loaderVersion;
    int modCount = -1;           ///< enabled mod files, -1 if unknown
    QImage cover;                ///< latest screenshot, downscaled; null if none
    mutable QPixmap coverPixmap;  ///< GUI-thread pixmap made from `cover` on first use

    QString loaderName() const;  ///< "NeoForge", "Fabric"... or "Vanilla"
    QColor loaderColor() const;  ///< brand-ish colour of the loader
    const QPixmap& coverPix() const;
};

/**
 * Loads instance metadata (version, loader, latest screenshot, mod count) on worker threads,
 * so painting never touches the disk. Purely additive: Prism's own data is untouched.
 */
class InstanceMetaCache : public QObject {
    Q_OBJECT
   public:
    static InstanceMetaCache* instance();

    /// Cached metadata; schedules a background load if needed and returns an unloaded entry meanwhile.
    const InstanceMeta& get(BaseInstance* inst);
    /// Cached metadata without scheduling anything.
    const InstanceMeta* peek(const QString& id) const;
    /// Forget and reload (e.g. after the game ran and took new screenshots).
    void refresh(BaseInstance* inst);

   signals:
    void metaUpdated(const QString& id);

   private:
    explicit InstanceMetaCache(QObject* parent = nullptr);
    void load(BaseInstance* inst);

    QHash<QString, InstanceMeta> m_cache;
    QSet<QString> m_pending;
};
