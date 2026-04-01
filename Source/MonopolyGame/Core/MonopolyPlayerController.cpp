#include "MonopolyPlayerController.h"
#include "MonopolyGameMode.h"
#include "MonopolyPlayerState.h"
#include "MonopolyGameState.h"

AMonopolyPlayerController::AMonopolyPlayerController()
{
}

void AMonopolyPlayerController::BeginPlay()
{
	Super::BeginPlay();
}

AMonopolyPlayerState* AMonopolyPlayerController::GetMonopolyPlayerState() const
{
	return GetPlayerState<AMonopolyPlayerState>();
}

// ============================================================================
// Server RPCs — Client sends action requests to the authoritative server
// ============================================================================

void AMonopolyPlayerController::Server_RequestRollDice_Implementation()
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (!GM || !PS || !GM->IsPlayerTurn(PS)) return;

	// Handle jail: if in jail, try to roll doubles
	if (PS->bIsInJail)
	{
		FDiceResult Result = GM->RollDice();
		if (Result.bIsDoubles)
		{
			PS->ReleaseFromJail();
			GM->MovePlayer(PS, (PS->BoardPosition + Result.Total) % MonopolyConstants::BOARD_SIZE);
			GM->ProcessTileLanding(PS, PS->BoardPosition, Result);
		}
		else
		{
			PS->DecrementJailTurn();
			GM->FinishTurn();
		}
		return;
	}

	FDiceResult Result = GM->RollDice();

	// Three doubles in a row = go to jail
	// (ConsecutiveDoubles is tracked inside GameMode::RollDice)
	AMonopolyGameState* GS = GetWorld()->GetGameState<AMonopolyGameState>();

	int32 NewPosition = (PS->BoardPosition + Result.Total) % MonopolyConstants::BOARD_SIZE;
	GM->MovePlayer(PS, NewPosition);
	GM->ProcessTileLanding(PS, NewPosition, Result);
}

void AMonopolyPlayerController::Server_RequestBuyProperty_Implementation()
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (!GM || !PS || !GM->IsPlayerTurn(PS)) return;

	GM->TryBuyProperty(PS, PS->BoardPosition);
	GM->FinishTurn();
}

void AMonopolyPlayerController::Server_RequestDeclineProperty_Implementation()
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (!GM || !PS || !GM->IsPlayerTurn(PS)) return;

	// TODO: Trigger auction for other players
	GM->FinishTurn();
}

void AMonopolyPlayerController::Server_RequestBuildOnProperty_Implementation(int32 TilePosition)
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (!GM || !PS) return;

	GM->TryBuildOnProperty(PS, TilePosition);
}

void AMonopolyPlayerController::Server_RequestMortgage_Implementation(int32 TilePosition)
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (!GM || !PS) return;

	GM->TryMortgageProperty(PS, TilePosition);
}

void AMonopolyPlayerController::Server_RequestUnmortgage_Implementation(int32 TilePosition)
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (!GM || !PS) return;

	GM->TryUnmortgageProperty(PS, TilePosition);
}

void AMonopolyPlayerController::Server_RequestEndTurn_Implementation()
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (!GM || !PS || !GM->IsPlayerTurn(PS)) return;

	GM->FinishTurn();
}

void AMonopolyPlayerController::Server_RequestJailEscape_Implementation(EJailEscapeMethod Method)
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (!GM || !PS || !GM->IsPlayerTurn(PS)) return;

	GM->TryEscapeJail(PS, Method);
}

void AMonopolyPlayerController::Server_RequestTrade_Implementation(const FTradeOffer& Offer)
{
	AMonopolyGameState* GS = GetWorld()->GetGameState<AMonopolyGameState>();
	if (!GS) return;

	// Forward offer to the receiving player
	if (GS->PlayerArray.IsValidIndex(Offer.ReceivingPlayerIndex))
	{
		AMonopolyPlayerState* Receiver = Cast<AMonopolyPlayerState>(GS->PlayerArray[Offer.ReceivingPlayerIndex]);
		if (Receiver)
		{
			AMonopolyPlayerController* ReceiverPC = Cast<AMonopolyPlayerController>(Receiver->GetOwner());
			if (ReceiverPC) ReceiverPC->Client_ShowTradeOffer(Offer);
		}
	}
}

void AMonopolyPlayerController::Server_RespondToTrade_Implementation(bool bAccepted)
{
	if (!bAccepted) return;

	// TODO: Store pending trade offer and execute here
	// AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	// GM->ExecuteTrade(PendingOffer);
}

void AMonopolyPlayerController::Server_SetReady_Implementation(bool bReady)
{
	AMonopolyPlayerState* PS = GetMonopolyPlayerState();
	if (PS) PS->bIsReady = bReady;
}

void AMonopolyPlayerController::Server_RequestStartGame_Implementation()
{
	AMonopolyGameMode* GM = GetWorld()->GetAuthGameMode<AMonopolyGameMode>();
	if (GM) GM->StartGame();
}

// ============================================================================
// Client RPCs — Server sends notifications to specific clients
// ============================================================================

void AMonopolyPlayerController::Client_NotifyYourTurn_Implementation()
{
	// UI: Show "Your Turn" prompt, enable dice roll button
}

void AMonopolyPlayerController::Client_ShowPropertyPurchaseOffer_Implementation(int32 TilePosition, int32 Price)
{
	// UI: Show buy/decline dialog
}

void AMonopolyPlayerController::Client_ShowCardEffect_Implementation(const FCardData& Card)
{
	// UI: Show card animation and text
}

void AMonopolyPlayerController::Client_NotifyPayment_Implementation(int32 Amount, const FString& Reason)
{
	// UI: Show payment notification
}

void AMonopolyPlayerController::Client_ShowTradeOffer_Implementation(const FTradeOffer& Offer)
{
	// UI: Show trade dialog
}

void AMonopolyPlayerController::Client_NotifyJailOptions_Implementation(bool bHasCard, int32 JailTurnsLeft)
{
	// UI: Show jail escape options
}

void AMonopolyPlayerController::Client_NotifyGameOver_Implementation(int32 WinnerIndex)
{
	// UI: Show game over screen
}

void AMonopolyPlayerController::Client_ShowMessage_Implementation(const FString& Message)
{
	// UI: Show toast message
}
