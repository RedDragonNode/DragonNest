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

#include "obs-restart.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <plugin-support.h>

#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTimer>
#include <QWidget>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {

bool wanted = false;

QString Quoted(const QString &arg)
{
	return QLatin1Char('"') + QString(arg).replace(QLatin1Char('"'), QStringLiteral("\\\"")) + QLatin1Char('"');
}

} // namespace

namespace ObsRestart {

bool OutputActive()
{
	bool active = false;
	obs_enum_outputs(
		[](void *param, obs_output_t *output) {
			if (obs_output_active(output))
				*static_cast<bool *>(param) = true;
			return true;
		},
		&active);
	return active;
}

void Request()
{
	wanted = true;
	/* If the user says no to closing, a later normal exit must not restart */
	QTimer::singleShot(30000, qApp, []() { wanted = false; });
	auto *main = static_cast<QWidget *>(obs_frontend_get_main_window());
	QTimer::singleShot(0, main, [main]() { main->close(); });
}

void OnExit()
{
#ifdef _WIN32
	if (!wanted)
		return;
	wanted = false;

	/* The same command line, but never go live or record by itself */
	QStringList args;
	const QStringList all = QCoreApplication::arguments().mid(1);
	for (const QString &arg : all)
		if (!arg.startsWith(QStringLiteral("--start")) && arg != QStringLiteral("--safe-mode"))
			args.append(Quoted(arg));

	wchar_t system[MAX_PATH];
	const UINT n = GetSystemDirectoryW(system, MAX_PATH);
	if (n == 0 || n >= MAX_PATH)
		return;

	/* Paths go through the environment, so nothing in them can be code */
	QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
	env.insert(QStringLiteral("DRAGONNEST_PID"), QString::number(QCoreApplication::applicationPid()));
	env.insert(QStringLiteral("DRAGONNEST_EXE"), QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
	env.insert(QStringLiteral("DRAGONNEST_DIR"), QDir::toNativeSeparators(QCoreApplication::applicationDirPath()));
	env.insert(QStringLiteral("DRAGONNEST_ARGS"), args.join(QLatin1Char(' ')));

	QProcess helper;
	helper.setProgram(QString::fromWCharArray(system, (int)n) +
			  QStringLiteral("/WindowsPowerShell/v1.0/powershell.exe"));
	helper.setArguments({QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"),
			     QStringLiteral("-Command"),
			     QStringLiteral("$p = Get-Process -Id $env:DRAGONNEST_PID -ErrorAction SilentlyContinue;"
					    "if ($p -and -not $p.WaitForExit(60000)) { exit 1 };"
					    "$s = New-Object Diagnostics.ProcessStartInfo $env:DRAGONNEST_EXE;"
					    "$s.WorkingDirectory = $env:DRAGONNEST_DIR;"
					    "$s.Arguments = $env:DRAGONNEST_ARGS;"
					    "$s.UseShellExecute = $false;"
					    "[void][Diagnostics.Process]::Start($s)")});
	helper.setProcessEnvironment(env);
	helper.setWorkingDirectory(QCoreApplication::applicationDirPath());
	helper.setCreateProcessArgumentsModifier(
		[](QProcess::CreateProcessArguments *a) { a->flags |= CREATE_NO_WINDOW; });
	if (helper.startDetached())
		obs_log(LOG_INFO, "OBS will be started again after it has closed");
	else
		obs_log(LOG_WARNING, "restarting OBS failed: %s", helper.errorString().toUtf8().constData());
#endif
}

} // namespace ObsRestart
