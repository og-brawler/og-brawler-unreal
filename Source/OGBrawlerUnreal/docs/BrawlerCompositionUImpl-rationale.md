<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: PhysicsBackendUImpl.h -- deleted by og-session-runtime task 31 (the brawler's engine seam header: its binding concept and the EngineTraits and EngineBinding aliases moved to the top of BrawlerSessionTraitsUImpl.h, its rationale with it); kept in the history -->
<!-- lint-external-ref: BrawlerSystemList -- retired member list template: replaced by og-simulation's SystemList in og-ue-simulationcomponentandmanagersplit task 36; named in §2's record of that change -->
<!-- lint-external-ref: BrawlerSimulatables -- retired re-export: deleted from AOGBrawlerSimulationManager by og-ue-simulationcomponentandmanagersplit task 24a; the table of §2 is task 81's -->
<!-- lint-external-ref: BrawlerNetSync -- retired re-export: deleted from AOGBrawlerSimulationManager by og-ue-simulationcomponentandmanagersplit task 24a; the table of §2 is task 81's -->
<!-- lint-external-ref: BrawlerIntegrationExecFor_UE -- retired re-export: deleted from AOGBrawlerSimulationManager by og-ue-simulationcomponentandmanagersplit task 24a; the table of §2 is task 81's -->
<!-- lint-external-ref: BrawlerIntegrationExec -- retired re-export: deleted from AOGBrawlerSimulationManager by og-ue-simulationcomponentandmanagersplit task 24a; the table of §2 and the history of §1 are task 81's -->
<!-- lint-external-ref: IntegrationLayerType -- retired alias: deleted from AOGBrawlerSimulationManager by og-ue-simulationcomponentandmanagersplit task 24a -->
<!-- lint-external-ref: BrawlerStorage -- retired re-export: deleted from AOGBrawlerSimulationManager by og-ue-simulationcomponentandmanagersplit task 24b (it typed one of the feed's const bridges); the table of §2 is task 81's -->
<!-- lint-external-ref: BrawlerInputResolution -- retired re-export: deleted from AOGBrawlerSimulationManager by og-ue-simulationcomponentandmanagersplit task 24b (it typed one of the feed's const bridges); the table of §2 is task 81's -->
<!-- lint-external-ref: BrawlerReconciliation -- retired re-export: deleted from AOGBrawlerSimulationManager by og-ue-simulationcomponentandmanagersplit task 24b (it typed one of the feed's const bridges); the table of §2 is task 81's -->
<!-- lint-external-ref: BrawlerHitDetectionSystem -- RETIRED name: the hit detector's alias (the manager's re-export, then the hook class's private alias, then a local alias in og-brawler's BrawlerSessionGame::emplaceSystems), deleted by og-brawler-feature-separation task A10b. It must NOT resolve -->
<!-- lint-external-ref: BrawlerSystemsExec -- RETIRED name: the Unreal manager's alias of the systems executor (until og-ue-simulationcomponentandmanagersplit task 24a); the order assert's message named it until og-brawler-feature-separation task A10b deleted the assert. It must NOT resolve -->
<!-- lint-external-ref: brawlerHitDetection::firesBefore -- RETIRED by og-brawler-feature-separation task A10b: og-brawler's order helper, replaced by og-simulation's declared order; named in history. It must NOT resolve -->
<!-- lint-external-ref: firesBefore -- RETIRED by og-brawler-feature-separation task A10b: og-brawler's order helper, replaced by the FiresBefore and Requires each detection system declared to og-simulation from A10b until P5 (og-simulation retired both in P7); named in history. It must NOT resolve -->
# `BrawlerCompositionUImpl` — rationale

Companion to `Source/OGBrawlerUnreal/BrawlerCompositionUImpl.h` (og-simulationscheduler-withjolt task
81). Prohibitions: `BrawlerCompositionUImpl-guards.md`. Since og-brawler-bevy task 1 the header is Unreal's
instantiation of og-brawler's `BrawlerComposition` (`OGBrawler/BrawlerComposition.h`) and an assert on its `Manager`
(§5; the order fence of three asserts until og-brawler-feature-separation task G2c deleted two);
what the composition holds and why is og-brawler's `BrawlerComposition-rationale.md`. This file keeps the Unreal
history. The class that owns the members these aliases type is og-sim-session's `SessionRuntime` since
og-session-runtime task 31, held by `UESimulationSession<BrawlerSessionTraitsUImpl>` as its runtime and naming them through
`BrawlerSessionTraitsUImpl::Composition`; `UESimulationSession` owned them from og-ue-simulationcomponentandmanagersplit
task 24a (`UESimulationSession-rationale.md` §2, in OGSimulationUnreal's docs), and `AOGBrawlerSimulationManager` before
(`OGBrawlerSimulationManager-rationale.md` §2).

---

## 1. Why the header exists

The brawler's composition (the simulatable pack, the storage, the three peers, the integration and
systems executors and the manager built from them) was a chain of private aliases inside
`AOGBrawlerSimulationManager`. A class declared outside the UImpl could not name any of them. Three
consumers need to:

* **The task-54 review, finding A1.** The Jolt step driver was then a `SimulationStepDriver` over
  `ManagerType`, `JoltWorld`, `BrawlerIntegrationExec` and the brawler's step hooks (since task 88 over the
  manager, the world and the hooks; since og-tickdriver task 8 it is og-simulation's tick driver's own member,
  over its `TickDriverStepHooks`). Its first
  and third arguments were private to the UImpl, so the driver and the hooks had to stay UImpl members
  instead of moving to the frame host. The review accepted that as a real type cycle.
* **Task 83 (the backend split).** It moves the Jolt host, step driver included, out of the UImpl into
  its own class. That class must spell the driver's type, so it must name the manager and the
  integration executor without the UImpl.
* **og-tickdriver, design D2.** Its tick driver is templated on a game traits type. D2 resolves the same
  A1 cycle by moving the brawler aliases into a traits header; this header is that move, and it
  absorbs og-tickdriver's draft task 10.

Since og-brawler-bevy task 1 the chain itself is og-brawler's (§5): a host outside Unreal needs it too, and og-brawler
cannot include an Unreal header. This header still gives the three consumers above their one name,
`BrawlerCompositionUImpl`.

## 2. What it holds

Since og-brawler-bevy task 1: `using BrawlerCompositionUImpl = BrawlerComposition<EngineTraits>;` and one `static_assert`,
on `Manager` (§5; three until og-brawler-feature-separation task G2c). The members are the instantiation's, in
og-brawler's order, and og-brawler's `BrawlerComposition-rationale.md` §2 says what each is; only the alias's name
reaches file scope here (og-brawler's `⛔G-01`).

Until that task `struct BrawlerCompositionUImpl` held the member aliases itself, two of them alias templates
(`IntegrationExecFor` and the systems' expander `SystemsExecFor`), and one `static_assert` (§4).
og-ue-simulationcomponentandmanagersplit task 35 added a member list template, `BrawlerSystemList`, and a struct expander;
task 36 replaced them with og-simulation's `SystemList` and the alias template. It was a struct and not a namespace so that
the whole composition can be passed as **one template argument**, which is what a traits type (D2) is.

| `AOGBrawlerSimulationManager` re-export | `BrawlerCompositionUImpl` member |
|---|---|
| `BrawlerSimulatables` | `Simulatables` |
| `BrawlerStorage` | `Storage` |
| `BrawlerNetSync` | `NetSync` |
| `BrawlerInputResolution` | `InputResolution` |
| `BrawlerReconciliation` | `Reconciliation` |
| `RenderSnapshot` | `RenderSnapshot` |
| `BrawlerIntegrationExecFor_UE` | `IntegrationExecFor` |
| `BrawlerIntegrationExec` | `IntegrationExec` |
| `BrawlerHitDetectionSystem` | `HitDetectionSystem` |
| `BrawlerSystemsExec` | `SystemsExec` |
| `ManagerType` | `Manager` |

The UImpl kept every old name as a one-line re-export of the member, so none of its member
declarations or uses changed (the table is task 81's). Since og-ue-simulationcomponentandmanagersplit task 24b it kept two, the ones its own code
still named: `BrawlerHitDetectionSystem` and `ManagerType`, which the two role branches of `BeginPlay` named in their emplaces.
Since task 27b it keeps none: the start-up is the session's, which names its own manager type, and
`BrawlerHitDetectionSystem` became the private alias of the hook class `BrawlerSessionGameUImpl`, whose `emplaceSystems` named
it, then (og-brawler-bevy task 1) a local alias in og-brawler's `BrawlerSessionGame::emplaceSystems`, until og-brawler-feature-separation task A10b
deleted it with the composition's hit detector member: the two detection systems are listed in `Systems` since.
Task 24a
deleted six with the members they typed, which are the session's, and kept five; task 24b deleted three more, the
storage, input-resolution and reconciliation re-exports, which typed the feed's four const bridges and went with them.
The other nine rows of the table are history. `IntegrationLayerType` was the
UImpl's own alias of `BrawlerIntegrationExec` until task 24a, and the Jolt-only step-driver alias stayed in the UImpl until task 83 moved it
(og-tickdriver task 8 replaced it with `TickDriverBackendUImpl`'s tick-driver alias, over the game binding
BrawlerTickDriverGameUImpl; over og-sim-session's `SessionTickGame` since og-session-runtime task 26).

The single source of truth (`Simulatables`), the two bind wrappers, the firing order and the 6 in `RenderSnapshot` moved with
the chain; they are og-brawler's `BrawlerComposition-rationale.md` §2.

**No backend switch.** The adapter types come from the configuration's `EngineTraits`, which `BrawlerSessionTraitsUImpl.h` names since
og-session-runtime task 31 (`PhysicsBackendUImpl.h` before, which held the switch until
og-session-runtime task 3 removed it), so this header never had an `OG_PHYSICS_BACKEND_CHAOS` of its own. Since og-brawler-bevy
task 1 it hands that `EngineTraits` to og-brawler's template as its argument. It does not include `OGBrawlerSimulationManager.h`;
the dependency runs the other way.

## 3. The compile-time checks

* **Unreal keeps the pre-move manager type (og-brawler-bevy task 1).** The `Manager` assert in this header: §5. Until
  og-brawler-feature-separation task G2c two more asserts there, the order fence, spelled out the systems list and its
  executor; since G2c the list's one pin is og-brawler-tests' `BrawlerCompositionTest.cpp`, for every engine (§5).
* **Detection fires before routing.** og-simulation checks it for every instantiation (`BrawlerComposition-rationale.md`
  §3). Since og-brawler-feature-separation task P5 the order follows from the data: each of og-brawler's two detection
  systems' pre hooks writes the reported-hits slice routing's pre hook owns, so og-simulation's timeline refuses a
  list with routing first, or without it. From task A10b until P5 each detection system declared `FiresBefore` and
  `Requires` naming routing. Until A10b it was the `brawlerHitDetection::firesBefore` `static_assert` under
  `SystemsExec`, moved here from the UImpl with its message unchanged. The message named `BrawlerSystemsExec`, the UImpl's re-export of `SystemsExec`.
  Task 81 swapped the two systems in `SystemsExec` and saw the assert fail. From og-brawler-bevy task 1 the assert was a
  member of og-brawler's `BrawlerComposition` with the same message, checked for every instantiation, until A10b deleted
  it with its helper.
* **The session's manager is this manager.** Since og-ue-simulationcomponentandmanagersplit task 24a the session's `compositionContractsHold` (og-sim-session's
  `SessionRuntime::compositionContractsHold` since og-session-runtime task 31, the Unreal session's before)
  asserts that the session's private `ManagerType` (this struct's `Manager`; since task 34 the session spells it as
  og-simulation's `SimulationManager` over its own aliases and asserts it equal to `Manager`, and before that it was its
  traits' `Composition::Manager`) is the
  tick-driver binding's `Manager` (`BrawlerSessionHooksUImpl`, which names this struct's member; BrawlerTickDriverGameUImpl
  until og-session-runtime task 26, since when the session compares it through its backend's `TickGame::Manager`). Until task 24a
  `compositionContractsHold()` in `OGBrawlerSimulationManager.h` asserted `std::is_same_v<ManagerType,
  BrawlerCompositionUImpl::Manager>`. It has to be inside the class,
  because `ManagerType` is private. A host outside the UImpl (task 83) names the manager through this
  struct; if `ManagerType` drifted to another `SimulationManager` instantiation, that host would type
  its driver over a different manager than `m_manager`. Task 81 pointed `ManagerType` at another
  instantiation and saw the assert fail.
* **The session's core systems are og-simulation's (task 34).** The session asserts that its `Storage`,
  `Reconciliation`, `InputResolution`, `NetSync` and `ManagerType` are this struct's `Storage`, `Reconciliation`,
  `InputResolution`, `NetSync` and `Manager` (user ruling 2026-10-24: the session requires og-simulation's own core
  systems), and the brawler's traits assert the rows of their core-system map against this struct's aliases
  (`BrawlerSessionTraitsUImpl-rationale.md` §4). An alias here that names another type fails the build.
* **The session's executors are og-simulation's (task 35).** The session spells `IntegrationExec` and `SystemsExec`
  itself, from this struct's `Simulatables` and `Systems` and its traits' `StaticData` and `EngineTraits`, and asserts
  that each is this struct's `IntegrationExec` and `SystemsExec` (`UESimulationSession-rationale.md` §14, in
  OGSimulationUnreal's docs). Because both are built from the same list, a reordered `Systems` list changes both and
  passes that row; og-simulation's assert of each detection system's declared order is what fails it when a detection
  system no longer precedes routing (§4; the `firesBefore` assert above until og-brawler-feature-separation task A10b).

## 4. The systems list (og-ue-simulationcomponentandmanagersplit tasks 35 and 36)

Since og-brawler-bevy task 1 the list is og-brawler's `BrawlerComposition::Systems` (`BrawlerComposition-rationale.md` §4,
present tense); this section is its history in this header. The order fence of §5 pinned it at the Unreal site until
og-brawler-feature-separation task G2c; since then og-brawler-tests' `BrawlerCompositionTest.cpp` is its one pin (§5).

**What changed.** Until task 35 `SystemsExec` was spelled directly: `SimulationSystemsExecutor<Simulatables,
simulatableBrawler::StaticData, HitDetectionSystem, brawlerHitRouting::System, brawlerRingout::ScoreSystem>`. Since task
35 the struct declares its systems once, in their firing order, as `Systems`, and `SystemsExec` is built from it: the
same `SimulationSystemsExecutor` over the same three systems in the same order. Since task 36 the list is og-simulation's
`SystemList` (`SimulatableList.h`), `Systems = SystemList<HitDetectionSystem, brawlerHitRouting::System,
brawlerRingout::ScoreSystem>`, and `SystemsExec` is `apply_t<SystemsExecFor, Systems>`, the shape of `IntegrationExec`
(§2). Task 35's game-side list template and its partially specialized expander struct are gone; the type is unchanged
(the session's row and the traits' row both compare it). The session spells its own `SystemsExec` from `Systems`
(`UESimulationSession-rationale.md` §14, in OGSimulationUnreal's docs), so a game hands the session its list, not an
executor.

**The fourth system (og-input-latency task 2d, 2026-11-11).** `Systems` ends with `brawlerRingout::RespawnSlotSystem`
(`BrawlerRingoutRespawnSystem.h`, og-brawler): `SystemList<HitDetectionSystem, brawlerHitRouting::System,
brawlerRingout::ScoreSystem, brawlerRingout::RespawnSlotSystem>`. It is `AuthorityOnly`. It moves a respawn off a spawn
point another character occupies, by rewriting the wire-carried `brawlerRingout::InitialConditions::spawnSlot` in its
`preIntegrate` (the respawn tick) and `postIntegrate` (the death tick). Its position in the list is free: no other
system reads or writes `spawnSlot`, and the score system reads only the ring-out `State` and `DerivedState`, which it does
not write. The golden harness (`GoldenTraceScene.h`, og-brawler-tests) carried the same four systems in the same order (and
takes the composition's own executor since og-brawler-feature-separation task A10b).

**Why og-simulation's `SystemList`, not `SimulatableList`.** `SimulatableList` is the simulatable pack: the systems
executor takes the simulatables through it, and its `IsSimulatableList` concept gates the list
`SimulationObjectStorage::projectTo` takes (until og-brawler-feature-separation task P7, which retired that shape, it also
gated each system's `RequiredSimulatables`). A list of systems spelled as a `SimulatableList` would model that concept and read
as a list of simulatables, so task 35 declared a minimal list of the brawler's own that carried the pack and nothing else (lead
ruling, 2026-10-24). Task 36 moved that marker into og-simulation as `SystemList`, beside `SimulatableList` and `apply`, with
its own `apply` specialization (lead ruling, 2026-10-24); `SimulatableList.h` asserts that `SystemList` does not model
`IsSimulatableList`.

**Why inside the struct.** Only the struct's name reaches file scope (`⛔G-01`), so the expander `SystemsExecFor` is a
member alias template, as `IntegrationExecFor` is.

**`SystemsExecFor` is the systems' bind wrapper.** Like `IntegrationExecFor` (§2), it fixes the executor's leading
parameters (the simulatable list and the static data), and `apply_t` applies the list's pack to it. Task 35 could not
use `apply_t`, which then unpacked only a `SimulatableList`; the `apply<F, SystemList<Ts...>>` specialization is what
lets it.

**The order.** Firing order is template order (§2), so the list's order is the order the systems fire in. Since
og-brawler-feature-separation task A10b a list that puts routing before either detection system fails og-simulation's declared-order
assert (`BrawlerComposition-rationale.md` §3); until then it failed the `firesBefore` assert, which read `SystemsExec`. Any
other order of the list is the game's choice (the user's ruling, 2026-10-24: a game chooses its systems and their order)
and is checked by no row: the session's row compares two types built from the same list.

**The ruling (user, 2026-10-24).** A game also uses og-simulation's own integration executor and systems executor; it
chooses the systems and their order, its static data, its engine (through its traits) and its physics backend.

## 5. og-brawler-bevy task 1: the composition moves to og-brawler

**What moved.** The includes and the struct moved to og-brawler's `OGBrawler/BrawlerComposition.h`: first verbatim (step (a)),
then (step (b)) as `template <typename EngineTraitsT> struct BrawlerComposition`, whose four `EngineTraits::` names became
`typename EngineTraitsT::`. The `firesBefore` assert and G-01 went with it (this file's G-01 is retired; og-brawler's G-01 is
its successor). The brawler's systems' emplace moved with it, from `BrawlerSessionGameUImpl::emplaceSystems`'s body to og-brawler's
`BrawlerSessionGame::emplaceSystems<CompositionT>`, which the Unreal hook calls with `BrawlerCompositionUImpl`
(`BrawlerSessionGameUImpl-rationale.md` §10).

**What stayed.** The header keeps its name, its include path and its role: `BrawlerSessionTraitsUImpl.h` and
`OGBrawlerSimulationManager.h` include it, and `BrawlerSessionTraitsUImpl::Composition`, the traits' core-system asserts and
`BrawlerSessionGameUImpl`'s two hooks name `BrawlerCompositionUImpl` as before.

**`using`, not a derived struct.** `BrawlerCompositionUImpl` is an alias, so it and `BrawlerComposition<EngineTraits>` are one
type, and `Composition::Manager`, `::SystemsExec` and `::Systems` are the instantiation's own members. A
`struct BrawlerCompositionUImpl : BrawlerComposition<EngineTraits> {}` would have been a second type with the same members. No
file declares `BrawlerCompositionUImpl` ahead of its definition (a forward declaration of a struct would not compile against an
alias), so the alias keeps every existing spelling compiling.

**The order fence (og-brawler-bevy task 1 until og-brawler-feature-separation task G2c).** Three `static_assert`s compared
the instantiation with the composition spelled out as it was before the move, with the hit detection split into two
systems since og-brawler-feature-separation task A10b; G2c deleted the first two:

| assert | spelled out |
|---|---|
| `Systems` (deleted by G2c) | `SystemList<brawlerRadial::HitDetectionSystem<EngineTraits::BodyAdapter, EngineTraits::QueryAdapter>, brawlerProjectile::HitDetectionSystem<EngineTraits::BodyAdapter, EngineTraits::QueryAdapter>, brawlerHitRouting::System, brawlerRingout::ScoreSystem, brawlerRingout::RespawnSlotSystem>` |
| `SystemsExec` (deleted by G2c) | `SimulationSystemsExecutor<SimulatableList<SimulatableBrawler>, simulatableBrawler::StaticData, …>` over the same five systems |
| `Manager` (kept) | `SimulationManager<SimulationIntegrationExecutor<simulatableBrawler::StaticData, EngineTraits::BodyAdapter, EngineTraits::QueryAdapter, SimulatableBrawler>, SimulationNetSync<SimulatableBrawler>, SimulationInputResolution<SimulatableBrawler>, SimulationReconciliation<SimulatableBrawler>, BrawlerCompositionUImpl::SystemsExec, SimulationObjectStorage<SimulatableBrawler>, simulatableBrawler::StaticData>` |

Until A10b the first row was the four systems, one hit detection system over the two adapters first, and the second was the
executor over them; each assert's message said so. The third names `BrawlerCompositionUImpl::SystemsExec`, which the second
pinned until G2c, so the executor was spelled once. The fence kept any change to Unreal's systems, their order or the
manager's arguments from passing silently: og-simulation's declared-order assert saw only each detection system against
routing (`firesBefore` saw only detection against routing until A10b), so a swap of the two detection systems passed it
and failed the fence. *Seen failing (task 1):* the score and respawn-slot systems swapped in og-brawler's list (the first two
asserts fail, `firesBefore` holds); routing before detection (`firesBefore` and the first two fail); the manager's net-sync and
input-resolution arguments swapped (the third fails). *The fence's premise, measured (task 1):* the pre-move struct, verbatim
from this header before step (a) and renamed, compiled beside the alias, and each of its eleven members is the same type as
`BrawlerCompositionUImpl`'s; with that struct's list reordered, the comparison fails on `Systems`, `SystemsExec` and `Manager`.

**Since og-brawler-feature-separation task G2c (user ruling, 2026-12-17).** Unreal registers no system, yet the `Systems`
and `SystemsExec` asserts spelled the brawler's systems out in full, so every system added, removed or reordered edited
this header (og-brawler-feature-separation task X1 had to). G2c deleted both and kept `Manager`: it names no system and
still pins the pack, the three peers, the storage and the argument order. Its `BrawlerCompositionUImpl::SystemsExec`
argument is the composition's own executor, which no assert here pins any more; its message says where the list is
pinned. The list's one pin is og-brawler-tests' `BrawlerCompositionTest.cpp`: its `static_assert` compares og-brawler's
`Systems`, instantiated over that test's two Jolt adapter aliases, with the five systems in their order, and
`BrawlerComposition` spells the list once for every engine traits type.

**Coverage since G2c.** Any reorder fails that assert, which stops the `OGBrawlerTests` build (the test's translation
unit includes no Unreal header) and so every og-brawler `[@og]` run. An Editor-only build no longer catches a reorder
that keeps each detection system before routing; og-brawler-bevy's C++ build, which spells no systems list, never did.
Routing listed before a detection system, or left out, still fails og-simulation's timeline check in every build, the
Editor's included (og-brawler's `BrawlerComposition-rationale.md` §3). *Seen (G2c):* with the two detection systems
swapped in og-brawler's `Systems`, `OGBrawlerTests` stopped on that assert, and the `OGBrawlerUnrealEditor` target
built (rc 0; its unity unit holding the composition's users recompiled against the swapped list).
