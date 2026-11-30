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

/* Compares version strings like "1.2.0", "v1.10" or "2.0.0-beta.1".
 * Returns <0, 0 or >0. Numbers are compared as numbers; a pre-release suffix
 * makes a version older than the same version without one. */
int CompareVersions(const QString &a, const QString &b);

/* "v1.2.0" -> "1.2.0" */
QString CleanVersion(const QString &v);
