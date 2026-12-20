<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `OGBrawlerDebugPresenterComponent.h` and `.cpp` — guards

The prohibitions of the `debug` presenter's component. Each entry has an **opaque, stable id**. In the source, a single
line `// ⛔G-nn  docs/OGBrawlerDebugPresenterComponent-guards.md` sits directly above the statement where the forbidden
edit would be typed.

**If this file and the source disagree, the source is authoritative and this file is stale.**

⛔ **An id is never reused.** A guard that is deleted, or that becomes a compile-time or run-time check, moves to a
retired section and its number is spent forever.

⭐ The join is machine-checked in both directions by this repository's guard-tag lint. ⚠ It checks that an entry EXISTS,
never that its text is TRUE.

All three entries moved here with their sites when the humanoid mesh left the character
(`OGBrawlerUECharacter-guards.md` §R: G-06, G-07 and G-13 retired, moved here). Their text is that file's, re-pointed
to the new site. Orientation and history live in `OGBrawlerDebugPresenterComponent-rationale.md`. Text in `>` blocks is
the shipped bytes of the comment the entry replaced.

---

## G-01 — `kRideHeightMirror` mirrors `m_movementStaticData.rideHeight`; change both together

**Site:** `static constexpr float kRideHeightMirror = 10.f;` in `OnRegister`. **Moved from** the character's G-06.

> ⚠ THE 10.f MIRRORS `m_movementStaticData.rideHeight` (`SimulatableBrawlerTypes.h`, the
> one place it is authored) exactly as the 42/96 capsule dimensions mirror
> `InitCapsuleSize` above — the sub-simulation is engine-free and cannot read this file,
> so the pairing is maintained by hand. CHANGE BOTH TOGETHER or the character walks with
> its feet 10 cm into, or 10 cm above, the floor.

"`InitCapsuleSize` above" was the character's constructor; the capsule sizes stay there
(`OGBrawlerUECharacter-guards.md` G-01). This file reads the half height from the capsule it is attached to, so only
the ride height is mirrored here.

**What breaks if the tag moves.** Nothing checks the pair. `rideHeight` is a constructor argument of a runtime-built
`StaticData`, so a `static_assert` cannot reach it.

---

## G-02 — `RebuildHumanoidMesh` ends by re-applying the brawler tint; never drop the call

**Site:** `ApplyBrawlerColor();` at the end of `RebuildHumanoidMesh`. **Moved from** the character's G-07.

> ⛔ MUST BE LAST. Every createSection above sets the BASE material, so a rebuild
> silently reverts the brawler tint. This re-applies it. Do not move this above
> the sections, and do not drop it when adding a fourth section.

**Consequence.** Without it every rebuild leaves the mesh in the base material, and the tint the scoreboard's swatch
column matches is gone from the world. The **ordering** half ("do not move this above the sections") is an ordering
prohibition a tag cannot stop; it is kept, untagged, in the rationale §3.

---

## G-03 — the material parameter is named `Color`, once, at this write site

**Site:** `HumanoidColorMID->SetVectorParameterValue(TEXT("Color"), BrawlerColor);` in `ApplyBrawlerColor`.
**Moved from** the character's G-13, where the value was `GetBrawlerColor()`.

> `Color` is BasicShapeMaterial's vector parameter. A wrong name here fails
> SILENTLY — the mesh renders in the base tint and nothing logs — so it is
> named once, at this single write site, rather than being spread around.
