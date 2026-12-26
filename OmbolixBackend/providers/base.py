from abc import ABC, abstractmethod
from typing import Optional
from pydantic import BaseModel


class ProviderStatus(BaseModel):
    id: str
    display_name: str
    configured: bool
    default_model: str
    env_var: str


class BaseLLMProvider(ABC):
    provider_id: str = ""
    display_name: str = ""
    env_var: str = ""
    default_model: str = ""

    @abstractmethod
    def is_configured(self) -> bool:
        raise NotImplementedError

    def status(self) -> ProviderStatus:
        return ProviderStatus(
            id=self.provider_id,
            display_name=self.display_name,
            configured=self.is_configured(),
            default_model=self.default_model,
            env_var=self.env_var,
        )

    @abstractmethod
    async def generate(
        self,
        system_prompt: str,
        user_prompt: str,
        model: Optional[str] = None,
        image_base64: Optional[str] = None,
        image_mime: str = "image/jpeg",
    ) -> str:
        raise NotImplementedError
