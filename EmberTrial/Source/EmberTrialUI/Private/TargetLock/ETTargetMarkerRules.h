#pragma once

#include "CoreMinimal.h"

namespace ETTargetMarkerRules
{
    // 世界单位为 cm。进入与离开的门限分开，避免边缘小步移动令血条闪烁。
    constexpr double EnterDistance = 900.;
    constexpr double ExitDistance = 1000.;
    constexpr float ScanInterval = .1f;

    inline bool IsNearby(double SquaredDistance, bool bWasNearby)
    {
        return SquaredDistance >= 0. &&
            SquaredDistance <= FMath::Square(bWasNearby ? ExitDistance : EnterDistance);
    }

    // Position和Size均为玩家界面的UMG单位；不在这里重复除DPI或做世界坐标投影。
    inline bool ShouldShow(bool bProjected, const FVector2D& Position, const FVector2D& Size,
                           float Inset)
    {
        return bProjected && !Position.ContainsNaN() && !Size.ContainsNaN() && FMath::IsFinite(Inset) &&
               Inset >= 0.0f && Size.X > 2.0 * Inset && Size.Y > 2.0 * Inset && Position.X >= Inset &&
               Position.Y >= Inset && Position.X <= Size.X - Inset && Position.Y <= Size.Y - Inset;
    }
    // 头骨在兜帽下方，颈部会随攻击前倾。直接使用投影后的上胸和头顶半径，
    // 不假定相机距离、角色始终在屏幕中央，或所有窗口都采用相同 DPI。
    inline FBox2D HeadBounds(const FVector2D& Head, const FVector2D& Chest, double Radius)
    {
        const double Width = Radius * .85;
        return FBox2D(FVector2D(FMath::Min(Head.X, Chest.X) - Width, Head.Y - Radius),
                      FVector2D(FMath::Max(Head.X, Chest.X) + Width,
                                FMath::Max(Head.Y + .65 * Radius, Chest.Y)));
    }

    // 已锁定的目标先占位。两名敌人前后重叠时，另一条向上避让菱形和已有血条。
    inline bool PlaceBar(const FVector2D& Anchor, const FVector2D& Size, bool bLocked,
                         TConstArrayView<FBox2D> Occupied, FBox2D& OutRect,
                         const FBox2D* PlayerHead = nullptr)
    {
        const double Width = bLocked ? 118. : 106.;
        constexpr double Height = 15.;
        constexpr double Margin = 10.;
        constexpr double VerticalInset = 4.;
        if (Size.X < Width + 2. * Margin || Anchor.ContainsNaN() || Size.ContainsNaN())
        {
            return false;
        }
        const double X = FMath::Clamp(Anchor.X - Width * .5, Margin, Size.X - Width - Margin);
        const double Y = Anchor.Y - (bLocked ? 35. : 10.);
        const FVector2D Extent(Width, Height);
        constexpr double Gap = 8.;
        const auto TryStack = [&](double Left, double Top)
        {
            if (Left < Margin || Left + Width > Size.X - Margin) return false;
            for (int32 Step = 0; Step < 4 && Top >= VerticalInset; ++Step, Top -= Height + 5.)
            {
                const FVector2D Corner(Left, Top);
                const FBox2D Rect(Corner, Corner + Extent);
                if (Rect.Max.Y <= Size.Y - VerticalInset && (!PlayerHead || !PlayerHead->Intersect(Rect)) &&
                    !Occupied.ContainsByPredicate(
                        [&Rect](const FBox2D& Other) { return Other.Intersect(Rect.ExpandBy(2.)); }))
                {
                    OutRect = Rect;
                    return true;
                }
            }
            return false;
        };

        constexpr double AlignedGap = 46.;
        if (!PlayerHead || Y > PlayerHead->Max.Y + Gap || Y + Height <= PlayerHead->Min.Y - AlignedGap)
        {
            return TryStack(X, Y);
        }
        // 敌人与玩家同轴时留出一段空白，避免像是给玩家戴了一条血条。
        // 横移先收回额外留白，再回到敌人上方。靠近屏幕顶边时优先保住原来的避让空间。
        const double Separation = FMath::Max(PlayerHead->Min.X - X - Width, X - PlayerHead->Max.X);
        const double Alignment = FMath::SmoothStep(0., .5 * Width, -Separation);
        const double WantedGap = FMath::Lerp(Gap, AlignedGap, Alignment);
        const double TopLimit = PlayerHead->Min.Y - Height;
        const double Clearance = FMath::Clamp(TopLimit - VerticalInset, Gap, WantedGap);
        const double Above = FMath::Min(Y, TopLimit - Clearance);
        const double ReturnWeight = FMath::SmoothStep(Gap, Gap + .5 * Width, Separation);
        if (TryStack(X, Above + (Y - Above) * ReturnWeight)) return true;

        // 贴墙时镜头可能把头顶推到屏幕外。只在上方无空间时尝试同侧、再试另一侧。
        if (Separation > Gap) return TryStack(X, Y);
        if (Y < VerticalInset) return false;
        const double Left = PlayerHead->Min.X - Gap - Width;
        const double Right = PlayerHead->Max.X + Gap;
        const bool bPreferLeft = X + .5 * Width <= PlayerHead->GetCenter().X;
        return TryStack(bPreferLeft ? Left : Right, Y) || TryStack(bPreferLeft ? Right : Left, Y);
    }
} // namespace ETTargetMarkerRules
