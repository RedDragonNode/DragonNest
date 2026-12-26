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

#include "zip-install.hpp"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QList>
#include <QPair>
#include <QProcess>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {

const QString OldMark = QStringLiteral(".dragonnest-old");

/* Windows 10 and 11 bring tar.exe, which also unpacks ZIP files. Always the
 * one from the system folder, never one found through PATH. */
QString TarProgram()
{
#ifdef _WIN32
	wchar_t dir[MAX_PATH];
	const UINT n = GetSystemDirectoryW(dir, MAX_PATH);
	if (n == 0 || n >= MAX_PATH)
		return {};
	return QString::fromWCharArray(dir, (int)n) + QStringLiteral("/tar.exe");
#else
	return {};
#endif
}

/* A free name next to the file: an older copy can still be loaded */
QString AsideName(const QString &file)
{
	for (int i = 1;; i++) {
		const QString name = file + OldMark + QString::number(i);
		if (!QFile::exists(name))
			return name;
	}
}

} // namespace

namespace ZipInstall {

bool Install(const QString &zipFile, const QString &id, const QString &pluginsDir, const QString &workDir,
	     QString *error)
{
	auto fail = [&](const QString &why) {
		*error = why;
		QDir(workDir).removeRecursively();
		return false;
	};

	QDir(workDir).removeRecursively();
	if (!QDir().mkpath(workDir))
		return fail(QStringLiteral("cannot create ") + workDir);

	/* Unpack into the work folder; tar refuses ".." and absolute paths */
	QProcess tar;
	tar.setWorkingDirectory(workDir);
	tar.start(TarProgram(), {QStringLiteral("-xf"), QStringLiteral("-")}, QIODevice::ReadWrite);
	QFile zip(zipFile);
	if (!zip.open(QIODevice::ReadOnly) || !tar.waitForStarted(10000)) {
		tar.kill();
		tar.waitForFinished(5000);
		return fail(QStringLiteral("cannot start tar.exe"));
	}
	tar.write(zip.readAll());
	tar.closeWriteChannel();
	if (!tar.waitForFinished(60000) || tar.exitStatus() != QProcess::NormalExit || tar.exitCode() != 0) {
		const QString text = QString::fromLocal8Bit(tar.readAllStandardError()).trimmed();
		tar.kill();
		tar.waitForFinished(5000);
		return fail(QStringLiteral("unpacking failed: ") + text);
	}

	const QDir work(QDir(workDir).absolutePath());
	const QStringList top = work.entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
	if (top.size() != 1 || top.first().compare(id, Qt::CaseInsensitive) != 0)
		return fail(QStringLiteral("unexpected content in the ZIP"));
	const QDir source(work.filePath(top.first()));
	if (!QFileInfo(source.filePath(id + QStringLiteral(".dll"))).isFile())
		return fail(QStringLiteral("no %1.dll in the ZIP").arg(id));

	QStringList files;
	QDirIterator it(source.path(), QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
			QDirIterator::Subdirectories);
	while (it.hasNext()) {
		it.next();
		const QFileInfo info = it.fileInfo();
		if (info.isSymLink() || info.isJunction())
			return fail(QStringLiteral("link in the ZIP"));
		if (info.isFile())
			files.append(source.relativeFilePath(info.filePath()));
	}

	/* Swap file by file and remember every step for the way back */
	const QDir target(QDir(pluginsDir).filePath(id));
	QList<QPair<QString, QString>> aside; /* original name, name aside */
	QStringList placed;
	QString why;
	for (const QString &file : files) {
		const QString to = target.filePath(file);
		if (!QDir().mkpath(QFileInfo(to).path())) {
			why = QStringLiteral("cannot create the folder of ") + to;
			break;
		}
		if (QFile::exists(to)) {
			const QString old = AsideName(to);
			if (!QFile::rename(to, old)) {
				why = QStringLiteral("cannot replace ") + to;
				break;
			}
			aside.append({to, old});
		}
		if (!QFile::rename(source.filePath(file), to)) {
			why = QStringLiteral("cannot write ") + to;
			break;
		}
		placed.append(to);
	}
	if (!why.isEmpty()) {
		for (const QString &file : placed)
			QFile::remove(file);
		for (const auto &pair : aside)
			QFile::rename(pair.second, pair.first);
		return fail(why);
	}

	/* The loaded DLL cannot be deleted yet; RemoveOldFiles gets it later */
	for (const auto &pair : aside)
		QFile::remove(pair.second);
	QDir(workDir).removeRecursively();
	return true;
}

void RemoveOldFiles(const QString &pluginsDir)
{
	const QDir dir(pluginsDir);
	for (const QString &plugin : dir.entryList({QStringLiteral("dragon*")}, QDir::Dirs | QDir::NoDotAndDotDot)) {
		QDirIterator it(dir.filePath(plugin), {QStringLiteral("*") + OldMark + QStringLiteral("*")},
				QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
		while (it.hasNext())
			QFile::remove(it.next());
	}
}

} // namespace ZipInstall
