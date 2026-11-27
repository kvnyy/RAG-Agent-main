"""Initial configurable RAG platform schema.

Revision ID: 20261127_0001
Revises:
Create Date: 2026-11-27
"""

from alembic import op

from backend.app.infrastructure.database import Base

revision = "20261127_0001"
down_revision = None
branch_labels = None
depends_on = None


def upgrade() -> None:
    Base.metadata.create_all(bind=op.get_bind())


def downgrade() -> None:
    Base.metadata.drop_all(bind=op.get_bind())
