// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "World/TaeIslandMesh.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "GeometryScript/MeshDeformFunctions.h"
#include "GeometryScript/MeshNormalsFunctions.h"
#include "GeometryScript/MeshSelectionFunctions.h"
#include "UDynamicMesh.h"
#include "World/TaeIslandShape.h"

namespace TaeIslandMesh
{
	namespace
	{
		using UE::Geometry::FDynamicMesh3;
		using UE::Geometry::FIndex3i;

		// Concentric rings on the walkable top; ~100 cm apart at the default radius
		constexpr int32 TopRings = 12;
		// The underside's rings sink to this share of UndersideDepth; tips reach the rest
		constexpr float RingDepthShare = 0.6f;
		constexpr float ApexDepthShare = 0.75f;
		// Smallest underside ring, as a share of the coast
		constexpr float BottomRingScale = 0.2f;
		// How far the underside's rings wander off-centre in total, as a share of Radius
		constexpr float MaxDrift = 0.1f;
		// Underside noise period ~400 cm: rocky, not bumpy
		constexpr float NoiseFrequency = 1.f / 400.f;
		// Faces meeting sharper than this keep a hard edge — a rock, not a blob
		constexpr float HardEdgeDeg = 60.f;

		struct FTip
		{
			float AngleRad;
			float Depth;
			float WidthRad;
		};

		// Triangles between two rings of equal size, both in increasing angle, Upper above or inside Lower.
		// Winding matches the top fan so every face points out of the solid.
		void Stitch(FDynamicMesh3& M, const TArray<int32>& Upper, const TArray<int32>& Lower)
		{
			const int32 N = Upper.Num();
			for (int32 i = 0; i < N; ++i)
			{
				const int32 j = (i + 1) % N;
				M.AppendTriangle(FIndex3i(Upper[i], Upper[j], Lower[j]));
				M.AppendTriangle(FIndex3i(Upper[i], Lower[j], Lower[i]));
			}
		}
	}

	void Build(UDynamicMesh* Mesh, const FTaeIslandParams& Params, TConstArrayView<FVector2D> Pads)
	{
		if (!Mesh)
		{
			return;
		}

		const TArray<float> Radii = TaeIslandShape::MakeOutlineRadii(Params, Pads);
		const int32 N = Radii.Num();
		const float StepRad = UE_TWO_PI / N;
		const float RingDepth = RingDepthShare * Params.UndersideDepth;

		// Own stream so tips and drift don't move in lockstep with the coast or the mounds
		FRandomStream Stream(Params.Seed * 131 + 17);
		TArray<FTip> Tips;
		for (int32 t = 0; t < Params.TipCount; ++t)
		{
			FTip Tip;
			Tip.AngleRad = static_cast<float>(Stream.FRandRange(0.f, UE_TWO_PI));
			Tip.Depth = static_cast<float>(Stream.FRandRange(0.5f, 1.f)) * (1.f - RingDepthShare) * Params.UndersideDepth;
			Tip.WidthRad = static_cast<float>(Stream.FRandRange(0.25f, 0.5f));
			Tips.Add(Tip);
		}
		TArray<FVector2D> Drift;
		FVector2D Offset = FVector2D::ZeroVector;
		for (int32 k = 0; k < Params.RingCount; ++k)
		{
			Offset += FVector2D(Stream.FRandRange(-1.f, 1.f), Stream.FRandRange(-1.f, 1.f))
				* (MaxDrift * Params.Radius / FMath::Max(Params.RingCount, 1));
			Drift.Add(Offset);
		}

		auto TipDepthAt = [&Tips](float AngleRad, float Share)
		{
			float Deepest = 0.f;
			for (const FTip& Tip : Tips)
			{
				float Delta = FMath::Abs(FMath::Fmod(AngleRad - Tip.AngleRad + 3.f * UE_PI, UE_TWO_PI) - UE_PI);
				Deepest = FMath::Max(Deepest, Tip.Depth * FMath::Exp(-FMath::Square(Delta / Tip.WidthRad)));
			}
			return Deepest * Share * Share;
		};

		Mesh->EditMesh([&](FDynamicMesh3& M)
		{
			M.Clear();
			M.EnableAttributes();

			auto Plateau = [&](const FVector2D& XY)
			{
				return FVector3d(XY.X, XY.Y, TaeIslandShape::PlateauHeight(Params, Radii, Pads, XY));
			};

			// Top: centre fan, then rings out to the coast
			const int32 Centre = M.AppendVertex(Plateau(FVector2D::ZeroVector));
			TArray<int32> Previous;
			for (int32 k = 1; k <= TopRings; ++k)
			{
				const float Share = static_cast<float>(k) / TopRings;
				TArray<int32> Ring;
				for (int32 i = 0; i < N; ++i)
				{
					const float Angle = i * StepRad;
					Ring.Add(M.AppendVertex(Plateau(FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (Share * Radii[i]))));
				}
				if (k == 1)
				{
					for (int32 i = 0; i < N; ++i)
					{
						M.AppendTriangle(FIndex3i(Centre, Ring[(i + 1) % N], Ring[i]));
					}
				}
				else
				{
					Stitch(M, Previous, Ring);
				}
				Previous = MoveTemp(Ring);
			}

			// Underside: rings shrink and wander as they sink, dragged down under each tip
			for (int32 k = 1; k <= Params.RingCount; ++k)
			{
				const float Share = static_cast<float>(k) / Params.RingCount;
				const float Scale = 1.f - (1.f - BottomRingScale) * Share;
				const float Depth = Params.RimDrop + RingDepth * FMath::Pow(Share, 1.5f);
				TArray<int32> Ring;
				for (int32 i = 0; i < N; ++i)
				{
					const float Angle = i * StepRad;
					const FVector2D XY = Drift[k - 1] + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (Scale * Radii[i]);
					Ring.Add(M.AppendVertex(FVector3d(XY.X, XY.Y, -Depth - TipDepthAt(Angle, Share))));
				}
				Stitch(M, Previous, Ring);
				Previous = MoveTemp(Ring);
			}

			// Close the bottom on a single apex under the last ring
			const FVector2D Last = Drift.Num() > 0 ? Drift.Last() : FVector2D::ZeroVector;
			const int32 Apex = M.AppendVertex(FVector3d(Last.X, Last.Y, -(Params.RimDrop + ApexDepthShare * Params.UndersideDepth)));
			for (int32 i = 0; i < N; ++i)
			{
				M.AppendTriangle(FIndex3i(Previous[i], Previous[(i + 1) % N], Apex));
			}
		}, EDynamicMeshChangeType::GeneralEdit, EDynamicMeshAttributeChangeFlags::Unknown);

		// Stock Geometry Script for the finish: rough up the underside only, then rock-style normals
		if (Params.UndersideNoise > 0.f)
		{
			constexpr double Far = 1.0e7;
			const double Below = -FMath::Max(1.5 * Params.RimDrop, 50.0);
			FGeometryScriptMeshSelection Underside;
			UGeometryScriptLibrary_MeshSelectionFunctions::SelectMeshElementsInBox(Mesh, Underside,
				FBox(FVector(-Far, -Far, -Far), FVector(Far, Far, Below)), EGeometryScriptMeshSelectionType::Vertices, false, 1);
			if (Underside.GetNumSelected() > 0)
			{
				FGeometryScriptPerlinNoiseOptions Noise;
				Noise.BaseLayer.Magnitude = Params.UndersideNoise;
				Noise.BaseLayer.Frequency = NoiseFrequency;
				Noise.BaseLayer.RandomSeed = Params.Seed;
				UGeometryScriptLibrary_MeshDeformFunctions::ApplyPerlinNoiseToMesh2(Mesh, Underside, Noise);
			}
		}

		FGeometryScriptSplitNormalsOptions Split;
		Split.bSplitByOpeningAngle = true;
		Split.OpeningAngleDeg = HardEdgeDeg;
		UGeometryScriptLibrary_MeshNormalsFunctions::ComputeSplitNormals(Mesh, Split, FGeometryScriptCalculateNormalsOptions());
	}
}
