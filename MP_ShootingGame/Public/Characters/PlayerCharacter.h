// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnumClasses/TurningInPlace.h"
#include "Interfaces/MP_CrosshairsInterface.h"
#include "Components/TimelineComponent.h"
#include "EnumClasses/CombatState.h"
#include "PlayerCharacter.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLeaveGame);

class USpringArmComponent;
class UCameraComponent;
struct FInputActionValue;
class UInputAction;
class AMP_WeaponBase;
class UMP_CombatComponent;
class UAnimMontage;
class AMP_PlayerController;
class AMP_PlayerState;
class UMP_BuffComponent;
class UBoxComponent;
class UMP_LagCompensationComponent;
class USoundCue;

UCLASS()
class MP_SHOOTINGGAME_API APlayerCharacter : public ACharacter, public IMP_CrosshairsInterface
{
	GENERATED_BODY()

public:
	APlayerCharacter();

	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void PostInitializeComponents() override;

	virtual void Destroyed() override;

	void UpdateHUDHealth();

	UFUNCTION(BlueprintCallable)
	void HideCharacterMesh();

	UFUNCTION(BlueprintCallable)
	void ShowCharacterMesh();

#pragma region Lag Compensation (Server-Side Rewind) - Hit Boxes

	UPROPERTY(EditAnywhere)
	UBoxComponent* head;

	UPROPERTY(EditAnywhere)
	UBoxComponent* pelvis;

	UPROPERTY(EditAnywhere)
	UBoxComponent* spine_02;

	UPROPERTY(EditAnywhere)
	UBoxComponent* spine_03;

	UPROPERTY(EditAnywhere)
	UBoxComponent* upperarm_l;

	UPROPERTY(EditAnywhere)
	UBoxComponent* lowerarm_l;

	UPROPERTY(EditAnywhere)
	UBoxComponent* hand_l;

	UPROPERTY(EditAnywhere)
	UBoxComponent* upperarm_r;

	UPROPERTY(EditAnywhere)
	UBoxComponent* lowerarm_r;

	UPROPERTY(EditAnywhere)
	UBoxComponent* hand_r;

	UPROPERTY(EditAnywhere)
	UBoxComponent* thigh_l;

	UPROPERTY(EditAnywhere)
	UBoxComponent* calf_l;

	UPROPERTY(EditAnywhere)
	UBoxComponent* foot_l;

	UPROPERTY(EditAnywhere)
	UBoxComponent* thigh_r;

	UPROPERTY(EditAnywhere)
	UBoxComponent* calf_r;

	UPROPERTY(EditAnywhere)
	UBoxComponent* foot_r;

	UPROPERTY()
	TMap<FName, UBoxComponent*> HitBoxes;

#pragma endregion

#pragma region Leave Game

	FOnLeaveGame OnLeaveGame;

	bool bLeaveGame = false;

	UFUNCTION(Server, Reliable)
	void ServerLeaveGame();

#pragma endregion

protected:
	virtual void BeginPlay() override;

#pragma region Inputs

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* PickupAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* CrouchAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* AimingAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* FireAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ReloadAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ThrowGrenadeAction;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	virtual void Jump() override;
	void PickupWeapon();
	void CrouchTrigger();
	void AimPressed();
	void AimReleased();
	void FirePressed();
	void FireReleased();
	void ReloadPressed();
	void ThrowGrenadePressed();

#pragma endregion

	void AimOffset(float DeltaTime);

	void CalculateAO_Pitch();

	void TurnInPlace(float DeltaTime);

	void SimProxiesTurn();

	// Bind Function
	UFUNCTION()
	void TakeDamaged(AActor* DamagedActor, float Damage, const class UDamageType* DamageType, class AController* InstigatedBy, AActor* DamageCauser);

private:
	UPROPERTY()
	AMP_PlayerController* PlayerController;

#pragma region Camera

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	void HideCharacterIfClose();

	UPROPERTY(EditAnywhere)
	float HideThreshold = 150.f;

#pragma endregion

#pragma region PickupWeapon

	UPROPERTY(ReplicatedUsing = OnRep_OverlappedWeapon)
	AMP_WeaponBase* OverlappedWeapon;

	UFUNCTION()
	void OnRep_OverlappedWeapon(AMP_WeaponBase* LastWeapon);

	UFUNCTION(Server, Reliable)
	void ServerPickupWeapon();

#pragma endregion

#pragma region Components

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	UMP_CombatComponent* CombatComponent;

	UPROPERTY(VisibleAnywhere)
	UMP_BuffComponent* BuffComponent;

	UPROPERTY(VisibleAnywhere)
	UMP_LagCompensationComponent* LagCompensationComponent;

#pragma endregion

#pragma region AimOffset

	float AO_Yaw;
	float AO_Pitch;

	FRotator CurrentAimRotation;
	FRotator BaseAimRotation;

#pragma endregion

#pragma region TurningInPlace

	ETurningInPlace TurningInPlace;
	float InterpAO_Yaw;
	float InterpSpeed = 4.f;

	bool bRotateRootBone;

#pragma endregion
	
#pragma region Fire

	UPROPERTY(EditAnywhere, Category = "Fire")
	UAnimMontage* FireAnimMontage;

#pragma endregion

#pragma region Reload

	UPROPERTY(EditAnywhere, Category = "Reload")
	UAnimMontage* ReloadAnimMontage;

#pragma endregion

#pragma region HitReact

	UPROPERTY(EditAnywhere, Category = "HitReact")
	UAnimMontage* HitReactAnimMontage;

	void PlayHitReactMontage();

#pragma endregion

#pragma region Health

	UPROPERTY(EditAnywhere, Category = "PlayerState")
	float MaxHealth = 100.f;

	UPROPERTY(ReplicatedUsing = OnRep_Health, VisibleAnywhere, Category = "PlayerState")
	float CurrentHealth = 100.f;

	UFUNCTION()
	void OnRep_Health(float LastHealth);

#pragma endregion

#pragma region Eliminate

	UPROPERTY(EditAnywhere)
	UAnimMontage* ElimMontage;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastElim(bool bPlayerLeaveGame);

	void PlayElimMontage();

	UPROPERTY(VisibleAnywhere)
	bool bElimmed = false;

	FTimerHandle ElimTimer;

	UPROPERTY(EditDefaultsOnly)
	float ElimDelay = 3.f;

	void ElimTimerFinished();

	UPROPERTY(EditAnywhere)
	UParticleSystem* ElimBot;

	UPROPERTY(VisibleAnywhere)
	UParticleSystemComponent* ElimBotComponent;

	UPROPERTY(EditAnywhere)
	USoundCue* ElimBotSound;

#pragma endregion

// 다시 공부
#pragma region Dissolve

	UPROPERTY(VisibleAnywhere)
	UTimelineComponent* DissolveTimeline;

	FOnTimelineFloat DissolveTrack;

	UFUNCTION()
	void UpdateDissolveMaterial(float DissolveValue);

	void StartDissolve();

	UPROPERTY(EditAnywhere, Category = "Dissolve")
	UCurveFloat* DissolveCurve;

	UPROPERTY(VisibleAnywhere, Category = "Dissolve")
	TArray<UMaterialInstanceDynamic*> DynamicDissolveMaterialInstances;

	UPROPERTY(EditAnywhere, Category = "Dissolve")
	TArray<UMaterialInstance*> DissolveMaterialInstances;

#pragma endregion

#pragma region Score

	UPROPERTY()
	AMP_PlayerState* PS;

	void InitScore();

#pragma endregion

#pragma region Throw Grenade

	UPROPERTY(EditAnywhere, Category = "Throw Grenade")
	UAnimMontage* ThrowGrenadeAnimMontage;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* AttachedGrenade;

#pragma endregion

public:
	void SetOverlappedWeapon(AMP_WeaponBase* BaseWeapon);
	bool IsEquippedWeapon();
	bool IsAiming();
	AMP_WeaponBase* GetEquippedWeapon();
	void PlayFireMontage(bool bAiming);
	void PlayReloadMontage();
	void PlayThrowGrenadeMontage();

	FVector GetHitTarget() const;

	void Elim(bool bPlayerLeaveGame);

	UFUNCTION(BlueprintImplementableEvent)
	void ShowScopeWidget(bool bShowScope);

#pragma region Setter & Getter

	FORCEINLINE float GetAO_Yaw() const { return AO_Yaw; }
	FORCEINLINE float GetAO_Pitch() const { return AO_Pitch; }
	FORCEINLINE ETurningInPlace GetTurningInPlace() const { return TurningInPlace; }
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	FORCEINLINE bool GetRotateRootBone() const { return bRotateRootBone; }
	FORCEINLINE bool GetElimmed() const { return bElimmed; }
	FORCEINLINE float GetMaxHealth() const { return MaxHealth; }
	FORCEINLINE float GetCurrentHealth() const { return CurrentHealth; }
	FORCEINLINE void SetCurrentHealth(float Health) { CurrentHealth = Health; }
	FORCEINLINE UMP_CombatComponent* GetCombatComponent() const { return CombatComponent; }
	FORCEINLINE UMP_BuffComponent* GetBuffComponent() const { return BuffComponent; }
	FORCEINLINE UMP_LagCompensationComponent* GetLagCompensationComponent() const { return LagCompensationComponent; }
	FORCEINLINE UAnimMontage* GetReloadAnimMontage() const { return ReloadAnimMontage; }
	FORCEINLINE UStaticMeshComponent* GetAttachedGrenade() const { return AttachedGrenade; }

	ECombatState GetCombatState() const;
	bool IsLocallyReloading() const;

#pragma endregion

};
