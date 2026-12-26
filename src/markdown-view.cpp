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

#include "markdown-view.hpp"

#include <QDesktopServices>
#include <QRegularExpression>
#include <QTextDocument>

QString StripImages(const QString &markdown, const QString &imageWord)
{
	QString s = markdown;
	auto label = [&](const QString &alt) {
		const QString a = alt.trimmed();
		return a.isEmpty() ? imageWord : imageWord + QStringLiteral(": ") + a;
	};

	/* [![alt](img)](link) -> [Bild: alt](link) */
	static const QRegularExpression linked(QStringLiteral(R"(\[!\[([^\]]*)\]\([^)]*\)\]\(([^)]*)\))"));
	/* ![alt](src "title") -> [Bild: alt](src) */
	static const QRegularExpression inlineImg(QStringLiteral(R"(!\[([^\]]*)\]\(([^)\s]*)[^)]*\))"));
	/* ![alt][ref] -> [Bild: alt][ref] */
	static const QRegularExpression refImg(QStringLiteral(R"(!\[([^\]]*)\]\[)"));
	/* <img ...> -> [Bild: alt] as plain text */
	static const QRegularExpression htmlImg(QStringLiteral(R"(<img\b[^>]*>)"),
						QRegularExpression::CaseInsensitiveOption);
	static const QRegularExpression htmlAlt(QStringLiteral(R"(\balt\s*=\s*["']([^"']*)["'])"),
						QRegularExpression::CaseInsensitiveOption);
	static const QRegularExpression htmlSource(QStringLiteral(R"(<source\b[^>]*>)"),
						   QRegularExpression::CaseInsensitiveOption);

	auto replaceAll = [&](const QRegularExpression &re, auto make) {
		QString out;
		qsizetype last = 0;
		auto it = re.globalMatch(s);
		while (it.hasNext()) {
			const auto m = it.next();
			out += s.mid(last, m.capturedStart() - last);
			out += make(m);
			last = m.capturedEnd();
		}
		out += s.mid(last);
		s = out;
	};

	replaceAll(linked, [&](const QRegularExpressionMatch &m) {
		return QStringLiteral("[%1](%2)").arg(label(m.captured(1)), m.captured(2));
	});
	replaceAll(inlineImg, [&](const QRegularExpressionMatch &m) {
		return QStringLiteral("[%1](%2)").arg(label(m.captured(1)), m.captured(2));
	});
	replaceAll(refImg,
		   [&](const QRegularExpressionMatch &m) { return QStringLiteral("[%1][").arg(label(m.captured(1))); });
	replaceAll(htmlImg, [&](const QRegularExpressionMatch &m) {
		const auto alt = htmlAlt.match(m.captured(0));
		return QStringLiteral("[%1]").arg(label(alt.hasMatch() ? alt.captured(1) : QString()));
	});
	replaceAll(htmlSource, [](const QRegularExpressionMatch &) { return QString(); });
	return s;
}

QString DropLeadingBanner(const QString &markdown)
{
	static const QRegularExpression banner(QStringLiteral(R"(\A\s*!\[[^\]]*\]\([^)]*banner[^)]*\)\s*)"),
					       QRegularExpression::CaseInsensitiveOption);
	QString s = markdown;
	return s.remove(banner);
}

MarkdownView::MarkdownView(QWidget *parent) : QTextBrowser(parent)
{
	setOpenLinks(false);
	setOpenExternalLinks(false);
	connect(this, &QTextBrowser::anchorClicked, this, &MarkdownView::OnLink);
}

QVariant MarkdownView::loadResource(int, const QUrl &)
{
	/* Nothing is ever loaded: not from the network, not from disk */
	return {};
}

void MarkdownView::ShowMarkdown(const QString &markdown, const QString &baseUrl)
{
	base = QUrl(baseUrl);
	document()->setMarkdown(markdown, QTextDocument::MarkdownDialectGitHub);
	moveCursor(QTextCursor::Start);
}

void MarkdownView::ShowNote(const QString &text)
{
	base = QUrl();
	setPlainText(text);
}

void MarkdownView::OnLink(const QUrl &url)
{
	if (url.isRelative() && url.path().isEmpty() && url.hasFragment()) {
		scrollToAnchor(url.fragment());
		return;
	}
	const QUrl target = url.isRelative() && base.isValid() ? base.resolved(url) : url;
	/* Only web links; they open in the browser, never here */
	if (target.scheme() == QStringLiteral("https") || target.scheme() == QStringLiteral("http"))
		QDesktopServices::openUrl(target);
}
