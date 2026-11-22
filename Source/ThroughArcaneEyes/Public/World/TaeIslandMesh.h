// Copyright © 2026 Helen Allien Poe. See LICENSE.

#pragma once

#include "CoreMinimal.h"

struct FTaeIslandParams;
class UDynamicMesh;

namespace TaeIslandMesh
{
	// Clears Mesh and builds the closed rock island in local space: a walkable top on the plateau height
	// field, rings shrinking below the coast into a jagged underside. Pads = local XY of attached actors.
	THROUGHARCANEEYES_API void Build(UDynamicMesh* Mesh, const FTaeIslandParams& Params, TConstArrayView<FVector2D> Pads);
}
