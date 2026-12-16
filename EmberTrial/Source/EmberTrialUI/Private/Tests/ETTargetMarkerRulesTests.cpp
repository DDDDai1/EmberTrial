#if WITH_DEV_AUTOMATION_TESTS
#include "TargetLock/ETTargetMarkerRules.h"
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FETTargetMarkerRulesTest, "EmberTrial.UI.TargetLock.MarkerRules",
                                 EAutomationTestFlags::EditorContext |
                                     EAutomationTestFlags::EngineFilter)

bool FETTargetMarkerRulesTest::RunTest(const FString& Parameters)
{
    (void)Parameters;
    using ETTargetMarkerRules::ShouldShow;
    const FVector2D Size(1280, 720);
    const FVector2D Center(640, 360);
    TestTrue(TEXT("Valid local point"), ShouldShow(true, Center, Size, 24.0f));
    TestFalse(TEXT("Failed / behind projection"), ShouldShow(false, Center, Size, 24.0f));
    TestTrue(TEXT("Inset boundary is inclusive"), ShouldShow(true, FVector2D(24, 24), Size, 24.0f));
    for (const FVector2D Point : {FVector2D(23, 360), FVector2D(1257, 360), FVector2D(640, 23),
                                  FVector2D(640, 697), FVector2D(-1, -1)})
    {
        TestFalse(TEXT("Outside safe viewport"), ShouldShow(true, Point, Size, 24.0f));
    }
    TestFalse(TEXT("No geometry yet"), ShouldShow(true, Center, FVector2D::ZeroVector, 24.0f));
    TestFalse(TEXT("Viewport smaller than inset"),
              ShouldShow(true, FVector2D(20, 20), FVector2D(40, 40), 24.0f));
    TestFalse(TEXT("Negative inset"), ShouldShow(true, Center, Size, -1.0f));
    const float NaN = std::numeric_limits<float>::quiet_NaN();
    const float Infinity = std::numeric_limits<float>::infinity();
    TestFalse(TEXT("NaN position"), ShouldShow(true, FVector2D(NaN, 100), Size, 24.0f));
    TestFalse(TEXT("Infinite size"), ShouldShow(true, Center, FVector2D(Infinity, 720), 24.0f));
    TestFalse(TEXT("NaN inset"), ShouldShow(true, Center, Size, NaN));
    TestTrue(TEXT("Another UMG canvas size"),
             ShouldShow(true, FVector2D(960, 540), FVector2D(1920, 1080), 24.0f));

    using ETTargetMarkerRules::IsNearby;
    TestTrue(TEXT("Acquire nearby without locking"), IsNearby(900. * 900., false));
    TestFalse(TEXT("Distant target cannot enter the near set"), IsNearby(950. * 950., false));
    TestTrue(TEXT("Already shown until exit boundary"), IsNearby(1000. * 1000., true));
    TestFalse(TEXT("Leave near set"), IsNearby(1001. * 1001., true));
    TestFalse(TEXT("Invalid nearby distance"), IsNearby(NaN, true) || IsNearby(-1., true));

    using ETTargetMarkerRules::PlaceBar;
    TArray<FBox2D> Occupied;
    FBox2D Bar;
    TestTrue(TEXT("No lock required to lay out an enemy bar"),
             PlaceBar(Center, Size, false, Occupied, Bar));
    using ETTargetMarkerRules::HeadBounds;
    // 入口的自由镜头里，敌人只露出半边身体。血条压住的是玩家后颈，需越过整顶兜帽。
    const FBox2D Foreground = HeadBounds(FVector2D(704., 302.), FVector2D(710., 380.), 69.);
    if (TestTrue(TEXT("Off-centre neck overlap resolves in a small PIE viewport"),
                 PlaceBar(Center, Size, false, Occupied, Bar, &Foreground)))
    {
        TestTrue(TEXT("Complete bar clears the hood even if it must move more than 80 units"),
                 Bar.Max.Y <= Foreground.Min.Y - 8. && Bar.GetCenter().X == Center.X);
        TArray<FBox2D> FirstBar{Bar};
        if (TestTrue(TEXT("Two nearby enemies behind the player remain readable"),
                     PlaceBar(Center, Size, false, FirstBar, Bar, &Foreground)))
        {
            TestTrue(TEXT("The second bar clears both the hood and the first bar"),
                     Bar.Max.Y < FirstBar[0].Min.Y && !Bar.Intersect(Foreground));
        }
    }
    const FBox2D Aligned = HeadBounds(FVector2D(640., 326.), Center, 40.);
    for (bool bLocked : {false, true})
    {
        if (TestTrue(TEXT("Enemy directly behind the player has a readable bar"),
                     PlaceBar(Center, Size, bLocked, Occupied, Bar, &Aligned)))
        {
            TestTrue(TEXT("The bar is detached from the player without moving off the enemy axis"),
                     Bar.Max.Y <= Aligned.Min.Y - 40. && Bar.GetCenter().X == Center.X);
        }
    }
    const FBox2D LowCeiling = HeadBounds(FVector2D(640., 71.), FVector2D(640., 120.), 35.);
    if (TestTrue(TEXT("Reduced headroom preserves enemy visibility"),
                 PlaceBar(FVector2D(640., 80.), Size, false, Occupied, Bar, &LowCeiling)))
    {
        TestTrue(TEXT("Use spare headroom before shifting the bar sideways"),
                 Bar.Min.Y >= 4. && Bar.Max.Y <= LowCeiling.Min.Y - 8. && Bar.GetCenter().X == Center.X);
    }
    const FBox2D Side = HeadBounds(FVector2D(440., 330.), FVector2D(440., 352.), 25.);
    if (TestTrue(TEXT("No foreground conflict to the side"), PlaceBar(Center, Size, false, Occupied, Bar, &Side)))
    {
        TestTrue(TEXT("Side bar keeps authored height"), Bar.Min.Y == Center.Y - 10.);
    }
    for (const double AnchorY : {160., 530.})
    {
        if (TestTrue(TEXT("Outside the vertical range of the player head"),
                     PlaceBar(FVector2D(Center.X, AnchorY), Size, false, Occupied, Bar, &Foreground)))
        {
            TestTrue(TEXT("Remote or raised camera keeps the original anchor height"), Bar.Min.Y == AnchorY - 10.);
        }
    }
    const FBox2D EdgeHead = HeadBounds(FVector2D(48., 25.), FVector2D(50., 102.), 40.);
    if (TestTrue(TEXT("Head at viewport corner still leaves room for a bar"),
                 PlaceBar(FVector2D(32., 90.), Size, false, Occupied, Bar, &EdgeHead)))
    {
        TestTrue(TEXT("Left edge obstruction resolves to the right"), Bar.Min.X >= EdgeHead.Max.X + 8.);
    }
    const FBox2D TightHead = HeadBounds(FVector2D(100., 25.), FVector2D(100., 126.), 70.);
    TestFalse(TEXT("Do not draw over the player when neither flank nor the top can fit"),
              PlaceBar(FVector2D(100., 80.), FVector2D(200., 144.), false, Occupied, Bar, &TightHead));
    double PreviousTop = 0.;
    for (int32 Step = 0; Step <= 155; ++Step)
    {
        const FVector2D Offset(Step, 0.);
        const FBox2D Moving = HeadBounds(FVector2D(640., 330.) + Offset, Center + Offset, 40.);
        if (TestTrue(TEXT("Camera passes the player silhouette"),
                     PlaceBar(Center, Size, false, Occupied, Bar, &Moving)))
        {
            TestTrue(TEXT("Continuous return to anchor height while panning"),
                     !Moving.Intersect(Bar) && (Step == 0 ||
                        (Bar.Min.Y >= PreviousTop && Bar.Min.Y - PreviousTop < 3.)));
            PreviousTop = Bar.Min.Y;
        }
    }
    Occupied.Emplace(Center - FVector2D(13, 13), Center + FVector2D(13, 13));
    if (TestTrue(TEXT("Locked bar also clears the local silhouette"),
                 PlaceBar(Center, Size, true, Occupied, Bar, &Foreground)))
    {
        TestFalse(TEXT("Lock diamond keeps its own space"), Bar.Intersect(Occupied[0]) || Bar.Intersect(Foreground));
    }
    if (TestTrue(TEXT("Locked enemy has room above its diamond"),
                 PlaceBar(Center, Size, true, Occupied, Bar)))
    {
        TestFalse(TEXT("Bar never covers its own diamond"), Bar.Intersect(Occupied[0]));
        Occupied.Add(Bar);
        if (TestTrue(TEXT("Two targets aligned with the camera get separate bars"),
                     PlaceBar(Center, Size, false, Occupied, Bar)))
        {
            TestFalse(TEXT("Nearby enemy overlaps neither diamond nor lock bar"),
                      Bar.Intersect(Occupied[0]) || Bar.Intersect(Occupied[1]));
        }
    }
    TestFalse(TEXT("No cropped lock bar against top edge"),
              PlaceBar(FVector2D(640, 24), Size, true, Occupied, Bar));
    TestFalse(TEXT("No overflow on miniature viewport"),
              PlaceBar(FVector2D(32, 80), FVector2D(64, 144), false, Occupied, Bar));
    if (TestTrue(TEXT("Edge bars stay inside the player canvas"),
                 PlaceBar(FVector2D(Size.X - 24, 100), Size, false, Occupied, Bar)))
    {
        TestTrue(TEXT("Right margin remains visible"), Bar.Max.X <= Size.X - 10.);
    }
    // DPI转换 / 相机 / 真实Viewport由引擎和实机检查负责，不把纯规则当成投影集成通过。
    return !HasAnyErrors();
}
#endif
