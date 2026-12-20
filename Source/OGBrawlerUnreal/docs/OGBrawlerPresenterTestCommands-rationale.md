<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: IConsoleManager::ProcessUserConsoleInput -- Unreal Engine console method (HAL/IConsoleManager.h), outside every scan root -->
# `OGBrawlerPresenterTestCommands` — rationale

Companion to `Source/OGBrawlerUnreal/OGBrawlerPresenterTestCommands.h` and `.cpp`. No guards document: nothing in either
file carries a tag.

## 1. What it is for

Two development console commands that prove the presenter switch (og-brawler-ue's `OGBrawlerPresentationUnreal-rationale.md`
§5) in a run, with nothing typed into a console:

| command | what it does |
|---|---|
| `og.Brawler.PresenterTest.Register` | registers the empty presenter `test`, priority 1. Its `CreateFor` returns `nullptr`, so a brawler under it has no presenter component and draws no body. A second call logs a warning and does nothing. |
| `og.Brawler.PresenterTest.Schedule <seconds>:<command>\|<seconds>:<command>\|…` | runs each console command that many seconds after the schedule command itself, in order of time, through `IConsoleManager::ProcessUserConsoleInput`. Each run logs `[PresenterTest.Run] at=… command=…`. A malformed item refuses the whole schedule with `[PresenterTest.Schedule] refused item`. A new schedule replaces the one pending. |

`-ExecCmds` runs its commands on the first frames, before any brawler exists, so it cannot switch the presenter of a
brawler by itself. The schedule waits until they exist. A switch run passes, for example:

```
-ExecCmds="og.Brawler.PresenterTest.Schedule 30:og.Brawler.Presenter debug|36:og.Brawler.PresenterTest.Register|42:og.Brawler.Presenter auto|48:og.Brawler.Presenter nope|54:og.Brawler.Presenter debug"
```

* Before 30 s only `debug` is registered, so `auto` chooses it.
* At 30 s an accepted change re-creates every brawler's component with the same presenter.
* At 42 s `auto` chooses `test`, the higher priority: every brawler loses its body.
* At 48 s an unknown id is refused, with the registered list, and nothing is re-created.
* At 54 s `debug` comes back.

The log lines of the registry (`[Presenter.Select]`, `[Presenter.Refused]`, `[Presenter.Destroy]`,
`[Presenter.Create] … presenterComponents=…`) show each step.

## 2. Out of Shipping, and off by default

Everything in the `.cpp` and the header's declaration sits inside `#if !UE_BUILD_SHIPPING`, and so does the game module's
call to `presenterTestCommands::shutdown`: a Shipping build has neither the commands nor the `test` presenter.

In other builds nothing happens until a command runs. The `test` presenter is registered only by
`og.Brawler.PresenterTest.Register`, never by a default run; the schedule's ticker exists only while commands are
pending. `presenterTestCommands::shutdown`, from the game module's `ShutdownModule`, removes a pending schedule and
unregisters `test` if it was registered.

The `test` presenter has no component class of its own. The header tool reads a reflected class's preprocessor
conditions from a fixed set (`WITH_EDITOR`, `WITH_EDITORONLY_DATA`, `WITH_TESTS` and a few others), and
`UE_BUILD_SHIPPING` is not one of them, so a component class could not sit inside the same `#if`; an empty presenter
needs none.
