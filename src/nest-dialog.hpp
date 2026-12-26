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

#include <QDialog>
#include <QHash>
#include <QSet>

class QFrame;
class QCheckBox;
class QLabel;
class QPushButton;
class QTabWidget;
class QTreeWidget;
class MarkdownView;
class BannerView;
struct PluginEntry;
struct ReleaseAsset;

/* Tools -> DragonNest: the list of Dragon plugins, and for the selected one
 * its README and its releases */
class NestDialog : public QDialog {
	Q_OBJECT

public:
	explicit NestDialog(QWidget *parent = nullptr);

	void SelectPlugin(const QString &id);

private:
	void Rebuild();
	void UpdateStatus();
	void ShowPlugin(const QString &id);
	void ShowReadme(const PluginEntry &p);
	void ShowReleases(const PluginEntry &p);
	void UpdateDownloadButton(const PluginEntry &p);
	bool PortableHint();
	bool CanInstall(const PluginEntry &p, const ReleaseAsset *asset) const;
	void InstallCurrent();
	void AskRestart(const QString &id);
	void InstallDone(const QString &id, const QString &version, const QString &error);
	QString SelectedId() const;

	QTreeWidget *list = nullptr;
	BannerView *banner = nullptr;
	QLabel *iconLabel = nullptr;
	QLabel *nameLabel = nullptr;
	QLabel *infoLabel = nullptr;
	QPushButton *downloadButton = nullptr;
	QString downloadUrl;
	QFrame *installBox = nullptr; /* only in a portable OBS */
	QCheckBox *autoInstall = nullptr;
	QString installing;                  /* id of the plugin being installed */
	QHash<QString, QString> needRestart; /* id -> version installed, OBS still runs the old one */
	QPushButton *repoButton = nullptr;
	QPushButton *releasesButton = nullptr;
	QTabWidget *tabs = nullptr;
	MarkdownView *readmeView = nullptr;
	MarkdownView *releasesView = nullptr;
	QCheckBox *checkOnStart = nullptr;
	QLabel *statusLabel = nullptr;
	QPushButton *checkButton = nullptr;

	QString current;
	QSet<QString> readmeAsked; /* asked GitHub for these READMEs while open */
};
