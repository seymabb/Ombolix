import os
from typing import Optional
import httpx
from .base import BaseLLMProvider


class GeminiProvider(BaseLLMProvider):
    provider_id = "gemini"
    display_name = "Gemini"
    env_var = "GEMINI_API_KEY"
    default_model = "gemini-3.5-flash-lite"

    def _api_key(self) -> str:
        return os.getenv(self.env_var, "").strip()

    def is_configured(self) -> bool:
        return bool(self._api_key())

    async def generate(
        self,
        system_prompt: str,
        user_prompt: str,
        model: Optional[str] = None,
    ) -> str:
        api_key = self._api_key()
        if not api_key:
            raise RuntimeError("GEMINI_API_KEY tanimli degil")

        target_model = model or self.default_model
        url = "https://generativelanguage.googleapis.com/v1beta/interactions"
        headers = {
            "Content-Type": "application/json",
            "x-goog-api-key": api_key,
        }
        payload = {
            "model": target_model,
            "system_instruction": system_prompt,
            "input": user_prompt,
        }
        async with httpx.AsyncClient(timeout=60.0) as client:
            r = await client.post(url, headers=headers, json=payload)
            r.raise_for_status()
            data = r.json()

        texts = []
        for step in data.get("steps", []):
            if step.get("type") == "model_output":
                for item in step.get("content", []):
                    if isinstance(item, dict) and "text" in item:
                        texts.append(item["text"])
        if texts:
            return "\n".join(texts).strip()

        for out in data.get("outputs", []):
            if isinstance(out, dict) and "text" in out:
                texts.append(out["text"])
        if texts:
            return "\n".join(texts).strip()

        raise RuntimeError(f"Gemini yanitindan metin okunamadi: {list(data.keys())}")
