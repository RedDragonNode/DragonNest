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

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

struct ReleaseAsset {
	QString name;
	QString url; /* browser_download_url */
	qint64 size = 0;
	QString sha256; /* hex, from GitHub's "digest"; empty if it has none */
};

struct ReleaseInfo {
	QString tag;
	QString name;
	QString body; /* release notes, Markdown */
	QString url;  /* the release page on github.com */
	QString date; /* ISO 8601 */
	bool prerelease = false;
	QList<ReleaseAsset> assets;
};

struct PluginEntry {
	QString id;   /* lower case: module name = repository name */
	QString name; /* display name */
	QString description;

	bool installed = false;
	QString installedVersion;

	bool onGitHub = false;
	QString repoName; /* as written on GitHub, e.g. "DragonCast" */
	QString repoUrl;
	QString defaultBranch;
	bool releasesKnown = false;
	QList<ReleaseInfo> releases; /* newest first */

	/* Icon and banner: a file of the installed plugin's data folder, or else
	 * the image from its repository (data/icon.svg ...), empty if none */
	QString iconFile;
	QString bannerFile;
	QByteArray iconData;
	QByteArray bannerData;

	/* Newest release that is not a pre-release */
	const ReleaseInfo *Latest() const;
	bool HasUpdate() const;
	bool IsNew() const { return onGitHub && !installed; }
};

/* The list of Dragon plugins: installed ones (read from OBS) merged with the
 * repositories found on GitHub. Main thread only. */
class Catalog : public QObject {
	Q_OBJECT

public:
	static Catalog *Instance();
	static void Destroy();

	const QList<PluginEntry> &Plugins() const { return plugins; }
	const PluginEntry *Find(const QString &id) const;

	/* Builds the list from the cache, without any request */
	void LoadCached();
	/* Asks GitHub: the repository list, then each Dragon repository's
	 * releases. Every answer goes through the ETag cache. */
	void Check();
	bool Checking() const { return checking; }

	/* Result of the last check */
	QString LastError() const { return lastError; }
	qint64 RateLimitReset() const { return rateReset; }

	/* Updates and new plugins, for the menu badge */
	int PendingCount() const;
	/* Findings not yet shown in the start notice; marks them as shown */
	QStringList TakeUnnotified();

	/* README of a plugin, Markdown. Cached text first, then (network) GitHub. */
	void FetchReadme(const QString &id, bool network);
	QString Readme(const QString &id) const { return readmes.value(id); }
	bool ReadmeKnown(const QString &id) const { return readmes.contains(id); }
	QString ReadmeBase(const QString &id) const;

signals:
	void Changed();
	void CheckFinished(bool ok);
	void ReadmeReady(const QString &id, bool ok);

private:
	explicit Catalog(QObject *parent = nullptr);
	void Run(bool network);
	void Merge(const QByteArray &reposJson, const QHash<QString, QByteArray> &releasesJson,
		   const QHash<QString, QByteArray> &icons, const QHash<QString, QByteArray> &banners);

	QList<PluginEntry> plugins;
	QHash<QString, QString> readmes;
	bool checking = false;
	QString lastError;
	qint64 rateReset = 0;
};
