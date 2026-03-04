#pragma once

#include "CoreMinimal.h"
#include "RHICommandList.h"
#include "Components/SceneCaptureComponent2D.h"
#include "MultiBufferTypes.h"

class FRenderTarget;
class FSceneRenderer;
class FTexture;
class FTextureRenderTargetResource;

void RenderSceneCaptureDeferred_RenderThread(
    FRHICommandListImmediate& RHICmdList, FSceneRenderer* SceneRenderer,
    FRenderTarget* MainRT, FTexture* MainRTTexture,
    const TMap<EGBufferCaptureSource, FTextureRenderTargetResource*>&
        BufferRTs);

void CaptureSceneToMultiBuffer(
    USceneCaptureComponent2D* MainCaptureComponent,
    const TArray<TPair<EGBufferCaptureSource, FTextureRenderTargetResource*>>&
        BufferRTs);
