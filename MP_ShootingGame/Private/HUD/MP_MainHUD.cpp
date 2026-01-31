// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/MP_MainHUD.h"
#include "Widgets/MP_PlayerWidget.h"
#include "Widgets/MP_AnnounceWidget.h"
#include "Widgets/MP_ElimAnnouncement.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/HorizontalBox.h"

void AMP_MainHUD::BeginPlay()
{
	Super::BeginPlay();

	AddAnnounceWidget();
}

void AMP_MainHUD::AddPlayerWidget()
{
	PlayerController = !PlayerController ? GetOwningPlayerController() : PlayerController;

	if (PlayerController && PlayerWidgetClass)
	{
		PlayerWidget = CreateWidget<UMP_PlayerWidget>(PlayerController, PlayerWidgetClass);
		PlayerWidget->AddToViewport();
	}
}

void AMP_MainHUD::AddAnnounceWidget()
{
	PlayerController = !PlayerController ? GetOwningPlayerController() : PlayerController;

	if (PlayerController && AnnounceWidgetClass && !AnnounceWidget)
	{
		AnnounceWidget = CreateWidget<UMP_AnnounceWidget>(PlayerController, AnnounceWidgetClass);
		AnnounceWidget->AddToViewport();
	}
}

void AMP_MainHUD::AddElimAnnouncement(FString Attacker, FString Victim)
{
	PlayerController = !PlayerController ? GetOwningPlayerController() : PlayerController;
	
	if (PlayerController && ElimAnnouncementClass)
	{
		UMP_ElimAnnouncement* ElimAnnouncement = CreateWidget<UMP_ElimAnnouncement>(PlayerController, ElimAnnouncementClass);
		if (ElimAnnouncement)
		{
			ElimAnnouncement->SetElimAnnouncementText(Attacker, Victim);
			ElimAnnouncement->AddToViewport();

			for (auto Msg : ElimMessages)
			{
				if (Msg && Msg->AnnouncementBox)
				{
					UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Msg->AnnouncementBox);
					if (CanvasSlot)
					{
						FVector2D CurrentPosition = CanvasSlot->GetPosition();
						FVector2D NewPosition(CurrentPosition.X, CurrentPosition.Y + CanvasSlot->GetSize().Y);
						CanvasSlot->SetPosition(NewPosition);
					}
				}
			}

			ElimMessages.Add(ElimAnnouncement);

			FTimerHandle ElimMsgTimer;
			FTimerDelegate ElimMsgDelegate;
			ElimMsgDelegate.BindUFunction(this, "ElimAnnouncementTimerFinished", ElimAnnouncement);
			GetWorldTimerManager().SetTimer(
				ElimMsgTimer,
				ElimMsgDelegate,
				ElimAnnouncementTime,
				false
			);
		}
	}
}

void AMP_MainHUD::ElimAnnouncementTimerFinished(UMP_ElimAnnouncement* ElimMsg)
{
	if (ElimMsg)
	{
		ElimMsg->RemoveFromParent();
	}
}

void AMP_MainHUD::DrawHUD()
{
	Super::DrawHUD();

	FVector2D ViewportSize;
	GEngine->GameViewport->GetViewportSize(ViewportSize);

	const FVector2D ViewportCenter(
		ViewportSize.X / 2.f,
		ViewportSize.Y / 2.f
	);

	float SpreadScaled = CrosshairsMaxSpread * CrosshairsHUD.CrosshairsSpread;

	if (CrosshairsHUD.CrosshairsCenter)
	{
		FVector2D Spread(0.f, 0.f);
		DrawCrosshairs(CrosshairsHUD.CrosshairsCenter, ViewportCenter, Spread, CrosshairsHUD.CrosshairsColor);
	}
	if (CrosshairsHUD.CrosshairsTop)
	{
		FVector2D Spread(0.f, -SpreadScaled);
		DrawCrosshairs(CrosshairsHUD.CrosshairsTop, ViewportCenter, Spread, CrosshairsHUD.CrosshairsColor);
	}
	if (CrosshairsHUD.CrosshairsBottom)
	{
		FVector2D Spread(0.f, SpreadScaled);
		DrawCrosshairs(CrosshairsHUD.CrosshairsBottom, ViewportCenter, Spread, CrosshairsHUD.CrosshairsColor);
	}
	if (CrosshairsHUD.CrosshairsRight)
	{
		FVector2D Spread(SpreadScaled, 0.f);
		DrawCrosshairs(CrosshairsHUD.CrosshairsRight, ViewportCenter, Spread, CrosshairsHUD.CrosshairsColor);
	}
	if (CrosshairsHUD.CrosshairsLeft)
	{
		FVector2D Spread(-SpreadScaled, 0.f);
		DrawCrosshairs(CrosshairsHUD.CrosshairsLeft, ViewportCenter, Spread, CrosshairsHUD.CrosshairsColor);
	}
}

void AMP_MainHUD::DrawCrosshairs(UTexture2D* Texture, FVector2D ViewportCenter, FVector2D Spread, FLinearColor Color)
{
	const float TextureWidth = Texture->GetSizeX();
	const float TextureHeight = Texture->GetSizeY();

	const FVector2D TextureDrawPoint(
		ViewportCenter.X - (TextureWidth / 2.f) + Spread.X,
		ViewportCenter.Y - (TextureHeight / 2.f) + Spread.Y
	);

	DrawTexture(
		Texture,
		TextureDrawPoint.X,
		TextureDrawPoint.Y,
		TextureWidth,
		TextureHeight,
		0.f,
		0.f,
		1.f,
		1.f,
		Color
	);
}
