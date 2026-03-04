#pragma once

#include "CoreMinimal.h"
#include "RHICommandList.h"
#include "Components/SceneCaptureComponent2D.h"
#include "MultiBufferTypes.h"

class FTextureRenderTargetResource;

void CaptureSceneToMultiBuffer(
    USceneCaptureComponent2D* MainCaptureComponent,
    const TArray<TPair<EGBufferCaptureSource, FTextureRenderTargetResource*>>&
        BufferRTs);
