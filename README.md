![DragonNest](media/banner-2400.png)

# DragonNest

DragonNest shows all Dragon plugins by RedDragonNode in one place, inside OBS Studio 33 (Windows).

> Unofficial third-party plugin by RedDragonNode. It is not made or endorsed by the OBS Project.

**[⬇ Download](https://github.com/RedDragonNode/DragonNest/releases/latest)** · [Report a bug or share an idea](https://github.com/RedDragonNode/DragonNest/issues/new/choose)

![The DragonNest window: the list of Dragon plugins with versions and status, and the selected plugin's banner, buttons and README](media/screenshots/window.png)

*DragonNest in a portable OBS: an update for DragonStems is ready to install.*

## What it does

Open **Tools → DragonNest**.

- **List of Dragon plugins**: the ones you have installed, with their version, and the ones on GitHub that you have not installed yet.
- **News**: it marks updates for installed plugins and new Dragon plugins. The Tools menu entry shows a count, for example "DragonNest (2 new)". After the automatic check at startup, a small notice tells you about each new finding once.
- **README and Releases**: click a plugin to see its README and its releases, meaning versions with their notes and links to the downloads on GitHub.

- **Download update**: for a plugin with an update (or a new one), this button opens the newest release's Windows file (`.zip`, `.exe` or `.msi`) in your web browser. Without such a file it opens the release page. You then install it as usual and restart OBS. In a portable OBS, the button opens the `.zip` instead of the installer; DragonNest first shows the folder it belongs in and can copy that path to the clipboard.

By default DragonNest **downloads nothing and installs nothing** itself. Every download link, the button included, opens in your web browser, and your browser does the download.

### Installing from DragonNest (portable OBS only)

In a portable OBS, the window shows the checkbox **DragonNest may download and install plugins itself**. It is off until you tick it. With it, the button becomes **Install update**: after your click, DragonNest downloads the release's ZIP from GitHub, checks it against the SHA-256 checksum GitHub publishes for the file, and unpacks it into `<OBS folder>\plugins\<plugin>`. If anything fails, the version you had stays in place. Then it asks whether to restart OBS; while something is streaming or recording it does not offer that. Nothing is ever installed without a click.

## The Dragon plugins

All of them are free, open source (GPL v2 or later) and made for OBS Studio 33 on Windows. Each one works on its own.

| Plugin | What it does |
| --- | --- |
| [DragonCam](https://github.com/RedDragonNode/DragonCam) | Your Android phone as camera and microphone in OBS, over Wi-Fi or USB |
| [DragonCast](https://github.com/RedDragonNode/dragoncast) | Stream to Twitch, YouTube, Kick and any RTMP/SRT server at once, with vertical canvases and multi-chat |
| [DragonDock](https://github.com/RedDragonNode/DragonDock) | Save and switch dock layouts, snap docks into place, scenes dock with folders |
| [DragonNest](https://github.com/RedDragonNode/DragonNest) | This plugin: all Dragon plugins and their updates in one place |
| [DragonStems](https://github.com/RedDragonNode/DragonStems) | Record every audio and video source into its own file, in sync |

## Privacy: what DragonNest sends

DragonNest only **reads** public data from GitHub. It sends no telemetry, no identifier, no statistics, and it has no server of its own.

- Requests are anonymous HTTPS `GET`s to `api.github.com` and `raw.githubusercontent.com` only. If you allow DragonNest to install plugins, the download itself also uses `github.com` and GitHub's file hosts `release-assets.githubusercontent.com` and `objects.githubusercontent.com`. Other hosts are refused in the code.
- There is no login, no token and no cookie. The only header that is not about the content is the User-Agent `DragonNest`, because GitHub's API requires one. The User-Agent is the same for everybody.
- **Be aware:** like any connection to a server, every request technically reveals your IP address to GitHub. GitHub's privacy statement applies to that.
- READMEs are shown without pictures. An image becomes a link that you can open in your browser, so no image host learns about you.
- The only pictures DragonNest loads are a plugin's own icon and banner, and only for plugins that do not bring them along installed. They come from the plugin's repository on `raw.githubusercontent.com`, the same host as the READMEs.

### When DragonNest asks GitHub

- At OBS startup, at most once a day, about 15 seconds after OBS has loaded. You can turn this off in the DragonNest window ("Look for news at startup").
- When you click **Check now**.
- When you open a plugin's README for the first time while the window is open.
- When you click **Install update** or **Install** (only if you allowed it).

Answers are cached in `plugin_config/dragonnest/cache` with their ETag. The next request asks "has it changed?" (`If-None-Match`), and an unchanged answer does not count against GitHub's limit of 60 requests per hour. A check takes one request for the repository list plus one per Dragon plugin. When the limit is reached, DragonNest shows the cached data and the time when checking is possible again.

## How plugins are found

- **On GitHub:** every public, not archived repository of the GitHub account `RedDragonNode` with the topic `dragon-plugin`. The repository name is the plugin's module name, for example `DragonCast` → `dragoncast.dll`.
- **Installed:** every loaded OBS module whose name starts with `dragon` and whose DLL names RedDragonNode as the company in its version resource, or whose name matches a repository found on GitHub. The version comes from the module's `manifest.json` (OBS 32+) if it has one, otherwise from the DLL's version resource.
- **Updates:** the newest release that is not a pre-release is compared with the installed version.

## Icon and banner

Every Dragon plugin can have an icon and a banner. DragonNest shows the icon in the list and next to the name, and the banner above README and Releases.

- Put `icon.svg` (or `icon.png`, square) and `banner.png` (or `banner.svg`, 1200 × 240, 5:1) into the plugin's `data` folder, which is installed with it, and into the repository's `data` folder.
- A plugin without an icon gets a plain grey egg. A plugin without a banner gets a drawn one with its icon, name and the first sentence of its description.
- DragonNest's own artwork: `data/icon.svg`, `data/banner.png` (made from `media/banner.svg`), and for GitHub, Ko-fi and social media `media/icon-512.png` and `media/banner-2400.png`.

## Installation

Download the newest release from [Releases](https://github.com/RedDragonNode/DragonNest/releases).

**Installer (recommended for a normal OBS install):** run `dragonnest-<version>-windows-x64-installer.exe`. It installs into `C:\ProgramData\obs-studio\plugins\dragonnest\`; for a portable OBS choose `<OBS folder>\plugins\dragonnest` instead. It asks for admin rights, warns while OBS is running, and DragonNest can be removed again in Windows' "Apps & features". The installer is not code-signed, so Windows SmartScreen may warn ("More info" → "Run anyway"). If you prefer, use the ZIP.

**ZIP:** copy the folder `dragonnest` from the ZIP into the OBS plugins folder:

- Normal install: `C:\ProgramData\obs-studio\plugins\dragonnest\` (`dragonnest.dll` and `data\`)
- Portable OBS: `<OBS>\plugins\dragonnest\`

## Problems and ideas

Found a bug or have an idea? Please open an [issue](https://github.com/RedDragonNode/DragonNest/issues/new/choose), in English or German. There is a form for bugs and one for ideas. For a bug, these help a lot:

- the versions of DragonNest (at the bottom of its window) and OBS Studio,
- whether your OBS is a normal install or portable,
- the OBS log (**Help → Log Files → Upload Current Log File**).

## For other Dragon plugins

DragonNest offers two procs on OBS's global proc handler; see [docs/integration.md](docs/integration.md).

## Building

DragonNest uses the [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate) build system (OBS 33.0.3, Qt 6). It links against libcurl, which OBS ships.

```
cmake --preset windows-x64
cmake --build build_x64 --config RelWithDebInfo
```

The installer is built with [Inno Setup 6](https://jrsoftware.org/isinfo.php) from `installer/dragonnest.iss`; it lands in `release/`:

```
cd installer
ISCC.exe /DVersion=1.0.0 dragonnest.iss
```

## Use of AI

This plugin was developed with the help of Claude Code (Anthropic), an AI coding assistant, which wrote large parts of the source code according to RedDragonNode's specifications. RedDragonNode defined the features, tested every version in OBS and decides what goes into a release.

## License

GPL v2 or later, see [LICENSE](LICENSE).
