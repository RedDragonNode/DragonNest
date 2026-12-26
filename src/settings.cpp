/*
DragonNest - shows all Dragon plugins of RedDragonNode in one place
Copyright (C) 2026 RedDragonNode

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "settings.hpp"

#include <obs-module.h>
#include <util/bmem.h>

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

namespace {

QString ConfigDir()
{
	char *path = obs_module_config_path("");
	QString dir = QString::fromUtf8(path);
	bfree(path);
	QDir().mkpath(dir);
	return dir;
}

QString SettingsFile()
{
	return QDir(ConfigDir()).filePath(QStringLiteral("settings.json"));
}

QJsonObject Load()
{
	QFile f(SettingsFile());
	if (!f.open(QIODevice::ReadOnly))
		return {};
	return QJsonDocument::fromJson(f.readAll()).object();
}

void Store(const QJsonObject &obj)
{
	QSaveFile f(SettingsFile());
	if (!f.open(QIODevice::WriteOnly))
		return;
	f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
	f.commit();
}

void Set(const char *key, const QJsonValue &value)
{
	QJsonObject obj = Load();
	obj.insert(QString::fromUtf8(key), value);
	Store(obj);
}

} // namespace

namespace Settings {

QString Owner()
{
	const QString owner = Load().value(QStringLiteral("owner")).toString().trimmed();
	return owner.isEmpty() ? QStringLiteral("RedDragonNode") : owner;
}

QString Topic()
{
	const QString topic = Load().value(QStringLiteral("topic")).toString().trimmed();
	return topic.isEmpty() ? QStringLiteral("dragon-plugin") : topic;
}

bool CheckOnStart()
{
	return Load().value(QStringLiteral("check_on_start")).toBool(true);
}

void SetCheckOnStart(bool on)
{
	Set("check_on_start", on);
}

bool AutoInstall()
{
	return Load().value(QStringLiteral("auto_install")).toBool(false);
}

void SetAutoInstall(bool on)
{
	Set("auto_install", on);
}

qint64 LastCheck()
{
	return (qint64)Load().value(QStringLiteral("last_check")).toDouble(0);
}

void SetLastCheck(qint64 secs)
{
	Set("last_check", (double)secs);
}

QJsonObject Notified()
{
	return Load().value(QStringLiteral("notified")).toObject();
}

void SetNotified(const QJsonObject &obj)
{
	Set("notified", obj);
}

QString CacheDir()
{
	const QString dir = QDir(ConfigDir()).filePath(QStringLiteral("cache"));
	QDir().mkpath(dir);
	return dir;
}

QString UpdateDir()
{
	/* Absolute: in a portable OBS the config path is relative */
	const QString dir = QDir::cleanPath(QDir(ConfigDir()).absoluteFilePath(QStringLiteral("update")));
	QDir().mkpath(dir);
	return dir;
}

} // namespace Settings
