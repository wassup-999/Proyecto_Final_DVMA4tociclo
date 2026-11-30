#include "FollowerCharacter.h"

#include "AIController.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"

AFollowerCharacter::AFollowerCharacter()
{
    PrimaryActorTick.bCanEverTick = false;
    AIControllerClass = AAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    SetCanBeDamaged(false);
}

void AFollowerCharacter::BeginPlay()
{
    Super::BeginPlay();

    SetCanBeDamaged(false);
    if (HasAuthority())
    {
        GetWorldTimerManager().SetTimer(FollowTimer, this, &AFollowerCharacter::FollowPlayer, 0.25f, true);
    }
}

void AFollowerCharacter::FollowPlayer()
{
    AAIController* FollowController = Cast<AAIController>(GetController());
    if (!FollowController)
    {
        return;
    }

    APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!IsValid(Player) || Player == this)
    {
        if (FollowTarget.IsValid())
        {
            FollowController->StopMovement();
        }
        FollowTarget.Reset();
        return;
    }

    // A move request that targets an actor tracks its changing position.
    if (FollowTarget.Get() != Player || FollowController->GetMoveStatus() == EPathFollowingStatus::Idle)
    {
        FollowTarget = Player;
        FollowController->MoveToActor(Player, FollowDistance, true, true);
    }
}
