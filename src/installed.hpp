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

#pragma once

#include <QList>
#include <QString>
#include <QStringList>

struct InstalledPlugin {
	QString id;          /* module name, e.g. "dragoncast" (lower case) */
	QString name;        /* display name, e.g. "DragonCast" */
	QString description; /* the module's own description */
	QString version;     /* "1.0.0", empty if unknown */
	QString iconFile;    /* data/icon.svg or data/icon.png, empty if none */
	QString bannerFile;  /* data/banner.png or data/banner.svg, empty if none */
};

/* File names a Dragon plugin uses for its icon and banner, in its data
 * folder and in its repository's data folder, in order of preference */
inline const QStringList &IconNames()
{
	static const QStringList names = {QStringLiteral("icon.svg"), QStringLiteral("icon.png")};
	return names;
}
inline const QStringList &BannerNames()
{
	static const QStringList names = {QStringLiteral("banner.png"), QStringLiteral("banner.svg")};
	return names;
}

/* The Dragon plugins loaded in this OBS. A module counts when its name starts
 * with "dragon" and either its DLL says RedDragonNode in the version resource
 * or its name is one of knownIds (repositories found on GitHub).
 * Only reads what OBS and the DLL files already have; main thread only. */
QList<InstalledPlugin> FindInstalledPlugins(const QStringList &knownIds);

/* The plugins folder of a portable OBS ("D:/OBS/plugins"), empty when this OBS
 * is a normal install. A portable OBS keeps its settings in its own folder,
 * whether portable_mode.txt or --portable made it portable. */
QString PortablePluginsDir();

/* True when OBS loaded this plugin from somewhere else than <pluginsDir>/<id>,
 * for example from the old obs-plugins folder */
bool LoadedFromElsewhere(const QString &id, const QString &pluginsDir);
