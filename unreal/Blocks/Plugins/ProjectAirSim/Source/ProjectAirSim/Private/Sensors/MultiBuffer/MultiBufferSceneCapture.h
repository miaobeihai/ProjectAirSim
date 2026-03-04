#pragma once

#include "CoreMinimal.h"
#include "RHICommandList.h"
#include "Sensors/MultiBuffer/MultiBufferTypes.h"

class FRenderTarget;
class FSceneRenderer;
class FTexture;
class FTextureRenderTargetResource;

void RenderSceneCaptureDeferred_RenderThread(
    FRHICommandListImmediate& RHICmdList, FSceneRenderer* SceneRenderer,
    FRenderTarget* MainRT, FTexture* MainRTTexture,
    const TMap<EGBufferCaptureSource, FTextureRenderTargetResource*>&
        BufferRTs);
