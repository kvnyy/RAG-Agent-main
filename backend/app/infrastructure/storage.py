from __future__ import annotations

import os
from pathlib import Path

from ..domain.errors import DependencyUnavailableError


class LocalObjectStorage:
    def __init__(self, root: str):
        self.root = Path(root)
        self.root.mkdir(parents=True, exist_ok=True)

    def _path(self, key: str) -> Path:
        normalized = key.replace("\\", "/").lstrip("/")
        if ".." in Path(normalized).parts:
            raise ValueError("非法对象键")
        target = self.root / normalized
        if self.root.resolve() not in target.resolve().parents and target.resolve() != self.root.resolve():
            raise ValueError("对象键越界")
        return target

    def put(self, key: str, data: bytes, content_type: str = "application/octet-stream") -> None:
        del content_type
        target = self._path(key)
        target.parent.mkdir(parents=True, exist_ok=True)
        temporary = target.with_suffix(target.suffix + ".tmp")
        temporary.write_bytes(data)
        os.replace(temporary, target)

    def get(self, key: str) -> bytes:
        return self._path(key).read_bytes()

    def delete(self, key: str) -> None:
        target = self._path(key)
        if target.exists():
            target.unlink()

    def ping(self) -> bool:
        return self.root.exists() and os.access(self.root, os.W_OK)


class MinioObjectStorage:
    def __init__(
        self,
        endpoint: str,
        access_key: str,
        secret_key: str,
        bucket: str,
        secure: bool = False,
    ):
        self.endpoint = endpoint
        self.access_key = access_key
        self.secret_key = secret_key
        self.bucket = bucket
        self.secure = secure

    def _client(self):
        try:
            from minio import Minio
        except ImportError as exc:
            raise DependencyUnavailableError("MinIO 客户端未安装") from exc
        return Minio(
            self.endpoint,
            access_key=self.access_key,
            secret_key=self.secret_key,
            secure=self.secure,
        )

    def put(self, key: str, data: bytes, content_type: str = "application/octet-stream") -> None:
        import io

        client = self._client()
        if not client.bucket_exists(self.bucket):
            client.make_bucket(self.bucket)
        client.put_object(
            self.bucket,
            key,
            io.BytesIO(data),
            length=len(data),
            content_type=content_type,
        )

    def get(self, key: str) -> bytes:
        client = self._client()
        response = client.get_object(self.bucket, key)
        try:
            return response.read()
        finally:
            response.close()
            response.release_conn()

    def delete(self, key: str) -> None:
        self._client().remove_object(self.bucket, key)

    def ping(self) -> bool:
        try:
            return self._client().bucket_exists(self.bucket)
        except Exception:
            return False

class ObjectStoreAdapter:
    def __init__(self, storage):
        self.storage = storage

    def put(self, key, data, content_type="application/octet-stream"):
        self.storage.put(key, data, content_type)

    def get(self, key):
        return self.storage.get(key)

    def delete(self, key):
        self.storage.delete(key)

    def ping(self):
        return bool(self.storage.ping())
