from __future__ import annotations

import base64
import hashlib


class SecretCodec:
    def __init__(self, configured_key: str):
        self._key = configured_key
        self._fernet = None
        if configured_key:
            try:
                from cryptography.fernet import Fernet

                digest = hashlib.sha256(configured_key.encode("utf-8")).digest()
                self._fernet = Fernet(base64.urlsafe_b64encode(digest))
            except ImportError:
                self._fernet = None

    def encrypt(self, value: str) -> str:
        if not value:
            return ""
        if self._fernet is None:
            raise RuntimeError("生产环境必须安装 cryptography 并配置 CONFIG_ENCRYPTION_KEY")
        return self._fernet.encrypt(value.encode("utf-8")).decode("ascii")

    def decrypt(self, value: str) -> str:
        if not value:
            return ""
        if self._fernet is None:
            raise RuntimeError("秘密解密密钥未配置")
        return self._fernet.decrypt(value.encode("ascii")).decode("utf-8")
