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
#include "version.hpp"

#include <QList>
#include <QRegularExpression>

QString CleanVersion(const QString &v)
{
	QString s = v.trimmed();
	if (s.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
		s.remove(0, 1);
	return s;
}

static void Split(const QString &v, QList<qulonglong> &numbers, QString &suffix)
{
	const QString s = CleanVersion(v);
	static const QRegularExpression re(QStringLiteral("^([0-9]+(?:\\.[0-9]+)*)(.*)$"));
	const auto m = re.match(s);
	if (!m.hasMatch()) {
		suffix = s;
		return;
	}
	for (const QString &part : m.captured(1).split(QLatin1Char('.')))
		numbers.append(part.toULongLong());
	/* Build metadata (+...) does not count */
	suffix = m.captured(2);
	const qsizetype plus = suffix.indexOf(QLatin1Char('+'));
	if (plus >= 0)
		suffix.truncate(plus);
	while (suffix.startsWith(QLatin1Char('-')) || suffix.startsWith(QLatin1Char('.')))
		suffix.remove(0, 1);
}

int CompareVersions(const QString &a, const QString &b)
{
	QList<qulonglong> na, nb;
	QString sa, sb;
	Split(a, na, sa);
	Split(b, nb, sb);
	const qsizetype n = qMax(na.size(), nb.size());
	for (qsizetype i = 0; i < n; i++) {
		const qulonglong x = i < na.size() ? na[i] : 0;
		const qulonglong y = i < nb.size() ? nb[i] : 0;
		if (x != y)
			return x < y ? -1 : 1;
	}
	if (sa.isEmpty() != sb.isEmpty())
		return sa.isEmpty() ? 1 : -1;
	return QString::compare(sa, sb, Qt::CaseInsensitive);
}
