#include "CityBlock.h"
#include "Components/InstancedStaticMeshComponent.h"

ACityBlock::ACityBlock()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Buildings = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Buildings"));
	Buildings->SetupAttachment(RootComponent);
	Buildings->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Buildings->SetCastShadow(false);   // es fondo: barata
}

void ACityBlock::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Buildings->ClearInstances();

	FRandomStream Rand(Seed);   // misma semilla = misma ciudad
	const int32 N = FMath::FloorToInt(RadiusM / CellM);

	for (int32 IX = -N; IX <= N; ++IX)
	{
		for (int32 IY = -N; IY <= N; ++IY)
		{
			const FVector2D Cell(IX * CellM, IY * CellM);
			const float Dist01 = Cell.Size() / RadiusM;
			if (Dist01 > 1.f || Rand.FRand() > Density) continue;

			// Rascacielos en el centro, casas bajas en el borde
			const float Core = FMath::Pow(1.f - Dist01, 2.5f);
			const float H = FMath::Lerp(MinHeightM, MaxHeightM, Core * Rand.FRandRange(0.35f, 1.f));
			const float W = CellM * Rand.FRandRange(0.35f, 0.65f);
			const float D = CellM * Rand.FRandRange(0.35f, 0.65f);

			// El cubo básico mide 1 m y su centro está a la mitad de la altura
			const FVector Loc(Cell.X * 100.f, Cell.Y * 100.f, H * 50.f);
			Buildings->AddInstance(FTransform(FRotator::ZeroRotator, Loc, FVector(W, D, H)));
		}
	}
}