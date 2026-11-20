# M4a Island Shape Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the grid-cube islands with `ATaeIsland`, a seeded rock island built in C++ with Geometry Script, whose attached actors never move when it rerolls.

**Architecture:** Pure shape maths (outline, plateau height field) lives in a plain C++ namespace so it is tested without a world. A mesh builder turns that shape into a closed `UDynamicMesh` (stacked rings below a flat-topped plateau), then stock Geometry Script adds underside noise and normals. `ATaeIsland` owns a `UDynamicMeshComponent`, rebuilds in `OnConstruction` only when its inputs change, and keeps the grid cubes' Arcane material swap.

**Tech Stack:** UE 5.8 C++, `GeometryScripting` plugin (`GeometryFramework`, `GeometryScriptingCore`, `DynamicMesh`), automation tests, `PythonScriptPlugin` for editor steps.

**Spec:** [docs/superpowers/specs/2026-11-19-m4a-island-shape-design.md](../specs/2026-11-19-m4a-island-shape-design.md)

## Global Constraints

- Work on branch `m4a-island-shape`; merge to `master` with `--no-ff` at the end.
- AGENTS.md rules: `Tae` prefixes, `TObjectPtr` members, `LogTae` only, copyright header, C++ first (BPs only assign assets), `IsDataValid` for BP-assigned properties.
- Commit format `[Tag][sigil] lowercase short description` + trailer `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. One commit per task at most. **Before every commit run `git diff --cached --name-only` and make sure nothing under `_ThirdParty` or `_Qarantine` is staged** (the editor's source control auto-stages pack files).
- `WorldNull` stays free of Fab pack content.
- Plateau slope cap: **30°**. Anchors/attached actors: XY never moved, ground under them at base height (Z = 0 local).
- Actor origin = centre of the plateau top at base height (local Z = 0).
- No static-mesh bake (M4b).
- Close the editor before building. Build, test and boot commands are in AGENTS.md (`/compile`, `/test`, `/boot`). Before merging, build once with `-DisableUnity`.

## Review Focus

1. **Attached actor near or past the default coast** — the outline must reach it with margin, without a spike that reads as a peninsula needle. Test: `World.IslandOutline` "far keep point covered, neighbours smooth" (Task 1).
2. **Two attached actors close together** — overlapping pads must stay flat, no ridge between them. Test: `World.IslandPlateau` "overlapping pads flat" (Task 2).
3. **Extreme parameters** (RingCount 1, TipCount 0, MoundHeight 0, OutlineNoise 0) — mesh still closed, no crash. Test: `World.IslandMesh` "minimal params still closed" (Task 3).
4. **Dragging an island in the editor** — no rebuild per mouse move. Test: `World.IslandActor` "transform-only change skips rebuild" (Task 4).
5. **An attached actor that is not an anchor** (player start, grove host) — treated exactly like an anchor. Test: `World.IslandActor` "any attached actor gets a pad" (Task 4).

---

### Task 1: Plugin, params and outline

**Files:**
- Modify: `ThroughArcaneEyes.uproject` (add plugin `GeometryScripting`, Enabled)
- Modify: `Source/ThroughArcaneEyes/ThroughArcaneEyes.Build.cs` (new group `// Geometry Script (procedural islands)`: public `GeometryFramework`, `GeometryScriptingCore`; private `DynamicMesh`, `GeometryCore`)
- Create: `Source/ThroughArcaneEyes/Public/World/TaeIslandShape.h`, `Private/World/TaeIslandShape.cpp`
- Test: `Source/ThroughArcaneEyes/Private/Tests/TaeIslandShapeTest.cpp`

**Interfaces — Produces:**
```cpp
USTRUCT(BlueprintType)
struct FTaeIslandParams   // all EditAnywhere, Category "Island"
{
    int32 Seed = 1;
    float Radius = 1200.f;          // cm, mean top radius
    int32 OutlinePoints = 48;
    float OutlineNoise = 0.18f;     // fraction of Radius
    float MoundHeight = 60.f;       // cm, max mound above base
    float PadRadius = 250.f;        // cm, flat ground around each attached actor
    float OutlineMargin = 300.f;    // cm, land beyond each attached actor
    float RimDrop = 80.f;           // cm, rounded drop at the edge
    float UndersideDepth = 1400.f;  // cm below base to the deepest tip
    int32 RingCount = 5;
    int32 TipCount = 4;
    float UndersideNoise = 90.f;    // cm, Perlin magnitude on the underside
};
uint32 GetTypeHash(const FTaeIslandParams&);   // every field

namespace TaeIslandShape
{
    // Radius per outline point, angle i * 2π / OutlinePoints; Keep = local XY of attached actors
    TArray<float> MakeOutlineRadii(const FTaeIslandParams& Params, TConstArrayView<FVector2D> Keep);
    // Outline radius at any angle, linear between points
    float OutlineRadiusAt(TConstArrayView<float> Radii, float AngleRad);
}
```

Outline approach: seeded radial noise from `FRandomStream(Seed)` (sum of 3 low-frequency sines with random phases, amplitude `OutlineNoise * Radius`), then for each Keep point raise radii within ±25° of its angle to at least `|Keep| + OutlineMargin` with a cosine falloff, then one smoothing pass.

- [ ] **Step 1:** Create the branch, add plugin and modules, run `/compile`. Expected: build succeeds.
- [ ] **Step 2: Write the failing tests** `ThroughArcaneEyes.World.IslandOutline`:
  - same seed twice → identical radii arrays; seed 1 vs 2 → arrays differ
  - for seeds 1..50, no Keep: every radius in `[Radius*(1-OutlineNoise)-1, Radius*(1+OutlineNoise)+1]`, size == `OutlinePoints`
  - for seeds 1..50, Keep `{(1400,0), (-900,600)}`: `OutlineRadiusAt(angle of k) >= |k| + OutlineMargin - 1` for each k
  - "far keep point covered, neighbours smooth": Keep `{(2500,0)}` → covered as above, and adjacent radii differ by less than `0.25 * Radius`
- [ ] **Step 3:** `/compile` + run `ThroughArcaneEyes.World.IslandOutline`. Expected: FAIL (functions not implemented / link error).
- [ ] **Step 4:** Implement `MakeOutlineRadii`, `OutlineRadiusAt`, `GetTypeHash`.
- [ ] **Step 5:** `/compile` + run the test. Expected: PASS.
- [ ] **Step 6:** Commit `[World][+] add geometry script plugin and seeded island outline`.

### Task 2: Plateau height field

**Files:**
- Modify: `Public/World/TaeIslandShape.h`, `Private/World/TaeIslandShape.cpp`
- Test: `Private/Tests/TaeIslandShapeTest.cpp`

**Interfaces — Produces:**
```cpp
namespace TaeIslandShape
{
    // Local Z of the walkable top at XY: base 0, plus mounds, minus the rim drop near the coast.
    // Exactly 0 within PadRadius of any Pad.
    float PlateauHeight(const FTaeIslandParams& Params, TConstArrayView<float> Radii, TConstArrayView<FVector2D> Pads, FVector2D XY);
}
```

Mounds: 3–6 seeded Gaussian bumps inside 0.7·Radius, heights up to `MoundHeight`, widths chosen so slope stays under the cap. Pad fade: multiply mound term by `SmoothStep(PadRadius, PadRadius*1.6, distance to nearest pad)`. Rim: subtract `RimDrop * SmoothStep(r_edge - RimDrop*2, r_edge, r)` where `r_edge = OutlineRadiusAt`. Pads also cancel the rim term (the outline margin keeps pads away from the rim).

- [ ] **Step 1: Write the failing tests** `ThroughArcaneEyes.World.IslandPlateau`:
  - same seed → identical heights on a 25×25 sample grid
  - for seeds 1..50: steepest slope between grid samples 20 cm apart, inside `0.8 * r_edge`, `<= tan(30°)`
  - pads at `(1400,0)` and `(-900,600)`: height == 0 (tolerance 0.01) at 30 sample points within `PadRadius` of each
  - "overlapping pads flat": pads `(0,0)` and `(300,0)` → height == 0 along the segment between them
  - all heights `<= MoundHeight + 0.01`
- [ ] **Step 2:** Run. Expected: FAIL.
- [ ] **Step 3:** Implement `PlateauHeight`.
- [ ] **Step 4:** Run. Expected: PASS.
- [ ] **Step 5:** Commit `[World][+] add island plateau height field with flat pads`.

### Task 3: Mesh builder

**Files:**
- Create: `Public/World/TaeIslandMesh.h`, `Private/World/TaeIslandMesh.cpp`
- Test: `Private/Tests/TaeIslandMeshTest.cpp`

**Interfaces:**
- Consumes: `FTaeIslandParams`, `TaeIslandShape::MakeOutlineRadii`, `PlateauHeight`
- Produces:
```cpp
namespace TaeIslandMesh
{
    // Clears Mesh and builds the closed island in local space. Pads = local XY of attached actors.
    void Build(UDynamicMesh* Mesh, const FTaeIslandParams& Params, TConstArrayView<FVector2D> Pads);
}
```

Construction (edit `FDynamicMesh3` via `Mesh->EditMesh`):
- **Top:** concentric rings at fractions of the outline (≈12 rings) plus a centre vertex, each vertex at `PlateauHeight`; triangulate ring to ring.
- **Underside:** `RingCount` rings below the outline; ring k at depth `UndersideDepth * (k/RingCount)^1.5`, radius scaled by `1 - 0.8*(k/RingCount)`, centre shifted by a seeded offset up to 10% of Radius; close with `TipCount` downward cones (seeded positions inside the last ring, depths up to `UndersideDepth`), or a flat-ish cap when `TipCount == 0`.
- Then, Geometry Script: `SelectMeshElementsInBox` for vertices below `-RimDrop*1.5` → `ApplyPerlinNoiseToMesh2` with that selection, magnitude `UndersideNoise`, seed `Seed`; `RecomputeNormals` (hard edges via angle threshold 60°).

- [ ] **Step 1: Write the failing tests** `ThroughArcaneEyes.World.IslandMesh` (`NewObject<UDynamicMesh>()`, no world):
  - default params: mesh `IsClosed()`, triangle count in `[500, 20000]`
  - max vertex Z `<= MoundHeight + 0.01`; min vertex Z `< -0.5 * UndersideDepth`
  - top vertex at pad `(1400,0)` (nearest vertex with Z > -1): Z within 0.5 of 0
  - same seed twice → identical vertex count and bounds
  - "minimal params still closed": RingCount 1, TipCount 0, MoundHeight 0, OutlineNoise 0 → `IsClosed()`
- [ ] **Step 2:** Run. Expected: FAIL.
- [ ] **Step 3:** Implement `Build`.
- [ ] **Step 4:** Run. Expected: PASS.
- [ ] **Step 5:** Commit `[World][+] build the rock island mesh with geometry script`.

### Task 4: `ATaeIsland` actor

**Files:**
- Create: `Public/World/TaeIsland.h`, `Private/World/TaeIsland.cpp`
- Test: `Private/Tests/TaeIslandActorTest.cpp` (uses `Tae::Test::FScopedTestWorld`)

**Interfaces:**
- Consumes: `TaeIslandMesh::Build`, `FTaeIslandParams`, `UTaeStateComponent::OnArcaneStateChanged`
- Produces:
```cpp
UCLASS() class ATaeIsland : public AActor
{
public:
    UFUNCTION(CallInEditor, Category = "Island") void Reroll();   // new random Seed, rebuild
    int32 GetRebuildCount() const;                                // for tests
    const FTaeIslandParams& GetShape() const;
    void SetShape(const FTaeIslandParams& InShape);               // no rebuild; next OnConstruction picks it up
    virtual void OnConstruction(const FTransform& Transform) override;
    // IsDataValid: errors for unset ForestMaterial / ArcaneMaterial
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UDynamicMeshComponent> MeshComponent;   // root
    UPROPERTY(VisibleAnywhere) TObjectPtr<UTaeStateComponent> StateComponent;
    UPROPERTY(EditAnywhere, Category = "Island") FTaeIslandParams Shape;
    UPROPERTY(EditDefaultsOnly, Category = "Island|Materials") TObjectPtr<UMaterialInterface> ForestMaterial;
    UPROPERTY(EditDefaultsOnly, Category = "Island|Materials") TObjectPtr<UMaterialInterface> ArcaneMaterial;
    uint32 LastBuildHash = 0;   // Transient
    int32 RebuildCount = 0;     // Transient
};
```

Behaviour: `OnConstruction` collects `GetAttachedActors` → local XY of each (via `GetActorTransform().InverseTransformPosition`), hashes `Shape` + those XYs; if equal to `LastBuildHash`, return; else `TaeIslandMesh::Build`, `MeshComponent->EnableComplexAsSimpleCollision()`, set material 0 to `ForestMaterial`, store hash, `++RebuildCount`. `BeginPlay` binds `OnArcaneStateChanged` → material swap (same as `ATaeGridCube::OnArcaneStateChanged` non-hidden branch). Root mobility Static.

- [ ] **Step 1: Write the failing tests** `ThroughArcaneEyes.World.IslandActor`:
  - spawned island: mesh triangle count > 0, `GetCollisionEnabled() != NoCollision`
  - "transform-only change skips rebuild": call `RerunConstructionScripts()` after `SetActorLocation` → `GetRebuildCount()` unchanged; after `SetShape` with a new `Seed` and `RerunConstructionScripts()` → incremented
  - "any attached actor gets a pad": spawn a plain `AActor` with a scene root at local `(1400, 0, 0)`, attach, rerun → mesh top vertex nearest that XY has Z within 0.5 of 0, and the actor's location is unchanged
  - `Reroll()` changes `Shape.Seed` and increments the rebuild count
- [ ] **Step 2:** Run. Expected: FAIL.
- [ ] **Step 3:** Implement `ATaeIsland`.
- [ ] **Step 4:** Run the full suite (`/test`). Expected: all PASS.
- [ ] **Step 5:** Commit `[World][+] add tae island actor with live seed reroll`.

### Task 5: `BP_TaeIsland` and the island lab (gate before deleting cubes)

**Files:**
- Create: `Tools/Python/tae_m4a_island_lab.py` (idempotent, same style as `tae_m3_level.py`)
- Creates assets: `Content/World/BP_TaeIsland` (parent `ATaeIsland`, `ForestMaterial = M_GridCube_Forest`, `ArcaneMaterial = M_GridCube_Arcane`), `Content/Maps/IslandLab.umap` (one island at origin, a `BP_RootAnchor` attached at local `(1400,0,0)`, a `PlayerStart` attached at `(0,0,0)`, a directional light + sky atmosphere + sky light so it's visible)

- [ ] **Step 1:** Write and run the script (pythonscript commandlet, AGENTS.md). Expected log: `created: /Game/World/BP_TaeIsland`, `saved /Game/Maps/IslandLab`; rerun logs `skipping`.
- [ ] **Step 2:** `/boot` on `/Game/Maps/IslandLab`. Expected: no `LogTae` warnings, no Python/asset errors.
- [ ] **Step 3: User gate (handoff note in `docs/issues/`)** — open IslandLab: press Reroll several times (anchor stays put on flat ground), drag the island (no hitch), PIE: walk the whole top, step off the edge. Tune defaults in `FTaeIslandParams` if needed. **Timebox (spec §8):** if it doesn't read as a rock island after ~two sessions, stop and raise the pack-floor fallback with the user; `WorldNull` keeps its cubes.
- [ ] **Step 4:** Commit `[World][+] add bp_tae_island and the island lab map` (include any tuned defaults).

### Task 6: Rebuild `WorldNull`, delete the grid

**Files:**
- Create: `Tools/Python/tae_m4a_level.py`
- Delete: `Public/World/TaeGridCube.h`, `Private/World/TaeGridCube.cpp`, `Public/World/TaeGridManager.h`, `Private/World/TaeGridManager.cpp`, `Content/World/BP_TaeGridCube`, `Content/World/BP_TaeGridManager`
- Modify: `Private/World/TaeRootPath.cpp:139` (comment mentions `ATaeGridCube`), `Tools/Python/tae_m3_level.py` (`ground_under` checks `TaeGridCube` → `TaeIsland`), `AGENTS.md` (plugins list, Build.cs groups), `docs/Architecture.md` (grid out, island in), `docs/Roadmap.md` (M4a status)

Script: load `WorldNull`; **dry run first** (`DRY_RUN = True`) logging every `TaeGridCube` and floor `StaticMeshActor` with bounds, clustered by XY gap > 500 cm. Then for each cluster: spawn `BP_TaeIsland` at (cluster centre XY, cluster top Z), `Shape.Radius` = half the cluster's smaller footprint side, label `Island_<n>`; attach every actor whose XY is inside the cluster footprint (anchors, player start, grove host, sapling spawn points, portal) with `attach_to_actor(..., KEEP_WORLD)`; delete the cluster's cubes/floors; save.

- [ ] **Step 1:** Run the script with `DRY_RUN = True`. Expected: the clusters match the islands seen in M3 (report them to the user if not).
- [ ] **Step 2:** Run with `DRY_RUN = False`. Expected: `saved /Game/Maps/WorldNull`; rerun logs `skipping`.
- [ ] **Step 3:** Delete the grid classes and BPs (BPs through the editor or `EditorAssetLibrary.delete_asset` in the script), fix the references listed above. `/compile` with `-DisableUnity`, `/test`, `/boot` on `WorldNull`. Expected: build OK, all tests pass, no `LogTae` warnings, no missing-class errors.
- [ ] **Step 4: User gate** — PIE the M3 loop on `WorldNull` (collect sapling, plant, grow, cross, victory) and record the reroll gif in IslandLab.
- [ ] **Step 5:** Commit `[World][*] rebuild worldnull on generated islands and retire the grid cubes`; merge `m4a-island-shape` to `master` with `--no-ff`.
