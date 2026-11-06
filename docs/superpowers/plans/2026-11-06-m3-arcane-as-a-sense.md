# M3 — Arcane As A Sense Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Arcane Vision draws the root network over the world with edge arrows for off-screen targets, things you can act on glow through rock, and saplings gate growing a broken root.

**Architecture:** Pure rules (planting, path colours, edge markers) live in small static helpers with automation tests. A `UTaeRevealSubsystem` keeps the live list of revealable actors (paths, anchors, saplings); a pure-paint `STaeConnectionNetwork` Slate widget, added to the viewport by `ATaeHud`, projects that list every frame. Saplings are a new `ATaeSapling` actor spawned by the existing spawner; `IA_Interact` collects and plants.

**Tech Stack:** UE 5.8 C++, Slate (`SLeafWidget`, `FSlateDrawElement::MakeLines`), GAS (`UGA_GrowRoot`), MVVM (`UTaeHudViewModel`), Enhanced Input, Custom Depth-Stencil, editor Python for assets.

**Spec:** [docs/superpowers/specs/2026-11-06-m3-arcane-as-a-sense-design.md](../specs/2026-11-06-m3-arcane-as-a-sense-design.md)

## Global Constraints

- Read AGENTS.md first; every rule there applies (naming, `TObjectPtr`, `IsDataValid`, `LogTae`, C++ first, licence header `// Copyright © 2026 Helen Allien Poe. See LICENSE.`).
- Single module `ThroughArcaneEyes`. `Slate`/`SlateCore` are already private dependencies in `ThroughArcaneEyes.Build.cs` — do not add modules.
- Slate widget naming: `S` + `Tae` (e.g. `STaeConnectionNetwork`). Add this row to the AGENTS.md naming table.
- The overlay is visible **only** in Arcane Vision; its opacity follows `UTaeArcaneSubsystem::GetArcaneBlendAlpha()`.
- Overlay colours come from `UTaeArcanePalette` (via `UTaeGameInstance::GetArcanePalette()`), never hardcoded. Slate cannot read the MPC.
- No persistent marks. No camera pull-back. No island nodes. No save.
- Planted state lives on `ATaeRootPath`. A path that is Growing or Restored counts as planted.
- Tests: `IMPLEMENT_SIMPLE_AUTOMATION_TEST` with `EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter`, names under `ThroughArcaneEyes.<Domain>.<Name>`, world tests use `Private/Tests/TaeTestWorld.h`.
- Close the editor before building. Build, test and boot commands are in AGENTS.md "Build & Test" (`/compile`, `/test`, `/boot` skills).
- Commit format `[TAG][sigil] short description`, single line, ending with the trailer `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Never commit `docs/issues/` or `docs/ideas/`.
- Work on a branch `m3-arcane-as-a-sense`; merge to master with `--no-ff` at the end (the user likes visible branches).

## Review Focus

1. **Target behind the camera** — an arrow must point the true way (behind-left stays left), never mirrored from a bogus projection. Pinned in Task 6.
2. **Sapling collected while the overlay is up** — it must vanish from the overlay at once, no dangling pointer. Pinned in Task 3 (unregister on `EndPlay`).
3. **Interact at a broken anchor with zero saplings** — nothing is spent, nothing is planted. Pinned in Task 1.
4. **Resuming a half-grown path** — growing is allowed and planting is refused, so no second sapling. Pinned in Task 1.
5. **Degenerate viewport** (zero size during load/resize) — marker placement returns finite values, no NaN. Pinned in Task 6.

---

### Task 1: Planting rules and the planted path

**Files:**
- Modify: `Source/ThroughArcaneEyes/Public/World/TaeConnectionTypes.h`, `Private/World/TaeConnectionTypes.cpp`
- Modify: `Public/World/TaeRootPath.h`, `Private/World/TaeRootPath.cpp`
- Modify: `Private/GAS/GA_GrowRoot.cpp` (`CanActivateAbility`)
- Test: `Private/Tests/TaePlantingRulesTest.cpp`

**Interfaces:**
- Produces:
  - `struct FTaePlantingRules` (in `TaeConnectionTypes.h`, beside `FTaeGrowthStep`):
    - `static bool CanPlant(ETaeConnectionState State, bool bPlanted, int32 Saplings);` — true only when `State == Broken`, `!bPlanted`, `Saplings > 0`.
    - `static bool CanGrow(ETaeConnectionState State, bool bPlanted);` — true when `State != Restored` and (`bPlanted` or `State == Growing`).
  - `ATaeRootPath`: `bool IsPlanted() const;` (returns `bPlanted || ConnectionState != Broken`), `void Plant();` (sets `bPlanted`), private `UPROPERTY(VisibleAnywhere, Category = "RootPath") bool bPlanted = false;`.

- [ ] **Step 1: Write the failing test** `ThroughArcaneEyes.World.PlantingRules`:
  ```cpp
  TestTrue (TEXT("broken, unplanted, one sapling plants"), FTaePlantingRules::CanPlant(ETaeConnectionState::Broken, false, 1));
  TestFalse(TEXT("no sapling never plants"),               FTaePlantingRules::CanPlant(ETaeConnectionState::Broken, false, 0));
  TestFalse(TEXT("already planted is not charged twice"),  FTaePlantingRules::CanPlant(ETaeConnectionState::Broken, true, 3));
  TestFalse(TEXT("half grown is not charged again"),       FTaePlantingRules::CanPlant(ETaeConnectionState::Growing, false, 3));
  TestFalse(TEXT("restored cannot be planted"),            FTaePlantingRules::CanPlant(ETaeConnectionState::Restored, false, 3));
  TestFalse(TEXT("unplanted broken cannot grow"),          FTaePlantingRules::CanGrow(ETaeConnectionState::Broken, false));
  TestTrue (TEXT("planted broken can grow"),               FTaePlantingRules::CanGrow(ETaeConnectionState::Broken, true));
  TestTrue (TEXT("half grown resumes without planting"),   FTaePlantingRules::CanGrow(ETaeConnectionState::Growing, false));
  TestFalse(TEXT("restored has nothing to grow"),          FTaePlantingRules::CanGrow(ETaeConnectionState::Restored, true));
  ```
- [ ] **Step 2: Build** — expected: compile error, `FTaePlantingRules` undefined.
- [ ] **Step 3: Implement** `FTaePlantingRules` and the `ATaeRootPath` members above.
- [ ] **Step 4: Gate growing** — in `UGA_GrowRoot::CanActivateAbility`, after finding the anchor, return false unless `FTaePlantingRules::CanGrow(Path->GetConnectionState(), Path->IsPlanted())`.
- [ ] **Step 5: Build and run** `ThroughArcaneEyes.World.PlantingRules` plus the full suite — expected: all pass.
- [ ] **Step 6: Commit** — `[GAS][+] require a planted path before a root can grow`

### Task 2: Sapling count on Ant and the HUD

**Files:**
- Modify: `Public/Character/TaeCharacter.h`, `Private/Character/TaeCharacter.cpp`
- Modify: `Public/UI/TaeHudViewModel.h`, `Private/UI/TaeHudViewModel.cpp`
- Test: `Private/Tests/TaeSaplingCountTest.cpp`

**Interfaces:**
- Produces:
  - `ATaeCharacter`: `int32 GetSaplings() const;`, `void AddSapling();`, `bool TrySpendSapling();` (false and no change at zero). Private `UPROPERTY(VisibleAnywhere, Category = "Saplings") int32 Saplings = 0;`. Each change pushes to the view model via `UTaeGameInstance::GetHudViewModel()` (null-safe; tests have no game instance).
  - `UTaeHudViewModel`: `void SetSaplings(int32 NewSaplings);`, FieldNotify `int32 Saplings = 0;`, FieldNotify `FText SaplingText` (the number as text, like `ManaText`).

- [ ] **Step 1: Write the failing test** `ThroughArcaneEyes.Character.SaplingCount` using `Tae::Test::FScopedTestWorld`, spawning an `ATaeCharacter`:
  ```cpp
  TestFalse(TEXT("cannot spend from zero"), Ant->TrySpendSapling());
  TestEqual(TEXT("zero stays zero"), Ant->GetSaplings(), 0);
  Ant->AddSapling(); Ant->AddSapling();
  TestTrue (TEXT("spend with stock"), Ant->TrySpendSapling());
  TestEqual(TEXT("one left"), Ant->GetSaplings(), 1);
  ```
  and on a `NewObject<UTaeHudViewModel>()`: `SetSaplings(3)` → `Saplings == 3`, `SaplingText` equals `"3"`.
- [ ] **Step 2: Build** — expected: compile error on the missing members.
- [ ] **Step 3: Implement** the members above.
- [ ] **Step 4: Build and run** the new test plus the full suite — expected: all pass.
- [ ] **Step 5: Commit** — `[Character][+] carry a sapling count and show it on the hud view model`

`WBP_HUD` binding of `SaplingText` is an editor step — record it in the handoff (Task 8).

### Task 3: Reveal subsystem

**Files:**
- Create: `Public/World/TaeRevealSubsystem.h`, `Private/World/TaeRevealSubsystem.cpp`
- Modify: `ATaeRootPath` and `ATaeRootAnchor` (`BeginPlay` register / `EndPlay` unregister; anchor needs `BeginPlay`/`EndPlay` overrides)
- Test: `Private/Tests/TaeRevealSubsystemTest.cpp`

**Interfaces:**
- Produces:
  - `UENUM() enum class ETaeRevealKind : uint8 { Anchor, Sapling };`
  - `UCLASS() class UTaeRevealSubsystem : public UWorldSubsystem` with:
    - `void RegisterPath(ATaeRootPath* Path); void UnregisterPath(ATaeRootPath* Path);`
    - `void RegisterTarget(AActor* Target, ETaeRevealKind Kind); void UnregisterTarget(AActor* Target);`
    - `const TArray<TWeakObjectPtr<ATaeRootPath>>& GetPaths() const;`
    - `void GetTargets(TArray<TPair<AActor*, ETaeRevealKind>>& Out) const;` — skips stale weak pointers.
  - `ATaeRootPath`: `void GetSplinePoints(TArray<FVector>& OutWorldPoints, int32 SamplesPerSegment) const;` — world-space points sampled along the spline (overlay input).

- [ ] **Step 1: Write the failing test** `ThroughArcaneEyes.World.RevealSubsystem` in a test world: spawn two plain `AActor`s, register one as `Anchor`, one as `Sapling`; `GetTargets` returns 2 with the right kinds; `UnregisterTarget` one → 1; `Destroy()` the other without unregistering → `GetTargets` returns 0 (stale skipped). Registering the same actor twice yields one entry.
- [ ] **Step 2: Build** — expected: compile error.
- [ ] **Step 3: Implement** the subsystem; register paths/anchors in their `BeginPlay`, unregister in `EndPlay`. Anchors register as `Anchor` always; the overlay decides per frame whether to draw them (path not restored).
- [ ] **Step 4: Build and run** the new test plus the full suite — expected: all pass.
- [ ] **Step 5: Commit** — `[World][+] add a reveal subsystem listing what arcane vision shows`

### Task 4: Saplings and guaranteed spawn points

**Files:**
- Create: `Public/World/TaeSapling.h`, `Private/World/TaeSapling.cpp`
- Create: `Public/World/TaeArcaneStencil.h` (shared stencil constant)
- Modify: `Public/World/TaeInteractableSpawnPoint.h`, `Private/World/TaeInteractableSpawner.cpp`
- Modify: `ATaeRootAnchor`, `ATaeRootPath` (custom depth on Arcane, see below)
- Test: `Private/Tests/TaeSaplingSpawnTest.cpp`

**Interfaces:**
- Consumes: `UTaeRevealSubsystem::RegisterTarget/UnregisterTarget` (Task 3), `ATaeCharacter::AddSapling` (Task 2), `UTaeStateComponent::OnArcaneStateChanged`.
- Produces:
  - `namespace TaeArcaneStencil { inline constexpr int32 Target = 1; }`
  - `ATaeSapling : AActor` — `UStaticMeshComponent` root (mesh assigned in `BP_Sapling`, `IsDataValid` error if unset), `UTaeStateComponent`. Hidden outside Arcane (`SetVisibility(bArcane)`), `SetRenderCustomDepth(true)` + `SetCustomDepthStencilValue(TaeArcaneStencil::Target)` always. Registers as `ETaeRevealKind::Sapling`. `void Collect(ATaeCharacter* Collector);` → `AddSapling()` then `Destroy()`.
  - `ATaeInteractableSpawnPoint`: `UPROPERTY(EditInstanceOnly, Category = "Interactable") TSubclassOf<AActor> GuaranteedClass;` — when set, the spawner spawns exactly this class here and skips the `SpawnChance` roll.
  - Anchors and the ungrown spline segments of a path get custom depth with `TaeArcaneStencil::Target` while Arcane is active (anchors: only while their path is not restored).

- [ ] **Step 1: Write the failing test** `ThroughArcaneEyes.World.SaplingSpawn` in a test world: a spawner with `SpawnChance = 0` and one spawn point whose `GuaranteedClass = ATaeSapling::StaticClass()` → after `BeginPlay`, exactly one `ATaeSapling` exists. A second point without `GuaranteedClass` spawns nothing. (Expose what the test needs through a test-only setter or `friend`; keep the editor properties private.)
- [ ] **Step 2: Build** — expected: compile error.
- [ ] **Step 3: Implement** `ATaeSapling`, the guaranteed branch in the spawner, and the custom-depth toggles.
- [ ] **Step 4: Build and run** the new test plus the full suite — expected: all pass.
- [ ] **Step 5: Commit** — `[World][+] add saplings revealed by arcane vision and guaranteed spawn points`

### Task 5: Interact — collect and plant

**Files:**
- Modify: `Public/Character/TaePlayerController.h`, `Private/Character/TaePlayerController.cpp`
- Create: `Public/Character/TaeInteraction.h`, `Private/Character/TaeInteraction.cpp`
- Create: `Tools/Python/tae_m3_assets.py` (creates `IA_Interact`, maps it in `IMC_Default` to `E` and gamepad face-left, assigns it on `BP_TaePlayerController`; idempotent, same style as `tae_material_repoint.py`)
- Test: `Private/Tests/TaeInteractionTest.cpp`

**Interfaces:**
- Consumes: `FTaePlantingRules::CanPlant`, `ATaeRootPath::Plant/IsPlanted`, `ATaeCharacter::TrySpendSapling/GetSaplings`, `ATaeSapling::Collect`.
- Produces:
  - `UENUM() enum class ETaeInteraction : uint8 { None, Collect, Plant };`
  - `struct FTaeInteraction { static ETaeInteraction Choose(bool bSaplingInRange, bool bPlantableAnchorInRange); };` — a sapling in range always wins.
  - `ATaePlayerController`: `UPROPERTY(EditAnywhere, Category = "Tae") TObjectPtr<UInputAction> InteractAction;`, `void DoInteract(const FInputActionInstance& Action);` bound on `Started`, `IsDataValid` error when `InteractAction` is unset. `UPROPERTY(EditDefaultsOnly, Category = "Tae") float InteractRange = 200.f;` — sapling search radius around the pawn. Anchors use their existing `ChannelRange` overlap (same as `UGA_GrowRoot::FindAnchorInRange`; share the lookup rather than copying it).
  - Plant: `TrySpendSapling()` then `Path->Plant()`, only when `CanPlant(State, IsPlanted(), GetSaplings())`.

- [ ] **Step 1: Write the failing test** `ThroughArcaneEyes.Character.Interaction`:
  ```cpp
  TestEqual(TEXT("nothing near"),       FTaeInteraction::Choose(false, false), ETaeInteraction::None);
  TestEqual(TEXT("sapling only"),       FTaeInteraction::Choose(true,  false), ETaeInteraction::Collect);
  TestEqual(TEXT("anchor only"),        FTaeInteraction::Choose(false, true),  ETaeInteraction::Plant);
  TestEqual(TEXT("sapling beats anchor"), FTaeInteraction::Choose(true, true), ETaeInteraction::Collect);
  ```
- [ ] **Step 2: Build** — expected: compile error.
- [ ] **Step 3: Implement** `FTaeInteraction`, `DoInteract`, the binding and validation. "Plantable anchor in range" means `CanPlant(...)` is true for its path, so a zero-sapling press does nothing.
- [ ] **Step 4: Build and run** the full suite — expected: all pass.
- [ ] **Step 5: Run** `tae_m3_assets.py` headless (command in AGENTS.md); expected log: `IA_Interact` created/mapped, no `Error:` lines; second run logs "skipping".
- [ ] **Step 6: Boot** headless on `WorldNull` — expected: no `LogTae` warnings about `InteractAction`.
- [ ] **Step 7: Commit** — `[Input][+] add interact to collect saplings and plant anchors` (include the script and the changed `IA_Interact`, `IMC_Default`, `BP_TaePlayerController` assets).

### Task 6: Overlay math

**Files:**
- Create: `Public/UI/TaeOverlayMath.h`, `Private/UI/TaeOverlayMath.cpp`
- Test: `Private/Tests/TaeOverlayMathTest.cpp`

**Interfaces:**
- Produces:
  ```cpp
  struct FTaeEdgeMarker { FVector2D Position = FVector2D::ZeroVector; float Angle = 0.f; bool bOffScreen = false; };
  struct FTaeOverlayMath
  {
      // ViewDir: direction to the target in camera space — X right, Y down, Z forward. ScreenPos is trusted only when Z > 0.
      static FTaeEdgeMarker PlaceMarker(const FVector2D& ScreenPos, const FVector& ViewDir, const FVector2D& ViewSize, float Margin);
      // One colour per spline point: points at t = i/(N-1) <= GrowthAlpha get Grown, the rest Ungrown.
      static void BuildPathColors(int32 NumPoints, float GrowthAlpha, const FLinearColor& Grown, const FLinearColor& Ungrown, TArray<FLinearColor>& Out);
  };
  ```
- `PlaceMarker` algorithm: if `ViewDir.Z > 0` and `ScreenPos` lies inside the rect inset by `Margin`, return it on-screen with `Angle = 0`. Otherwise take `D = (ViewDir.X, ViewDir.Y)` normalised (if near zero, use `(0, 1)` — straight behind points down), and from the centre `C = ViewSize / 2` scale `D` until it touches the inset rect; `Angle = atan2(D.Y, D.X)`. If `ViewSize` has a zero component, return `Position = C` (zero), `bOffScreen = true`, finite angle.

- [ ] **Step 1: Write the failing test** `ThroughArcaneEyes.UI.OverlayMath` with `ViewSize = (1000, 500)`, `Margin = 20`:
  - on-screen: `PlaceMarker((300,200), (0.1,0,1), …)` → `bOffScreen == false`, `Position == (300,200)`.
  - off right: `PlaceMarker((5000,250), (1,0,1), …)` → `bOffScreen`, `Position.X == 980`, `Position.Y == 250`.
  - behind-left: `PlaceMarker((700,250), (-1,0,-1), …)` → `Position.X == 20` (left edge, **not** mirrored to the right).
  - straight behind: `ViewDir = (0,0,-1)` → `Position == (500, 480)`.
  - degenerate: `ViewSize = (0,0)` → `FMath::IsFinite` on both coordinates and the angle.
  - colours: `BuildPathColors(5, 0.5, G, U, Out)` → `Out == {G, G, G, U, U}`; `NumPoints = 1, alpha 0` → `{G}`; `NumPoints = 0` → empty.
- [ ] **Step 2: Build** — expected: compile error.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Build and run** the new test plus the full suite — expected: all pass.
- [ ] **Step 5: Commit** — `[UI][+] add overlay marker and path colour math`

### Task 7: The constellation overlay

**Files:**
- Create: `Public/UI/STaeConnectionNetwork.h`, `Private/UI/STaeConnectionNetwork.cpp`
- Modify: `Public/Core/TaeHud.h`, `Private/Core/TaeHud.cpp`
- Modify: `AGENTS.md` (naming table row for Slate widgets)

**Interfaces:**
- Consumes: `UTaeRevealSubsystem` (Task 3), `ATaeRootPath::GetSplinePoints/GetGrowthAlpha/GetConnectionState/IsPlanted`, `FTaeOverlayMath` (Task 6), `UTaeArcaneSubsystem::GetArcaneBlendAlpha()`, `UTaeGameInstance::GetArcanePalette()`.
- Produces: `class STaeConnectionNetwork : public SLeafWidget` with `SLATE_BEGIN_ARGS` taking `TWeakObjectPtr<APlayerController> PlayerController`; `OnPaint` and `ComputeDesiredSize` overrides only. `ATaeHud::BeginPlay` creates it and adds it with `GEngine->GameViewport->AddViewportWidgetContent(…, ZOrder)` below menus; removed in `EndPlay`. No `UWidget` wrapper (the spec's wrapper only existed for placing it in `WBP_HUD`; the C++ route makes it unnecessary).

What `OnPaint` draws, when `ArcaneBlendAlpha > 0` (else nothing):
- **Projection:** once per frame, take the controller's view location/rotation; for every point compute `ViewDir` (camera space) and the screen position via `APlayerController::ProjectWorldLocationToScreen`, then convert viewport pixels to the widget's local space by `AllottedGeometry.GetLocalSize() / ViewportSize`.
- **Paths:** `GetSplinePoints(Points, 4)`, colours from `BuildPathColors` with palette `GrowthFront` (grown) and `SpectralEdge` at low alpha (ungrown), one `MakeLines` with per-point colours. Restored paths: thickness 1, opacity 0.25. Others: thickness 3. Points behind the camera split the line.
- **Anchors** (path not restored): pulsing ring. Unplanted with zero saplings: dimmer ring (the "needs a sapling" cue).
- **Saplings:** filled node in palette `GroveBloom`.
- **Off-screen anchors/saplings:** arrow at `PlaceMarker(...).Position` rotated by `Angle`. Paths never get arrows.
- **Look:** each line and marker drawn three times (base, red pass, blue pass offset by `2 px * ArcaneBlendAlpha`); pulse quantised to steps like `M_SpectralEdge` (`Floor(Time * 4) / 4`); everything multiplied by `ArcaneBlendAlpha`. Thicknesses and offsets are tuning values — constants at the top of the `.cpp`.

- [ ] **Step 1: Implement** the widget and the HUD hookup.
- [ ] **Step 2: Build** non-unity (`-DisableUnity` appended to the Build.bat line) — expected: success.
- [ ] **Step 3: Run the full suite** — expected: all pass.
- [ ] **Step 4: Boot** headless on `WorldNull` — expected: clean log, no `Error:` from Slate.
- [ ] **Step 5: Commit** — `[UI][+] draw the root network as a constellation in arcane vision`

The visual check (fade-in, arrows swinging, lines filling) is the user's PIE pass — Task 8 lists it.

### Task 8: Editor handoff and merge

**Files:**
- Create: `docs/issues/2026-11-06-m3-handoff.md` (gitignored — do not commit)
- Modify: `docs/Roadmap.md` (M3 row → in progress / done as appropriate)

- [ ] **Step 1: Write the handoff** with the manual editor steps, each with what "done" looks like:
  1. Create `BP_Sapling` (parent `ATaeSapling`), assign a placeholder mesh.
  2. In `WorldNull`, add `ATaeInteractableSpawner` + spawn points per island, with at least one guaranteed `BP_Sapling` point per broken path.
  3. Bind `SaplingText` in `WBP_HUD` next to the mana bar.
  4. Author `M_ArcaneSilhouette` (post-process, reads `CustomStencil == 1` and glows where custom depth is behind scene depth) and add it to the level's post-process volume blendables. Colour from `MPC_Arcane`.
  5. PIE check against the spec §8 gate.
- [ ] **Step 2: Update** `docs/Roadmap.md` M3 status.
- [ ] **Step 3: Final verification** — non-unity build, full suite, headless boot; all clean.
- [ ] **Step 4: Commit** — `[Docs][*] mark m3 in progress and note its editor steps`
- [ ] **Step 5: Merge** to master with `git merge --no-ff m3-arcane-as-a-sense`, subject `[UI][+] merge arcane as a sense`.
