#include "OmbolixViewportCapture.h"
#include "Ombolix.h"
#include "Editor.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/Base64.h"
#include "Modules/ModuleManager.h"
#include "UnrealClient.h"

namespace
{
	void DownscaleNearest(
		const TArray<FColor>& SrcPixels,
		int32 SrcW,
		int32 SrcH,
		int32 DstW,
		int32 DstH,
		TArray<FColor>& OutPixels)
	{
		OutPixels.SetNumUninitialized(DstW * DstH);
		for (int32 Y = 0; Y < DstH; ++Y)
		{
			const int32 SrcY = FMath::Clamp((Y * SrcH) / DstH, 0, SrcH - 1);
			for (int32 X = 0; X < DstW; ++X)
			{
				const int32 SrcX = FMath::Clamp((X * SrcW) / DstW, 0, SrcW - 1);
				OutPixels[Y * DstW + X] = SrcPixels[SrcY * SrcW + SrcX];
			}
		}
	}
}

bool FOmbolixViewportCapture::CaptureActiveViewportAsBase64(FString& OutBase64Jpeg, int32 MaxDimension, int32 Quality)
{
	OutBase64Jpeg.Empty();

	if (!IsInGameThread() || !GEditor)
	{
		return false;
	}

	FViewport* ActiveViewport = GEditor->GetActiveViewport();
	if (!ActiveViewport)
	{
		UE_LOG(LogOmbolix, Warning, TEXT("ViewportCapture: No active viewport available."));
		return false;
	}

	const FIntPoint SizeXY = ActiveViewport->GetSizeXY();
	if (SizeXY.X <= 0 || SizeXY.Y <= 0)
	{
		return false;
	}

	TArray<FColor> Pixels;
	if (!ActiveViewport->ReadPixels(Pixels) || Pixels.Num() != SizeXY.X * SizeXY.Y)
	{
		UE_LOG(LogOmbolix, Warning, TEXT("ViewportCapture: Failed to read viewport pixels."));
		return false;
	}

	const int32 SafeMaxDim = FMath::Clamp(MaxDimension, 128, 2048);
	const int32 CurrentMax = FMath::Max(SizeXY.X, SizeXY.Y);

	if (CurrentMax > SafeMaxDim)
	{
		const float Scale = static_cast<float>(SafeMaxDim) / static_cast<float>(CurrentMax);
		const int32 DstW = FMath::Max(1, FMath::RoundToInt(SizeXY.X * Scale));
		const int32 DstH = FMath::Max(1, FMath::RoundToInt(SizeXY.Y * Scale));
		TArray<FColor> Resized;
		DownscaleNearest(Pixels, SizeXY.X, SizeXY.Y, DstW, DstH, Resized);
		return EncodeRgbaBufferToBase64Jpeg(Resized, DstW, DstH, OutBase64Jpeg, Quality);
	}

	return EncodeRgbaBufferToBase64Jpeg(Pixels, SizeXY.X, SizeXY.Y, OutBase64Jpeg, Quality);
}

bool FOmbolixViewportCapture::EncodeRgbaBufferToBase64Jpeg(
	const TArray<FColor>& Pixels,
	int32 Width,
	int32 Height,
	FString& OutBase64,
	int32 Quality)
{
	OutBase64.Empty();

	if (Width <= 0 || Height <= 0 || Pixels.Num() != Width * Height)
	{
		return false;
	}

	IImageWrapperModule& ImageWrapperModule = FModuleManager::LoadModuleChecked<IImageWrapperModule>(FName("ImageWrapper"));
	TSharedPtr<IImageWrapper> ImageWrapper = ImageWrapperModule.CreateImageWrapper(EImageFormat::JPEG);
	if (!ImageWrapper.IsValid())
	{
		return false;
	}

	const int64 RawByteSize = static_cast<int64>(Pixels.Num()) * static_cast<int64>(sizeof(FColor));
	if (!ImageWrapper->SetRaw(Pixels.GetData(), RawByteSize, Width, Height, ERGBFormat::BGRA, 8))
	{
		return false;
	}

	const TArray64<uint8>& Compressed = ImageWrapper->GetCompressed(FMath::Clamp(Quality, 10, 95));
	if (Compressed.Num() <= 0)
	{
		return false;
	}

	OutBase64 = FBase64::Encode(Compressed.GetData(), static_cast<uint32>(Compressed.Num()));
	if (OutBase64.IsEmpty() || OutBase64.Len() > MaxBase64Length)
	{
		UE_LOG(LogOmbolix, Warning, TEXT("ViewportCapture: Encoded JPEG Base64 exceeded 2MB cap (%d chars)."), OutBase64.Len());
		OutBase64.Empty();
		return false;
	}

	return true;
}
