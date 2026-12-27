import os
os.environ.setdefault("DJANGO_SETTINGS_MODULE", "envyserver.settings")
from django.core.asgi import get_asgi_application
from channels.routing import ProtocolTypeRouter, URLRouter
from django.urls import re_path
from .consumer import SessionConsumer

application = ProtocolTypeRouter({
    "http": get_asgi_application(),
    "websocket": URLRouter([
        re_path(r"^ws/sessions/(?P<sid>[0-9a-f-]{36})/$", SessionConsumer.as_asgi()),
    ]),
})
