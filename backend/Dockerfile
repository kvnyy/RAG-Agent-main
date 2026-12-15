FROM node:22.22.0-bookworm-slim AS documentation-runtime
RUN npm install --prefix /opt/openwiki --omit=dev openwiki@0.9.0

FROM python:3.11-slim

ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1 \
    PIP_NO_CACHE_DIR=1 \
    PYTHONPATH=/app \
    OPENWIKI_PACKAGE_DIR=/opt/openwiki/node_modules/openwiki

WORKDIR /app
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential libgl1 libglib2.0-0 curl git \
    && rm -rf /var/lib/apt/lists/*

COPY backend/requirements.txt /tmp/requirements.txt
RUN pip install -r /tmp/requirements.txt

COPY backend /app/backend
COPY --from=documentation-runtime /usr/local/bin/node /usr/local/bin/node
COPY --from=documentation-runtime /opt/openwiki /opt/openwiki

EXPOSE 8000
CMD ["sh", "-c", "alembic -c backend/alembic.ini upgrade head && uvicorn backend.app.main:app --host 0.0.0.0 --port 8000"]
