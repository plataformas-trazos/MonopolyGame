#include "PieceActor.h"
#include "Components/StaticMeshComponent.h"

APieceActor::APieceActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	PieceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PieceMesh"));
	PieceMesh->SetupAttachment(Root);
}

void APieceActor::BeginPlay()
{
	Super::BeginPlay();

	if (PieceMesh && PieceMesh->GetMaterial(0))
	{
		DynamicMaterial = PieceMesh->CreateAndSetMaterialInstanceDynamic(0);
	}
}

void APieceActor::InitializeForPlayer(int32 PlayerIndex, FLinearColor Color)
{
	OwnerPlayerIndex = PlayerIndex;
	SetPieceColor(Color);
}

void APieceActor::SetPieceColor(FLinearColor Color)
{
	PieceColor = Color;
	if (DynamicMaterial)
	{
		DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
	}
}

void APieceActor::MoveToPosition(const FVector& TargetLocation, float Duration)
{
	AnimationPath.Empty();
	AnimationPath.Add(TargetLocation);
	CurrentPathIndex = 0;
	AnimDuration = Duration;
	StartNextStep();
}

void APieceActor::AnimateAlongPath(const TArray<FVector>& Path, float StepDuration)
{
	if (Path.Num() == 0) return;

	AnimationPath = Path;
	CurrentPathIndex = 0;
	AnimDuration = StepDuration;
	StartNextStep();
}

void APieceActor::StartNextStep()
{
	if (!AnimationPath.IsValidIndex(CurrentPathIndex))
	{
		FinishAnimation();
		return;
	}

	AnimStartLocation = GetActorLocation();
	AnimTargetLocation = AnimationPath[CurrentPathIndex];
	AnimElapsed = 0.f;
	bIsAnimating = true;
	SetActorTickEnabled(true);
}

void APieceActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsAnimating) return;

	AnimElapsed += DeltaTime;
	float Alpha = FMath::Clamp(AnimElapsed / AnimDuration, 0.f, 1.f);

	// Smooth interpolation with slight hop
	FVector NewLocation = FMath::Lerp(AnimStartLocation, AnimTargetLocation, Alpha);

	// Add a parabolic hop
	float HopHeight = 30.f;
	float Hop = HopHeight * FMath::Sin(Alpha * PI);
	NewLocation.Z += Hop;

	SetActorLocation(NewLocation);

	if (Alpha >= 1.f)
	{
		SetActorLocation(AnimTargetLocation);
		CurrentPathIndex++;

		if (CurrentPathIndex >= AnimationPath.Num())
		{
			FinishAnimation();
		}
		else
		{
			StartNextStep();
		}
	}
}

void APieceActor::FinishAnimation()
{
	bIsAnimating = false;
	SetActorTickEnabled(false);
	AnimationPath.Empty();
	OnMovementComplete.Broadcast();
}
