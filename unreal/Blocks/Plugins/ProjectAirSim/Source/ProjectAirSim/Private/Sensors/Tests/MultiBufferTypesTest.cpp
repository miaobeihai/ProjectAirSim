#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Sensors/MultiBuffer/MultiBufferTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FMultiBufferMappingTest, "ProjectAirSim.Sensors.MultiBuffer.Mapping",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMultiBufferMappingTest::RunTest(const FString& Parameters) {
  using microsoft::projectairsim::ImageType;

  TestEqual(TEXT("Scene maps to SceneColorHDR"),
            ToCaptureSource(ImageType::kScene),
            EGBufferCaptureSource::SceneColorHDR);
  TestEqual(TEXT("DepthPlanar maps to SceneDepth"),
            ToCaptureSource(ImageType::kDepthPlanar),
            EGBufferCaptureSource::SceneDepth);
  TestEqual(TEXT("DepthPerspective maps to SceneDepth"),
            ToCaptureSource(ImageType::kDepthPerspective),
            EGBufferCaptureSource::SceneDepth);
  TestEqual(TEXT("Segmentation maps to CustomStencil"),
            ToCaptureSource(ImageType::kSegmentation),
            EGBufferCaptureSource::CustomStencil);
  TestEqual(TEXT("DepthVis maps to SceneDepth"),
            ToCaptureSource(ImageType::kDepthVis),
            EGBufferCaptureSource::SceneDepth);
  TestEqual(TEXT("Disparity maps to SceneDepth"),
            ToCaptureSource(ImageType::kDisparityNormalized),
            EGBufferCaptureSource::SceneDepth);
  TestEqual(TEXT("SurfaceNormals maps to Normal"),
            ToCaptureSource(ImageType::kSurfaceNormals),
            EGBufferCaptureSource::Normal);

  return true;
}

#endif
