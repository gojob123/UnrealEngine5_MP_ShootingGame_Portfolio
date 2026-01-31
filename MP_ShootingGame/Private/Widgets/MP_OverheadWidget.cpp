// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/MP_OverheadWidget.h"
#include "Components/TextBlock.h"

void UMP_OverheadWidget::SetDisplayText(FString TextString)
{
	if (DisplayText)
	{
		DisplayText->SetText(FText::FromString(TextString));
	}
}

void UMP_OverheadWidget::ShowPlayerNetRole(APawn* InPawn)
{
	ENetRole LocalRole = InPawn->GetLocalRole();
	FString Role;

	switch (LocalRole)
	{
	case ENetRole::ROLE_Authority:
		Role = FString("Authority");
		break;
	case ENetRole::ROLE_AutonomousProxy:
		Role = FString("AutonomousProxy");
		break;
	case ENetRole::ROLE_SimulatedProxy:
		Role = FString("SimulatedProxy");
		break;
	case ENetRole::ROLE_None:
		Role = FString("None");
		break;
	}

	FString LocalRoleString = FString::Printf(TEXT("Local Role: %s"), *Role);

	SetDisplayText(LocalRoleString);
}
