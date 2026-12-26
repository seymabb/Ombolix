import os
from typing import Any, Dict, Optional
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

    def build_payload(
        self,
        system_prompt: str,
        user_prompt: str,
        model: Optional[str] = None,
        image_base64: Optional[str] = None,
        image_mime: str = "image/jpeg",
    ) -> Dict[str, Any]:
        target_model = model or self.default_model
        if image_base64 and image_base64.strip():
            input_field: Any = [
                {"type": "text", "text": user_prompt},
                {"type": "image", "data": image_base64.strip(), "mime_type": image_mime or "image/jpeg"},
            ]
        else:
            input_field = user_prompt
        return {
            "model": target_model,
            "system_instruction": system_prompt,
            "input": input_field,
        }

    async def generate(
        self,
        system_prompt: str,
        user_prompt: str,
        model: Optional[str] = None,
        image_base64: Optional[str] = None,
        image_mime: str = "image/jpeg",
    ) -> str:
        api_key = self._api_key()
        if not api_key:
            raise RuntimeError("GEMINI_API_KEY tanimli degil")

        url = "https://generativelanguage.googleapis.com/v1beta/interactions"
        headers = {
            "Content-Type": "application/json",
            "x-goog-api-key": api_key,
        }
        payload = self.build_payload(system_prompt, user_prompt, model, image_base64, image_mime)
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
