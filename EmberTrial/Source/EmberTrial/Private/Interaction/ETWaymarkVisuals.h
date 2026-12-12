#pragma once

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace ETWaymarkVisuals
{
// 仅在 BeginPlay 采样静态地面。忽略装饰所属的角色出生胶囊、触发器与祭坛。
inline bool FloorAt(AActor& Owner, const FVector& Origin, FHitResult& Hit)
{
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ETWaymarkFloor), false, &Owner);
    return Owner.GetWorld()->LineTraceSingleByObjectType(
        Hit, Origin + FVector::UpVector * 75.0, Origin - FVector::UpVector * 240.0,
        FCollisionObjectQueryParams(ECC_WorldStatic), Query) && Hit.ImpactNormal.Z > 0.7;
}

// 圆盘跨越不止一个地形三角面。用等角采样拟合坡度，避免按中心面法线摆放时外圈埋入坡面。
inline FVector FitDisc(AActor& Owner, FVector& Centre, const FVector& Fallback, double Scale)
{
    constexpr int32 Count = 12;
    const double Radius = 91.0 * Scale;
    FVector Samples[Count];
    FVector Gradient = FVector::ZeroVector;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const double Angle = UE_TWO_PI * Index / Count;
        const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
        FHitResult Hit;
        if (!FloorAt(Owner, Centre + Direction * Radius, Hit))
        {
            return Fallback;
        }
        Samples[Index] = Hit.ImpactPoint - Centre;
        Gradient += Direction * Samples[Index].Z;
    }

    Gradient *= 2.0 / (Radius * Count);
    const FVector Up = (FVector::UpVector - Gradient).GetSafeNormal();
    if (Up.Z < 0.7)
    {
        return Fallback;
    }

    double Lift = 0.0;
    for (const FVector& Sample : Samples)
    {
        Lift = FMath::Max(Lift, Sample.Z - FVector::DotProduct(Sample, Gradient));
    }
    // 厚底嵌入坡面。仅抬高可视部分，避免把脚底、复活位置或交互范围一并抬起。
    Centre.Z += FMath::Min(Lift, 6.0);
    return Up;
}

inline UStaticMeshComponent* Attach(AActor& Owner, UStaticMesh* Asset, FName Name,
                                    const FTransform& Transform)
{
    auto* Mesh = NewObject<UStaticMeshComponent>(&Owner, Name, RF_Transient);
    Mesh->SetupAttachment(Owner.GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetStaticMesh(Asset);
    Mesh->SetWorldTransform(Transform);
    Mesh->RegisterComponent();
    return Mesh;
}

inline UStaticMeshComponent* Mount(AActor& Owner, UStaticMesh* Asset, FName Name, bool bAllowCompact = false)
{
    FHitResult Ground;
    if (!Asset || Owner.GetNetMode() == NM_DedicatedServer || !FloorAt(Owner, Owner.GetActorLocation(), Ground))
    {
        return nullptr;
    }

    // 只有检查点在陡坡收窄。祭坛始终保留完整的外圈直径和 Niagara 发射半径。
    const double Scale = bAllowCompact && Ground.ImpactNormal.Z < 0.94 ? 0.60 : 1.0;
    FVector Centre = Ground.ImpactPoint;
    const FVector Up = FitDisc(Owner, Centre, Ground.ImpactNormal, Scale);
    const FQuat Facing = FRotationMatrix::MakeFromZX(Up, Owner.GetActorForwardVector()).ToQuat();
    return Attach(Owner, Asset, Name, FTransform(Facing, Centre, FVector(Scale, Scale, 1.0)));
}
}
