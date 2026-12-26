#pragma once

#include "CoreMinimal.h"

DECLARE_DELEGATE_FourParams(
	FOnOmbolixResponse,
	const FString& /*ReplyText*/,
	const FString& /*UsedModel*/,
	bool /*bSuccess*/,
	const FString& /*ProposedActionJson*/
);

class FOmbolixHttpClient
{
public:
	static void SendChatRequest(
		const FString& UserPrompt,
		const FString& Mode,
		const FString& ProjectContext,
		const FString& SceneSummary,
		FOnOmbolixResponse OnComplete,
		const FString& ViewportImageBase64 = FString()
	);
};
