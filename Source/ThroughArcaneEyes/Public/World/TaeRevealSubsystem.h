// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TaeRevealSubsystem.generated.h"

class ATaeRootPath;

UENUM()
enum class ETaeRevealKind : uint8
{
	Anchor,
	Sapling,
};

// Live list of what Arcane Vision reveals. Actors register in BeginPlay and unregister in EndPlay;
// the overlay reads it every frame. Weak pointers, so a stale entry is skipped, never dereferenced.
UCLASS()
class THROUGHARCANEEYES_API UTaeRevealSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterPath(ATaeRootPath* Path);
	void UnregisterPath(ATaeRootPath* Path);

	// Registering the same actor again updates its kind instead of adding a second entry.
	void RegisterTarget(AActor* Target, ETaeRevealKind Kind);
	void UnregisterTarget(AActor* Target);

	const TArray<TWeakObjectPtr<ATaeRootPath>>& GetPaths() const { return Paths; }

	// Skips stale entries.
	void GetTargets(TArray<TPair<AActor*, ETaeRevealKind>>& Out) const;

private:
	TArray<TWeakObjectPtr<ATaeRootPath>> Paths;
	TArray<TPair<TWeakObjectPtr<AActor>, ETaeRevealKind>> Targets;
};
