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

#include "catalog.hpp"

#include "http-cache.hpp"
#include "installed.hpp"
#include "settings.hpp"
#include "version.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QSet>
#include <QUrl>

#include <algorithm>

namespace {

Catalog *instance = nullptr;

const QString Api = QStringLiteral("https://api.github.com");

struct Repo {
	QString name;
	QString url;
	QString description;
	QString branch;
};

QString Enc(const QString &s)
{
	return QString::fromLatin1(QUrl::toPercentEncoding(s));
}

/* The Dragon plugin repositories in a /users/{owner}/repos answer */
QList<Repo> ParseRepos(const QByteArray &json, const QString &topic)
{
	QList<Repo> repos;
	const QJsonArray arr = QJsonDocument::fromJson(json).array();
	for (const QJsonValue &v : arr) {
		const QJsonObject o = v.toObject();
		if (o.value(QStringLiteral("archived")).toBool() || o.value(QStringLiteral("private")).toBool())
			continue;
		bool tagged = false;
		for (const QJsonValue &t : o.value(QStringLiteral("topics")).toArray())
			if (t.toString().compare(topic, Qt::CaseInsensitive) == 0)
				tagged = true;
		if (!tagged)
			continue;
		Repo r;
		r.name = o.value(QStringLiteral("name")).toString();
		r.url = o.value(QStringLiteral("html_url")).toString();
		r.description = o.value(QStringLiteral("description")).toString();
		r.branch = o.value(QStringLiteral("default_branch")).toString();
		if (!r.name.isEmpty())
			repos.append(r);
	}
	return repos;
}

QList<ReleaseInfo> ParseReleases(const QByteArray &json)
{
	QList<ReleaseInfo> list;
	const QJsonArray arr = QJsonDocument::fromJson(json).array();
	for (const QJsonValue &v : arr) {
		const QJsonObject o = v.toObject();
		if (o.value(QStringLiteral("draft")).toBool())
			continue;
		ReleaseInfo r;
		r.tag = o.value(QStringLiteral("tag_name")).toString();
		r.name = o.value(QStringLiteral("name")).toString();
		r.body = o.value(QStringLiteral("body")).toString();
		r.url = o.value(QStringLiteral("html_url")).toString();
		r.date = o.value(QStringLiteral("published_at")).toString();
		r.prerelease = o.value(QStringLiteral("prerelease")).toBool();
		for (const QJsonValue &a : o.value(QStringLiteral("assets")).toArray()) {
			const QJsonObject ao = a.toObject();
			ReleaseAsset asset;
			asset.name = ao.value(QStringLiteral("name")).toString();
			asset.url = ao.value(QStringLiteral("browser_download_url")).toString();
			asset.size = (qint64)ao.value(QStringLiteral("size")).toDouble();
			const QString digest = ao.value(QStringLiteral("digest")).toString();
			if (digest.startsWith(QStringLiteral("sha256:")))
				asset.sha256 = digest.mid(7).toLower();
			r.assets.append(asset);
		}
		list.append(r);
	}
	std::stable_sort(list.begin(), list.end(),
			 [](const ReleaseInfo &a, const ReleaseInfo &b) { return a.date > b.date; });
	return list;
}

} // namespace

const ReleaseInfo *PluginEntry::Latest() const
{
	for (const ReleaseInfo &r : releases)
		if (!r.prerelease)
			return &r;
	return nullptr;
}

bool PluginEntry::HasUpdate() const
{
	const ReleaseInfo *latest = Latest();
	if (!installed || !latest || installedVersion.isEmpty())
		return false;
	return CompareVersions(latest->tag, installedVersion) > 0;
}

Catalog::Catalog(QObject *parent) : QObject(parent) {}

Catalog *Catalog::Instance()
{
	if (!instance)
		instance = new Catalog();
	return instance;
}

void Catalog::Destroy()
{
	delete instance;
	instance = nullptr;
}

const PluginEntry *Catalog::Find(const QString &id) const
{
	for (const PluginEntry &p : plugins)
		if (p.id == id)
			return &p;
	return nullptr;
}

void Catalog::LoadCached()
{
	Run(false);
}

void Catalog::Check()
{
	if (checking)
		return;
	checking = true;
	emit Changed();
	Run(true);
}

void Catalog::Run(bool network)
{
	const QString owner = Settings::Owner();
	const QString topic = Settings::Topic();
	QPointer<Catalog> self(this);

	/* Installed plugins bring their own icon and banner: no need to ask */
	QSet<QString> localIcon, localBanner;
	for (const InstalledPlugin &ip : FindInstalledPlugins({})) {
		if (!ip.iconFile.isEmpty())
			localIcon.insert(ip.id);
		if (!ip.bannerFile.isEmpty())
			localBanner.insert(ip.id);
	}

	Http::Post([self, owner, topic, network, localIcon, localBanner]() {
		const QString reposUrl =
			Api + QStringLiteral("/users/%1/repos?per_page=100&type=owner").arg(Enc(owner));
		const Http::Result repos = Http::Get(reposUrl, network);

		QString error;
		bool rateLimited = repos.rateLimited;
		qint64 reset = repos.rateReset;
		if (network && !repos.fromNetwork)
			error = repos.error.isEmpty() ? QStringLiteral("?") : repos.error;

		QHash<QString, QByteArray> releases, icons, banners;
		if (repos.ok) {
			for (const Repo &r : ParseRepos(repos.body, topic)) {
				const QString url = Api + QStringLiteral("/repos/%1/%2/releases?per_page=20")
								  .arg(Enc(owner), Enc(r.name));
				/* After the limit is hit, use the cache for the rest */
				const Http::Result rel = Http::Get(url, network && !rateLimited);
				if (rel.rateLimited) {
					rateLimited = true;
					reset = rel.rateReset;
				}
				if (network && !rel.fromNetwork && error.isEmpty() && !rateLimited)
					error = rel.error;
				if (rel.ok)
					releases.insert(r.name.toLower(), rel.body);

				/* Icon and banner from the repository: raw.githubusercontent.com,
				 * the same host as the READMEs, not counted by the API limit */
				const QString id = r.name.toLower();
				const QString branch = r.branch.isEmpty() ? QStringLiteral("HEAD") : r.branch;
				auto fetchImage = [&](const QStringList &names, QHash<QString, QByteArray> &out) {
					for (const QString &name : names) {
						const QString url =
							QStringLiteral(
								"https://raw.githubusercontent.com/%1/%2/%3/data/%4")
								.arg(Enc(owner), Enc(r.name), Enc(branch), name);
						const Http::Result img = Http::Get(url, network);
						if (img.ok && !img.body.isEmpty()) {
							out.insert(id, img.body);
							return;
						}
					}
				};
				if (!localIcon.contains(id))
					fetchImage(IconNames(), icons);
				if (!localBanner.contains(id))
					fetchImage(BannerNames(), banners);
			}
		}
		const QByteArray reposBody = repos.ok ? repos.body : QByteArray();

		QMetaObject::invokeMethod(
			qApp,
			[self, network, reposBody, releases, icons, banners, error, rateLimited, reset]() {
				if (!self)
					return;
				self->Merge(reposBody, releases, icons, banners);
				if (network) {
					self->checking = false;
					self->lastError = rateLimited ? QString() : error;
					self->rateReset = rateLimited ? reset : 0;
					if (error.isEmpty() && !rateLimited)
						Settings::SetLastCheck(QDateTime::currentSecsSinceEpoch());
					emit self->Changed();
					emit self->CheckFinished(error.isEmpty() && !rateLimited);
				} else {
					emit self->Changed();
				}
			},
			Qt::QueuedConnection);
	});
}

void Catalog::Merge(const QByteArray &reposJson, const QHash<QString, QByteArray> &releasesJson,
		    const QHash<QString, QByteArray> &icons, const QHash<QString, QByteArray> &banners)
{
	const QList<Repo> repos = ParseRepos(reposJson, Settings::Topic());
	QStringList ids;
	for (const Repo &r : repos)
		ids.append(r.name.toLower());

	QList<PluginEntry> list;
	for (const InstalledPlugin &ip : FindInstalledPlugins(ids)) {
		PluginEntry e;
		e.id = ip.id;
		e.name = ip.name;
		e.description = ip.description;
		e.installed = true;
		e.installedVersion = CleanVersion(ip.version);
		e.iconFile = ip.iconFile;
		e.bannerFile = ip.bannerFile;
		list.append(e);
	}
	for (const Repo &r : repos) {
		const QString id = r.name.toLower();
		auto it = std::find_if(list.begin(), list.end(), [&](const PluginEntry &e) { return e.id == id; });
		if (it == list.end()) {
			PluginEntry e;
			e.id = id;
			e.name = r.name;
			list.append(e);
			it = list.end() - 1;
		}
		/* A module without a display name only has its file name, all lower
		 * case: the repository's spelling looks better */
		if (it->name == id)
			it->name = r.name;
		it->onGitHub = true;
		it->repoName = r.name;
		it->repoUrl = r.url;
		it->defaultBranch = r.branch;
		if (it->description.isEmpty())
			it->description = r.description;
		if (it->iconFile.isEmpty())
			it->iconData = icons.value(id);
		if (it->bannerFile.isEmpty())
			it->bannerData = banners.value(id);
		if (releasesJson.contains(id)) {
			it->releasesKnown = true;
			it->releases = ParseReleases(releasesJson.value(id));
		}
	}
	std::sort(list.begin(), list.end(), [](const PluginEntry &a, const PluginEntry &b) {
		return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
	});
	plugins = list;
}

int Catalog::PendingCount() const
{
	int n = 0;
	for (const PluginEntry &p : plugins)
		if (p.HasUpdate() || p.IsNew())
			n++;
	return n;
}

QStringList Catalog::TakeUnnotified()
{
	QJsonObject notified = Settings::Notified();
	QStringList findings;
	for (const PluginEntry &p : plugins) {
		if (p.HasUpdate()) {
			const QString v = CleanVersion(p.Latest()->tag);
			if (notified.value(p.id).toString() != v) {
				findings.append(p.id);
				notified.insert(p.id, v);
			}
		} else if (p.IsNew() && !notified.contains(p.id)) {
			findings.append(p.id);
			notified.insert(p.id, QStringLiteral("new"));
		}
	}
	if (!findings.isEmpty())
		Settings::SetNotified(notified);
	return findings;
}

QString Catalog::ReadmeBase(const QString &id) const
{
	const PluginEntry *p = Find(id);
	if (!p || !p->onGitHub)
		return {};
	const QString branch = p->defaultBranch.isEmpty() ? QStringLiteral("HEAD") : p->defaultBranch;
	return p->repoUrl + QStringLiteral("/blob/") + branch + QStringLiteral("/");
}

void Catalog::FetchReadme(const QString &id, bool network)
{
	const PluginEntry *p = Find(id);
	if (!p || !p->onGitHub)
		return;
	const QString owner = Settings::Owner();
	const QString repo = p->repoName;
	const QString branch = p->defaultBranch.isEmpty() ? QStringLiteral("HEAD") : p->defaultBranch;
	QPointer<Catalog> self(this);

	Http::Post([self, id, owner, repo, branch, network]() {
		/* raw.githubusercontent.com does not count against the API limit */
		const QString raw = QStringLiteral("https://raw.githubusercontent.com/%1/%2/%3/README.md")
					    .arg(Enc(owner), Enc(repo), Enc(branch));
		Http::Result r = Http::Get(raw, network);
		QString text;
		bool ok = r.ok;
		if (ok) {
			text = QString::fromUtf8(r.body);
		} else {
			/* Other file name (readme.md, README.rst ...): ask the API */
			const QString api = Api + QStringLiteral("/repos/%1/%2/readme").arg(Enc(owner), Enc(repo));
			const Http::Result a = Http::Get(api, network);
			ok = a.ok;
			if (ok) {
				const QJsonObject o = QJsonDocument::fromJson(a.body).object();
				text = QString::fromUtf8(QByteArray::fromBase64(
					o.value(QStringLiteral("content")).toString().toLatin1()));
			}
		}
		QMetaObject::invokeMethod(
			qApp,
			[self, id, text, ok]() {
				if (!self)
					return;
				if (ok)
					self->readmes.insert(id, text);
				emit self->ReadmeReady(id, ok);
			},
			Qt::QueuedConnection);
	});
}
