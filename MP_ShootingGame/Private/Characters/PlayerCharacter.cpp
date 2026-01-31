// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/PlayerCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/WidgetComponent.h"
#include "Net/UnrealNetwork.h"
#include "Weapons/MP_WeaponBase.h"
#include "Components/MP_CombatComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "MP_ShootingGame/MP_ShootingGame.h"
#include "Controllers/MP_PlayerController.h"
#include "Mode/MP_GameMode.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundCue.h"
#include "Particles/ParticleSystemComponent.h"
#include "PlayerStates/MP_PlayerState.h"
#include "EnumClasses/WeaponTypes.h"
#include "Components/MP_BuffComponent.h"
#include "Components/BoxComponent.h"
#include "Components/MP_LagCompensationComponent.h"

APlayerCharacter::APlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetMesh());
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	GetMesh()->SetCollisionObjectType(ECC_SkeletalMesh);

	GetCharacterMovement()->bOrientRotationToMovement = true;

	CombatComponent = CreateDefaultSubobject<UMP_CombatComponent>(TEXT("CombatComponent"));
	CombatComponent->SetIsReplicated(true);

	BuffComponent = CreateDefaultSubobject<UMP_BuffComponent>(TEXT("BuffComponent"));
	BuffComponent->SetIsReplicated(true);

	LagCompensationComponent = CreateDefaultSubobject<UMP_LagCompensationComponent>(TEXT("LagCompensationComponent"));

	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;

	TurningInPlace = ETurningInPlace::ETIP_NotTurning;
	NetUpdateFrequency = 66.f;
	MinNetUpdateFrequency = 33.f;

	DissolveTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("DissolveTimeline"));

	AttachedGrenade = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AttachedGrenade"));
	AttachedGrenade->SetupAttachment(GetMesh(), FName("GrenadeSocket"));
	AttachedGrenade->SetCollisionEnabled(ECollisionEnabled::NoCollision);

#pragma region Lag Compensation (Server-Side Rewind) - Hit Boxes

	head = CreateDefaultSubobject<UBoxComponent>(TEXT("head"));
	head->SetupAttachment(GetMesh(), FName("head"));
	HitBoxes.Add(FName("head"), head);

	pelvis = CreateDefaultSubobject<UBoxComponent>(TEXT("pelvis"));
	pelvis->SetupAttachment(GetMesh(), FName("pelvis"));
	HitBoxes.Add(FName("pelvis"), pelvis);

	spine_02 = CreateDefaultSubobject<UBoxComponent>(TEXT("spine_02"));
	spine_02->SetupAttachment(GetMesh(), FName("spine_02"));
	HitBoxes.Add(FName("spine_02"), spine_02);

	spine_03 = CreateDefaultSubobject<UBoxComponent>(TEXT("spine_03"));
	spine_03->SetupAttachment(GetMesh(), FName("spine_03"));
	HitBoxes.Add(FName("spine_03"), spine_03);

	upperarm_l = CreateDefaultSubobject<UBoxComponent>(TEXT("upperarm_l"));
	upperarm_l->SetupAttachment(GetMesh(), FName("upperarm_l"));
	HitBoxes.Add(FName("upperarm_l"), upperarm_l);

	lowerarm_l = CreateDefaultSubobject<UBoxComponent>(TEXT("lowerarm_l"));
	lowerarm_l->SetupAttachment(GetMesh(), FName("lowerarm_l"));
	HitBoxes.Add(FName("lowerarm_l"), lowerarm_l);

	hand_l = CreateDefaultSubobject<UBoxComponent>(TEXT("hand_l"));
	hand_l->SetupAttachment(GetMesh(), FName("hand_l"));
	HitBoxes.Add(FName("hand_l"), hand_l);

	upperarm_r = CreateDefaultSubobject<UBoxComponent>(TEXT("upperarm_r"));
	upperarm_r->SetupAttachment(GetMesh(), FName("upperarm_r"));
	HitBoxes.Add(FName("upperarm_r"), upperarm_r);

	lowerarm_r = CreateDefaultSubobject<UBoxComponent>(TEXT("lowerarm_r"));
	lowerarm_r->SetupAttachment(GetMesh(), FName("lowerarm_r"));
	HitBoxes.Add(FName("lowerarm_r"), lowerarm_r);

	hand_r = CreateDefaultSubobject<UBoxComponent>(TEXT("hand_r"));
	hand_r->SetupAttachment(GetMesh(), FName("hand_r"));
	HitBoxes.Add(FName("hand_r"), hand_r);

	thigh_l = CreateDefaultSubobject<UBoxComponent>(TEXT("thigh_l"));
	thigh_l->SetupAttachment(GetMesh(), FName("thigh_l"));
	HitBoxes.Add(FName("thigh_l"), thigh_l);

	calf_l = CreateDefaultSubobject<UBoxComponent>(TEXT("calf_l"));
	calf_l->SetupAttachment(GetMesh(), FName("calf_l"));
	HitBoxes.Add(FName("calf_l"), calf_l);

	foot_l = CreateDefaultSubobject<UBoxComponent>(TEXT("foot_l"));
	foot_l->SetupAttachment(GetMesh(), FName("foot_l"));
	HitBoxes.Add(FName("foot_l"), foot_l);

	thigh_r = CreateDefaultSubobject<UBoxComponent>(TEXT("thigh_r"));
	thigh_r->SetupAttachment(GetMesh(), FName("thigh_r"));
	HitBoxes.Add(FName("thigh_r"), thigh_r);

	calf_r = CreateDefaultSubobject<UBoxComponent>(TEXT("calf_r"));
	calf_r->SetupAttachment(GetMesh(), FName("calf_r"));
	HitBoxes.Add(FName("calf_r"), calf_r);

	foot_r = CreateDefaultSubobject<UBoxComponent>(TEXT("foot_r"));
	foot_r->SetupAttachment(GetMesh(), FName("foot_r"));
	HitBoxes.Add(FName("foot_r"), foot_r);

	for (auto HitBox : HitBoxes)
	{
		if (HitBox.Value)
		{
			HitBox.Value->SetCollisionObjectType(ECC_HitBox);
			HitBox.Value->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
			HitBox.Value->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
			HitBox.Value->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

#pragma endregion
}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	UpdateHUDHealth();

	if (HasAuthority())
	{
		OnTakeAnyDamage.AddUniqueDynamic(this, &ThisClass::TakeDamaged);
	}

	AttachedGrenade->SetVisibility(false);
}

void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetLocalRole() > ENetRole::ROLE_SimulatedProxy && IsLocallyControlled())
	{
		AimOffset(DeltaTime);
	}
	else
	{
		SimProxiesTurn();
	}
	
	HideCharacterIfClose();

	InitScore();
}

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ThisClass::Jump);

		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::Look);
		EnhancedInputComponent->BindAction(PickupAction, ETriggerEvent::Triggered, this, &ThisClass::PickupWeapon);
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ThisClass::CrouchTrigger);
		EnhancedInputComponent->BindAction(AimingAction, ETriggerEvent::Started, this, &ThisClass::AimPressed);
		EnhancedInputComponent->BindAction(AimingAction, ETriggerEvent::Completed, this, &ThisClass::AimReleased);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &ThisClass::FirePressed);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &ThisClass::FireReleased);
		EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &ThisClass::ReloadPressed);
		EnhancedInputComponent->BindAction(ThrowGrenadeAction, ETriggerEvent::Started, this, &ThisClass::ThrowGrenadePressed);
	}
}

void APlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ThisClass, OverlappedWeapon, COND_OwnerOnly);
	DOREPLIFETIME(ThisClass, CurrentHealth);
}

void APlayerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (CombatComponent)
	{
		CombatComponent->PlayerCharacter = this;
	}

	if (BuffComponent)
	{
		BuffComponent->PlayerCharacter = this;
		BuffComponent->SetInitialSpeed(GetCharacterMovement()->MaxWalkSpeed, GetCharacterMovement()->MaxWalkSpeedCrouched);
		BuffComponent->SetInitialJump(GetCharacterMovement()->JumpZVelocity);
	}

	if (LagCompensationComponent)
	{
		LagCompensationComponent->PlayerCharacter = this;
		if (GetController())
		{
			LagCompensationComponent->PlayerController = Cast<AMP_PlayerController>(GetController());
		}
	}
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	const FRotator MovementRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);

	if (MovementVector.Y != 0.f)
	{
		const FVector ForwardDirection = MovementRotation.RotateVector(FVector::ForwardVector);

		AddMovementInput(ForwardDirection, MovementVector.Y);
	}

	if (MovementVector.X != 0.f)
	{
		const FVector RightDirection = MovementRotation.RotateVector(FVector::RightVector);

		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (LookAxisVector.X != 0.f)
	{
		AddControllerYawInput(LookAxisVector.X);
	}

	if (LookAxisVector.Y != 0.f)
	{
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void APlayerCharacter::Jump()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Super::Jump();
	}
}

void APlayerCharacter::PickupWeapon()
{
	if (CombatComponent)
	{
		if (HasAuthority())
		{
			CombatComponent->EquipWeapon(OverlappedWeapon);
		}
		else
		{
			ServerPickupWeapon();
		}
	}
}

void APlayerCharacter::CrouchTrigger()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void APlayerCharacter::AimPressed()
{
	if (CombatComponent)
	{
		CombatComponent->SetAiming(true);
	}
}

void APlayerCharacter::AimReleased()
{
	if (CombatComponent)
	{
		CombatComponent->SetAiming(false);
	}
}

void APlayerCharacter::FirePressed()
{
	if (CombatComponent)
	{
		CombatComponent->Fire(true);
	}
}

void APlayerCharacter::FireReleased()
{
	if (CombatComponent)
	{
		CombatComponent->Fire(false);
	}
}

void APlayerCharacter::ReloadPressed()
{
	if (CombatComponent)
	{
		CombatComponent->Reload();
	}
}

void APlayerCharacter::ThrowGrenadePressed()
{
	if (CombatComponent)
	{
		CombatComponent->ThrowGrenade();
	}
}

void APlayerCharacter::AimOffset(float DeltaTime)
{
	if (CombatComponent && !CombatComponent->EquippedWeapon)
	{
		BaseAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		return;
	}

	float GroundSpeed = GetVelocity().Size2D();
	bool bIsFalling = GetCharacterMovement()->IsFalling();

	// Standing && !Jumping
	if (GroundSpeed == 0.f && !bIsFalling)
	{
		bRotateRootBone = true;
		CurrentAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		FRotator DeltaAimRotation = UKismetMathLibrary::NormalizedDeltaRotator(CurrentAimRotation, BaseAimRotation);
		AO_Yaw = DeltaAimRotation.Yaw;
		if (TurningInPlace == ETurningInPlace::ETIP_NotTurning)
		{
			InterpAO_Yaw = AO_Yaw;
		}
		bUseControllerRotationYaw = true;
		TurnInPlace(DeltaTime);
	}
	
	// Running || Jumping
	if (GroundSpeed > 0.f || bIsFalling)
	{
		bRotateRootBone = false;
		BaseAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		AO_Yaw = 0.f;
		bUseControllerRotationYaw = true;
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
	}

	CalculateAO_Pitch();
}

void APlayerCharacter::CalculateAO_Pitch()
{
	AO_Pitch = GetBaseAimRotation().Pitch;

	// Fix Pitch bug
	if (AO_Pitch > 90.f && !IsLocallyControlled())
	{
		FVector2D InRange(270.f, 360.f);
		FVector2D OutRange(-90.f, 0.f);
		AO_Pitch = FMath::GetMappedRangeValueClamped(InRange, OutRange, AO_Pitch);
	}
}

void APlayerCharacter::TurnInPlace(float DeltaTime)
{
	if (AO_Yaw > 90.f)
	{
		TurningInPlace = ETurningInPlace::ETIP_Right;
	}
	else if (AO_Yaw < -90.f)
	{
		TurningInPlace = ETurningInPlace::ETIP_Left;
	}

	if (TurningInPlace != ETurningInPlace::ETIP_NotTurning)
	{
		InterpAO_Yaw = FMath::FInterpTo(InterpAO_Yaw, 0.f, DeltaTime, InterpSpeed);
		AO_Yaw = InterpAO_Yaw;
		if (FMath::Abs(AO_Yaw) < 15.f)
		{
			TurningInPlace = ETurningInPlace::ETIP_NotTurning;
			BaseAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		}
	}
}

void APlayerCharacter::SimProxiesTurn()
{
	if (!CombatComponent || !CombatComponent->EquippedWeapon) return;

	bRotateRootBone = false;

	CalculateAO_Pitch();
}

void APlayerCharacter::TakeDamaged(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (bElimmed) return;

	CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0.f, MaxHealth);

	UpdateHUDHealth();
	PlayHitReactMontage();

	if (CurrentHealth <= 0.f)
	{
		AMP_GameMode* GameMode = GetWorld()->GetAuthGameMode<AMP_GameMode>();

		if (GameMode)
		{
			PlayerController = !PlayerController ? Cast<AMP_PlayerController>(GetController()) : PlayerController;
			AMP_PlayerController* AttackerController = Cast<AMP_PlayerController>(InstigatedBy);
			GameMode->PlayerEliminated(this, PlayerController, AttackerController);
		}
	}
}

void APlayerCharacter::UpdateHUDHealth()
{
	PlayerController = !PlayerController ? Cast<AMP_PlayerController>(GetController()) : PlayerController;

	if (PlayerController)
	{
		PlayerController->SetHUDHealth(CurrentHealth, MaxHealth);
	}
}

void APlayerCharacter::HideCharacterIfClose()
{
	if (!IsLocallyControlled()) return;

	if ((FollowCamera->GetComponentLocation() - GetActorLocation()).Size() < HideThreshold)
	{
		GetMesh()->SetVisibility(false);

		if (CombatComponent && CombatComponent->EquippedWeapon  && CombatComponent->EquippedWeapon->GetWeaponMesh())
		{
			CombatComponent->EquippedWeapon->GetWeaponMesh()->bOwnerNoSee = true;
		}
	}
	else
	{
		GetMesh()->SetVisibility(true);

		if (CombatComponent && CombatComponent->EquippedWeapon && CombatComponent->EquippedWeapon->GetWeaponMesh())
		{
			CombatComponent->EquippedWeapon->GetWeaponMesh()->bOwnerNoSee = false;
		}
	}
}

void APlayerCharacter::HideCharacterMesh()
{
	GetMesh()->SetVisibility(false);
}

void APlayerCharacter::ShowCharacterMesh()
{
	GetMesh()->SetVisibility(true);
}

void APlayerCharacter::ServerPickupWeapon_Implementation()
{
	CombatComponent->EquipWeapon(OverlappedWeapon);
}

void APlayerCharacter::OnRep_Health(float LastHealth)
{
	UpdateHUDHealth();
	if (CurrentHealth < LastHealth)
	{
		PlayHitReactMontage();
	}
}

void APlayerCharacter::SetOverlappedWeapon(AMP_WeaponBase* BaseWeapon)
{
	if (OverlappedWeapon)
	{
		OverlappedWeapon->ShowPickupWidget(false);
	}

	OverlappedWeapon = BaseWeapon;

	if (IsLocallyControlled())
	{
		if (OverlappedWeapon)
		{
			OverlappedWeapon->ShowPickupWidget(true);
		}
	}
}

void APlayerCharacter::OnRep_OverlappedWeapon(AMP_WeaponBase* LastWeapon)
{
	if (OverlappedWeapon)
	{
		OverlappedWeapon->ShowPickupWidget(true);
	}
	if (LastWeapon)
	{
		LastWeapon->ShowPickupWidget(false);
	}
}

bool APlayerCharacter::IsEquippedWeapon()
{
	return (CombatComponent && CombatComponent->EquippedWeapon);
}

bool APlayerCharacter::IsAiming()
{
	return (CombatComponent && CombatComponent->bIsAiming);
}

AMP_WeaponBase* APlayerCharacter::GetEquippedWeapon()
{
	if (!CombatComponent) return nullptr;

	return CombatComponent->EquippedWeapon;
}

void APlayerCharacter::PlayFireMontage(bool bAiming)
{
	if (!CombatComponent || !CombatComponent->EquippedWeapon) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (AnimInstance && FireAnimMontage)
	{
		AnimInstance->Montage_Play(FireAnimMontage);
		FName SectionName;
		SectionName = bAiming ? FName("RifleAim") : FName("RifleHip");
		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

void APlayerCharacter::PlayReloadMontage()
{
	if (!CombatComponent || !CombatComponent->EquippedWeapon) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (AnimInstance && ReloadAnimMontage)
	{
		AnimInstance->Montage_Play(ReloadAnimMontage);
		FName SectionName;

		switch (CombatComponent->EquippedWeapon->GetWeaponType())
		{
		case EWeaponType::EWT_Rifle:
			SectionName = FName("Rifle");
			break;
		case EWeaponType::EWT_Rocket:
			SectionName = FName("Rocket");
			break;
		case EWeaponType::EWT_Pistol:
			SectionName = FName("Pistol");
			break;
		case EWeaponType::EWT_Shotgun:
			SectionName = FName("Shotgun");
			break;
		case EWeaponType::EWT_Sniper:
			SectionName = FName("Sniper");
			break;
		}

		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

void APlayerCharacter::PlayThrowGrenadeMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (AnimInstance && ThrowGrenadeAnimMontage)
	{
		AnimInstance->Montage_Play(ThrowGrenadeAnimMontage);
	}
}

void APlayerCharacter::PlayHitReactMontage()
{
	if (!CombatComponent || !CombatComponent->EquippedWeapon) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (AnimInstance && HitReactAnimMontage)
	{
		AnimInstance->Montage_Play(HitReactAnimMontage);
		FName SectionName = FName("Forward");
		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

FVector APlayerCharacter::GetHitTarget() const
{
	if (!CombatComponent) return FVector();

	return CombatComponent->HitTargets;
}

void APlayerCharacter::ServerLeaveGame_Implementation()
{
	AMP_GameMode* GameMode = GetWorld()->GetAuthGameMode<AMP_GameMode>();
	PS = !PS ? GetPlayerState<AMP_PlayerState>() : PS;

	if (GameMode && PS)
	{
		GameMode->PlayerLeaveGame(PS);
	}
}

void APlayerCharacter::Elim(bool bPlayerLeaveGame)
{
	if (CombatComponent && CombatComponent->EquippedWeapon)
	{
		CombatComponent->EquippedWeapon->Dropped();
	}

	MulticastElim(bPlayerLeaveGame);
}

void APlayerCharacter::ElimTimerFinished()
{
	AMP_GameMode* GameMode = GetWorld()->GetAuthGameMode<AMP_GameMode>();

	if (GameMode && !bLeaveGame)
	{
		GameMode->RequestRespawn(this, GetController());
	}
	if (bLeaveGame && IsLocallyControlled())
	{
		OnLeaveGame.Broadcast();
	}
}

void APlayerCharacter::MulticastElim_Implementation(bool bPlayerLeaveGame)
{
	bLeaveGame = bPlayerLeaveGame;

	bElimmed = true;
	PlayElimMontage();

	// Dissolve Effect
	DynamicDissolveMaterialInstances.SetNum(DissolveMaterialInstances.Num());
	for (int32 i = 0; i < DissolveMaterialInstances.Num(); i++)
	{
		UMaterialInstance* MI = DissolveMaterialInstances[i];
		if (MI)
		{
			DynamicDissolveMaterialInstances[i] = UMaterialInstanceDynamic::Create(MI, this);
			GetMesh()->SetMaterial(i, DynamicDissolveMaterialInstances[i]);
			DynamicDissolveMaterialInstances[i]->SetScalarParameterValue(TEXT("Dissolve"), -0.55f);
			DynamicDissolveMaterialInstances[i]->SetScalarParameterValue(TEXT("Glow"), 200.f);
		}
	}
	StartDissolve();

	// Disable Character Movement
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->StopMovementImmediately();

	// Disable Input Component
	if (PlayerController)
	{
		DisableInput(PlayerController);
	}

	// Disable Collision
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Spawn Elim Bot
	if (ElimBot)
	{
		FVector ElimBotSpawnLocation(GetActorLocation().X, GetActorLocation().Y, GetActorLocation().Z + 200.f);

		ElimBotComponent = UGameplayStatics::SpawnEmitterAtLocation(
			GetWorld(),
			ElimBot,
			ElimBotSpawnLocation,
			GetActorRotation()
		);
	}

	// Elim Bot Sound
	if (ElimBotSound)
	{
		UGameplayStatics::SpawnSoundAtLocation(
			this,
			ElimBotSound,
			GetActorLocation()
		);
	}

	// Update Ammo to 0
	if (PlayerController)
	{
		PlayerController->SetHUDAmmo(0);
	}

	// SetTimer
	GetWorldTimerManager().SetTimer(
		ElimTimer,
		this,
		&ThisClass::ElimTimerFinished,
		ElimDelay
	);
}

void APlayerCharacter::Destroyed()
{
	if (ElimBotComponent)
	{
		ElimBotComponent->DestroyComponent();
	}
}

void APlayerCharacter::PlayElimMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (AnimInstance && ElimMontage)
	{
		AnimInstance->Montage_Play(ElimMontage);
	}
}

void APlayerCharacter::UpdateDissolveMaterial(float DissolveValue)
{
	for (UMaterialInstanceDynamic* MID : DynamicDissolveMaterialInstances)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(TEXT("Dissolve"), DissolveValue);
		}
	}
}

void APlayerCharacter::StartDissolve()
{
	DissolveTrack.BindDynamic(this, &ThisClass::UpdateDissolveMaterial);

	if (DissolveCurve && DissolveTimeline)
	{
		DissolveTimeline->AddInterpFloat(DissolveCurve, DissolveTrack);
		DissolveTimeline->Play();
	}
}

void APlayerCharacter::InitScore()
{
	if (!PS)
	{
		PS = GetPlayerState<AMP_PlayerState>();

		if (PS)
		{
			PS->AddToScore(0.f);
			PS->AddToDeath(0);
		}
	}
}

ECombatState APlayerCharacter::GetCombatState() const
{
	if (!CombatComponent) return ECombatState::ECS_MAX;

	return CombatComponent->CombatState;
}

bool APlayerCharacter::IsLocallyReloading() const
{
	if (!CombatComponent) return false;

	return CombatComponent->bLocallyReloading;
}