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

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <callback/calldata.h>
#include <callback/proc.h>
#include <plugin-support.h>

#include "catalog.hpp"
#include "http-cache.hpp"
#include "installed.hpp"
#include "nest-dialog.hpp"
#include "obs-restart.hpp"
#include "plugin-art.hpp"
#include "settings.hpp"
#include "zip-install.hpp"

#include <QAction>
#include <QApplication>
#include <QDateTime>
#include <QMainWindow>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QTimer>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")
OBS_MODULE_AUTHOR("RedDragonNode")

namespace {

/* Interface for the other Dragon plugins, see docs/integration.md */
constexpr long long ApiVersion = 1;

/* At most one automatic check per day */
constexpr qint64 CheckInterval = 24 * 60 * 60;
/* Let OBS settle before the first request */
constexpr int StartDelayMs = 15000;

QPointer<QAction> menuAction;
QPointer<NestDialog> dialog;
QPointer<QMessageBox> notice;
bool startupCheck = false;

QString T(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

QWidget *MainWindow()
{
	return static_cast<QWidget *>(obs_frontend_get_main_window());
}

void UpdateMenu()
{
	if (!menuAction)
		return;
	const int n = Catalog::Instance()->PendingCount();
	menuAction->setText(n > 0 ? T("Menu.Badge").arg(n) : T("Menu"));
}

void OpenDialog(const QString &id)
{
	const bool created = !dialog;
	if (created)
		dialog = new NestDialog(MainWindow());
	if (!id.isEmpty())
		dialog->SelectPlugin(id);
	dialog->show();
	if (created) {
		/* 100 px from every edge of the screen OBS is on, frame included */
		QWidget *main = MainWindow();
		QScreen *screen = main && main->screen() ? main->screen() : QGuiApplication::primaryScreen();
		if (screen) {
			const QRect frame = dialog->frameGeometry();
			const QRect inner = dialog->geometry();
			const QMargins border(inner.left() - frame.left(), inner.top() - frame.top(),
					      frame.right() - inner.right(), frame.bottom() - inner.bottom());
			dialog->setGeometry(screen->availableGeometry().marginsRemoved(QMargins(100, 100, 100, 100)) -
					    border);
		}
	}
	dialog->raise();
	dialog->activateWindow();
}

/* After the automatic check: tell the user once about each new finding */
void ShowNotice()
{
	const QStringList ids = Catalog::Instance()->TakeUnnotified();
	if (ids.isEmpty() || (dialog && dialog->isVisible()))
		return;

	QStringList lines;
	for (const QString &id : ids) {
		const PluginEntry *p = Catalog::Instance()->Find(id);
		if (!p)
			continue;
		if (p->HasUpdate())
			lines << T("Notice.Update").arg(p->name, p->installedVersion, p->Latest()->tag);
		else
			lines << T("Notice.New").arg(p->name);
	}
	if (lines.isEmpty())
		return;

	if (notice)
		notice->close();
	notice = new QMessageBox(QMessageBox::Information, T("Dialog.Title"),
				 T("Notice.Text") + QStringLiteral("\n\n• ") + lines.join(QStringLiteral("\n• ")),
				 QMessageBox::NoButton, MainWindow());
	notice->setAttribute(Qt::WA_DeleteOnClose);
	notice->setModal(false);
	QPushButton *show = notice->addButton(T("Notice.Show"), QMessageBox::AcceptRole);
	notice->addButton(T("Notice.Later"), QMessageBox::RejectRole);
	const QString first = ids.first();
	QObject::connect(show, &QPushButton::clicked, show, [first]() { OpenDialog(first); });
	notice->show();
}

void OnFrontendEvent(enum obs_frontend_event event, void *)
{
	switch (event) {
	case OBS_FRONTEND_EVENT_FINISHED_LOADING: {
		/* From the cache first: no request yet */
		Catalog::Instance()->LoadCached();
		const qint64 now = QDateTime::currentSecsSinceEpoch();
		if (Settings::CheckOnStart() && now - Settings::LastCheck() >= CheckInterval) {
			QTimer::singleShot(StartDelayMs, Catalog::Instance(), []() {
				if (!Settings::CheckOnStart())
					return;
				startupCheck = true;
				Catalog::Instance()->Check();
			});
		}
		break;
	}
	case OBS_FRONTEND_EVENT_EXIT:
		ObsRestart::OnExit();
		Http::Stop();
		if (notice)
			delete notice;
		if (dialog)
			delete dialog;
		break;
	default:
		break;
	}
}

void ProcGetApi(void *, calldata_t *cd)
{
	calldata_set_int(cd, "version", ApiVersion);
}

void ProcOpen(void *, calldata_t *cd)
{
	const char *plugin = calldata_string(cd, "plugin");
	const QString id = QString::fromUtf8(plugin ? plugin : "");
	QMetaObject::invokeMethod(qApp, [id]() { OpenDialog(id); }, Qt::QueuedConnection);
}

} // namespace

MODULE_EXPORT const char *obs_module_name(void)
{
	return obs_module_text("PluginName");
}

MODULE_EXPORT const char *obs_module_description(void)
{
	return obs_module_text("Description");
}

bool obs_module_load(void)
{
	proc_handler_t *ph = obs_get_proc_handler();
	proc_handler_add(ph, "void dragonnest_get_api(out int version)", ProcGetApi, nullptr);
	proc_handler_add(ph, "void dragonnest_open(in string plugin)", ProcOpen, nullptr);

	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_post_load(void)
{
	Http::Start(Settings::CacheDir());

	/* DLLs that an install during the last run moved aside */
	const QString portable = PortablePluginsDir();
	if (!portable.isEmpty())
		ZipInstall::RemoveOldFiles(portable);

	menuAction = static_cast<QAction *>(obs_frontend_add_tools_menu_qaction(obs_module_text("Menu")));
	menuAction->setIcon(NestIcon());
	QObject::connect(menuAction, &QAction::triggered, []() { OpenDialog(QString()); });

	Catalog *catalog = Catalog::Instance();
	QObject::connect(catalog, &Catalog::Changed, catalog, []() { UpdateMenu(); });
	QObject::connect(catalog, &Catalog::CheckFinished, catalog, [](bool) {
		if (startupCheck) {
			startupCheck = false;
			ShowNotice();
		} else {
			/* Checked by hand: the user sees it already */
			Catalog::Instance()->TakeUnnotified();
		}
	});

	obs_frontend_add_event_callback(OnFrontendEvent, nullptr);
}

void obs_module_unload(void)
{
	obs_frontend_remove_event_callback(OnFrontendEvent, nullptr);
	Http::Stop();
	Catalog::Destroy();
	obs_log(LOG_INFO, "plugin unloaded");
}
