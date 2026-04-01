#include "TileActor.h"
#include "Components/StaticMeshComponent.h"

ATileActor::ATileActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	TileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TileMesh"));
	TileMesh->SetupAttachment(Root);

	BuildingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BuildingMesh"));
	BuildingMesh->SetupAttachment(Root);
	BuildingMesh->SetVisibility(false);

	// Default piece positions (up to 8 players)
	PieceStandPositions = {
		FVector(20.f, 20.f, 10.f),
		FVector(-20.f, 20.f, 10.f),
		FVector(20.f, -20.f, 10.f),
		FVector(-20.f, -20.f, 10.f),
		FVector(0.f, 30.f, 10.f),
		FVector(0.f, -30.f, 10.f),
		FVector(30.f, 0.f, 10.f),
		FVector(-30.f, 0.f, 10.f)
	};
}

void ATileActor::BeginPlay()
{
	Super::BeginPlay();

	// Create dynamic material for color changes
	if (TileMesh && TileMesh->GetMaterial(0))
	{
		DynamicMaterial = TileMesh->CreateAndSetMaterialInstanceDynamic(0);
	}
}

void ATileActor::InitializeFromData(const FTileData& InData)
{
	TileData = InData;
	BoardPosition = InData.Position;

	if (DynamicMaterial && InData.Group != EPropertyGroup::None)
	{
		DynamicMaterial->SetVectorParameterValue(TEXT("GroupColor"), InData.GroupColor);
	}
}

void ATileActor::SetHighlighted(bool bHighlight)
{
	if (DynamicMaterial)
	{
		DynamicMaterial->SetScalarParameterValue(TEXT("Highlight"), bHighlight ? 1.f : 0.f);
	}
}

void ATileActor::SetOwnerColor(FLinearColor Color)
{
	if (DynamicMaterial)
	{
		DynamicMaterial->SetVectorParameterValue(TEXT("OwnerColor"), Color);
	}
}

void ATileActor::UpdateBuildings(int32 BuildingCount)
{
	if (!BuildingMesh) return;

	if (BuildingCount <= 0)
	{
		BuildingMesh->SetVisibility(false);
	}
	else
	{
		BuildingMesh->SetVisibility(true);
		// Scale to represent number of houses (1-4) or hotel (5)
		float Scale = (BuildingCount == MonopolyConstants::HOTEL_BUILDING_COUNT) ? 2.f : 0.5f * BuildingCount;
		BuildingMesh->SetWorldScale3D(FVector(Scale, Scale, Scale));
	}
}

FVector ATileActor::GetPiecePosition(int32 OffsetIndex) const
{
	if (PieceStandPositions.IsValidIndex(OffsetIndex))
	{
		return GetActorLocation() + PieceStandPositions[OffsetIndex];
	}
	return GetActorLocation() + FVector(0.f, 0.f, 10.f);
}
