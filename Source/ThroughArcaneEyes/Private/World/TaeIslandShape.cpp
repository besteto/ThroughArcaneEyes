// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "World/TaeIslandShape.h"

uint32 GetTypeHash(const FTaeIslandParams& Params)
{
	uint32 Hash = ::GetTypeHash(Params.Seed);
	for (const float Value : { Params.Radius, Params.OutlineNoise, Params.MoundHeight, Params.PadRadius,
		Params.OutlineMargin, Params.RimDrop, Params.UndersideDepth, Params.UndersideNoise })
	{
		Hash = HashCombine(Hash, ::GetTypeHash(Value));
	}
	for (const int32 Value : { Params.OutlinePoints, Params.RingCount, Params.TipCount })
	{
		Hash = HashCombine(Hash, ::GetTypeHash(Value));
	}
	return Hash;
}

namespace TaeIslandShape
{
	namespace
	{
		// Low whole-number frequencies so the coast closes on itself without a seam
		constexpr int32 WaveFrequencies[] = { 2, 3, 5 };
		constexpr float WaveWeights[] = { 0.5f, 0.3f, 0.2f };

		// Largest change between neighbouring outline points while bulging out to cover an actor,
		// as a fraction of Radius — keeps the bulge a headland, not a needle. Leaves room for the wobble's own
		// slope (up to ~0.07 Radius per point at the default 48 points) under a 0.25 Radius step.
		constexpr float MaxBulgeStep = 0.15f;
		constexpr float MinBulgeHalfWidthRad = UE_PI * 25.f / 180.f;

		float Wrap(float AngleRad)
		{
			const float Wrapped = FMath::Fmod(AngleRad, UE_TWO_PI);
			return Wrapped < 0.f ? Wrapped + UE_TWO_PI : Wrapped;
		}
	}

	TArray<float> MakeOutlineRadii(const FTaeIslandParams& Params, TConstArrayView<FVector2D> Keep)
	{
		const int32 Count = FMath::Max(Params.OutlinePoints, 3);
		const float StepRad = UE_TWO_PI / Count;

		FRandomStream Stream(Params.Seed);
		float Phases[UE_ARRAY_COUNT(WaveFrequencies)];
		for (float& Phase : Phases)
		{
			Phase = Stream.FRandRange(0.f, UE_TWO_PI);
		}

		// Seeded wobble, weights sum to 1 so it stays inside ±OutlineNoise
		TArray<float> Raw;
		Raw.SetNumUninitialized(Count);
		for (int32 i = 0; i < Count; ++i)
		{
			float Wave = 0.f;
			for (int32 w = 0; w < UE_ARRAY_COUNT(WaveFrequencies); ++w)
			{
				Wave += WaveWeights[w] * FMath::Sin(WaveFrequencies[w] * i * StepRad + Phases[w]);
			}
			Raw[i] = Params.Radius * (1.f + Params.OutlineNoise * Wave);
		}

		// One smoothing pass — a weighted average can't leave the band
		TArray<float> Radii;
		Radii.SetNumUninitialized(Count);
		for (int32 i = 0; i < Count; ++i)
		{
			Radii[i] = 0.25f * Raw[(i + Count - 1) % Count] + 0.5f * Raw[i] + 0.25f * Raw[(i + 1) % Count];
		}

		// Bulge out under each attached actor: full height within one point of it, cosine falloff beyond,
		// wide enough that no step between neighbours exceeds MaxBulgeStep * Radius
		for (const FVector2D& K : Keep)
		{
			const float Required = K.Length() + Params.OutlineMargin;
			const float AngleK = Wrap(FMath::Atan2(K.Y, K.X));
			const float Lift = Required - OutlineRadiusAt(Radii, AngleK);
			if (Lift <= 0.f)
			{
				continue;
			}

			const float HalfWidthRad = FMath::Max(MinBulgeHalfWidthRad,
				Lift * UE_PI / (2.f * MaxBulgeStep * Params.Radius) * StepRad);
			for (int32 i = 0; i < Count; ++i)
			{
				float Distance = FMath::Abs(Wrap(i * StepRad - AngleK));
				Distance = FMath::Min(Distance, UE_TWO_PI - Distance);
				const float Beyond = FMath::Max(0.f, Distance - StepRad);
				if (Beyond >= HalfWidthRad)
				{
					continue;
				}
				const float Weight = 0.5f * (1.f + FMath::Cos(UE_PI * Beyond / HalfWidthRad));
				Radii[i] = FMath::Max(Radii[i], FMath::Lerp(Radii[i], Required, Weight));
			}
		}

		return Radii;
	}

	float OutlineRadiusAt(TConstArrayView<float> Radii, float AngleRad)
	{
		const int32 Count = Radii.Num();
		if (Count == 0)
		{
			return 0.f;
		}
		const float Position = Wrap(AngleRad) / (UE_TWO_PI / Count);
		const int32 Index = FMath::FloorToInt32(Position) % Count;
		return FMath::Lerp(Radii[Index], Radii[(Index + 1) % Count], Position - FMath::FloorToFloat(Position));
	}

	float PlateauHeight(const FTaeIslandParams& Params, TConstArrayView<float> Radii, TConstArrayView<FVector2D> Pads, FVector2D XY)
	{
		// Mounds: the tallest of a few wide Gaussian bumps — max, not sum, so they never stack past
		// MoundHeight. Width >= 2 * height keeps each bump's slope under ~0.3. Own stream so the mounds
		// don't move in lockstep with the coast.
		float Mounds = 0.f;
		if (Params.MoundHeight > 0.f)
		{
			FRandomStream Stream(Params.Seed * 31 + 7);
			const int32 Count = Stream.RandRange(3, 6);
			const float MinSigma = FMath::Max(2.f * Params.MoundHeight, 0.15f * Params.Radius);
			const float MaxSigma = FMath::Max(MinSigma, 0.3f * Params.Radius);
			for (int32 i = 0; i < Count; ++i)
			{
				const float Angle = Stream.FRandRange(0.f, UE_TWO_PI);
				const float Reach = 0.7f * Params.Radius * FMath::Sqrt(Stream.FRand());
				const FVector2D Centre(FMath::Cos(Angle) * Reach, FMath::Sin(Angle) * Reach);
				const float Height = Params.MoundHeight * Stream.FRandRange(0.4f, 1.f);
				const float Sigma = Stream.FRandRange(MinSigma, MaxSigma);
				const float DistSquared = static_cast<float>(FVector2D::DistSquared(XY, Centre));
				Mounds = FMath::Max(Mounds, Height * FMath::Exp(-DistSquared / (2.f * Sigma * Sigma)));
			}
		}

		// Rounded drop over the last 2 * RimDrop before the coast
		const float Edge = OutlineRadiusAt(Radii, FMath::Atan2(XY.Y, XY.X));
		const float Rim = Params.RimDrop * FMath::SmoothStep(Edge - 2.f * Params.RimDrop, Edge, static_cast<float>(XY.Length()));

		// Flat at base height on every pad, easing back over a band wide enough to stay walkable
		float Fade = 1.f;
		if (Pads.Num() > 0)
		{
			float Nearest = BIG_NUMBER;
			for (const FVector2D& Pad : Pads)
			{
				Nearest = FMath::Min(Nearest, static_cast<float>(FVector2D::Distance(XY, Pad)));
			}
			const float Band = FMath::Max(0.6f * Params.PadRadius, 6.f * Params.MoundHeight);
			Fade = FMath::SmoothStep(Params.PadRadius, Params.PadRadius + Band, Nearest);
		}

		return Fade * (Mounds - Rim);
	}
}
