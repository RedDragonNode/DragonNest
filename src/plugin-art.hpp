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

#include <QIcon>
#include <QImage>
#include <QWidget>

struct PluginEntry;

/* DragonNest's own emblem (data/icon.svg) */
QIcon NestIcon();

/* A plugin's icon: its own (installed data folder or repository), else a
 * plain grey egg */
QIcon PluginIcon(const PluginEntry &p);

/* The banner above README and Releases. Shows the plugin's banner image,
 * scaled to the width; a plugin without one gets a drawn banner in the same
 * style with its icon and name. */
class BannerView : public QWidget {
	Q_OBJECT

public:
	explicit BannerView(QWidget *parent = nullptr);

	void ShowPlugin(const PluginEntry &p);

	bool hasHeightForWidth() const override { return true; }
	int heightForWidth(int width) const override;
	QSize sizeHint() const override;

protected:
	void paintEvent(QPaintEvent *event) override;

private:
	QImage image;  /* the plugin's banner, null if it has none */
	QImage icon;   /* for the drawn banner */
	QString title; /* for the drawn banner */
	QString subtitle;
};
