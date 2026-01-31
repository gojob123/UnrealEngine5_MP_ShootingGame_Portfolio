// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MP_WeaponBase.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Characters/PlayerCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Weapons/MP_BulletShell.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Controllers/MP_PlayerController.h"
#include "Components/MP_CombatComponent.h"

AMP_WeaponBase::AMP_WeaponBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	SetRootComponent(WeaponMesh);
	WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WeaponMesh->SetCustomDepthStencilValue(251);
	WeaponMesh->MarkRenderStateDirty();
	EnableCustomDepth(true);

	AreaSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AreaSphere"));
	AreaSphere->SetupAttachment(RootComponent);
	AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PickupWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PickupWidget"));
	PickupWidget->SetupAttachment(RootComponent);
}

void AMP_WeaponBase::BeginPlay()
{
	Super::BeginPlay();

	if (PickupWidget)
	{
		PickupWidget->SetVisibility(false);
	}
	
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	AreaSphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	AreaSphere->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnSphereOverlap);
	AreaSphere->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::OnSphereEndOverlap);
}

void AMP_WeaponBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);


}

void AMP_WeaponBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, WeaponState);
	DOREPLIFETIME_CONDITION(ThisClass, bUseServerSideRewind, COND_OwnerOnly);
}

void AMP_WeaponBase::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (!Player) return;

	Player->SetOverlappedWeapon(this);
}

void AMP_WeaponBase::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (!Player) return;

	Player->SetOverlappedWeapon(nullptr);
}

void AMP_WeaponBase::SetWeaponState(EWeaponState State)
{
	WeaponState = State;
	switch (WeaponState)
	{
	case EWeaponState::EWS_Equipped:
		ShowPickupWidget(false);
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		WeaponMesh->SetSimulatePhysics(false);
		WeaponMesh->SetEnableGravity(false);
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		EnableCustomDepth(false);

		PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetOwner()) : PlayerCharacter;
		if (PlayerCharacter)
		{
			PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;
			if (PlayerController && HasAuthority() && !PlayerController->HighPingDelegate.IsBound())
			{
				PlayerController->HighPingDelegate.AddUniqueDynamic(this, &ThisClass::OnPingTooHigh);
			}
		}
		break;
	case EWeaponState::EWS_Dropped:
		if (HasAuthority())
		{
			AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}
		WeaponMesh->SetSimulatePhysics(true);
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);

		WeaponMesh->SetCustomDepthStencilValue(251);
		WeaponMesh->MarkRenderStateDirty();
		EnableCustomDepth(true);
		break;
	}
}

void AMP_WeaponBase::OnRep_WeaponState()
{
	switch (WeaponState)
	{
	case EWeaponState::EWS_Equipped:
		ShowPickupWidget(false);
		WeaponMesh->SetSimulatePhysics(false);
		WeaponMesh->SetEnableGravity(false);
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		EnableCustomDepth(false);

		PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetOwner()) : PlayerCharacter;
		if (PlayerCharacter && bUseServerSideRewind)
		{
			PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;
			if (PlayerController && HasAuthority() && !PlayerController->HighPingDelegate.IsBound())
			{
				PlayerController->HighPingDelegate.AddUniqueDynamic(this, &ThisClass::OnPingTooHigh);
			}
		}
		break;
	case EWeaponState::EWS_Dropped:
		WeaponMesh->SetSimulatePhysics(true);
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);

		WeaponMesh->SetCustomDepthStencilValue(251);
		WeaponMesh->MarkRenderStateDirty();
		EnableCustomDepth(true);
		break;
	}
}

void AMP_WeaponBase::UpdateAmmoHUD()
{
	PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetOwner()) : PlayerCharacter;

	if (PlayerCharacter)
	{
		PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

		if (PlayerController)
		{
			PlayerController->SetHUDAmmo(CurrentAmmo);
		}
	}
}

void AMP_WeaponBase::AddReloadAmmo(int32 AmmoAmount)
{
	CurrentAmmo = FMath::Clamp(CurrentAmmo + AmmoAmount, 0, MaxAmmo);
	UpdateAmmoHUD();
	ClientAddReloadAmmo(AmmoAmount);
}

void AMP_WeaponBase::OnPingTooHigh(bool bPingTooHigh)
{
	bUseServerSideRewind = !bPingTooHigh;
}

void AMP_WeaponBase::ClientAddReloadAmmo_Implementation(int32 AmmoAmount)
{
	if (HasAuthority()) return;

	CurrentAmmo = FMath::Clamp(CurrentAmmo + AmmoAmount, 0, MaxAmmo);

	PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetOwner()) : PlayerCharacter;

	if (PlayerCharacter && PlayerCharacter->GetCombatComponent() && IsAmmoFull())
	{
		PlayerCharacter->GetCombatComponent()->JumpToShotgunEnd();
	}

	UpdateAmmoHUD();
}

void AMP_WeaponBase::ConsumeAmmo()
{
	CurrentAmmo = FMath::Clamp(CurrentAmmo - 1, 0, MaxAmmo);
	UpdateAmmoHUD();

	if (HasAuthority())
	{
		ClientConsumeAmmo(CurrentAmmo);
	}
	else
	{
		++Sequence;
	}
}

void AMP_WeaponBase::ClientConsumeAmmo_Implementation(int32 ServerAmmo)
{
	if (HasAuthority()) return;

	CurrentAmmo = ServerAmmo;
	--Sequence;
	CurrentAmmo -= Sequence;
	UpdateAmmoHUD();
}

void AMP_WeaponBase::EnableCustomDepth(bool bEnable)
{
	if (WeaponMesh)
	{
		WeaponMesh->SetRenderCustomDepth(bEnable);
	}
}

void AMP_WeaponBase::OnRep_Owner()
{
	if (!Owner)
	{
		PlayerCharacter = nullptr;
		PlayerController = nullptr;
	}
	else
	{
		UpdateAmmoHUD();
	}
}

void AMP_WeaponBase::ShowPickupWidget(bool bShowWidget)
{
	if (PickupWidget)
	{
		PickupWidget->SetVisibility(bShowWidget);
	}
}

void AMP_WeaponBase::Fire(const FVector& HitTarget)
{
	if (FireAnimation)
	{
		WeaponMesh->PlayAnimation(FireAnimation, false);
	}

	if (BulletShellClass)
	{
		const USkeletalMeshSocket* AmmoEjectSocket = WeaponMesh->GetSocketByName("AmmoEject");

		if (AmmoEjectSocket)
		{
			FTransform SocketTransform = AmmoEjectSocket->GetSocketTransform(WeaponMesh);

			GetWorld()->SpawnActor<AMP_BulletShell>(
				BulletShellClass,
				SocketTransform.GetLocation(),
				SocketTransform.GetRotation().Rotator()
			);
		}
	}

	ConsumeAmmo();
}

void AMP_WeaponBase::Dropped()
{
	SetWeaponState(EWeaponState::EWS_Dropped);

	FDetachmentTransformRules DetachmentRules(EDetachmentRule::KeepWorld, true);
	WeaponMesh->DetachFromComponent(DetachmentRules);

	SetOwner(nullptr);
	PlayerCharacter = nullptr;
	PlayerController = nullptr;

	PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetOwner()) : PlayerCharacter;
	if (PlayerCharacter)
	{
		PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;
		if (PlayerController && HasAuthority() && PlayerController->HighPingDelegate.IsBound())
		{
			PlayerController->HighPingDelegate.RemoveDynamic(this, &ThisClass::OnPingTooHigh);
		}
	}
}

