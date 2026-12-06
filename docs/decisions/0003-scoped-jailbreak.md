# 0003 — Jailbreak only while it is needed

**Status:** accepted, pending console validation (2026-12-05)

## Context

The first console build jailbroke at startup (Itemzflow's `jb.prx`, based on ps4-libjbc) and stayed jailbroken. Closing it from the PS4 menu froze the console until it was forced off. The log showed no `shutdown` line in any session: the system ended the process without the app running its own cleanup.

The Remote PKG Installer v3.53 README describes the same failure with `libjbc.prx`: when the app was closed, the system force-killed it (`SIGKILL`), the `/app0` mount was orphaned, and the console locked up (`CE-32871-1`) until rebooted. Its fix was to stop using libjbc under GoldHEN and to leave through `sceSystemServiceLoadExec("exit", NULL)`. These are the README author's statements; no source code is published to verify them.

`SIGKILL` cannot be caught, so the signal handlers added earlier (rejail on `SIGQUIT`, `SIGTERM`, faults) cannot help in that case.

## Decision

- Jailbreak only inside `platform::JailbreakScope`, a nestable process-wide guard. The first scope to open escalates; the last to close rejails. Startup checks once that escalation and rejail both work, then returns to the sandbox.
- Scopes cover only the work that needs console paths or USB access: the installed-game scan, USB polling and inventory, restore scans, the file browser and package metadata, icon loading, backup/dump/install operations, game launch, and opening the USB log mirror. Nothing runs jailbroken while the app is idle on a screen.
- Add **Exit app** to every Triangle menu. It ends the main loop, rejails if needed and leaves through `sceSystemServiceLoadExec("exit")`. This is the recommended way to close the app.
- Keep the signal handlers as a fallback for catchable close signals and crashes.
- The startup log probes key paths both in the sandbox and jailbroken, to show on real hardware which features need escalation at all.

## Consequences

- Closing from the PS4 menu while the app is idle should no longer leave a jailbroken process behind. Closing it in the middle of a copy or install still can, because the operation holds a scope; the UI should be closed with **Exit app** after operations finish.
- Escalation toggles often (the USB watcher checks once per second). Each toggle is a few kernel writes inside `jb.prx`. If the console shows problems with repeated toggling, the watcher can be changed to poll without escalation.
- If the probes show that installed titles and USB are readable in the GoldHEN sandbox, the jailbreak can be dropped entirely, as Remote PKG Installer did.
