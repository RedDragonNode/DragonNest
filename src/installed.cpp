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

#include "installed.hpp"

#include <obs-module.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {

struct FileInfo {
	QString company;
	QString version;
};

#ifdef _WIN32
QString QueryString(const QByteArray &data, const wchar_t *lang, const wchar_t *key)
{
	wchar_t sub[128];
	swprintf(sub, 128, L"\\StringFileInfo\\%s\\%s", lang, key);
	void *value = nullptr;
	UINT len = 0;
	if (!VerQueryValueW(data.constData(), sub, &value, &len) || !value || len == 0)
		return {};
	return QString::fromWCharArray(static_cast<const wchar_t *>(value)).trimmed();
}

FileInfo ReadFileInfo(const char *binaryPath)
{
	FileInfo info;
	if (!binaryPath)
		return info;
	const std::wstring path = QString::fromUtf8(binaryPath).toStdWString();
	DWORD handle = 0;
	const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &handle);
	if (size == 0)
		return info;
	QByteArray data(size, 0);
	if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data()))
		return info;

	/* The plugin template writes the block 040904b0; try the first
	 * translation the file declares as well */
	wchar_t lang[16] = L"040904b0";
	struct Translation {
		WORD language;
		WORD codepage;
	} *tr = nullptr;
	UINT len = 0;
	if (VerQueryValueW(data.constData(), L"\\VarFileInfo\\Translation", (void **)&tr, &len) && tr &&
	    len >= sizeof(Translation))
		swprintf(lang, 16, L"%04x%04x", tr->language, tr->codepage);

	info.company = QueryString(data, lang, L"CompanyName");
	info.version = QueryString(data, lang, L"ProductVersion");
	if (info.version.isEmpty())
		info.version = QueryString(data, lang, L"FileVersion");
	if (info.company.isEmpty() && wcscmp(lang, L"040904b0") != 0) {
		info.company = QueryString(data, L"040904b0", L"CompanyName");
		if (info.version.isEmpty())
			info.version = QueryString(data, L"040904b0", L"ProductVersion");
	}
	return info;
}
#else
FileInfo ReadFileInfo(const char *)
{
	return {};
}
#endif

struct EnumData {
	QStringList known;
	QList<InstalledPlugin> found;
};

void EnumModule(void *param, obs_module_t *module)
{
	auto *data = static_cast<EnumData *>(param);
	const QString file = QString::fromUtf8(obs_get_module_file_name(module));
	const QString id = QFileInfo(file).completeBaseName().toLower();
	if (!id.startsWith(QStringLiteral("dragon")))
		return;

	const FileInfo info = ReadFileInfo(obs_get_module_binary_path(module));
	const bool ours = info.company.compare(QStringLiteral("RedDragonNode"), Qt::CaseInsensitive) == 0;
	if (!ours && !data->known.contains(id))
		return;

	InstalledPlugin p;
	p.id = id;
	p.name = QString::fromUtf8(obs_get_module_name(module));
	if (p.name.isEmpty())
		p.name = id;
	p.description = QString::fromUtf8(obs_get_module_description(module));
	/* A manifest.json (OBS 32+) wins over the DLL's version resource */
	p.version = QString::fromUtf8(obs_get_module_version(module));
	if (p.version.isEmpty())
		p.version = info.version;

	const QDir dataDir(QString::fromUtf8(obs_get_module_data_path(module)));
	for (const QString &name : IconNames())
		if (p.iconFile.isEmpty() && QFileInfo::exists(dataDir.filePath(name)))
			p.iconFile = dataDir.filePath(name);
	for (const QString &name : BannerNames())
		if (p.bannerFile.isEmpty() && QFileInfo::exists(dataDir.filePath(name)))
			p.bannerFile = dataDir.filePath(name);
	data->found.append(p);
}

} // namespace

QList<InstalledPlugin> FindInstalledPlugins(const QStringList &knownIds)
{
	EnumData data;
	for (const QString &id : knownIds)
		data.known.append(id.toLower());
	obs_enum_modules(EnumModule, &data);
	return data.found;
}

QString PortablePluginsDir()
{
	/* obs64.exe is in <OBS>/bin/64bit */
	const QString root = QDir::cleanPath(QCoreApplication::applicationDirPath() + QStringLiteral("/../.."));
	char *path = obs_module_config_path("");
	/* In portable mode this path can be relative to the working directory */
	const QString config = QDir::cleanPath(QFileInfo(QString::fromUtf8(path)).absoluteFilePath());
	bfree(path);
	const QString prefix = root.endsWith(QLatin1Char('/')) ? root : root + QLatin1Char('/');
	if (!config.startsWith(prefix, Qt::CaseInsensitive))
		return {};
	return prefix + QStringLiteral("plugins");
}

bool LoadedFromElsewhere(const QString &id, const QString &pluginsDir)
{
	obs_module_t *module = obs_get_module(id.toUtf8().constData());
	if (!module)
		return false;
	const QFileInfo dll(QString::fromUtf8(obs_get_module_binary_path(module)));
	const QString dir = QDir::cleanPath(QFileInfo(dll.absoluteFilePath()).path());
	return dir.compare(QDir::cleanPath(pluginsDir + QLatin1Char('/') + id), Qt::CaseInsensitive) != 0;
}
