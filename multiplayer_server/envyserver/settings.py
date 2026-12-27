"""Minimal dedicated ASGI game service; deploy behind an HTTPS reverse proxy."""
import os
import secrets
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent.parent
SECRET_KEY = os.environ.get("DJANGO_SECRET_KEY", secrets.token_urlsafe(48))
DEBUG = False
ALLOWED_HOSTS = [host.strip() for host in os.environ.get("ENVY_ALLOWED_HOSTS", "127.0.0.1,localhost").split(",") if host.strip()]
INSTALLED_APPS = ["channels"]
MIDDLEWARE = []
ROOT_URLCONF = "envyserver.urls"
ASGI_APPLICATION = "envyserver.asgi.application"
CHANNEL_LAYERS = {"default": {"BACKEND": "channels.layers.InMemoryChannelLayer"}}
DEFAULT_AUTO_FIELD = "django.db.models.BigAutoField"
USE_TZ = True
