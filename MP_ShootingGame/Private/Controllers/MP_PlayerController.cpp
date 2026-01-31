// Fill out your copyright notice in the Description page of Project Settings.


#include "Controllers/MP_PlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "HUD/MP_MainHUD.h"
#include "Widgets/MP_PlayerWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Characters/PlayerCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Mode/MP_GameMode.h"
#include "Widgets/MP_AnnounceWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameStates/MP_GameState.h"
#include "PlayerStates/MP_PlayerState.h"
#include "Components/Button.h"
#include "Components/MP_CombatComponent.h"
#include "Components/Image.h"
#include "Widgets/MP_ReturnToMainMenu.h"

void AMP_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	MainHUD = Cast<AMP_MainHUD>(GetHUD());

	/*MatchState는 GameMode에 존재, HUD는 PlayerController에 존재
	* 게임 시작 실행 순서
	* 1. GameMode 생성
	* 2. MatchState 설정 (WaitingToStart)
	* 3. PlayerController 생성
	* 4. HUD 생성
	* 
	* if (MainHUD)
	* {
	*	MainHUD->AddAnnounceWidget();
	* }
	*/
}

void AMP_PlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	SetHUDTime();
	CheckTimeSync(DeltaTime);
	PollInit();
	CheckPing(DeltaTime);
}

void AMP_PlayerController::CheckPing(float DeltaTime)
{
	HighPingRunningTIme += DeltaTime;

	if (HighPingRunningTIme > CheckPingFrequency)
	{
		PlayerState = !PlayerState ? GetPlayerState<AMP_PlayerState>() : PlayerState;

		if (PlayerState)
		{
			if (PlayerState->GetPingInMilliseconds() * 4 > HighPingThreshold)
			{
				PlayHighPingAnimation();
				PingAnimationRunningTime = 0.f;
				ServerReportPingStatus(true);
			}
			else
			{
				ServerReportPingStatus(false);
			}
		}

		HighPingRunningTIme = 0.f;
	}

	PingAnimationRunningTime += DeltaTime;
	if (PingAnimationRunningTime > HighPingDuration)
	{
		StopHighPingAnimation();
	}
}

void AMP_PlayerController::ServerReportPingStatus_Implementation(bool bHighPing)
{
	HighPingDelegate.Broadcast(bHighPing);
}

void AMP_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalPlayerController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	if (!InputComponent) return;

	InputComponent->BindAction("Quit", IE_Pressed, this, &ThisClass::ShowReturnToMainMenu);
}

void AMP_PlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();

	if (IsLocalController())
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
	}
}

void AMP_PlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, MatchState);
}

void AMP_PlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (IsLocalController())
	{
		ApplyDisableInput();
	}

	APlayerCharacter* OwningCharacter = Cast<APlayerCharacter>(InPawn);

	if (OwningCharacter)
	{
		SetHUDHealth(OwningCharacter->GetCurrentHealth(), OwningCharacter->GetMaxHealth());
	}
}

void AMP_PlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();

	if (IsLocalController())
	{
		ApplyDisableInput();
	}
}

void AMP_PlayerController::PlayHighPingAnimation()
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->HighPingImage && MainHUD->PlayerWidget->HighPingAnimation)
	{
		MainHUD->PlayerWidget->HighPingImage->SetOpacity(1.f);
		MainHUD->PlayerWidget->PlayAnimation(MainHUD->PlayerWidget->HighPingAnimation, 0.f, 5);
	}
}

void AMP_PlayerController::StopHighPingAnimation()
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->HighPingImage && MainHUD->PlayerWidget->HighPingAnimation)
	{
		MainHUD->PlayerWidget->HighPingImage->SetOpacity(0.f);

		if (MainHUD->PlayerWidget->IsAnimationPlaying(MainHUD->PlayerWidget->HighPingAnimation))
		{
			MainHUD->PlayerWidget->StopAnimation(MainHUD->PlayerWidget->HighPingAnimation);
		}	
	}
}

void AMP_PlayerController::SetHUDHealth(float CurrentHealth, float MaxHealth)
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->HealthBar && MainHUD->PlayerWidget->HealthText)
	{
		const float HealthPercent = CurrentHealth / MaxHealth;
		MainHUD->PlayerWidget->HealthBar->SetPercent(HealthPercent);

		FString HealthText = FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(CurrentHealth), FMath::CeilToInt(MaxHealth));
		MainHUD->PlayerWidget->HealthText->SetText(FText::FromString(HealthText));
	}
}

void AMP_PlayerController::SetHUDScore(float Score)
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->ScoreText)
	{
		FString ScoreText = FString::Printf(TEXT("%d"), FMath::FloorToInt(Score));
		MainHUD->PlayerWidget->ScoreText->SetText(FText::FromString(ScoreText));
	}
}

void AMP_PlayerController::SetHUDDeath(int32 Death)
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->DeathText)
	{
		FString DeathText = FString::Printf(TEXT("%d"), Death);
		MainHUD->PlayerWidget->DeathText->SetText(FText::FromString(DeathText));
	}
}

void AMP_PlayerController::SetHUDAmmo(int32 AmmoCount)
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->AmmoText)
	{
		FString AmmoText = FString::Printf(TEXT("%d"), AmmoCount);
		MainHUD->PlayerWidget->AmmoText->SetText(FText::FromString(AmmoText));
	}
}

void AMP_PlayerController::SetHUDCarriedAmmo(int32 CarriedAmmoCount)
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->CarriedAmmoText)
	{
		FString CarriedAmmoText = FString::Printf(TEXT("%d"), CarriedAmmoCount);
		MainHUD->PlayerWidget->CarriedAmmoText->SetText(FText::FromString(CarriedAmmoText));
	}
}

void AMP_PlayerController::SetHUDMatchCountdown(float Countdown)
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->MatchCountdownText)
	{
		int32 CheckTimeLeft = FMath::FloorToInt(Countdown);
		if (CheckTimeLeft < 0)
		{
			MainHUD->PlayerWidget->MatchCountdownText->SetText(FText());
			return;
		}

		int32 Minutes = FMath::FloorToInt(Countdown / 60.f);
		int32 Seconds = Countdown - Minutes * 60;

		FString MatchCountdownText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
		MainHUD->PlayerWidget->MatchCountdownText->SetText(FText::FromString(MatchCountdownText));
	}
}

void AMP_PlayerController::SetHUDAnnounceCountdown(float Countdown)
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->AnnounceWidget && MainHUD->AnnounceWidget->WarmupTimerText)
	{
		int32 CheckTimeLeft = FMath::FloorToInt(Countdown);
		if (CheckTimeLeft < 0)
		{
			MainHUD->AnnounceWidget->WarmupTimerText->SetText(FText());
			return;
		}

		int32 Minutes = FMath::FloorToInt(Countdown / 60.f);
		int32 Seconds = Countdown - Minutes * 60;

		FString WarmupTimerText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
		MainHUD->AnnounceWidget->WarmupTimerText->SetText(FText::FromString(WarmupTimerText));
	}
}

void AMP_PlayerController::SetHUDGrenades(int32 Grenades)
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD && MainHUD->PlayerWidget && MainHUD->PlayerWidget->GrenadesText)
	{
		FString GrenadesText = FString::Printf(TEXT("%d"), Grenades);
		MainHUD->PlayerWidget->GrenadesText->SetText(FText::FromString(GrenadesText));
	}
}

void AMP_PlayerController::SetHUDTime()
{
	uint32 TimeLeft = 0.f;

	if (MatchState == MatchState::WaitingToStart)
	{
		TimeLeft = FMath::CeilToInt(WarmupTime - GetServerTime() + LevelStartingTime);
	}
	else if (MatchState == MatchState::InProgress)
	{
		TimeLeft = FMath::CeilToInt(WarmupTime - GetServerTime() + LevelStartingTime + MatchTime);
	}
	else if (MatchState == MatchState::PostMatch)
	{
		TimeLeft = FMath::CeilToInt(WarmupTime - GetServerTime() + LevelStartingTime + MatchTime + PostMatchTime);
	}

	if (LastTimeLeft != TimeLeft)
	{
		if (MatchState == MatchState::WaitingToStart || MatchState == MatchState::PostMatch)
		{
			SetHUDAnnounceCountdown(TimeLeft);
		}
		if (MatchState == MatchState::InProgress)
		{
			SetHUDMatchCountdown(TimeLeft);
		}
	}

	LastTimeLeft = TimeLeft;
}

void AMP_PlayerController::ServerRequestServerTime_Implementation(float ClientRequestTime)
{
	float ServerTime = GetWorld()->GetTimeSeconds();
	ClientReceiveServerTime(ClientRequestTime, ServerTime);
}

void AMP_PlayerController::ClientReceiveServerTime_Implementation(float ClientRequestTime, float ServerTimeReceivedClientRequest)
{
	float RoundTripTime = GetWorld()->GetTimeSeconds() - ClientRequestTime;
	SingleTripTime = RoundTripTime / 2.f;

	float CurrentServerTime = ServerTimeReceivedClientRequest + SingleTripTime;

	ClientServerDelta = CurrentServerTime - GetWorld()->GetTimeSeconds();
}

float AMP_PlayerController::GetServerTime()
{
	if (HasAuthority())
	{
		return GetWorld()->GetTimeSeconds();
	}
	else
	{
		return GetWorld()->GetTimeSeconds() + ClientServerDelta;
	}
}


void AMP_PlayerController::CheckTimeSync(float DeltaTime)
{
	TimeSyncRunningTime += DeltaTime;

	if (IsLocalController() && TimeSyncRunningTime > TimeSyncFrequency)
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
		TimeSyncRunningTime = 0.f;
	}
}

void AMP_PlayerController::ServerCheckMatchState_Implementation()
{
	AMP_GameMode* GameMode = Cast<AMP_GameMode>(UGameplayStatics::GetGameMode(this));

	if (GameMode)
	{
		MatchState = GameMode->GetMatchState();
		MatchTime = GameMode->MatchTime;
		WarmupTime = GameMode->WarmupTime;
		PostMatchTime = GameMode->PostMatchTime;
		LevelStartingTime = GameMode->LevelStartingTime;
		ClientJoinMidGame(MatchState, MatchTime, WarmupTime, PostMatchTime, LevelStartingTime);
	}
}

void AMP_PlayerController::ClientJoinMidGame_Implementation(FName StateOfMatch, float TimeOfMatch, float TimeOfWarmup, float TimeOfPostMatch, float StartingTime)
{
	MatchState = StateOfMatch;
	MatchTime = TimeOfMatch;
	WarmupTime = TimeOfWarmup;
	PostMatchTime = TimeOfPostMatch;
	LevelStartingTime = StartingTime;
	OnMatchStateSet(MatchState);

	if (MainHUD && MatchState == MatchState::WaitingToStart)
	{
		MainHUD->AddAnnounceWidget();
	}
}

void AMP_PlayerController::OnMatchStateSet(FName State)
{
	MatchState = State;

	if (MatchState == MatchState::InProgress)
	{
		HandleMatchStateInProgress();
	}
	else if (MatchState == MatchState::PostMatch)
	{
		HandlePostMatch();
	}
}

void AMP_PlayerController::OnRep_MatchState()
{
	if (MatchState == MatchState::InProgress)
	{
		HandleMatchStateInProgress();
	}
	else if (MatchState == MatchState::PostMatch)
	{
		HandlePostMatch();
	}
}

void AMP_PlayerController::HandleMatchStateInProgress()
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD)
	{
		MainHUD->AddPlayerWidget();

		if (MainHUD->AnnounceWidget)
		{
			MainHUD->AnnounceWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void AMP_PlayerController::HandlePostMatch()
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

	if (MainHUD)
	{
		MainHUD->PlayerWidget->RemoveFromParent();

		if (MainHUD->AnnounceWidget && MainHUD->AnnounceWidget->AnnouncementText && MainHUD->AnnounceWidget->InfoText && MainHUD->AnnounceWidget->LobbyButton)
		{
			MainHUD->AnnounceWidget->SetVisibility(ESlateVisibility::Visible);
			MainHUD->AnnounceWidget->LobbyButton->SetVisibility(ESlateVisibility::Visible);
			
			FString AnnouncementText("Returning to Main Menu in");
			MainHUD->AnnounceWidget->AnnouncementText->SetText(FText::FromString(AnnouncementText));

			AMP_GameState* GameState = Cast<AMP_GameState>(UGameplayStatics::GetGameState(this));
			AMP_PlayerState* OwningPlayerState = GetPlayerState<AMP_PlayerState>();

			if (GameState && OwningPlayerState)
			{
				TArray<AMP_PlayerState*> TopPlayers = GameState->TopScorePlayers;
				FString InfoText;

				if (TopPlayers.Num() == 0)
				{
					InfoText = FString("No Winner.");
				}
				else if (TopPlayers.Num() == 1 && TopPlayers[0] == OwningPlayerState)
				{
					InfoText = FString("You are the winner!");
				}
				else if (TopPlayers.Num() == 1)
				{
					InfoText = FString::Printf(TEXT("Winner: \n%s"), *TopPlayers[0]->GetPlayerName());
				}
				else if (TopPlayers.Num() > 1)
				{
					InfoText = FString::Printf(TEXT("Winners: \n"));
					for (auto Winners : TopPlayers)
					{
						InfoText.Append(FString::Printf(TEXT("%s\n"), *Winners->GetPlayerName()));
					}
				}

				MainHUD->AnnounceWidget->InfoText->SetText(FText::FromString(InfoText));
			}
		}
	}

	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn());

	if (PlayerCharacter)
	{
		PlayerCharacter->DisableInput(this);
	}

	bShowMouseCursor = true;
}

void AMP_PlayerController::ClientSetDisableInput_Implementation(bool bLocked)
{
	bLockedInput = bLocked;

	ApplyDisableInput();
}

void AMP_PlayerController::ApplyDisableInput()
{
	APawn* OwningPawn = GetPawn();

	if (!OwningPawn) return;

	if (bLockedInput)
	{
		OwningPawn->DisableInput(this);
	}
	else
	{
		OwningPawn->EnableInput(this);
	}
}

void AMP_PlayerController::ShowReturnToMainMenu()
{
	if (!ReturnToMainMenuClass) return;

	if (!ReturnToMainMenu)
	{
		ReturnToMainMenu = CreateWidget<UMP_ReturnToMainMenu>(this, ReturnToMainMenuClass);
	}

	if (ReturnToMainMenu)
	{
		bReturnToMainMenuOpen = !bReturnToMainMenuOpen;
		if (bReturnToMainMenuOpen)
		{
			ReturnToMainMenu->MenuSetup();
		}
		else
		{
			ReturnToMainMenu->MenuTearDown();
		}
	}
}

void AMP_PlayerController::PollInit()
{
	MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;
	if (!bHUDInitialized && MainHUD)
	{
		ServerCheckMatchState();
		bHUDInitialized = true;
	}

	if (!PlayerWidget)
	{
		if (MainHUD && MainHUD->PlayerWidget)
		{
			PlayerWidget = MainHUD->PlayerWidget;
			if (PlayerWidget)
			{
				APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn());

				if (PlayerCharacter && PlayerCharacter->GetCombatComponent())
				{
					SetHUDGrenades(PlayerCharacter->GetCombatComponent()->GetGrenades());
				}
			}
		}
	}
}

void AMP_PlayerController::BroadcastElim(APlayerState* Attacker, APlayerState* Victim)
{
	ClientBroadcastElim(Attacker, Victim);
}

void AMP_PlayerController::ClientBroadcastElim_Implementation(APlayerState* Attacker, APlayerState* Victim)
{
	APlayerState* Self = GetPlayerState<APlayerState>();
	if (Attacker && Victim && Self)
	{
		MainHUD = !MainHUD ? Cast<AMP_MainHUD>(GetHUD()) : MainHUD;

		if (MainHUD)
		{
			if (Attacker == Self && Victim != Self)
			{
				MainHUD->AddElimAnnouncement("You", Victim->GetPlayerName());
				return;
			}
			if (Victim == Self && Attacker != Self)
			{
				MainHUD->AddElimAnnouncement(Attacker->GetPlayerName(), "you");
				return;
			}
			if (Attacker == Victim && Attacker == Self)
			{
				MainHUD->AddElimAnnouncement("You", "yourself");
				return;
			}
			if (Attacker == Victim && Attacker != Self)
			{
				MainHUD->AddElimAnnouncement(Attacker->GetPlayerName(), "themselves");
				return;
			}
			MainHUD->AddElimAnnouncement(Attacker->GetPlayerName(), Victim->GetPlayerName());
		}
	}
}