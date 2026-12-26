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
#include "http-cache.hpp"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#include <curl/curl.h>

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QUrl>

#include <obs-module.h>
#include <plugin-support.h>

namespace {

std::mutex mutex;
std::condition_variable wake;
std::deque<std::function<void()>> queue;
std::thread worker;
std::atomic<bool> stopping{false};
bool running = false;
QString cacheDir;

bool Allowed(const QUrl &url)
{
	if (url.scheme() != QStringLiteral("https"))
		return false;
	const QString host = url.host().toLower();
	return host == QStringLiteral("api.github.com") || host == QStringLiteral("raw.githubusercontent.com");
}

/* Release files: github.com redirects to one of its two file hosts */
bool AllowedDownload(const QUrl &url)
{
	const QString host = url.host().toLower();
	return url.scheme() == QStringLiteral("https") &&
	       (host == QStringLiteral("github.com") ||
		host == QStringLiteral("release-assets.githubusercontent.com") ||
		host == QStringLiteral("objects.githubusercontent.com"));
}

QString CacheBase(const QString &url)
{
	const QByteArray hash = QCryptographicHash::hash(url.toUtf8(), QCryptographicHash::Sha1).toHex();
	return QDir(cacheDir).filePath(QString::fromLatin1(hash));
}

QByteArray ReadFile(const QString &path)
{
	QFile f(path);
	if (!f.open(QIODevice::ReadOnly))
		return {};
	return f.readAll();
}

void WriteFile(const QString &path, const QByteArray &data)
{
	QSaveFile f(path);
	if (!f.open(QIODevice::WriteOnly))
		return;
	f.write(data);
	f.commit();
}

struct FileBody {
	QByteArray data;
	qint64 max = 0;
};

size_t OnFileBody(char *ptr, size_t size, size_t nmemb, void *userdata)
{
	auto *body = static_cast<FileBody *>(userdata);
	const size_t n = size * nmemb;
	if (body->data.size() + (qint64)n > body->max)
		return 0;
	body->data.append(ptr, (qsizetype)n);
	return n;
}

struct Headers {
	QByteArray etag;
	long remaining = -1;
	qint64 reset = 0;
};

size_t OnBody(char *ptr, size_t size, size_t nmemb, void *userdata)
{
	auto *body = static_cast<QByteArray *>(userdata);
	const size_t n = size * nmemb;
	/* No GitHub answer we read is near this; stop runaway downloads */
	if (body->size() + (qsizetype)n > 8 * 1024 * 1024)
		return 0;
	body->append(ptr, (qsizetype)n);
	return n;
}

size_t OnHeader(char *buffer, size_t size, size_t nitems, void *userdata)
{
	auto *h = static_cast<Headers *>(userdata);
	const size_t n = size * nitems;
	const QByteArray line = QByteArray(buffer, (qsizetype)n).trimmed();
	const int colon = line.indexOf(':');
	if (colon > 0) {
		const QByteArray name = line.left(colon).trimmed().toLower();
		const QByteArray value = line.mid(colon + 1).trimmed();
		if (name == "etag")
			h->etag = value;
		else if (name == "x-ratelimit-remaining")
			h->remaining = value.toLong();
		else if (name == "x-ratelimit-reset")
			h->reset = value.toLongLong();
	}
	return n;
}

int OnProgress(void *, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
{
	return stopping ? 1 : 0;
}

/* The same for every request: HTTPS only, no redirects, no identifier */
void SetCommonOptions(CURL *curl)
{
	curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
	curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "https");
	curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
	curl_easy_setopt(curl, CURLOPT_USERAGENT, "DragonNest");
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
	curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
	curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
	curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, OnProgress);
#ifdef CURLSSLOPT_NATIVE_CA
	curl_easy_setopt(curl, CURLOPT_SSL_OPTIONS, (long)CURLSSLOPT_NATIVE_CA);
#endif
}

void Run()
{
	for (;;) {
		std::function<void()> fn;
		{
			std::unique_lock<std::mutex> lock(mutex);
			wake.wait(lock, [] { return stopping || !queue.empty(); });
			if (stopping)
				return;
			fn = std::move(queue.front());
			queue.pop_front();
		}
		fn();
	}
}

} // namespace

namespace Http {

void Start(const QString &dir)
{
	std::lock_guard<std::mutex> lock(mutex);
	if (running)
		return;
	cacheDir = dir;
	curl_global_init(CURL_GLOBAL_DEFAULT);
	stopping = false;
	worker = std::thread(Run);
	running = true;
}

void Stop()
{
	{
		std::lock_guard<std::mutex> lock(mutex);
		if (!running)
			return;
		stopping = true;
		queue.clear();
	}
	wake.notify_all();
	if (worker.joinable())
		worker.join();
	curl_global_cleanup();
	running = false;
}

void Post(std::function<void()> fn)
{
	{
		std::lock_guard<std::mutex> lock(mutex);
		if (!running || stopping)
			return;
		queue.push_back(std::move(fn));
	}
	wake.notify_one();
}

Result Get(const QString &url, bool network)
{
	Result r;
	const QString base = CacheBase(url);
	const QByteArray cachedBody = ReadFile(base + QStringLiteral(".body"));
	const QByteArray cachedEtag = ReadFile(base + QStringLiteral(".etag")).trimmed();
	const bool haveCache = QFile::exists(base + QStringLiteral(".body"));

	auto useCache = [&]() {
		if (haveCache) {
			r.ok = true;
			r.body = cachedBody;
		}
	};

	const QUrl qurl(url);
	if (!Allowed(qurl)) {
		r.error = QStringLiteral("blocked URL");
		obs_log(LOG_WARNING, "refusing request to %s", qurl.host().toUtf8().constData());
		return r;
	}
	if (!network || stopping) {
		useCache();
		return r;
	}

	CURL *curl = curl_easy_init();
	if (!curl) {
		r.error = QStringLiteral("curl");
		useCache();
		return r;
	}

	QByteArray body;
	Headers headers;
	struct curl_slist *list = nullptr;
	const bool api = qurl.host().toLower() == QStringLiteral("api.github.com");
	if (api) {
		list = curl_slist_append(list, "Accept: application/vnd.github+json");
		list = curl_slist_append(list, "X-GitHub-Api-Version: 2022-11-28");
	}
	if (haveCache && !cachedEtag.isEmpty())
		list = curl_slist_append(list, ("If-None-Match: " + cachedEtag).constData());

	const QByteArray urlUtf8 = qurl.toString(QUrl::FullyEncoded).toUtf8();
	curl_easy_setopt(curl, CURLOPT_URL, urlUtf8.constData());
	SetCommonOptions(curl);
	curl_easy_setopt(curl, CURLOPT_HTTPHEADER, list);
	curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, OnBody);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
	curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, OnHeader);
	curl_easy_setopt(curl, CURLOPT_HEADERDATA, &headers);

	const CURLcode code = curl_easy_perform(curl);
	long status = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
	curl_slist_free_all(list);
	curl_easy_cleanup(curl);

	r.status = status;
	if (code != CURLE_OK) {
		r.error = QString::fromUtf8(curl_easy_strerror(code));
		obs_log(LOG_INFO, "GET %s failed: %s", urlUtf8.constData(), curl_easy_strerror(code));
		useCache();
		return r;
	}

	if (status == 200) {
		r.ok = true;
		r.fromNetwork = true;
		r.body = body;
		WriteFile(base + QStringLiteral(".body"), body);
		WriteFile(base + QStringLiteral(".etag"), headers.etag);
		return r;
	}
	if (status == 304 && haveCache) {
		r.ok = true;
		r.fromNetwork = true;
		r.body = cachedBody;
		return r;
	}

	if ((status == 403 || status == 429) && headers.remaining == 0) {
		r.rateLimited = true;
		r.rateReset = headers.reset;
	}
	r.error = QStringLiteral("HTTP %1").arg(status);
	obs_log(LOG_INFO, "GET %s: HTTP %ld", urlUtf8.constData(), status);
	if (status == 404) {
		/* Gone on GitHub: forget the cached copy */
		QFile::remove(base + QStringLiteral(".body"));
		QFile::remove(base + QStringLiteral(".etag"));
		return r;
	}
	useCache();
	return r;
}

Result Download(const QString &url, qint64 maxBytes)
{
	Result r;
	QByteArray next = QUrl(url).toString(QUrl::FullyEncoded).toUtf8();
	for (int hop = 0; hop < 4; hop++) {
		const QUrl qurl = QUrl::fromEncoded(next);
		if (!AllowedDownload(qurl)) {
			r.error = QStringLiteral("blocked URL");
			obs_log(LOG_WARNING, "refusing download from %s", qurl.host().toUtf8().constData());
			return r;
		}
		CURL *curl = stopping ? nullptr : curl_easy_init();
		if (!curl) {
			r.error = QStringLiteral("curl");
			return r;
		}
		FileBody body;
		body.max = maxBytes;
		SetCommonOptions(curl);
		curl_easy_setopt(curl, CURLOPT_URL, next.constData());
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, OnFileBody);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
		/* No fixed limit for slow lines, but give up when nothing comes */
		curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 100L);
		curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);

		const CURLcode code = curl_easy_perform(curl);
		long status = 0;
		char *redirect = nullptr;
		curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
		curl_easy_getinfo(curl, CURLINFO_REDIRECT_URL, &redirect);
		next = redirect ? QByteArray(redirect) : QByteArray();
		curl_easy_cleanup(curl);

		r.status = status;
		if (code != CURLE_OK) {
			r.error = QString::fromUtf8(curl_easy_strerror(code));
			return r;
		}
		if (status == 200) {
			r.ok = true;
			r.fromNetwork = true;
			r.body = body.data;
			return r;
		}
		if (next.isEmpty()) {
			r.error = QStringLiteral("HTTP %1").arg(status);
			return r;
		}
	}
	r.error = QStringLiteral("too many redirects");
	return r;
}

} // namespace Http
