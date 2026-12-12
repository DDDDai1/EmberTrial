#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/ETANS_AttackWindow.h"
#include "Characters/EmberTrialCharacter.h"
#include "Combat/ETCombatTraceComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FETBladeSweepTest, "EmberTrial.M8.Combat.BladeSweep",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FETBladeSweepTest::RunTest(const FString& Parameters)
{
    FTestWorldWrapper Fixture;
    if (!Fixture.CreateTestWorld(EWorldType::Game))
    {
        Fixture.ForwardErrorMessages(this);
        return false;
    }
    UWorld* World = Fixture.GetTestWorld();
    auto* Body = World->SpawnActor<AEmberTrialCharacter>();
    auto* Skeleton = LoadObject<USkeletalMesh>(nullptr,
        TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    auto* Montage = LoadObject<UAnimMontage>(nullptr,
        TEXT("/Game/EmberTrial/Animations/Combo/Montages/AM_ET_Light_03.AM_ET_Light_03"));
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!TestTrue(TEXT("Source, mesh and montage exist"), Body && Skeleton && Montage && Cube))
    {
        return false;
    }
    USkeletalMeshComponent* Mesh = Body->GetMesh();
    Mesh->SetSkeletalMeshAsset(Skeleton);
    Mesh->SetAnimInstanceClass(UAnimInstance::StaticClass());

    // 临时网格仅为构造可重复的两帧姿势，不能改动现有美术资产。
    auto* Asset = DuplicateObject<UStaticMesh>(Cube, GetTransientPackage());
    auto* Base = NewObject<UStaticMeshSocket>(Asset);
    Base->SocketName = TEXT("ET_EdgeStart");
    Asset->AddSocket(Base);
    auto* Tip = NewObject<UStaticMeshSocket>(Asset);
    Tip->SocketName = TEXT("ET_EdgeTip");
    Tip->RelativeLocation = FVector(60, 0, 0);
    auto* Prop = NewObject<UStaticMeshComponent>(Body, TEXT("TrialProp"));
    Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Prop->SetStaticMesh(Asset);
    Prop->SetupAttachment(Mesh, TEXT("hand_r"));
    Prop->RegisterComponent();

    const auto SpawnPoint = [World](double X)
    {
        APawn* Target = World->SpawnActor<APawn>();
        auto* Marker = NewObject<USphereComponent>(Target);
        Target->SetRootComponent(Marker);
        Marker->InitSphereRadius(3.f);
        Marker->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Marker->SetCollisionResponseToAllChannels(ECR_Ignore);
        Marker->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);
        Marker->SetRelativeLocation(FVector(X, 0, 25));
        Marker->RegisterComponent();
        return Target;
    };
    APawn* Near = SpawnPoint(62);
    APawn* Middle = SpawnPoint(90);
    APawn* Edge = SpawnPoint(124);
    APawn* Outside = SpawnPoint(130);
    APawn* Rear = SpawnPoint(-75);
    auto* Obstacle = World->SpawnActor<AActor>();
    auto* Wall = NewObject<UBoxComponent>(Obstacle);
    Obstacle->SetRootComponent(Wall);
    Wall->InitBoxExtent(FVector(2, 70, 80));
    Wall->SetCollisionProfileName(TEXT("BlockAll"));
    Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Wall->RegisterComponent();
    if (!Fixture.BeginPlayInTestWorld())
    {
        Fixture.ForwardErrorMessages(this);
        return false;
    }
    auto* Trace = Body->FindComponentByClass<UETCombatTraceComponent>();
    UAnimInstance* Anim = Mesh->GetAnimInstance();
    if (!TestTrue(TEXT("Trace and active montage"), Trace && Anim && Anim->Montage_Play(Montage) > 0.f))
    {
        return false;
    }
    const auto* Instance = Anim->GetActiveInstanceForMontage(Montage);
    if (!TestNotNull(TEXT("Instance exists"), Instance))
    {
        return false;
    }
    const int32 ID = Instance->GetInstanceID();
    auto* Token = NewObject<UETANS_AttackWindow>(Trace);
    Trace->bDrawDebug = false;
    TestTrue(TEXT("Default single point path retained"), Trace->CanStartAttack());
    Trace->BladeComponentName = Prop->GetFName();
    TestFalse(TEXT("Missing tip does not silently fall back"), Trace->CanStartAttack());
    Asset->AddSocket(Tip);
    TestTrue(TEXT("Both sockets ready"), Trace->CanStartAttack());

    TArray<AActor*> Hits;
    bool bCancelOnHit = false;
    bool bDestroyPropOnHit = false;
    Trace->OnTraceHit.AddLambda([&](uint32 Serial, const FHitResult& Hit)
    {
        Hits.Add(Hit.GetActor());
        if (bCancelOnHit)
        {
            Trace->EndAttack(Serial);
        }
        if (bDestroyPropOnHit && IsValid(Prop))
        {
            Prop->DestroyComponent();
        }
    });
    const auto Window = [&](bool bOpen)
    {
        Trace->SetAttackWindow(Mesh, Montage, ID, Token, bOpen, nullptr, nullptr);
    };
    const auto Begin = [&]()
    {
        Trace->CancelActiveAttack();
        Hits.Reset();
        TestTrue(TEXT("Each new serial can arm"), Trace->BeginAttack(Montage, ID) != 0);
        Window(true);
    };
    const auto Pose = [&](double Y, double Yaw = 0.)
    {
        Prop->SetWorldTransform(FTransform(FRotator(0, Yaw, 0), FVector(60, Y, 25)));
        Trace->TickComponent(1.f / 30.f, LEVELTICK_All, &Trace->PrimaryComponentTick);
    };
    Begin();
    Pose(-48);
    TestTrue(TEXT("No anticipation hit"), Hits.IsEmpty());
    Pose(48);
    Pose(-48);
    TestTrue(TEXT("Fast sweep covers both ends and middle exactly once"),
             Hits.Num() == 3 && Hits.Contains(Near) && Hits.Contains(Middle) && Hits.Contains(Edge));
    TestFalse(TEXT("Outside radius and behind stay clear"), Hits.Contains(Outside) || Hits.Contains(Rear));

    Begin();
    Pose(-48);
    Window(false);
    Window(true);
    Pose(48);
    TestTrue(TEXT("Closed interval not swept on reopen"), Hits.IsEmpty());
    Begin();
    Pose(0, -70);
    Pose(0, 70);
    TestTrue(TEXT("Rotation retains the outer arc"), Hits.Contains(Edge));
    Begin();
    Pose(0);
    TestTrue(TEXT("Opening frame spans the edge"), Hits.Num() == 3 && Hits.Contains(Middle));
    Pose(400);
    TestFalse(TEXT("Teleport closes sampling"), Trace->IsComponentTickEnabled());

    Obstacle->SetActorLocation(FVector(40, 0, 25));
    Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Begin();
    Pose(0);
    TestTrue(TEXT("Obstructed origin blocks the entire window"), Hits.IsEmpty() && Trace->bBlockedByWorld);
    Obstacle->SetActorLocation(FVector(75, 0, 25));
    Begin();
    Pose(0);
    TestTrue(TEXT("Only a candidate before the wall survives"), Hits.Num() == 1 && Hits[0] == Near &&
             Trace->bBlockedByWorld && !Trace->IsComponentTickEnabled());
    Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // 直接复现 UE 对相同 Time 的返回顺序，避免碰撞容差让相切变成一前一后。
    const auto Contact = [](AActor* Actor, float Time, bool bBlocking)
    {
        FHitResult Hit(Actor, Cast<UPrimitiveComponent>(Actor->GetRootComponent()),
                       Actor->GetActorLocation(), FVector::UpVector);
        Hit.Time = Time;
        Hit.bBlockingHit = bBlocking;
        return Hit;
    };
    Begin();
    Trace->ProcessHitResults({Contact(Near, .1f, false), Contact(Middle, .5f, false),
                              Contact(Obstacle, .5f, true)}, Prop);
    TestTrue(TEXT("Wall wins ties but preserves strictly earlier hits"), Hits.Num() == 1 && Hits[0] == Near &&
             Trace->bBlockedByWorld && !Trace->IsComponentTickEnabled());
    Begin();
    Trace->ProcessHitResults({Contact(Near, 0.f, false), Contact(Obstacle, 0.f, true)}, Prop);
    TestTrue(TEXT("Initial wall overlap beats initial touch"), Hits.IsEmpty() && Trace->bBlockedByWorld &&
             !Trace->IsComponentTickEnabled());

    Begin();
    bCancelOnHit = true;
    Pose(0);
    TestTrue(TEXT("Synchronous cancel stops later results"), Hits.Num() == 1 && !Trace->IsComponentTickEnabled());
    bCancelOnHit = false;
    Begin();
    Pose(-48);
    Asset->RemoveSocket(Tip);
    Pose(48);
    TestTrue(TEXT("Socket loss retires sampling"), Hits.IsEmpty() && !Trace->IsComponentTickEnabled());
    Trace->CancelActiveAttack();
    TestFalse(TEXT("No rearm with missing socket"), Trace->CanStartAttack());
    Asset->AddSocket(Tip);
    Begin();
    bDestroyPropOnHit = true;
    Pose(0);
    TestTrue(TEXT("Prop destroyed by first callback suppresses other hits in this sweep"),
             Hits.Num() == 1 && Hits[0] == Near && !IsValid(Prop) && !Trace->IsComponentTickEnabled());
    Trace->CancelActiveAttack();
    TestFalse(TEXT("No rearm after component destruction"), Trace->CanStartAttack());
    if (!Fixture.EndPlayInTestWorld())
    {
        Fixture.ForwardErrorMessages(this);
        return false;
    }
    Fixture.ForwardErrorMessages(this);
    return !HasAnyErrors();
}

#endif
