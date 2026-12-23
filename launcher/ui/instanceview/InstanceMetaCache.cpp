// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Modern - a modern UI flavour of Prism Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "InstanceMetaCache.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QtConcurrent>

#include "BaseInstance.h"

namespace {

constexpr QSize kCoverSize(560, 315);  // enough for cards and the detail panel at 2x

InstanceMeta loadMeta(const QString& instanceRoot, const QString& gameRoot)
{
    InstanceMeta meta;
    meta.loaded = true;

    // BEGIN: components (mmc-pack.json)
    QFile pack(QDir(instanceRoot).filePath("mmc-pack.json"));
    if (pack.open(QIODevice::ReadOnly)) {
        const auto components = QJsonDocument::fromJson(pack.readAll()).object().value("components").toArray();
        for (const auto& value : components) {
            const auto component = value.toObject();
            if (component.value("disabled").toBool())
                continue;
            const QString uid = component.value("uid").toString();
            QString version = component.value("version").toString();
            if (version.isEmpty())
                version = component.value("cachedVersion").toString();
            if (uid == QLatin1String("net.minecraft")) {
                meta.mcVersion = version;
                continue;
            }
            if (meta.loader.isValid())
                continue;
            for (const auto loader : ModLoaderType::all()) {
                const auto id = loader.componentId();
                if (id.has_value() && id.value() == uid) {
                    meta.loader = loader;
                    meta.loaderVersion = version;
                    break;
                }
            }
        }
    }
    // END: components

    // BEGIN: mods
    QDir mods(QDir(gameRoot).filePath("mods"));
    if (mods.exists()) {
        meta.modCount = int(mods.entryList({ "*.jar", "*.zip", "*.litemod" }, QDir::Files).size());
    }
    // END: mods

    // BEGIN: cover = latest screenshot
    QDir shots(QDir(gameRoot).filePath("screenshots"));
    if (shots.exists()) {
        const auto files = shots.entryInfoList({ "*.png", "*.jpg", "*.jpeg" }, QDir::Files, QDir::Time);
        for (const auto& file : files) {
            QImageReader reader(file.absoluteFilePath());
            const QSize size = reader.size();
            if (!size.isValid())
                continue;
            // decode at reduced size directly when the format supports it
            reader.setScaledSize(size.scaled(kCoverSize, Qt::KeepAspectRatioByExpanding));
            QImage img = reader.read();
            if (img.isNull())
                continue;
            meta.cover = img.convertToFormat(QImage::Format_RGB32);
            break;
        }
    }
    // END: cover
    return meta;
}

}  // namespace

QString InstanceMeta::loaderName() const
{
    return loader.isValid() ? loader.displayName() : QStringLiteral("Vanilla");
}

QColor InstanceMeta::loaderColor() const
{
    if (!loader.isValid())
        return QColor(0x1b, 0xd9, 0x6a);
    switch (loader.value()) {
        case ModLoaderTypeValue::NeoForge:
            return QColor(0xf4, 0x8a, 0x3c);
        case ModLoaderTypeValue::Forge:
            return QColor(0x6e, 0x9b, 0xf5);
        case ModLoaderTypeValue::Fabric:
        case ModLoaderTypeValue::LegacyFabric:
        case ModLoaderTypeValue::Babric:
        case ModLoaderTypeValue::BTABabric:
            return QColor(0xdb, 0xb6, 0x9b);
        case ModLoaderTypeValue::Quilt:
            return QColor(0xc7, 0x96, 0xf9);
        default:
            return QColor(0x9a, 0xa0, 0xa8);
    }
}

const QPixmap& InstanceMeta::coverPix() const
{
    if (coverPixmap.isNull() && !cover.isNull())
        coverPixmap = QPixmap::fromImage(cover);
    return coverPixmap;
}

InstanceMetaCache* InstanceMetaCache::instance()
{
    static QPointer<InstanceMetaCache> s_instance;
    if (!s_instance)
        s_instance = new InstanceMetaCache(QCoreApplication::instance());
    return s_instance;
}

InstanceMetaCache::InstanceMetaCache(QObject* parent) : QObject(parent) {}

const InstanceMeta& InstanceMetaCache::get(BaseInstance* inst)
{
    static const InstanceMeta empty;
    if (!inst)
        return empty;
    const QString id = inst->id();
    auto it = m_cache.find(id);
    if (it != m_cache.end())
        return *it;
    load(inst);
    return empty;
}

const InstanceMeta* InstanceMetaCache::peek(const QString& id) const
{
    auto it = m_cache.constFind(id);
    return it == m_cache.constEnd() ? nullptr : &*it;
}

void InstanceMetaCache::refresh(BaseInstance* inst)
{
    if (!inst)
        return;
    load(inst);
}

void InstanceMetaCache::load(BaseInstance* inst)
{
    const QString id = inst->id();
    if (m_pending.contains(id))
        return;
    m_pending.insert(id);
    // paths are read on the GUI thread; only file I/O happens on the worker
    const QString instanceRoot = inst->instanceRoot();
    const QString gameRoot = inst->gameRoot();
    QtConcurrent::run(loadMeta, instanceRoot, gameRoot).then(this, [this, id](InstanceMeta meta) {
        m_pending.remove(id);
        m_cache.insert(id, std::move(meta));
        emit metaUpdated(id);
    });
}
