// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MP_BuffComponent.generated.h"

class APlayerCharacter;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MP_SHOOTINGGAME_API UMP_BuffComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UMP_BuffComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	friend class APlayerCharacter;

	void Heal(float HealAmount, float HealingTime);

	void BuffSpeed(float BuffBaseSpeed, float BuffCrouchSpeed, float BuffTime);
	void SetInitialSpeed(float BaseSpeed, float CrouchSpeed);

	void BuffJump(float BuffJumpPower, float BuffTime);
	void SetInitialJump(float BaseJump);

protected:
	virtual void BeginPlay() override;

	void UpdateHealing(float DeltaTime);

private:
	UPROPERTY()
	APlayerCharacter* PlayerCharacter;

#pragma region Health

	bool bHealing = false;
	float HealingRate = 0.f;
	float AmountToHeal = 0.f;

#pragma endregion

#pragma region SpeedBuff

	FTimerHandle SpeedBuffTimer;
	void ResetSpeed();
	float InitialBaseSpeed;
	float InitialCrouchSpeed;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastBuffSpeed(float BaseSpeed, float CrouchSpeed);

#pragma endregion

#pragma region JumpBuff

	FTimerHandle JumpBuffTimer;
	void ResetJump();
	float InitialJumpPower;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastBuffJump(float JumpPower);

#pragma endregion

public:
		
};
