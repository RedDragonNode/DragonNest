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

#include "nest-dialog.hpp"

#include "catalog.hpp"
#include "markdown-view.hpp"
#include "plugin-art.hpp"
#include "settings.hpp"
#include "version.hpp"

#include <obs-module.h>
#include <plugin-support.h>

#include <QCheckBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QRegularExpression>
#include <QSplitter>
#include <QTabWidget>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <functional>

namespace {

QString T(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

enum Column { ColName, ColInstalled, ColGitHub, ColStatus };

QString StatusText(const PluginEntry &p)
{
	if (p.HasUpdate())
		return T("Status.Update");
	if (p.IsNew())
		return T("Status.New");
	if (!p.onGitHub)
		return T("Status.NotOnGitHub");
	if (!p.releasesKnown)
		return T("Status.Unknown");
	if (!p.Latest())
		return T("Status.NoRelease");
	if (p.installedVersion.isEmpty())
		return T("Status.Unknown");
	return T("Status.Current");
}

QString FormatDate(const QString &iso)
{
	const QDateTime dt = QDateTime::fromString(iso, Qt::ISODate);
	if (!dt.isValid())
		return iso;
	return QLocale().toString(dt.toLocalTime().date(), QLocale::ShortFormat);
}

/* Release notes: no pictures, and headings one level below the release's */
QString NotesMarkdown(const QString &body)
{
	QString s = StripImages(body, T("Image"));
	static const QRegularExpression heading(QStringLiteral(R"(^(#{1,4})(\s))"),
						QRegularExpression::MultilineOption);
	s.replace(heading, QStringLiteral("##\\1\\2"));
	return s;
}

} // namespace

NestDialog::NestDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("Dialog.Title"));
	setWindowIcon(NestIcon());
	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
	resize(1000, 640);

	list = new QTreeWidget(this);
	list->setColumnCount(4);
	list->setHeaderLabels({T("Column.Plugin"), T("Column.Installed"), T("Column.GitHub"), T("Column.Status")});
	list->setRootIsDecorated(false);
	list->setUniformRowHeights(true);
	list->setIconSize(QSize(26, 26));
	list->setSelectionMode(QAbstractItemView::SingleSelection);
	/* Four equal, centred columns and taller rows with a larger font */
	list->header()->setSectionResizeMode(QHeaderView::Stretch);
	list->header()->setDefaultAlignment(Qt::AlignCenter);
	QFont listFont = list->font();
	listFont.setPointSizeF(listFont.pointSizeF() * 1.15);
	list->setFont(listFont);

	banner = new BannerView(this);
	iconLabel = new QLabel(this);
	iconLabel->setFixedSize(52, 52);
	iconLabel->setAlignment(Qt::AlignCenter);
	nameLabel = new QLabel(this);
	QFont big = nameLabel->font();
	big.setPointSizeF(big.pointSizeF() * 1.4);
	big.setBold(true);
	nameLabel->setFont(big);
	infoLabel = new QLabel(this);
	infoLabel->setWordWrap(true);
	infoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

	downloadButton = new QPushButton(this);
	connect(downloadButton, &QPushButton::clicked, this, [this]() {
		/* Opens the file in the browser; DragonNest itself downloads nothing */
		const QUrl url(downloadUrl);
		if (url.scheme() == QStringLiteral("https"))
			QDesktopServices::openUrl(url);
	});

	repoButton = new QPushButton(T("Button.Repo"), this);
	releasesButton = new QPushButton(T("Button.ReleasesPage"), this);
	repoButton->setToolTip(T("Button.BrowserHint"));
	releasesButton->setToolTip(T("Button.BrowserHint"));
	connect(repoButton, &QPushButton::clicked, this, [this]() {
		const PluginEntry *p = Catalog::Instance()->Find(current);
		if (p && p->onGitHub)
			QDesktopServices::openUrl(QUrl(p->repoUrl));
	});
	connect(releasesButton, &QPushButton::clicked, this, [this]() {
		const PluginEntry *p = Catalog::Instance()->Find(current);
		if (p && p->onGitHub)
			QDesktopServices::openUrl(QUrl(p->repoUrl + QStringLiteral("/releases")));
	});

	readmeView = new MarkdownView(this);
	releasesView = new MarkdownView(this);
	tabs = new QTabWidget(this);
	tabs->addTab(readmeView, T("Tab.Readme"));
	tabs->addTab(releasesView, T("Tab.Releases"));

	auto *buttons = new QHBoxLayout();
	buttons->addWidget(downloadButton);
	buttons->addWidget(repoButton);
	buttons->addWidget(releasesButton);
	buttons->addStretch(1);

	auto *detail = new QWidget(this);
	auto *detailLayout = new QVBoxLayout(detail);
	detailLayout->setContentsMargins(8, 0, 0, 0);
	auto *titleText = new QVBoxLayout();
	titleText->setSpacing(2);
	titleText->addWidget(nameLabel);
	titleText->addWidget(infoLabel);
	auto *titleRow = new QHBoxLayout();
	titleRow->addWidget(iconLabel, 0, Qt::AlignTop);
	titleRow->addLayout(titleText, 1);
	detailLayout->addWidget(banner);
	detailLayout->addLayout(titleRow);
	detailLayout->addLayout(buttons);
	detailLayout->addWidget(tabs, 1);

	auto *splitter = new QSplitter(Qt::Horizontal, this);
	splitter->addWidget(list);
	splitter->addWidget(detail);
	splitter->setStretchFactor(0, 0);
	splitter->setStretchFactor(1, 1);
	splitter->setSizes({560, 1000});

	checkOnStart = new QCheckBox(T("CheckOnStart"), this);
	checkOnStart->setChecked(Settings::CheckOnStart());
	connect(checkOnStart, &QCheckBox::toggled, this, [](bool on) { Settings::SetCheckOnStart(on); });

	statusLabel = new QLabel(this);
	checkButton = new QPushButton(T("Button.Check"), this);
	connect(checkButton, &QPushButton::clicked, this, []() { Catalog::Instance()->Check(); });

	auto *bottom = new QHBoxLayout();
	bottom->addWidget(checkOnStart);
	bottom->addStretch(1);
	bottom->addWidget(statusLabel);
	bottom->addWidget(checkButton);

	auto *privacy = new QLabel(T("Privacy"), this);
	privacy->setWordWrap(true);
	privacy->setEnabled(false);
	privacy->setAlignment(Qt::AlignCenter);

	/* Copyright and licence, as GPL v2 section 2c asks of interactive programs */
	auto *copyright = new QLabel(T("Footer.Copyright").arg(QString::fromUtf8(PLUGIN_VERSION)), this);
	copyright->setEnabled(false);
	copyright->setAlignment(Qt::AlignCenter);

	auto *layout = new QVBoxLayout(this);
	layout->addWidget(splitter, 1);
	layout->addLayout(bottom);
	layout->addWidget(privacy);
	layout->addWidget(copyright);

	connect(list, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem *item) {
		if (item)
			ShowPlugin(item->data(ColName, Qt::UserRole).toString());
	});

	Catalog *catalog = Catalog::Instance();
	connect(catalog, &Catalog::Changed, this, &NestDialog::Rebuild);
	connect(catalog, &Catalog::ReadmeReady, this, [this](const QString &id, bool ok) {
		if (id != current)
			return;
		if (!ok && !Catalog::Instance()->ReadmeKnown(id)) {
			readmeView->ShowNote(T("Readme.Failed"));
			return;
		}
		if (const PluginEntry *p = Catalog::Instance()->Find(id))
			ShowReadme(*p);
	});

	Rebuild();
}

QString NestDialog::SelectedId() const
{
	QTreeWidgetItem *item = list->currentItem();
	return item ? item->data(ColName, Qt::UserRole).toString() : QString();
}

void NestDialog::SelectPlugin(const QString &id)
{
	for (int i = 0; i < list->topLevelItemCount(); i++) {
		QTreeWidgetItem *item = list->topLevelItem(i);
		if (item->data(ColName, Qt::UserRole).toString() == id.toLower()) {
			list->setCurrentItem(item);
			return;
		}
	}
}

void NestDialog::Rebuild()
{
	const QString keep = current;
	const QList<PluginEntry> &plugins = Catalog::Instance()->Plugins();

	list->blockSignals(true);
	list->clear();
	QTreeWidgetItem *select = nullptr;
	for (const PluginEntry &p : plugins) {
		auto *item = new QTreeWidgetItem(list);
		item->setData(ColName, Qt::UserRole, p.id);
		item->setText(ColName, p.name);
		item->setText(ColInstalled,
			      p.installed ? (p.installedVersion.isEmpty() ? QStringLiteral("?") : p.installedVersion)
					  : QStringLiteral("–"));
		const ReleaseInfo *latest = p.Latest();
		item->setText(ColGitHub, latest ? CleanVersion(latest->tag) : QStringLiteral("–"));
		item->setText(ColStatus, StatusText(p));
		for (int c = 0; c < 4; c++)
			item->setTextAlignment(c, Qt::AlignCenter);
		item->setSizeHint(ColName, QSize(0, 36));
		item->setIcon(ColName, PluginIcon(p));
		if (p.HasUpdate() || p.IsNew()) {
			QFont f = item->font(ColName);
			f.setBold(true);
			for (int c = 0; c < 4; c++)
				item->setFont(c, f);
			item->setForeground(ColStatus, QColor(0xE0, 0x40, 0x40));
		}
		if (p.id == keep)
			select = item;
	}
	if (!select && list->topLevelItemCount() > 0)
		select = list->topLevelItem(0);
	list->blockSignals(false);

	if (select) {
		list->setCurrentItem(select);
		ShowPlugin(select->data(ColName, Qt::UserRole).toString());
	} else {
		current.clear();
		banner->hide();
		iconLabel->clear();
		nameLabel->setText(T("Empty.Title"));
		infoLabel->setText(QString());
		repoButton->setEnabled(false);
		releasesButton->setEnabled(false);
		downloadButton->hide();
		readmeView->ShowNote(T("Empty.Text"));
		releasesView->ShowNote(QString());
	}
	UpdateStatus();
}

void NestDialog::UpdateStatus()
{
	Catalog *catalog = Catalog::Instance();
	checkButton->setEnabled(!catalog->Checking());
	QString text;
	if (catalog->Checking()) {
		text = T("Check.Running");
	} else if (catalog->RateLimitReset() > 0) {
		const QDateTime reset = QDateTime::fromSecsSinceEpoch(catalog->RateLimitReset());
		text = T("Check.RateLimit").arg(QLocale().toString(reset.time(), QLocale::ShortFormat));
	} else if (!catalog->LastError().isEmpty()) {
		text = T("Check.Failed").arg(catalog->LastError());
	} else if (Settings::LastCheck() > 0) {
		const QDateTime last = QDateTime::fromSecsSinceEpoch(Settings::LastCheck());
		text = T("Check.Last").arg(QLocale().toString(last, QLocale::ShortFormat));
	} else {
		text = T("Check.Never");
	}
	statusLabel->setText(text);
}

void NestDialog::ShowPlugin(const QString &id)
{
	const PluginEntry *p = Catalog::Instance()->Find(id);
	if (!p)
		return;
	const bool changed = id != current;
	current = id;

	nameLabel->setText(p->name);
	banner->ShowPlugin(*p);
	banner->show();
	iconLabel->setPixmap(PluginIcon(*p).pixmap(QSize(48, 48)));
	QStringList info;
	if (p->installed)
		info << T("Info.Installed")
				.arg(p->installedVersion.isEmpty() ? QStringLiteral("?") : p->installedVersion);
	else
		info << T("Info.NotInstalled");
	if (const ReleaseInfo *latest = p->Latest())
		info << T("Info.Latest").arg(CleanVersion(latest->tag));
	if (p->HasUpdate())
		info << T("Info.UpdateHint");
	else if (p->IsNew())
		info << T("Info.NewHint");
	QString text = info.join(QStringLiteral(" · "));
	if (!p->description.isEmpty())
		text = p->description + QStringLiteral("\n") + text;
	infoLabel->setText(text);
	repoButton->setEnabled(p->onGitHub);
	releasesButton->setEnabled(p->onGitHub);
	UpdateDownloadButton(*p);

	ShowReadme(*p);
	ShowReleases(*p);
	if (changed && p->onGitHub && !readmeAsked.contains(id)) {
		readmeAsked.insert(id);
		Catalog::Instance()->FetchReadme(id, true);
	}
}

/* The Windows file of a release. An installer (.exe/.msi) comes before a .zip,
 * and a name that says "windows"/"win64"/"x64" before one that does not.
 * Files for macOS or Linux never count. Null if there is none. */
static const ReleaseAsset *WindowsAsset(const ReleaseInfo &r)
{
	auto isInstaller = [](const QString &n) {
		return n.endsWith(QStringLiteral(".exe")) || n.endsWith(QStringLiteral(".msi"));
	};
	auto isZip = [](const QString &n) {
		return n.endsWith(QStringLiteral(".zip"));
	};
	auto isWindows = [](const QString &n) {
		return n.contains(QStringLiteral("windows")) || n.contains(QStringLiteral("win64")) ||
		       n.contains(QStringLiteral("win-")) || n.contains(QStringLiteral("x64"));
	};
	auto isOtherOs = [](const QString &n) {
		return n.contains(QStringLiteral("mac")) || n.contains(QStringLiteral("linux")) ||
		       n.contains(QStringLiteral("ubuntu"));
	};
	const std::function<bool(const QString &)> passes[] = {
		[&](const QString &n) { return isInstaller(n) && isWindows(n); },
		[&](const QString &n) { return isZip(n) && isWindows(n); },
		[&](const QString &n) { return isInstaller(n) && !isOtherOs(n); },
		[&](const QString &n) { return isZip(n) && !isOtherOs(n); },
	};
	for (const auto &pass : passes)
		for (const ReleaseAsset &a : r.assets)
			if (pass(a.name.toLower()))
				return &a;
	return nullptr;
}

void NestDialog::UpdateDownloadButton(const PluginEntry &p)
{
	const ReleaseInfo *latest = p.Latest();
	if (!latest || !(p.HasUpdate() || p.IsNew())) {
		downloadUrl.clear();
		downloadButton->hide();
		return;
	}
	const ReleaseAsset *asset = WindowsAsset(*latest);
	/* Without a Windows file, the release page is the next best thing */
	downloadUrl = asset ? asset->url : latest->url;
	const QString version = CleanVersion(latest->tag);
	downloadButton->setText(p.HasUpdate() ? T("Button.DownloadUpdate").arg(version)
					      : T("Button.Download").arg(version));
	downloadButton->setToolTip(asset ? T("Button.DownloadHint").arg(asset->name) : T("Button.DownloadPageHint"));
	downloadButton->show();
}

void NestDialog::ShowReadme(const PluginEntry &p)
{
	Catalog *catalog = Catalog::Instance();
	if (!p.onGitHub) {
		readmeView->ShowNote(T("Readme.NotOnGitHub"));
		return;
	}
	if (!catalog->ReadmeKnown(p.id)) {
		readmeView->ShowNote(readmeAsked.contains(p.id) ? T("Readme.Loading") : T("Readme.Missing"));
		return;
	}
	readmeView->ShowMarkdown(StripImages(DropLeadingBanner(catalog->Readme(p.id)), T("Image")),
				 catalog->ReadmeBase(p.id));
}

void NestDialog::ShowReleases(const PluginEntry &p)
{
	if (!p.onGitHub) {
		releasesView->ShowNote(T("Readme.NotOnGitHub"));
		return;
	}
	if (!p.releasesKnown) {
		releasesView->ShowNote(T("Releases.Unknown"));
		return;
	}
	if (p.releases.isEmpty()) {
		releasesView->ShowNote(T("Releases.None"));
		return;
	}

	QString md;
	const QLocale locale;
	for (const ReleaseInfo &r : p.releases) {
		const QString version = CleanVersion(r.tag);
		QString title = r.name.trimmed().isEmpty() ? r.tag : r.name.trimmed();
		md += QStringLiteral("## ") + title + QStringLiteral("\n\n");

		QStringList meta;
		meta << r.tag;
		if (!r.date.isEmpty())
			meta << FormatDate(r.date);
		if (r.prerelease)
			meta << T("Releases.Prerelease");
		if (p.installed && CompareVersions(version, p.installedVersion) == 0)
			meta << T("Releases.InstalledMark");
		md += QStringLiteral("*") + meta.join(QStringLiteral(" · ")) + QStringLiteral("*\n\n");

		if (!r.body.trimmed().isEmpty())
			md += NotesMarkdown(r.body) + QStringLiteral("\n\n");

		QStringList links;
		links << QStringLiteral("[%1](%2)").arg(T("Releases.Page"), r.url);
		for (const ReleaseAsset &a : r.assets)
			links << QStringLiteral("[%1](%2) (%3)").arg(a.name, a.url, locale.formattedDataSize(a.size));
		md += QStringLiteral("**") + T("Releases.Download") + QStringLiteral("** ") +
		      links.join(QStringLiteral(" · ")) + QStringLiteral("\n\n---\n\n");
	}
	md += QStringLiteral("*") + T("Releases.BrowserNote") + QStringLiteral("*\n");
	releasesView->ShowMarkdown(md, p.repoUrl + QStringLiteral("/"));
}
