"""Vertical-domain AdaptiveRAG integration.

The experimental sources remain unchanged.  This package contains the online,
API-backed implementation used by the platform workflow registry.
"""

from .executor import AdaptiveRagExecutor
from .stage import AdaptiveRagStage

__all__ = ["AdaptiveRagExecutor", "AdaptiveRagStage"]
