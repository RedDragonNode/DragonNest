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

/* Restarts OBS after an install, but only when the user asked for it */
namespace ObsRestart {

/* Something is streaming, recording or sending, in OBS or in a plugin */
bool OutputActive();

/* Closes OBS the normal way; OBS may still ask the user, who can say no */
void Request();

/* On OBS_FRONTEND_EVENT_EXIT: if a restart was asked for, leaves a small
 * process behind that starts OBS again once this one is gone */
void OnExit();

} // namespace ObsRestart
