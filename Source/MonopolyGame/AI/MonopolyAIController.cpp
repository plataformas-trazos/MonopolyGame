#include "MonopolyAIController.h"
#include "Core/MonopolyPlayerState.h"
#include "Core/MonopolyGameMode.h"
#include "Core/MonopolyPlayerController.h"
#include "Board/BoardManager.h"
#include "Kismet/GameplayStatics.h"

AMonopolyAIController::AMonopolyAIController()
{
}

AMonopolyPlayerState* AMonopolyAIController::GetBotPlayerState() const
{
	APawn* MyPawn = GetPawn();
	if (!MyPawn) return nullptr;
	return MyPawn->GetPlayerState<AMonopolyPlayerState>();
}

void AMonopolyAIController::ProcessTurn()
{
	AMonopolyPlayerState* PS = GetBotPlayerState();
	if (!PS) return;

	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	if (!GM) return;

	// Handle jail
	if (PS->bIsInJail)
	{
		EJailEscapeMethod Method = ChooseJailEscapeMethod();
		if (Method != EJailEscapeMethod::RollDoubles)
		{
			GM->TryEscapeJail(PS, Method);
		}
		// Roll dice (either to try doubles or after escaping)
		FDiceResult Result = GM->RollDice();
		if (PS->bIsInJail)
		{
			// Still in jail (didn't roll doubles)
			PS->DecrementJailTurn();
			GM->FinishTurn();
			return;
		}

		// Escaped — move normally
		int32 NewPos = (PS->BoardPosition + Result.Total) % MonopolyConstants::BOARD_SIZE;
		GM->MovePlayer(PS, NewPos);
		GM->ProcessTileLanding(PS, NewPos, Result);
		return;
	}

	// Normal turn: roll dice
	FDiceResult Result = GM->RollDice();
	int32 NewPos = (PS->BoardPosition + Result.Total) % MonopolyConstants::BOARD_SIZE;
	GM->MovePlayer(PS, NewPos);

	// AI decides on tile action automatically in ProcessTileLanding
	// For buying, the GameMode will check and we handle it here
	GM->ProcessTileLanding(PS, NewPos, Result);

	// Try building on properties we own
	int32 BuildTarget = ChoosePropertyToBuild();
	if (BuildTarget >= 0)
	{
		GM->TryBuildOnProperty(PS, BuildTarget);
	}

	GM->FinishTurn();
}

bool AMonopolyAIController::ShouldBuyProperty(int32 TilePosition) const
{
	AMonopolyPlayerState* PS = GetBotPlayerState();
	if (!PS) return false;

	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	if (!GM) return false;

	float Value = EvaluatePropertyValue(TilePosition);

	// Always buy if it completes a monopoly
	if (WouldCompleteMonopoly(TilePosition)) return true;

	// Check if we can afford it while keeping a reserve
	const FTileData* Tile = nullptr;
	// Get tile data from board manager (would need reference)
	// For now: simple heuristic based on balance
	if (PS->Balance - MinCashReserve <= 0) return false;

	// Random factor based on aggressiveness
	float Roll = FMath::FRand();
	return Roll < (BuyAggressiveness * Value);
}

int32 AMonopolyAIController::ChoosePropertyToBuild() const
{
	AMonopolyPlayerState* PS = GetBotPlayerState();
	if (!PS) return -1;

	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	if (!GM) return -1;

	// Find properties where we have a monopoly and can build
	int32 BestPosition = -1;
	int32 LowestBuildCount = MonopolyConstants::HOTEL_BUILDING_COUNT;

	for (const FOwnedProperty& Prop : PS->OwnedProperties)
	{
		if (Prop.bIsMortgaged || !Prop.CanBuild()) continue;
		if (!GM->PlayerHasMonopoly(PS, Prop.Group)) continue;

		// Prefer building on properties with fewer buildings (even building rule)
		if (Prop.BuildingCount < LowestBuildCount)
		{
			// Check if we can afford it and maintain reserve
			if (PS->Balance - MinCashReserve > 0)
			{
				float Roll = FMath::FRand();
				if (Roll < BuildAggressiveness)
				{
					BestPosition = Prop.TilePosition;
					LowestBuildCount = Prop.BuildingCount;
				}
			}
		}
	}

	return BestPosition;
}

EJailEscapeMethod AMonopolyAIController::ChooseJailEscapeMethod() const
{
	AMonopolyPlayerState* PS = GetBotPlayerState();
	if (!PS) return EJailEscapeMethod::RollDoubles;

	// Use card if available
	if (PS->GetOutOfJailCards > 0)
	{
		return EJailEscapeMethod::UseCard;
	}

	// Pay fine if we have lots of money and few turns left
	if (PS->CanAfford(MonopolyConstants::JAIL_FINE) && PS->Balance > MinCashReserve + MonopolyConstants::JAIL_FINE)
	{
		// Pay if last jail turn (about to be forced to pay anyway)
		if (PS->JailTurnsRemaining <= 1)
		{
			return EJailEscapeMethod::PayFine;
		}
		// Or if we own properties that need buildings
		if (PS->OwnedProperties.Num() > 4)
		{
			return EJailEscapeMethod::PayFine;
		}
	}

	// Default: try to roll doubles
	return EJailEscapeMethod::RollDoubles;
}

float AMonopolyAIController::EvaluatePropertyValue(int32 TilePosition) const
{
	// Simple heuristic: properties closer to the middle of the board are more valuable
	// (higher traffic probability)
	// Properties that would complete a set are much more valuable

	if (WouldCompleteMonopoly(TilePosition)) return 1.0f;

	AMonopolyPlayerState* PS = GetBotPlayerState();
	if (!PS) return 0.5f;

	// Count how many properties in the same group we already own
	// More = more valuable (closer to monopoly)
	EPropertyGroup Group = EPropertyGroup::None;
	for (const FOwnedProperty& Prop : PS->OwnedProperties)
	{
		if (Prop.TilePosition == TilePosition)
		{
			Group = Prop.Group;
			break;
		}
	}

	int32 OwnedInGroup = PS->CountPropertiesInGroup(Group);
	float GroupBonus = OwnedInGroup * 0.2f;

	// Railroads and utilities have consistent value
	// Orange/Red groups statistically most landed on
	float BaseValue = 0.5f;
	return FMath::Clamp(BaseValue + GroupBonus, 0.f, 1.f);
}

bool AMonopolyAIController::WouldCompleteMonopoly(int32 TilePosition) const
{
	AMonopolyPlayerState* PS = GetBotPlayerState();
	AMonopolyGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AMonopolyGameMode>() : nullptr;
	if (!PS || !GM) return false;

	// This would require checking if buying this property gives us all in the group
	// Simplified: check current ownership count vs group size - 1
	// (If we own GroupSize - 1, buying one more completes it)

	// Would need BoardManager access for full implementation
	return false;
}
