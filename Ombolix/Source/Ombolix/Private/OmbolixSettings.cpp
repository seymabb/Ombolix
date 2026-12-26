#include "OmbolixSettings.h"

namespace
{
	FString NormalizeBaseUrl(const FString& RawUrl)
	{
		FString Base = RawUrl;
		Base.TrimStartAndEndInline();
		while (Base.EndsWith(TEXT("/")))
		{
			Base.LeftChopInline(1);
		}
		if (Base.IsEmpty())
		{
			Base = TEXT("http://127.0.0.1:8000");
		}
		return Base;
	}
}

FString UOmbolixSettings::GetChatEndpointUrl() const
{
	return NormalizeBaseUrl(BackendBaseUrl) + TEXT("/api/v1/chat");
}

FString UOmbolixSettings::GetHealthEndpointUrl() const
{
	return NormalizeBaseUrl(BackendBaseUrl) + TEXT("/health");
}

FString UOmbolixSettings::GetPreferredProviderString() const
{
	switch (PreferredProvider)
	{
	case EOmbolixProvider::Gemini:   return TEXT("Gemini");
	case EOmbolixProvider::Claude:   return TEXT("Claude");
	case EOmbolixProvider::DeepSeek: return TEXT("DeepSeek");
	case EOmbolixProvider::OpenAI:   return TEXT("OpenAI");
	case EOmbolixProvider::Ollama:   return TEXT("Ollama");
	case EOmbolixProvider::Auto:
	default:                         return TEXT("Auto");
	}
}

FString UOmbolixSettings::GetRoutingPolicyString() const
{
	switch (RoutingPolicy)
	{
	case EOmbolixRoutingPolicy::Fast:         return TEXT("Fast");
	case EOmbolixRoutingPolicy::Coding:       return TEXT("Coding");
	case EOmbolixRoutingPolicy::Architecture: return TEXT("Architecture");
	case EOmbolixRoutingPolicy::Auto:
	default:                                  return TEXT("Auto");
	}
}
