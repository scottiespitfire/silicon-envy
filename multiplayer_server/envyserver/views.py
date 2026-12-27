"""HTTP upload, join, save checkpoint and exit handshake endpoints."""
import json
from functools import wraps
from pathlib import Path

from django.http import HttpResponse, JsonResponse
from django.views.decorators.csrf import csrf_exempt

import authority as core


def endpoint(handler):
    @csrf_exempt
    @wraps(handler)
    def wrapped(request, *args, **kwargs):
        try:
            return handler(request, *args, **kwargs)
        except core.SessionError as error:
            return JsonResponse({"error": str(error)}, status=error.status)
        except (ValueError, UnicodeError, json.JSONDecodeError):
            return JsonResponse({"error": "Invalid request"}, status=400)
    return wrapped


def method(request, allowed):
    core.require(request.method in allowed, "Method not allowed", 405)


def body_json(request):
    data = json.loads(request.body or b"{}")
    core.require(isinstance(data, dict), "JSON object expected")
    return data


def token(request):
    header = request.headers.get("Authorization", "")
    core.require(header.startswith("Bearer ") and len(header) > 20, "Bearer token required", 401)
    return header[7:]


def result(data, status=200):
    return JsonResponse(data, status=status, json_dumps_params={"separators": (",", ":")})


def binary(data, checksum):
    response = HttpResponse(data, content_type="application/octet-stream")
    response["X-Save-SHA256"] = checksum
    response["Cache-Control"] = "no-store"
    response["Content-Disposition"] = 'attachment; filename="silicon-envy.save"'
    return response


@endpoint
def health(request):
    method(request, ("GET",))
    return result({"ok": True, "service": "silicon-envy-multiplayer", "protocol": 1})


@endpoint
def begin(request):
    method(request, ("POST",))
    return result(core.begin_upload(), 201)


@endpoint
def chunk(request, upload_id):
    method(request, ("PUT",))
    return result(core.upload_chunk(str(upload_id), token(request),
                                    int(request.headers.get("X-Offset", "-1")), request.body))


@endpoint
def finish(request, upload_id):
    method(request, ("POST",))
    sha = request.headers.get("X-Save-SHA256", "")
    return result(core.finish_upload(str(upload_id), token(request), sha,
                                     request.headers.get("X-Player-Name", "Host")), 201)


@endpoint
def cancel(request, upload_id):
    method(request, ("DELETE",))
    return result(core.cancel_upload(str(upload_id), token(request)))


@endpoint
def join_code(request):
    method(request, ("POST",))
    payload = body_json(request)
    return result(core.join_by_code(payload.get("invite_code", ""),
                                    request.META.get("REMOTE_ADDR", "unknown"),
                                    payload.get("player_name", "")), 201)


@endpoint
def join(request, sid):
    method(request, ("POST",))
    payload = body_json(request)
    return result(core.join(str(sid), payload.get("invite_code", ""),
                            request.META.get("REMOTE_ADDR", "unknown"),
                            payload.get("player_name", "")), 201)


@endpoint
def snapshot(request, sid):
    method(request, ("GET",))
    return result(core.snapshot(str(sid), token(request)))


@endpoint
def initial_save(request, sid):
    method(request, ("GET",))
    session, _ = core.authenticate(str(sid), token(request))
    data = (core.session_path(str(sid)) / "save.bin").read_bytes()
    core.require(core.digest(data) == session["save_sha"], "Server save corrupted", 500)
    return binary(data, session["save_sha"])


@endpoint
def checkpoint(request, sid):
    method(request, ("PUT",))
    return result(core.checkpoint(str(sid), token(request), request.body,
                                  request.headers.get("X-Save-SHA256", ""),
                                  int(request.headers.get("X-Session-Revision", "-1"))))


@endpoint
def prepare_exit(request, sid):
    method(request, ("POST",))
    return result(core.prepare_exit(str(sid), token(request)))


@endpoint
def download_exit(request, sid, ticket):
    method(request, ("GET",))
    data = core.download_exit(str(sid), token(request), ticket)
    return binary(data, core.digest(data))


@endpoint
def ack_exit(request, sid):
    method(request, ("POST",))
    payload = body_json(request)
    return result(core.acknowledge_exit(str(sid), token(request),
                                        str(payload.get("ticket", "")),
                                        str(payload.get("sha256", "")),
                                        payload.get("persisted", False)))


@endpoint
def cancel_exit(request, sid):
    method(request, ("POST",))
    return result(core.cancel_exit(str(sid), token(request)))
