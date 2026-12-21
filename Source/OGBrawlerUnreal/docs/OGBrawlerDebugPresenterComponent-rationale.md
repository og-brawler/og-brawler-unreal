<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `UOGBrawlerDebugPresenterComponent` — rationale

Companion to `Source/OGBrawlerUnreal/OGBrawlerDebugPresenterComponent.h` and `.cpp`. The prohibitions are in
`OGBrawlerDebugPresenterComponent-guards.md`. The presenter interface, the registry and the console variable
`og.Brawler.Presenter` are og-brawler-ue's `OGBrawlerPresentationUnreal` module (its `OGBrawlerPresentationUnreal-rationale.md`).

## 1. What it is

The **`debug` presenter**: the brawler's procedural body, its tint and its facing, drawn through the presenter
interface. Until it moved here, the same code was part of `AOGBrawlerUECharacter`: the `HumanoidMesh` subobject, its
material and tint, `RebuildHumanoidMesh` and the facing block of `Tick`. It moved without changing the look.

* **The presenter**, `UOGBrawlerDebugPresenterComponent::Presenter()`, is a function-local static `IOGBrawlerPresenter`
  with id `debug` and priority 0. `FOGBrawlerUEModule::StartupModule` registers it and `ShutdownModule` unregisters it
  (`OGBrawlerUnreal-rationale.md`). With no other presenter registered, `auto` chooses it.
* **Its `CreateFor`** creates one `UOGBrawlerDebugPresenterComponent` with the pawn as its outer, named from
  `DebugPresenter` and made unique on the pawn: a switch creates the new component while the destroyed one may still
  hold its name until garbage collection.
* **The character** owns the component: it creates it, calls `Present` every frame and pushes the tint
  (`OGBrawlerUECharacter-rationale.md` §4). `Present` only keeps the record's facing, which a brawler without live
  input turns to; the turn itself runs from the component's own tick (§4, §5).

## 2. The component and its mesh

The registry attaches the component to the character's capsule at an identity relative transform and registers it.
`OnRegister` then creates the body: a `UProceduralMeshComponent` named `HumanoidMesh` (made unique on the pawn), attached
to this component, without collision or overlap events, registered, and built by `RebuildHumanoidMesh`. `OnRegister`
runs again whenever the component is re-registered, so the mesh is created only while there is none.
`OnComponentDestroyed` destroys the mesh, so a presenter switch leaves no body behind.

The character's subobject was attached to the capsule itself; this mesh is attached to a component that sits at the
capsule's origin with no rotation or scale, so its relative location below is the same one, and its world placement is
the same.

**The mesh's height.**

> [movement-sim task 15] THE CAPSULE HOVERS NOW, so the feet no longer sit at
> `-CapsuleHalfHeight`. `brawlerMovementSimulation`'s hover servo holds the capsule
> CENTRE at `rideHeight` above the surface, so the mesh must drop by the half-height AND
> the ride height for the feet to touch the ground.
> ⚠ THE 10.f MIRRORS `m_movementStaticData.rideHeight` (`SimulatableBrawlerTypes.h`, the
> one place it is authored) exactly as the 42/96 capsule dimensions mirror
> `InitCapsuleSize` above — the sub-simulation is engine-free and cannot read this file,
> so the pairing is maintained by hand. CHANGE BOTH TOGETHER or the character walks with
> its feet 10 cm into, or 10 cm above, the floor.

Verified: `SimulatableBrawlerTypes.h` passes `/*rideHeight=*/ 10.f`. Guard G-01. A `static_assert` was not possible:
`rideHeight` is a constructor argument of a runtime-built `StaticData`, not a `constexpr` this file can read.

The half height is read from the capsule this component is attached to (`GetUnscaledCapsuleHalfHeight`, 96 from the
character's `InitCapsuleSize`), as the character's constructor read its own capsule. If the attach parent is not a
capsule, an `ensureMsgf` reports it and the mesh drops by the ride height only.

**The sections** are three ellipsoids from `humanoidVisualizationDefaults::buildDefault()` (head, torso, legs), 12 by 16
segments, built by `HumanoidMeshBuilder` (`HumanoidMeshBuilder-rationale.md`). The base material is the engine's
`BasicShapeMaterial`, found once in the constructor by `ConstructorHelpers::FObjectFinder`; if it is missing, the
engine's default surface material.

## 3. The tint

The component does not know the brawler's id. It keeps `BrawlerColor`, white until set, and `SetBrawlerColor` stores a
colour and applies it. The character calls `SetBrawlerColor(GetBrawlerColor())` from its `ApplyBrawlerColor`, at the
moments it always tinted: after creating a presenter (where the mesh used to be rebuilt), when the id replicates in on a
client, and when the authority assigns the id (`OGBrawlerUECharacter-rationale.md` §5, `OGBrawlerUECharacter-guards.md`
G-22). The colour itself, from the sim id, is unchanged.

> The one dynamic instance the tint is written to. Created lazily because
> RebuildHumanoidMesh() re-applies the BASE material to every section.

The dynamic instance's outer is this component (it was the character).

> ⛔ MUST BE LAST. Every createSection above sets the BASE material, so a rebuild
> silently reverts the brawler tint. This re-applies it. Do not move this above
> the sections, and do not drop it when adding a fourth section.

Dropping the call is guard G-02. **Moving it above the sections** is an ordering prohibition, which a tag cannot stop,
so it lives here with no tag: the call must stay after the last `createSection`, including any section added later.

> `Color` is BasicShapeMaterial's vector parameter. A wrong name here fails
> SILENTLY — the mesh renders in the base tint and nothing logs — so it is
> named once, at this single write site, rather than being spread around.

Guard G-03.

> RebuildHumanoidMesh() re-applies the BASE material to every section, so the
> MID must be re-applied after any rebuild, not just once at possession.

The tint is first applied when the sim id is known, not at possession (`OGBrawlerUECharacter-rationale.md` §5). The
point about rebuilds is unchanged. On a presenter switch back to `debug`, the new component is built white and the
character pushes the brawler's colour right after creating it, in the same frame.

## 4. The facing: `TurnToAim`

`TurnToAim` turns the mesh to the brawler's aim. The component's `TickComponent` calls it every frame from the first,
record or not (§5).

**A brawler without live input turns to the record's `facing`.** `Present` keeps it as a direction, `PresentedFacing`
(`Input.facing` applied to `simFrame::kForward`), and `TurnToAim` uses it when the input collection has no input component.
The record's facing of such a brawler is the aim of its newest relayed input, or og-brawler's facing rule while nothing has
been relayed (`BrawlerPresentation-rationale.md` §6), so the humanoid turns with its aim indicator. Until the first
`Present`, and on a dedicated server, which never gets one, `PresentedFacing` is `simFrame::kForward`. Before 2026-12-21
the humanoid of a remote brawler always faced `simFrame::kForward`.

**A brawler with live input keeps the facing it had, from the same aim.** `TurnToAim` runs the code the character's
`Tick` ran before the move, unchanged: the aim is `buildAimDirection()` of the pawn's input collection, and the same
flatten, 1e-3 threshold, fallback to Unreal +Y and `dMathUtil::getRotationMatrix` turn the mesh. `buildAimDirection()`
is called first and unconditionally, as it was. The input collection is the owner's
`UOGBrawlerInputCollectionComponent`, found in `OnRegister`; without one, `TurnToAim` leaves the mesh as it is.

**Why a brawler with live input does not use the record's `facing`.** The record holds the facing as a rotation about
`simFrame::kTurnAxis`, `facingRotationOf(horizontalFacingOf(aim))`, and no field of it carries the 3D aim (the intent's
`aimWorld` is a planar projection). Turning the mesh from that rotation is a different computation. A temporary probe on
2026-12-20 computed both:

* in a two-client run every frame was bit-equal, local and remote (about 5,600 frames each);
* over 100,000 random horizontal aims 64 % were bit-equal and the largest difference was 0.087° of yaw. The quaternion
  round trip moves the direction by a few float ulps, and the `acos` in `getRotationMatrix` magnifies that near the
  mesh's default forward and its opposite;
* an aim within 1e-3 of vertical (only a look scheme with the camera straight down gives one) would face
  `simFrame::kForward`, og-brawler's `horizontalFacingOf` fallback, 90° from the Unreal +Y the code below keeps.

Moving a brawler with live input onto the record's facing would change those cases, and is not done here. A brawler without
live input has no older facing to keep.

**The facing crosses the frame edge (og-sim-metres-yup task 8).** The aim is in og-simulation axes. The humanoid mesh
is UE-native data (design ruling Q6): its default forward `(0, 1, 0)` and the rotation built from it are UE-frame maths.
So `TurnToAim` converts the aim with `ueFrame::directionToUe` (narrowed back to `glm::vec3` by `ueNative::toGlm`)
before `dMathUtil::getRotationMatrix`, and the rotation reaches the mesh through `ueNative::toFTransform`. In the Y-up
frame `directionToUe` maps the og direction `(x, y, z)` to Unreal's `(−z, x, y)`, exactly (a direction has no length
factor). The statement sits inside this file's `OGSIM_OPTIMIZE_OFF` span, as it did in the character's.

**The facing is a yaw about Unreal +Z (og-sim-metres-yup task 26b).** `TurnToAim` builds `ueHorizontalAim` from the
Unreal-frame aim with its Z (vertical) component set to 0, and turns the mesh toward that direction, renormalized.
When its length is not above `kMinHumanoidFacingHorizontalLength` (1e-3: a direction straight up or down, or a NaN
length), the facing stays `humanoidDefaultForward` and the rotation is the identity. `humanoidTurnAxis` (Unreal +Z) is
passed as `getRotationMatrix`'s `antiparallelAxis`, so a direction exactly opposite the default forward turns π about +Z.
- **Why.** The mouse aim carries float noise in its horizontal and its vertical component alike. At camera yaw exactly 0
  with the cursor on the character's pixel row, the aim is Unreal ≈ `(−3.0e-7, −1, 2.0e-7)`. Both residuals are the same
  size, so the shortest-arc rotation from `(0, 1, 0)` turned ≈ π about the tilted axis
  `normalize(cross((0, 1, 0), aim))` ≈ `(0.547, 0, 0.837)`, and the mesh lay on its side. The code before og-sim-metres-yup
  gave the same quaternion on that input, so the defect was older than that initiative.
- **After the flatten** the cross product is `(0, 0, −x)` for a horizontal direction `(x, y, 0)`. The axis is ±Z and the
  rotation a yaw for every direction. When `x` is 0 the cross is zero and `getRotationMatrix` returns the identity
  (direction along `(0, 1, 0)`) or the half turn about `humanoidTurnAxis` (direction along `(0, −1, 0)`).
- **Measured** by task 26b on the 274 distinct aims both clients logged in a recorded session (3,086 frames, nearly all
  at camera yaw 0): with that code every quaternion has x = y = +0; the code before it tilted 34 of them by more than
  1e-3.
- **Visual only.** No code reads the mesh's rotation back, and the mesh has no collision.

The mesh's rotation is a world rotation (`SetWorldRotation`), as it was: the capsule's own rotation does not turn it.

## 5. When the facing runs, and on which peers

* **Every peer** creates the component and its mesh in the character's `PostInitializeComponents`, as every peer
  created the subobject in the constructor: clients, a listen server and a dedicated server. A dedicated server renders
  nothing, but it builds the mesh, as before.
* **Every frame, from the first**, on every peer, the component ticks and calls `TurnToAim`, as the character's `Tick`
  turned the mesh every frame before the move. It does not wait for a presentation record: the character calls `Present`
  only once a record exists, and a dedicated server builds none.
* **The same point in the frame.** `OnRegister` puts the component's tick in the owner's tick group and makes the
  owner's actor tick its prerequisite, so it runs right after the character's `Tick`, where the facing block ran.
  The aim it reads is unchanged in between: `updateGameThreadCache`, called from that `Tick`, and the input callbacks,
  dispatched in the controller's tick before the pawn's, are its only writers. The character calls `Present` in that
  `Tick`, so the facing of a brawler without live input is this frame's record's too.
* **Measured** on 2026-12-20 in one join (server and two clients) with the code before the move and with this code:
  each brawler's first turn fell in its first tick on every peer, and every frame after it turned the mesh, in both.
* `DeltaSeconds` is not used: the facing is not smoothed. A brawler without live input keeps its last record's facing in a
  frame without one.
