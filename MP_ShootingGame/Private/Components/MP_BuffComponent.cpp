// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/MP_BuffComponent.h"
#include "Characters/PlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

UMP_BuffComponent::UMP_BuffComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

}

void UMP_BuffComponent::BeginPlay()
{
	Super::BeginPlay();
	
}

void UMP_BuffComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateHealing(DeltaTime);
}

void UMP_BuffComponent::Heal(float HealAmount, float HealingTime)
{
	bHealing = true;
	HealingRate = HealAmount / HealingTime;
	// ¿¬¼ÓÀûÀ¸·Î ÈúÆÑÀ» ¸ÔÀ» °æ¿ì ´©ÀûÇØ¼­ Èú
	AmountToHeal += HealAmount;
}

void UMP_BuffComponent::UpdateHealing(float DeltaTime)
{
	if (!bHealing || !PlayerCharacter || PlayerCharacter->GetElimmed()) return;

	const float HealAmountEveryFrame = HealingRate * DeltaTime;
	PlayerCharacter->SetCurrentHealth(FMath::Clamp(PlayerCharacter->GetCurrentHealth() + HealAmountEveryFrame, 0, PlayerCharacter->GetMaxHealth()));
	PlayerCharacter->UpdateHUDHealth();
	AmountToHeal -= HealAmountEveryFrame;
	
	if (AmountToHeal <= 0.f || PlayerCharacter->GetCurrentHealth() >= PlayerCharacter->GetMaxHealth())
	{
		bHealing = false;
		AmountToHeal = 0.f;
	}
}

void UMP_BuffComponent::SetInitialSpeed(float BaseSpeed, float CrouchSpeed)
{
	InitialBaseSpeed = BaseSpeed;
	InitialCrouchSpeed = CrouchSpeed;
}

void UMP_BuffComponent::BuffSpeed(float BuffBaseSpeed, float BuffCrouchSpeed, float BuffTime)
{
	if (!PlayerCharacter) return;

	PlayerCharacter->GetWorldTimerManager().SetTimer(
		SpeedBuffTimer,
		this,
		&ThisClass::ResetSpeed,
		BuffTime
	);

	if (PlayerCharacter->GetCharacterMovement())
	{
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = BuffBaseSpeed;
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeedCrouched = BuffCrouchSpeed;
	}

	MulticastBuffSpeed(BuffBaseSpeed, BuffCrouchSpeed);
}

void UMP_BuffComponent::ResetSpeed()
{
	if (!PlayerCharacter || !PlayerCharacter->GetCharacterMovement()) return;

	PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = InitialBaseSpeed;
	PlayerCharacter->GetCharacterMovement()->MaxWalkSpeedCrouched = InitialCrouchSpeed;

	MulticastBuffSpeed(InitialBaseSpeed, InitialCrouchSpeed);
}

void UMP_BuffComponent::MulticastBuffSpeed_Implementation(float BaseSpeed, float CrouchSpeed)
{
	PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;
	PlayerCharacter->GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
}

void UMP_BuffComponent::SetInitialJump(float BaseJump)
{
	InitialJumpPower = BaseJump;
}

void UMP_BuffComponent::BuffJump(float BuffJumpPower, float BuffTime)
{
	if (!PlayerCharacter) return;

	PlayerCharacter->GetWorldTimerManager().SetTimer(
		JumpBuffTimer,
		this,
		&ThisClass::ResetJump,
		BuffTime
	);

	if (PlayerCharacter->GetCharacterMovement())
	{
		PlayerCharacter->GetCharacterMovement()->JumpZVelocity = BuffJumpPower;
	}

	MulticastBuffJump(BuffJumpPower);
}

void UMP_BuffComponent::ResetJump()
{
	if (!PlayerCharacter || !PlayerCharacter->GetCharacterMovement()) return;

	PlayerCharacter->GetCharacterMovement()->JumpZVelocity = InitialJumpPower;

	MulticastBuffJump(InitialJumpPower);
}

void UMP_BuffComponent::MulticastBuffJump_Implementation(float JumpPower)
{
	PlayerCharacter->GetCharacterMovement()->JumpZVelocity = JumpPower;
}