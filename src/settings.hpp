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

#include <QJsonObject>
#include <QString>

/* DragonNest's own settings (plugin_config/dragonnest/settings.json).
 * Nothing of this ever leaves the computer. */
namespace Settings {

/* Owner and topic that make a repository a Dragon plugin. Both can be changed
 * in settings.json (keys "owner" and "topic") for testing; there is no UI. */
QString Owner();
QString Topic();

bool CheckOnStart();
void SetCheckOnStart(bool on);

/* May DragonNest download and install plugin ZIPs itself? Off until the user
 * allows it; only offered in a portable OBS. */
bool AutoInstall();
void SetAutoInstall(bool on);

/* Seconds since the epoch of the last finished check with GitHub, 0 = never */
qint64 LastCheck();
void SetLastCheck(qint64 secs);

/* What the user has already been told about, so the start notice shows a
 * finding only once: key = plugin id, value = version (updates) or "new" */
QJsonObject Notified();
void SetNotified(const QJsonObject &obj);

/* Directory for cached GitHub answers */
QString CacheDir();
/* Directory for a downloaded ZIP while it is being installed */
QString UpdateDir();

} // namespace Settings
