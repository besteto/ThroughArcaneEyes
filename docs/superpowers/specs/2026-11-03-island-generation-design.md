# Island Generation — Design

> Parked for **M4 — The World Heals**. Not scheduled yet. Amends §7 of the [connection loop spec](2026-08-10-connection-loop-design.md) (the silhouette is now generated, not authored) and gives a shape to decision 2 of the [restoration economy spec](2026-08-11-restoration-economy-design.md) ("restoration re-runs PCG").

## 1. Summary

Islands in `WorldNull` are flat cube meshes. They read as nothing, and the user does not want to model islands by hand. This design makes every island generated: a C++ procedural shape, dressed from mesh libraries, with a dead and an alive state. Healing an island is a **bloom** that spreads outward from where the root lands.

## 2. Intent

- **No hand-modelled islands.** Placing an island actor and picking a seed is the whole authoring job.
- **Islands look alike; their tops differ.** Size and silhouette stay close across islands. Variety comes from what is scattered on top.
- **Healing is the payoff.** The dead→alive change is the moment the player works for, so it has to be visible and spread across the island, not a switch.

## 3. Decisions

| # | Decision | Instead of |
|---|---|---|
| 1 | **Island shape built in C++ with Geometry Script** | Artist-authored silhouette (connection loop §7); a PCG-only shape |
| 2 | **Dressing scattered by PCG from mesh libraries** | Hand-placed dressing; keeping `ATaeClutterScatter` |
| 3 | **Dead/alive on surfaces is a shader blend, not geometry** | Swapping meshes per state |
| 4 | **Alive adds things: flowers (meshes) and creatures (Niagara)** | Shader-only healing |
| 5 | **The bloom spreads from the root's landing point** | Whole island flipping at once |

### Why C++ for the shape

The shape is simple and uniform across islands, so code expresses it well, and an agent can build and change it without editor graph work. Geometry Script is a runtime plugin (`GeometryScripting`), already named as an allowed dependency in the connection loop spec. This loosens decision 1 of that spec: the silhouette is no longer authored. Puzzle layout (anchor positions, connection topology) **stays authored**, unchanged.

### Why PCG still scatters

Scatter from libraries with density, spacing and slope rules is exactly what PCG is for, and "restoration re-runs PCG" is an existing decision. PCG reads the generated island mesh as its surface.

## 4. The island

One actor, `ATaeIsland`, replaces the cube islands.

**Shape, seen from the side:**
- **Top:** a mostly flat, walkable plateau. Small raised bumps and mounds are allowed but the walkable area must stay walkable for the character movement component.
- **Underside:** a jagged, tapering rock mass hanging below, like a reef or stalactite cluster. Purely visual.
- **Outline (top view):** an irregular blob, not a circle or a box.

**Variation:** one seed per island drives small changes to outline, plateau bumps and underside jags. Overall size stays close across islands (a size parameter exists but is tuned, not randomised widely).

**Rebuild:** the mesh regenerates in `OnConstruction`, following the dynamic-component pattern in AGENTS.md, so seed and parameter edits preview live in the editor. Same seed → same island.

**Collision:** the plateau needs collision for walking, root anchoring and scatter ground traces.

## 5. Dressing

Mesh libraries, each a list of static meshes plus scatter rules:

- **Rocks** — boulders and rubble.
- **Trees** — dead trees. They stay when the island heals; the material blend turns them alive.
- **Factory ruins** — machine parts, pipes, broken walls; the "ruined factory world".
- **Flowers** — alive state only (see §6).

Each island mixes several libraries. Which libraries and how dense is per-island config; placement within them comes from the island seed. Libraries should be data assets so new meshes are added without code.

`ATaeClutterScatter` and the grid cube classes are deleted when this lands, as connection loop §7 already planned.

## 6. Dead and alive

**Dead (default):** rusted, grey, dry. Surfaces use a material with a heal blend (0 = dead, 1 = alive).

**Alive:** the island **blooms**:
- **Surfaces** — ground, rocks, dead trees, ruins and Ant's vines/roots on the island turn green and wet through the material blend.
- **Flowers** — sprout as new instances (scale up from zero as the bloom reaches them).
- **Creatures** — butterflies, insects, birds and small animals as Niagara particles. Decoration only, no gameplay, no interaction.

The look should match the grove, which is already "the one living patch" (`NS_GroveBloom`). A healed island is a new grove; whether it literally gains a `UTaeGroveComponent` for mana regen follows the restoration economy spec, not this one.

Colours come from `UTaeArcanePalette` → `MPC_Arcane`, never hardcoded.

## 7. The bloom front

The bloom spreads as a circle from the root's landing point across the island over a few seconds.

- C++ owns a **bloom front**: origin (the landing point) and radius growing over time, until it covers the island. Naming mirrors the root's growth front.
- The material blend reads the front per pixel: alive inside the radius, dead outside, with a soft edge.
- Flowers and creatures follow the same front: flowers grow in as the front passes, creature spawning is limited to the alive area.
- Trigger: the **first** root connection to this island completes. Later connections do nothing. The starting grove island begins alive. Exact hookup to `ATaeWorldManager` / `FOnNetworkChanged` is the builder's call. *(Agent's call.)*
- **Both layers are generated up front**, not by re-running PCG at heal time. Flowers exist from the start at zero scale; C++ scales them up as the front passes. This meets "restoration re-runs PCG" in spirit while avoiding the unproven runtime-PCG risk the restoration spec already names. *(Agent's call.)*
- Roots: an `ATaeRootPath` turns alive where it lies inside a healed island's front, from whichever end. *(Agent's call; how the root material learns about fronts stays the builder's.)*

**Anchors:** `ATaeRootAnchor` stays authored and placed in the world. On rebuild, the island snaps each anchor attached to it down onto the plateau surface, so seed changes never leave an anchor floating or buried. *(Agent's call.)*

A healed island stays healed (a save stores this when save lands in M5).

## 8. Goals, non-goals, anti-goals

**Goals:** generated shape; library-mixed dressing; spreading dead→alive bloom; editor preview by seed.

**Non-goals:** big shape variety between islands; generating puzzle layout or anchors; interactive wildlife; final art (placeholder meshes are fine to prove it).

**Anti-goals — fail even if it works:**
- Islands that need hand-modelling or hand-placing dressing to look acceptable.
- A bloom that pops the whole island at once.
- Logic in Blueprint graphs (C++ first; BPs only assign assets).

## 9. Constraints

- UE 5.8. Plugins to enable: `GeometryScripting`, `PCG` (not `PCGBiomeCore`, experimental).
- Mostly agent-buildable: C++ for shape, bloom front and parameter contracts. Editor-authored by hand: the PCG graph (unless scriptable through `PythonScriptPlugin`), the heal material, the creatures Niagara system, mesh libraries.
- Niagara and material parameter names are declared as constants in the owning header, as `TaeRootParams` does.

## 10. Left to the builder

- Geometry Script approach for the shape (extruded polygon + displaced underside, or another method).
- How the material reads the front (MPC, custom primitive data, or a material instance per island).
- PCG graph structure and how dead/alive layers are split.
- Bloom duration and edge softness (tuning).
- How `WorldNull` is rebuilt with the new islands.
