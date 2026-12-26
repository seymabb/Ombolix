import os
from typing import Optional
import httpx
from .base import BaseLLMProvider


class AnthropicProvider(BaseLLMProvider):
    provider_id = "claude"
    display_name = "Claude (Anthropic)"
    env_var = "ANTHROPIC_API_KEY"
    default_model = "claude-sonnet-4-20250514"

    def _api_key(self) -> str:
        return os.getenv(self.env_var, "").strip()

    def is_configured(self) -> bool:
        return bool(self._api_key())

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
            raise RuntimeError("ANTHROPIC_API_KEY tanimli degil")

        url = "https://api.anthropic.com/v1/messages"
        headers = {
            "x-api-key": api_key,
            "anthropic-version": "2023-06-01",
            "content-type": "application/json",
        }
        payload = {
            "model": model or self.default_model,
            "max_tokens": 2048,
            "system": system_prompt,
            "messages": [{"role": "user", "content": user_prompt}],
        }
        async with httpx.AsyncClient(timeout=60.0) as client:
            r = await client.post(url, headers=headers, json=payload)
            r.raise_for_status()
            data = r.json()
            return data["content"][0]["text"]


class DeepSeekProvider(BaseLLMProvider):
    provider_id = "deepseek"
    display_name = "DeepSeek"
    env_var = "DEEPSEEK_API_KEY"
    default_model = "deepseek-chat"

    def _api_key(self) -> str:
        return os.getenv(self.env_var, "").strip()

    def is_configured(self) -> bool:
        return bool(self._api_key())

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
            raise RuntimeError("DEEPSEEK_API_KEY tanimli degil")

        url = "https://api.deepseek.com/v1/chat/completions"
        headers = {
            "Authorization": f"Bearer {api_key}",
            "Content-Type": "application/json",
        }
        payload = {
            "model": model or self.default_model,
            "messages": [
                {"role": "system", "content": system_prompt},
                {"role": "user", "content": user_prompt},
            ],
        }
        async with httpx.AsyncClient(timeout=60.0) as client:
            r = await client.post(url, headers=headers, json=payload)
            r.raise_for_status()
            data = r.json()
            return data["choices"][0]["message"]["content"]


class OpenAIProvider(BaseLLMProvider):
    provider_id = "openai"
    display_name = "OpenAI"
    env_var = "OPENAI_API_KEY"
    default_model = "gpt-4.1-mini"

    def _api_key(self) -> str:
        return os.getenv(self.env_var, "").strip()

    def is_configured(self) -> bool:
        return bool(self._api_key())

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
            raise RuntimeError("OPENAI_API_KEY tanimli degil")

        url = "https://api.openai.com/v1/chat/completions"
        headers = {
            "Authorization": f"Bearer {api_key}",
            "Content-Type": "application/json",
        }
        payload = {
            "model": model or self.default_model,
            "messages": [
                {"role": "system", "content": system_prompt},
                {"role": "user", "content": user_prompt},
            ],
        }
        async with httpx.AsyncClient(timeout=60.0) as client:
            r = await client.post(url, headers=headers, json=payload)
            r.raise_for_status()
            data = r.json()
            return data["choices"][0]["message"]["content"]


class OllamaProvider(BaseLLMProvider):
    provider_id = "ollama"
    display_name = "Ollama (Local)"
    env_var = "OLLAMA_BASE_URL"
    default_model = "qwen2.5-coder:7b"

    def _base_url(self) -> str:
        return os.getenv(self.env_var, "").strip().rstrip("/")

    def is_configured(self) -> bool:
        return bool(self._base_url())

    async def generate(
        self,
        system_prompt: str,
        user_prompt: str,
        model: Optional[str] = None,
        image_base64: Optional[str] = None,
        image_mime: str = "image/jpeg",
    ) -> str:
        base_url = self._base_url()
        if not base_url:
            raise RuntimeError("OLLAMA_BASE_URL tanimli degil")

        target_model = model or os.getenv("OLLAMA_MODEL", self.default_model).strip() or self.default_model
        url = f"{base_url}/api/chat"
        payload = {
            "model": target_model,
            "stream": False,
            "messages": [
                {"role": "system", "content": system_prompt},
                {"role": "user", "content": user_prompt},
            ],
        }
        async with httpx.AsyncClient(timeout=60.0) as client:
            r = await client.post(url, json=payload)
            r.raise_for_status()
            data = r.json()
            return data["message"]["content"]
