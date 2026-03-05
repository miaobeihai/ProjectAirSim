#include "MultiBufferSceneCapture.h"

#include "RendererInterface.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "SceneTextures.h"
#include "GBufferExtractShader.h"
#include "Modules/ModuleManager.h"
#include "Misc/ScopeLock.h"
#include "RenderCommandFence.h"

namespace {
IRendererModule& GetRendererModuleRef() {
  return FModuleManager::LoadModuleChecked<IRendererModule>("Renderer");
}

FCriticalSection GMultiBufferCaptureMutex;
}  // namespace

void CaptureSceneToMultiBuffer(
    USceneCaptureComponent2D* MainCaptureComponent,
    const TArray<TPair<EGBufferCaptureSource, FTextureRenderTargetResource*>>&
        BufferRTs) {
  if (!MainCaptureComponent || BufferRTs.IsEmpty()) {
    return;
  }

  // Scene-color callbacks are global in the renderer module. Serialize this
  // scoped registration/removal window to avoid cross-camera contamination.
  FScopeLock ScopeLock(&GMultiBufferCaptureMutex);

  TSharedRef<FDelegateHandle, ESPMode::ThreadSafe> CallbackHandle =
      MakeShared<FDelegateHandle, ESPMode::ThreadSafe>();

  ENQUEUE_RENDER_COMMAND(ProjectAirSim_AddMultiBufferCallback)(
      [BufferRTs, CallbackHandle](FRHICommandListImmediate& RHICmdList) {
        IRendererModule& RendererModule = GetRendererModuleRef();
        *CallbackHandle =
            RendererModule.GetResolvedSceneColorCallbacks().AddLambda(
                [BufferRTs](FRDGBuilder& GraphBuilder,
                            const FSceneTextures& SceneTextures) {
                  TArray<TPair<EGBufferCaptureSource, FRDGTextureRef>>
                      TargetTextures;
                  TargetTextures.Reserve(BufferRTs.Num());
                  for (const TPair<EGBufferCaptureSource,
                                   FTextureRenderTargetResource*>& Pair :
                       BufferRTs) {
                    if (!Pair.Value) {
                      continue;
                    }
                    FRDGTextureRef TargetTexture = RegisterExternalTexture(
                        GraphBuilder, Pair.Value->GetRenderTargetTexture(),
                        TEXT("ProjectAirSimGBufferTarget"));
                    TargetTextures.Add(TPair<EGBufferCaptureSource, FRDGTextureRef>(
                        Pair.Key, TargetTexture));
                  }
                  CopyGBufferToTargets(GraphBuilder, SceneTextures, TargetTextures);
                });
      });

  MainCaptureComponent->CaptureScene();

  ENQUEUE_RENDER_COMMAND(ProjectAirSim_RemoveMultiBufferCallback)(
      [CallbackHandle](FRHICommandListImmediate& RHICmdList) {
        IRendererModule& RendererModule = GetRendererModuleRef();
        if (CallbackHandle->IsValid()) {
          RendererModule.GetResolvedSceneColorCallbacks().Remove(*CallbackHandle);
        }
      });

  FRenderCommandFence RemovalFence;
  RemovalFence.BeginFence();
  RemovalFence.Wait();
}
