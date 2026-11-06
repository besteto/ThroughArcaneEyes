# M3 — Arcane As A Sense — Design

> Next milestone after the arcane presentation pass. Builds on §5 and §6.3 of the [connection loop spec](2026-08-10-connection-loop-design.md) and on the sapling rules of the [restoration economy spec](2026-08-11-restoration-economy-design.md) §4, and **changes two things**: there are no persistent marks, and off-screen targets get edge arrows. Island nodes wait for `ATaeIsland` in the [island generation design](2026-11-03-island-generation-design.md).

## 1. Summary

Arcane Vision should tell the player where to go. Today it tints the screen and nothing more. M3 makes it a sense: a plasma-like overlay draws the root network over the world, things you can act on glow through rock, and anything off-screen is pointed at from the screen edge. It also adds **saplings**: hidden in normal view, revealed in Arcane Vision, picked up with a button, and required to start growing a broken root.

## 2. Intent

- **Arcane Vision answers "where should I be?"** Anchors to grow from, broken roots, saplings: all readable at a glance, through geometry.
- **Mana stays the pressure.** You see more only while you pay for it. Nothing you saw stays marked when you leave: you remember, or you keep walking in Arcane Vision while the mana lasts.
- **It feels magical.** Plasma, fuchsia-violet with cyan and electric lime, rainbow glitches. Final colours are a later palette pass.

## 3. Decisions

| # | Decision | Instead of |
|---|---|---|
| 1 | **Constellation over the world, edge arrows for what's off-screen** | Corner minimap; arrows only |
| 2 | **Overlay is Arcane Vision only**, fading with `ArcaneBlendAlpha` | Always on |
| 3 | **No persistent marks** — memory or staying in Arcane | Restoration spec's "the mark persists" |
| 4 | **A sapling is required to start a broken root** | Optional decorative planting |
| 5 | **One button, `IA_Interact`, picks up and plants** | Walk-over pickup; planting on GrowRoot start |
| 6 | **Overlay redraws every frame** from projected world points | Cached screen layout |

Decision 5's "same button plants" and decision 6 are agent's calls; the rest are the user's.

### Why no marks

The user's call. It also simplifies the build (no marker state, no save concern) and keeps Arcane as the paid scanning mode: the information is only reliable while you pay for it.

### Why redraw every frame

The camera rotates freely, so screen positions change every frame. Projecting a few dozen world points and painting lines in Slate's `OnPaint` is negligible next to the world render. This is the standard way to draw world-anchored markers.

## 4. The overlay

`STaeConnectionNetwork` (an `SLeafWidget`, pure paint) inside a `UTaeConnectionNetworkWidget` (`UWidget` wrapper) on the HUD. `Slate`/`SlateCore` are already private dependencies in `Build.cs`.

**What it draws, in Arcane Vision only:**
- **Root paths:** each `ATaeRootPath`'s spline points projected to screen and drawn with `MakeLines` per-point colours: restored part in one colour, broken part dashed or dim, the change sitting at `GrowthAlpha`. Same data as the 3D root, so they never disagree (connection loop §5). **Fully restored paths are drawn thin and faint** so broken ones stay the loudest thing on screen. *(Agent's call.)*
- **Anchors:** a pulsing ring at each `ATaeRootAnchor` whose path is not restored. This is "where to stand to grow".
- **Saplings:** a node at each uncollected sapling.
- **Island nodes:** not in M3. They arrive when `ATaeIsland` exists (island design, M4).

**Off-screen:** a target (anchor or sapling) that projects outside the screen or behind the camera is clamped to the screen edge and drawn as an arrow pointing toward it. Root path lines are clipped as normal, no arrows.

**Look:** plasma-like and glitchy, per connection loop §6.3: chromatic-aberration passes (each line drawn again in offset red/blue), a stepped pulse matching `M_SpectralEdge`, rainbow glitch flicker. Colours come from `UTaeArcanePalette` (Slate can't read the MPC). The whole overlay's opacity follows `UTaeArcaneSubsystem::GetArcaneBlendAlpha()`.

**Scale:** must stay cheap with up to ~50 paths and ~50 targets. Project each point once per frame.

## 5. Glow through rock

Separate from the overlay: the **3D meshes** of anchors, broken roots and saplings glow as silhouettes through geometry in Arcane Vision. Agent's call on the method: Custom Depth-Stencil (`bRenderCustomDepth` + stencil value set in C++) read by a post-process material. Needs `r.CustomDepth=3` in `DefaultEngine.ini`. The post-process material is editor-authored (or scripted like `tae_material_repoint.py`).

Overlay and glow agree because both read the same actors.

## 6. Saplings

**A new actor, `ATaeSapling`.**
- **Placement:** spawned by the existing `ATaeInteractableSpawner` / `ATaeInteractableSpawnPoint` (a `BP_Sapling` entry in its pool). No new placement system. **Supply is guaranteed:** a spawn point can be marked as always spawning a given class, skipping the `SpawnChance` roll, and the level places at least one guaranteed sapling per broken path, so a bad roll can never make the level unfinishable. *(Agent's call.)*
- **Only at level start in M3.** "New saplings appear when a connection is restored" (restoration spec §5) waits for M4's healing. *(Agent's call.)*
- **Hidden in normal view:** the mesh is not visible outside Arcane Vision (reacts via `UTaeStateComponent`). In Arcane it is visible, glows (§5) and is a target in the overlay (§4).
- **Pickup:** within range, press `IA_Interact` → the sapling is collected, the actor is removed, Ant's sapling count goes up by one. Pickup works in either mode: you can collect in normal view if you remember where it was.
- **Count:** Ant carries a sapling count, shown on the HUD next to mana through `UTaeHudViewModel` (new FieldNotify property). How the count is stored is the builder's call (a plain int on the character or a GAS attribute).

**Planting:**
- At an `ATaeRootAnchor` whose path is **Broken**, press `IA_Interact` with at least one sapling → one sapling is spent, and the **path** becomes **planted**. Planted state lives on `ATaeRootPath`, not the anchor: planting at either end unlocks growing from both ends, for one sapling. *(Agent's call.)*
- `UGA_GrowRoot::CanActivateAbility` refuses an anchor whose path is not planted. A path already **Growing** (partially grown) counts as planted: stopping a channel halfway never costs a second sapling.
- No sapling → nothing happens on press; the overlay/HUD should make it readable why (e.g. the anchor ring shows "needs a sapling"). Exact feedback is the builder's call.

**Input:** `IA_Interact` follows the project's input rules: `EditAnywhere` property on `ATaePlayerController`, `DoInteract` handler (Started), mapped in `IMC_Default`, `IsDataValid` error when unset. Interact picks the nearest valid target in range: a sapling to collect, or a broken unplanted anchor to plant.

## 7. Goals, non-goals, anti-goals

**Goals:** constellation overlay with edge arrows; glow through rock; saplings revealed, collected, planted; growing gated on planting.

**Non-goals:** persistent marks; camera pull-back in Arcane (GameplayCameras is experimental, stays out); island nodes; final palette; saplings as decoration elsewhere (the user's later idea: planting extra saplings for butterflies; M4 or later); saving sapling state (M5).

**Anti-goals — fail even if it works:**
- Overlay visible outside Arcane Vision.
- Losing a target just by turning the camera.
- Logic in Blueprint graphs (BPs assign assets only).
- A second sapling charged for resuming a half-grown root.

## 8. Gate

Clip: enter Arcane Vision, the overlay fades in with the post-process; turn the camera and an off-screen sapling's arrow swings to the edge; walk to it, collect it; go to a broken anchor, plant, channel, and watch the overlay line fill as the root grows.

## 9. Constraints

- UE 5.8, single `ThroughArcaneEyes` module. Slate widget naming: `S` + `Tae` (add the row to the AGENTS.md naming table).
- `WBP_HUD` is the only WBP; the overlay is added to it or created by `ATaeHud` in C++ (builder's call, C++ preferred).
- Tests: the pure parts (edge clamping of off-screen points, planting rules) get automation tests like `FTaeGrowthStep`.

## 10. Left to the builder

- Sapling count storage; interact range; target priority when a sapling and an anchor are both in range.
- How "needs a sapling" is shown.
- Line thickness, glitch timing, arrow shape (tuning).
- Whether the glow post-process material is scripted or hand-authored.
