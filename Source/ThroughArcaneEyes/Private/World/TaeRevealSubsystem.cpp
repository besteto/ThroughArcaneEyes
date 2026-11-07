// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "World/TaeRevealSubsystem.h"
#include "World/TaeRootPath.h"

void UTaeRevealSubsystem::RegisterPath(ATaeRootPath* Path)
{
	if (Path)
	{
		Paths.AddUnique(Path);
	}
}

void UTaeRevealSubsystem::UnregisterPath(ATaeRootPath* Path)
{
	Paths.RemoveAll([Path](const TWeakObjectPtr<ATaeRootPath>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == Path;
	});
}

void UTaeRevealSubsystem::RegisterTarget(AActor* Target, ETaeRevealKind Kind)
{
	if (!Target)
	{
		return;
	}
	for (TPair<TWeakObjectPtr<AActor>, ETaeRevealKind>& Entry : Targets)
	{
		if (Entry.Key.Get() == Target)
		{
			Entry.Value = Kind;
			return;
		}
	}
	Targets.Emplace(Target, Kind);
}

void UTaeRevealSubsystem::UnregisterTarget(AActor* Target)
{
	Targets.RemoveAll([Target](const TPair<TWeakObjectPtr<AActor>, ETaeRevealKind>& Entry)
	{
		return !Entry.Key.IsValid() || Entry.Key.Get() == Target;
	});
}

void UTaeRevealSubsystem::GetTargets(TArray<TPair<AActor*, ETaeRevealKind>>& Out) const
{
	Out.Reset();
	for (const TPair<TWeakObjectPtr<AActor>, ETaeRevealKind>& Entry : Targets)
	{
		if (AActor* Actor = Entry.Key.Get())
		{
			Out.Emplace(Actor, Entry.Value);
		}
	}
}
