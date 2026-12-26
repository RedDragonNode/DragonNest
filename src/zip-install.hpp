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

#include <QString>

/* Puts a plugin's release ZIP into a portable OBS's plugins folder. Only used
 * when the user has allowed it. No OBS functions in here. */
namespace ZipInstall {

/* The ZIP must hold exactly one folder "<id>" with "<id>.dll" in it, as all
 * Dragon releases do. Its files replace those in <pluginsDir>/<id>; files the
 * ZIP does not have stay. Works while OBS has the old DLL loaded: Windows lets
 * a loaded DLL be renamed, so it is moved aside. If anything fails, the old
 * files are put back. workDir must be on the same drive as pluginsDir and is
 * emptied. Blocks; returns false and sets error on failure. */
bool Install(const QString &zipFile, const QString &id, const QString &pluginsDir, const QString &workDir,
	     QString *error);

/* Deletes the files moved aside by earlier installs that are not in use */
void RemoveOldFiles(const QString &pluginsDir);

} // namespace ZipInstall
