#include "Sensors/MultiBuffer/MultiBufferTypes.h"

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
