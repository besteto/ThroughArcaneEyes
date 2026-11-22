// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "Misc/AutomationTest.h"
#include "UDynamicMesh.h"
#include "World/TaeIslandMesh.h"
#include "World/TaeIslandShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	struct FMeshFacts
	{
		bool bClosed = false;
		int32 Triangles = 0;
		int32 Vertices = 0;
		FBox Bounds = FBox(ForceInit);
		bool bTopFacesUp = false;
	};

	FMeshFacts Inspect(const FTaeIslandParams& Params, TConstArrayView<FVector2D> Pads)
	{
		UDynamicMesh* Mesh = NewObject<UDynamicMesh>();
		TaeIslandMesh::Build(Mesh, Params, Pads);

		FMeshFacts Facts;
		Mesh->ProcessMesh([&Facts](const UE::Geometry::FDynamicMesh3& M)
		{
			Facts.bClosed = M.TriangleCount() > 0 && M.IsClosed();
			Facts.Triangles = M.TriangleCount();
			Facts.Vertices = M.VertexCount();
			for (const int32 V : M.VertexIndicesItr())
			{
				Facts.Bounds += M.GetVertex(V);
			}
			// The triangle nearest the centre of the top must face the sky, or the island renders inside out
			double Nearest = TNumericLimits<double>::Max();
			for (const int32 T : M.TriangleIndicesItr())
			{
				const FVector3d C = M.GetTriCentroid(T);
				const double D = FVector2d(C.X, C.Y).Length() + FMath::Abs(C.Z) * 10.0;
				if (D < Nearest)
				{
					Nearest = D;
					Facts.bTopFacesUp = M.GetTriNormal(T).Z > 0.9;
				}
			}
		});
		return Facts;
	}

	// Z of the top vertex nearest XY (top = above the rim drop)
	double TopZNear(const FTaeIslandParams& Params, TConstArrayView<FVector2D> Pads, const FVector2D& XY)
	{
		UDynamicMesh* Mesh = NewObject<UDynamicMesh>();
		TaeIslandMesh::Build(Mesh, Params, Pads);
		double Z = TNumericLimits<double>::Max();
		Mesh->ProcessMesh([&](const UE::Geometry::FDynamicMesh3& M)
		{
			double Nearest = TNumericLimits<double>::Max();
			for (const int32 V : M.VertexIndicesItr())
			{
				const FVector3d P = M.GetVertex(V);
				if (P.Z < -1.0)
				{
					continue;
				}
				const double D = FVector2d::Distance(FVector2d(P.X, P.Y), XY);
				if (D < Nearest)
				{
					Nearest = D;
					Z = P.Z;
				}
			}
		});
		return Z;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FTaeIslandMeshTest,
	"ThroughArcaneEyes.World.IslandMesh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTaeIslandMeshTest::RunTest(const FString& Parameters)
{
	const FTaeIslandParams Params;
	const TArray<FVector2D> Pads = { FVector2D(1400.0, 0.0) };

	const FMeshFacts Facts = Inspect(Params, Pads);
	TestTrue(TEXT("island is a closed solid"), Facts.bClosed);
	TestTrue(TEXT("triangle count is sane"), Facts.Triangles >= 500 && Facts.Triangles <= 20000);
	TestTrue(TEXT("nothing pokes above the highest mound"), Facts.Bounds.Max.Z <= Params.MoundHeight + 0.01);
	TestTrue(TEXT("underside hangs deep"), Facts.Bounds.Min.Z < -0.5 * Params.UndersideDepth);
	TestTrue(TEXT("top faces up"), Facts.bTopFacesUp);
	TestTrue(TEXT("ground under the attached actor is base height"),
		FMath::IsNearlyZero(TopZNear(Params, Pads, Pads[0]), 0.5));

	const FMeshFacts Again = Inspect(Params, Pads);
	TestEqual(TEXT("same seed, same vertex count"), Again.Vertices, Facts.Vertices);
	TestTrue(TEXT("same seed, same bounds"), Again.Bounds.Equals(Facts.Bounds, 0.001));

	FTaeIslandParams Minimal;
	Minimal.RingCount = 1;
	Minimal.TipCount = 0;
	Minimal.MoundHeight = 0.f;
	Minimal.OutlineNoise = 0.f;
	TestTrue(TEXT("minimal params still closed"), Inspect(Minimal, {}).bClosed);

	return true;
}

#endif
