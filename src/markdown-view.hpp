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

#include <QTextBrowser>
#include <QUrl>

/* Shows Markdown (GitHub dialect) without loading anything: images become
 * links with their alt text, and every resource request returns nothing.
 * Links open in the system browser; relative links are resolved against
 * the repository on github.com. */
class MarkdownView : public QTextBrowser {
	Q_OBJECT

public:
	explicit MarkdownView(QWidget *parent = nullptr);

	void ShowMarkdown(const QString &markdown, const QString &base);
	void ShowNote(const QString &text);

	QVariant loadResource(int type, const QUrl &name) override;

private:
	void OnLink(const QUrl &url);
	QUrl base;
};

/* Turns images into links, so no picture is fetched: "![alt](src)" and
 * "<img ... alt=... src=...>" both become "[Bild: alt](src)" */
QString StripImages(const QString &markdown, const QString &imageWord);

/* Removes a banner image at the very top of a README: the window already
 * shows the plugin's banner above the text */
QString DropLeadingBanner(const QString &markdown);
