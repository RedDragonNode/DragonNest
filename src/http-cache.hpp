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

#include <functional>

#include <QByteArray>
#include <QString>

/* Read-only HTTPS GETs to GitHub, with an on-disk cache.
 *
 * - Only GET, only https, only api.github.com and raw.githubusercontent.com.
 *   Download() alone also uses github.com and the host GitHub keeps release
 *   files on; it only runs when the user has allowed DragonNest to install.
 * - No cookies, no login, no token, no identifier: the only header that is
 *   not about the content is the User-Agent "DragonNest", which GitHub's API
 *   requires.
 * - Answers are cached with their ETag. The next request sends If-None-Match,
 *   and a "304 Not Modified" does not count against GitHub's limit of 60
 *   requests per hour.
 * - All requests run one after another on a single worker thread. */
namespace Http {

struct Result {
	bool ok = false;          /* body is usable (fresh, 304 or cached) */
	bool fromNetwork = false; /* GitHub answered (200 or 304) */
	long status = 0;          /* HTTP status, 0 = no answer */
	QByteArray body;
	QString error;            /* short reason when the request failed */
	bool rateLimited = false; /* GitHub's hourly limit is used up */
	qint64 rateReset = 0;     /* when it resets, seconds since the epoch */
};

void Start(const QString &cacheDir);
/* Aborts a running request and stops the worker; waits for it */
void Stop();

/* Runs fn on the worker thread. fn may call Get() and Download(). */
void Post(std::function<void()> fn);

/* Worker thread only: GET with ETag. With network == false, the cache only. */
Result Get(const QString &url, bool network = true);

/* Worker thread only: a release file, not cached. Follows GitHub's redirect to
 * its own file host and to no other. Fails if it is larger than maxBytes. */
Result Download(const QString &url, qint64 maxBytes);

} // namespace Http
