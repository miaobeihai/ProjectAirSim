#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "MultiBuffer/MultiBufferTypes.h"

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

  TArray<ImageType> Types = {
      ImageType::kDepthPlanar, ImageType::kDepthPerspective,
      ImageType::kDepthVis,    ImageType::kScene,
      ImageType::kSegmentation, ImageType::kDisparityNormalized,
      ImageType::kSurfaceNormals};
  TArray<EGBufferCaptureSource> Unique = BuildUniqueCaptureSources(Types);

  TestEqual(TEXT("Unique source count"), Unique.Num(), 4);
  TestEqual(TEXT("First source is SceneDepth"), Unique[0],
            EGBufferCaptureSource::SceneDepth);
  TestEqual(TEXT("Second source is SceneColorHDR"), Unique[1],
            EGBufferCaptureSource::SceneColorHDR);
  TestEqual(TEXT("Third source is CustomStencil"), Unique[2],
            EGBufferCaptureSource::CustomStencil);
  TestEqual(TEXT("Fourth source is Normal"), Unique[3],
            EGBufferCaptureSource::Normal);

  return true;
}

#endif
