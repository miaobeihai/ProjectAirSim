#include "MultiBufferTypes.h"

EGBufferCaptureSource ToCaptureSource(microsoft::projectairsim::ImageType Type) {
  using microsoft::projectairsim::ImageType;

  switch (Type) {
    case ImageType::kScene:
      return EGBufferCaptureSource::SceneColorHDR;
    case ImageType::kDepthPlanar:
    case ImageType::kDepthPerspective:
    case ImageType::kDepthVis:
    case ImageType::kDisparityNormalized:
      return EGBufferCaptureSource::SceneDepth;
    case ImageType::kSegmentation:
      return EGBufferCaptureSource::CustomStencil;
    case ImageType::kSurfaceNormals:
      return EGBufferCaptureSource::Normal;
    default:
      ensureMsgf(false, TEXT("Unsupported ImageType for GBuffer mapping: %d"),
                 static_cast<int>(Type));
      return EGBufferCaptureSource::SceneColorHDR;
  }
}

TArray<EGBufferCaptureSource> BuildUniqueCaptureSources(
    const TArray<microsoft::projectairsim::ImageType>& Types) {
  TArray<EGBufferCaptureSource> UniqueSources;
  TSet<EGBufferCaptureSource> SeenSources;
  UniqueSources.Reserve(Types.Num());

  for (microsoft::projectairsim::ImageType Type : Types) {
    const EGBufferCaptureSource Source = ToCaptureSource(Type);
    if (!SeenSources.Contains(Source)) {
      SeenSources.Add(Source);
      UniqueSources.Add(Source);
    }
  }

  return UniqueSources;
}
