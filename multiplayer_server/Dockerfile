FROM python:3.12-slim
ENV PYTHONDONTWRITEBYTECODE=1 PYTHONUNBUFFERED=1 ENVY_DATA_DIR=/app/data
WORKDIR /app
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt && groupadd -r envy && useradd -r -g envy -u 10001 envy && mkdir -p /app/data && chown -R envy:envy /app
COPY --chown=envy:envy . .
USER envy
EXPOSE 8765
CMD ["daphne", "-b", "0.0.0.0", "-p", "8765", "envyserver.asgi:application"]
