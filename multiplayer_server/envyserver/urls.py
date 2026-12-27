from django.urls import path
from . import views

urlpatterns = [
    path("health", views.health),
    path("api/uploads/begin", views.begin),
    path("api/join", views.join_code),
    path("api/uploads/<uuid:upload_id>/chunk", views.chunk),
    path("api/uploads/<uuid:upload_id>/finish", views.finish),
    path("api/uploads/<uuid:upload_id>", views.cancel),
    path("api/sessions/<uuid:sid>/join", views.join),
    path("api/sessions/<uuid:sid>/snapshot", views.snapshot),
    path("api/sessions/<uuid:sid>/initial-save", views.initial_save),
    path("api/sessions/<uuid:sid>/checkpoint", views.checkpoint),
    path("api/sessions/<uuid:sid>/exit/prepare", views.prepare_exit),
    path("api/sessions/<uuid:sid>/exit/download/<str:ticket>", views.download_exit),
    path("api/sessions/<uuid:sid>/exit/ack", views.ack_exit),
    path("api/sessions/<uuid:sid>/exit/cancel", views.cancel_exit),
]
