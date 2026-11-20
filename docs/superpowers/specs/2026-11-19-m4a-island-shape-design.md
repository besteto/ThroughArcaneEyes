# M4a Island Shape — Design

> First slice of M4 in the [Roadmap](../../Roadmap.md). Builds §4 and the anchor rule of §7 of the [island generation design](2026-11-03-island-generation-design.md); everything else in that spec (PCG dressing, heal blend, bloom, flowers, creatures) waits for M4b/M4c.

## 1. Intent

The islands in `WorldNull` are grid cubes and read as nothing. M4a replaces them with a generated **rock island**: one actor, one seed, no hand modelling. It is the first portfolio proof of Geometry Script, so the gate is visual: **an island rerolls by seed in the editor and its root anchors stay put** (a short gif/clip).

The island look was chosen on 2026-11-19 after the Fab packs arrived: a rock island with factory ruins on top later (M4b), not a chunk of factory floor.

## 2. Goals, non-goals, anti-goals

**Goals**
- `ATaeIsland`: a C++ actor that builds a rock island mesh with Geometry Script from a seed and a few tuned parameters.
- Live editor preview: changing the seed or a parameter rebuilds the island at once. Same seed → same island.
- Root anchors attached to an island stay on solid ground through any reroll.
- `WorldNull` rebuilt with islands instead of grid cubes; the M3 loop still plays end to end.
- Grid cube classes deleted.

**Non-goals**
- PCG scatter, landmarks, pack meshes on the island (M4b).
- Heal material, bloom front, dead/alive (M4c).
- Big shape variety between islands; generating anchors or puzzle layout.
- Island nodes in the Arcane overlay.
- Baking to a static mesh. A `UDynamicMeshComponent` gets no Nanite and no distance fields (its `UpdateDistanceField` is empty), so it lights worse under Lumen than the pack meshes. UE practice for procedural level geometry is generate live in the editor, then bake to a `UStaticMesh`; that bake lands in **M4b**, where the island is dressed and lit (user's call, 2026-11-19).

**Anti-goals — fail even if it works**
- An island that needs hand sculpting or a hand-made mesh to look acceptable.
- A top the character can't walk on, or snags on.
- Rerolling a seed leaves an anchor floating, buried or off the edge.
- Logic in Blueprint graphs.

## 3. Approaches

| | Approach | Trade-off | |
|---|---|---|---|
| 1 | **Stacked rings** — a seeded bumpy outline is the flat top; rings below it shrink and drift down to a few jagged tips; noise roughens only the underside | Full control over size and walkability; the base mesh is built by hand in C++, so fewer stock Geometry Script calls in the core | **Picked** |
| 2 | Sculpted blob — sphere, plane cut for the top, Perlin noise and smoothing on the underside | All stock Geometry Script nodes, more organic; outline hard to steer, noise near the cut makes the rim wavy and bumps unwalkable, fiddly to tune | |
| — | Island bases from the pack's floor pieces | Not an approach — the **fallback** if Geometry Script stalls (see §8) | |

Picked by the user on 2026-11-19. Stock Geometry Script still does the finishing steps (underside noise, normals, collision), so the plugin is visible in the code and the clip.

## 4. The island

**Actor.** `ATaeIsland : AActor` in `World/`, root is a `UDynamicMeshComponent` (fixed component count, so `CreateDefaultSubobject`). The mesh is rebuilt in `OnConstruction`, so it previews live in the editor. In a cooked game, construction does not re-run for actors placed in a level: the component's serialized mesh is what ships, so determinism matters for editor rerolls and tests, not for loading. *(Agent's call: no `AGeneratedDynamicMeshActor` — it lives in the editor-only `GeometryScriptingEditor` module and can't be the parent of a runtime class.)*

**Rebuild cost.** `OnConstruction` also fires on every transform change while dragging. The island hashes its shape inputs (parameters plus attached actors' local XY) and skips the rebuild when nothing changed. *(Agent's call, UE practice.)*

**Origin.** The actor location is the **centre of the plateau top at base height**. Placing an island where a cube island's top was keeps everything already standing there (player start, grove, sapling point, portal) at the right height, because the ground under attached actors stays at base height (§5). *(Agent's call.)*

**Shape, side view:**
- **Top:** a walkable plateau. A gentle height field of low mounds on top of the flat base; slope everywhere stays well under the character's walkable floor angle. *(Agent's call: cap at 30° so it never comes near the CMC default of ~44.8°.)*
- **Rim:** a short rounded drop at the edge into the underside, so the top doesn't end in a knife edge.
- **Underside:** rings below the top outline, each smaller and shifted a little, tapering to a few jagged tips (stalactite / reef cluster). Stock Geometry Script noise displaces the underside only. Purely visual.
- **Outline, top view:** an irregular blob — a circle of N points with seeded radial noise, smoothed so it has no spikes.

**Parameters** (`EditAnywhere`, category `Island`): `Seed`, `Radius`, `OutlineNoise`, `MoundHeight`, `UndersideDepth`, `RingCount`, `TipCount`, `UndersideNoise`. Radius and depth are tuned, not randomised widely — islands look alike, tops differ (island spec §2). A `CallInEditor` **Reroll** button sets a new random seed, for the gif. *(Agent's call.)*

**Determinism.** All randomness comes from one `FRandomStream(Seed)`. The shape maths (outline, height field, ring layout) lives in **pure static functions** so automation tests can check it without a world.

**Collision.** Complex-as-simple from the generated mesh (`EnableComplexAsSimpleCollision`), so the CMC walks the real plateau and future scatter traces hit it. Known limit: simulated physics bodies don't collide with complex-only collision; none exist now, revisit if M4b adds physics props.

**Material.** One material slot assigned in `BP_TaeIsland`. Islands keep the grid cubes' Arcane material swap (`UTaeStateComponent`, forest/arcane material pair, `M_GridCube_Forest` / `M_GridCube_Arcane` for now) so the Arcane look doesn't regress; M4c replaces it with the heal material. *(Agent's call.)*

## 5. Anchors stay put

`ATaeRootAnchor` stays authored and placed by the designer. An actor belongs to an island by being **attached** to it in the level (Outliner parenting): root anchors, and also everything else standing on it — player start, grove host, sapling spawn points, portal. *(Agent's call: no list to keep in sync.)*

On every rebuild the island, for each attached actor:
1. **Keeps the outline under it.** The outline is pushed outward locally so the actor's XY sits inside the top with a margin (for an anchor, enough for its channel range to stand on ground). Rerolling changes the coast elsewhere, never under an attached actor.
2. **Flattens a pad under it.** Mound height fades to zero within a pad radius around the actor, so the ground there is always at base height. The actor's Z never changes, and the root path's end, which is authored separately in `ATaeRootPath`'s own spline, still meets the ground it was built for. *(Agent's call: a flat pad instead of snapping Z, so `ATaeRootPath` doesn't change.)*

No attached actor is ever moved. A root's first segment may lie on the pushed-out coast; it sits at base height on flat rock, which reads as the root leaving the island.

## 6. Level and cleanup

- **`WorldNull` rebuild** by an idempotent Python script in `Tools/Python/` (like `tae_m3_level.py`): one `BP_TaeIsland` per existing cube island, centred on the cluster and placed at its top height, sized to its footprint; the actors standing on each island attached to it; grid cubes deleted.
- **Order:** the island is built and checked in PIE on a test placement first; the grid cubes and classes are deleted only after it passes. `WorldNull` stays free of Fab pack content (tests and the headless boot use it, and the packs aren't in git), so if the fallback in §8 triggers, `WorldNull` keeps its cubes and pack-floor islands live only on the M4b map.
- **Delete** `ATaeGridCube`, `ATaeGridManager`, `BP_GridCube` and any grid DataTable. Keep `M_GridCube_*` (still used by islands and `BP_RootPath`); renaming them is out of scope. `ATaeClutterScatter` and `CharacterInfo`, also listed in the Roadmap row, were already deleted in M3 (`9baed56`); the row is corrected.
- **Plugin:** enable `GeometryScripting` in the `.uproject`; add `GeometryFramework` and `GeometryScriptingCore` to Build.cs.
- **Docs:** AGENTS.md (plugins, domain list), Architecture.md (grid classes out, island in), Roadmap M4a row.

## 7. Tests

Automation tests on the pure functions:
- same seed → identical outline and height field; different seed → different outline
- the plateau's steepest slope stays under the cap for a sweep of seeds
- the outline covers every attached actor's XY with the margin, for a sweep of seeds
- plateau height is exactly base height inside every pad

Plus the usual headless boot on `WorldNull` and a PIE check of the M3 loop on the new islands.

## 8. Constraints

- UE 5.8. Geometry Script is a runtime plugin, not flagged experimental. Collision on `UDynamicMeshComponent` must work in a packaged build (itch.io after M4/M5).
- C++ first: `BP_TaeIsland` only assigns materials and tuning.
- **Timebox:** if after about two working sessions the island does not read as a rock island in PIE, stop and fall back to island bases assembled from pack floor pieces (review report, M4a).

## 9. Left to the builder

- Exact mesh construction (triangulating the top, stitching rings, where stock Geometry Script calls are used).
- Default parameter values, outline margin and pad radius.
- Triangle density, as long as the top is smooth enough to walk and cheap enough to rebuild live.
- Island footprint sizes in `WorldNull`.
