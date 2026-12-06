# Architecture decisions

Numbered records of decisions that shape the code. Each record gives its status, context, the options considered, the decision, and its consequences, including license and firmware implications.

| # | Decision | Status |
| --- | --- | --- |
| [0001](0001-upstream-integration.md) | Vendor Itemzflow's self-contained libraries unmodified; adapt app-coupled functions in `src/` | Accepted |
| [0002](0002-dumping-without-daemon.md) | Dump from the app after the user starts the game, without Itemzflow's system daemon | Accepted, pending console validation |
| [0003](0003-scoped-jailbreak.md) | Jailbreak only while needed, plus an in-app Exit through the system launcher | Accepted, pending console validation |

Add a new file for each further decision (`0003-short-title.md`). Do not rewrite an accepted record; supersede it with a new one.
