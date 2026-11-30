# DragonNest integration interface

Other Dragon plugins can open the DragonNest window, for example from their own settings ("Look for updates"). Nothing links against DragonNest: everything goes through the **global proc handler** of libobs. If DragonNest is missing, `proc_handler_call` returns `false` and the caller goes on without it.

**Interface version: 1**

| Proc | Purpose |
|---|---|
| `void dragonnest_get_api(out int version)` | Interface version. |
| `void dragonnest_open(in string plugin)` | Opens Tools → DragonNest. `plugin` is a module name such as `"dragoncast"`, which is then selected, or empty. Safe to call from any thread; the window opens on the Qt main thread. |

DragonNest registers both in `obs_module_load`. It is a module named `dragonnest`, so `obs_get_module("dragonnest")` tells whether it is loaded.

## Being found by DragonNest

- Publish the plugin in a public repository of `RedDragonNode` with the GitHub topic `dragon-plugin`. The repository name must be the module name (case does not matter), for example `DragonCast` for `dragoncast.dll`.
- Keep `"author": "RedDragonNode"` in `buildspec.json`. The plugin template writes it as the company into the DLL's version resource, and that is how DragonNest recognises the plugin before its repository exists.
- Ship `data/icon.svg` (or `icon.png`) and `data/banner.png` (or `banner.svg`, 1200 × 240) with the plugin and keep them in the repository's `data` folder. DragonNest shows them; without them it uses a grey egg and a drawn banner.
- Tag releases with the version, for example `v1.2.0` or `1.2.0`. Pre-releases are listed but not offered as updates.

```cpp
static void OpenDragonNest()
{
	calldata_t cd;
	calldata_init(&cd);
	calldata_set_string(&cd, "plugin", "dragoncast");
	proc_handler_call(obs_get_proc_handler(), "dragonnest_open", &cd);
	calldata_free(&cd);
}
```
