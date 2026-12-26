#pragma once

#include "CoreMinimal.h"

class FOmbolixViewportCapture
{
public:
	static constexpr int32 MaxBase64Length = 2 * 1024 * 1024; // 2 MB Base64 safety cap

	/** Captures active Level Editor viewport pixels, downscales to MaxDimension, and encodes as JPEG Base64. Safe in headless mode (returns false). */
	static bool CaptureActiveViewportAsBase64(FString& OutBase64Jpeg, int32 MaxDimension = 1024, int32 Quality = 75);

	/** Pure RGBA-to-JPEG-Base64 encoder (testable in headless automation with synthetic buffers). Enforces 2MB Base64 cap. */
	static bool EncodeRgbaBufferToBase64Jpeg(
		const TArray<FColor>& Pixels,
		int32 Width,
		int32 Height,
		FString& OutBase64,
		int32 Quality = 75
	);
};
