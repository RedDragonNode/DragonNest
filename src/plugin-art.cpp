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

#include "plugin-art.hpp"

#include "catalog.hpp"

#include <obs-module.h>
#include <util/bmem.h>

#include <QBuffer>
#include <QImageReader>
#include <QLinearGradient>
#include <QPainter>
#include <QPixmap>

namespace {

/* Banners are 5:1 (1200 x 240); never taller than this on screen */
constexpr int BannerMaxHeight = 160;
constexpr double DrawnAspect = 5.0;

QString DataFile(const char *name)
{
	char *path = obs_module_file(name);
	const QString file = QString::fromUtf8(path ? path : "");
	bfree(path);
	return file;
}

/* Reads a PNG or SVG from a file or from memory. An SVG is rendered at
 * width pixels wide; a bitmap keeps its own size. */
QImage ReadImage(const QString &file, const QByteArray &data, int width)
{
	QBuffer buffer;
	QImageReader reader;
	if (!file.isEmpty()) {
		reader.setFileName(file);
	} else if (!data.isEmpty()) {
		buffer.setData(data);
		buffer.open(QIODevice::ReadOnly);
		reader.setDevice(&buffer);
	} else {
		return {};
	}
	/* Only these two: nothing else is expected from a Dragon repository */
	const QByteArray format = reader.format().toLower();
	if (format != "png" && format != "svg")
		return {};
	if (format == "svg") {
		const QSize native = reader.size();
		if (native.isValid() && native.width() > 0)
			reader.setScaledSize(QSize(width, width * native.height() / native.width()));
	}
	return reader.read();
}

QImage IconImage(const PluginEntry &p, int size)
{
	QImage img = ReadImage(p.iconFile, p.iconData, size);
	if (img.isNull())
		img = ReadImage(DataFile("icons/plugin-default.svg"), {}, size);
	return img;
}

} // namespace

QIcon NestIcon()
{
	return QIcon(DataFile("icon.svg"));
}

QIcon PluginIcon(const PluginEntry &p)
{
	const QImage img = IconImage(p, 128);
	return img.isNull() ? QIcon() : QIcon(QPixmap::fromImage(img));
}

BannerView::BannerView(QWidget *parent) : QWidget(parent)
{
	QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	policy.setHeightForWidth(true);
	setSizePolicy(policy);
}

void BannerView::ShowPlugin(const PluginEntry &p)
{
	image = ReadImage(p.bannerFile, p.bannerData, 2400);
	icon = IconImage(p, 256);
	title = p.name;
	/* First sentence of the description, for the drawn banner */
	subtitle = p.description;
	const qsizetype dot = subtitle.indexOf(QStringLiteral(". "));
	if (dot > 0)
		subtitle.truncate(dot + 1);
	updateGeometry();
	update();
}

int BannerView::heightForWidth(int width) const
{
	const double aspect = image.isNull() || image.height() == 0 ? DrawnAspect
								      : (double)image.width() / image.height();
	return qMin(BannerMaxHeight, qRound(width / aspect));
}

QSize BannerView::sizeHint() const
{
	return QSize(800, heightForWidth(800));
}

void BannerView::paintEvent(QPaintEvent *)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	const QRectF r = rect();

	/* RedDragon background, also beside a banner narrower than the view */
	QLinearGradient bg(r.topLeft(), r.bottomRight());
	bg.setColorAt(0.0, QColor(0x0F, 0x0C, 0x0D));
	bg.setColorAt(0.6, QColor(0x1E, 0x0A, 0x0F));
	bg.setColorAt(1.0, QColor(0x4A, 0x0F, 0x1B));
	painter.fillRect(r, bg);

	if (!image.isNull()) {
		QSizeF size = image.size();
		size.scale(r.size(), Qt::KeepAspectRatio);
		const QRectF target(r.left() + (r.width() - size.width()) / 2, r.top(), size.width(), size.height());
		painter.drawImage(target, image);
		return;
	}

	/* No banner of its own: icon, name and a line about it */
	const qreal h = r.height();
	const qreal pad = h * 0.12;
	qreal x = pad;
	if (!icon.isNull()) {
		const qreal s = h - 2 * pad;
		painter.drawImage(QRectF(x, pad, s, s), icon);
		x += s + pad * 1.2;
	}
	const qreal textWidth = r.width() - x - pad;

	QFont titleFont = font();
	titleFont.setBold(true);
	titleFont.setPixelSize(qMax(12, qRound(h * 0.32)));
	painter.setFont(titleFont);
	painter.setPen(Qt::white);
	const QRectF titleRect(x, h * 0.16, textWidth, h * 0.42);
	painter.drawText(titleRect, Qt::AlignLeft | Qt::AlignBottom,
			 QFontMetrics(titleFont).elidedText(title, Qt::ElideRight, qRound(textWidth)));

	QFont subFont = font();
	subFont.setPixelSize(qMax(10, qRound(h * 0.13)));
	painter.setFont(subFont);
	painter.setPen(QColor(0xE6, 0xC9, 0xCE));
	const QRectF subRect(x, h * 0.6, textWidth, h * 0.25);
	painter.drawText(subRect, Qt::AlignLeft | Qt::AlignTop,
			 QFontMetrics(subFont).elidedText(subtitle, Qt::ElideRight, qRound(textWidth)));

	painter.fillRect(QRectF(0, h - 3, r.width(), 3), QColor(0xD9, 0x2E, 0x45));
}
