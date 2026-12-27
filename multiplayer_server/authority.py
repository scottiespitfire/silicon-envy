"""Single-process session authority for the optional OCI multiplayer service.

Run exactly one ASGI worker until a shared transaction/store backend is introduced.
The server arbitrates resource ownership; Unreal remains responsible for validating
gameplay semantics and producing the game's canonical save-file format.
"""
from __future__ import annotations

import hashlib
import hmac
import json
import math
import os
from pathlib import Path
import re
import secrets
import shutil
import threading
import time
import uuid

ROOT = Path(os.environ.get("ENVY_DATA_DIR", Path(__file__).resolve().parent / "data"))
MAX_SAVE = 2 * 1024 * 1024
MAX_CHUNK = 256 * 1024
LEASE_SECONDS = 10.0
MAX_PLAYERS = 4
RESOURCE = re.compile(r"^[a-z][a-z0-9:_/-]{1,95}$")
CODE_CONSONANTS = "bcdfghjklmnprstvwxz"
CODE_VOWELS = "aeiou"
GUARD = threading.RLock()
SESSIONS = {}
UPLOADS = {}
ATTEMPTS = {}


class SessionError(Exception):
    def __init__(self, message, status=400):
        super().__init__(message)
        self.status = status


def digest(data):
    return hashlib.sha256(data).hexdigest()


def token_digest(token):
    return digest(token.encode("utf-8"))


def require(condition, message, status=400):
    if not condition:
        raise SessionError(message, status)


def atomic(path, data):
    path = Path(path)
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    temporary = path.with_name(path.name + "." + secrets.token_hex(5) + ".tmp")
    try:
        with open(temporary, "xb") as out:
            os.chmod(temporary, 0o600)
            out.write(data)
            out.flush()
            os.fsync(out.fileno())
        os.replace(temporary, path)
    finally:
        temporary.unlink(missing_ok=True)


def session_path(sid):
    require(bool(re.fullmatch(r"[0-9a-f-]{36}", sid)), "Invalid session ID")
    return ROOT / "sessions" / sid


def code_new():
    # Generated CVCVC identifiers (pronounceable, not guaranteed dictionary words).
    for _ in range(1000):
        candidate = "".join(secrets.choice(CODE_CONSONANTS if i % 2 == 0 else CODE_VOWELS) for i in range(5)).upper()
        if not any(x["code"] == candidate for x in SESSIONS.values()):
            return candidate
    raise SessionError("No invitation code available", 503)


def save_valid(data, claimed):
    require(32 <= len(data) <= MAX_SAVE, "Invalid save size")
    # Existing Unreal CompanySave.cpp uses little-endian SENV magic.
    require(data[:4] == b"SENV", "Not a Silicon Envy company save")
    actual = digest(data)
    require(hmac.compare_digest(actual, claimed.lower()), "Save checksum mismatch")
    return actual


def persist(session):
    sid = session["id"]
    persistent = {k: v for k, v in session.items()
                  if k not in ("locks", "poses", "recent_requests")}
    atomic(session_path(sid) / "meta.json", json.dumps(persistent, separators=(",", ":"), sort_keys=True).encode())


def load():
    with GUARD:
        ROOT.mkdir(parents=True, exist_ok=True)
        (ROOT / "sessions").mkdir(exist_ok=True)
        (ROOT / "uploads").mkdir(exist_ok=True)
        (ROOT / "failed").mkdir(exist_ok=True)
        for meta in (ROOT / "sessions").glob("*/meta.json"):
            try:
                doc = json.loads(meta.read_text())
                if (doc["id"] == meta.parent.name and
                        (meta.parent / "save.bin").exists() and
                        digest((meta.parent / "save.bin").read_bytes()) == doc["save_sha"]):
                    doc["locks"] = {}
                    doc["poses"] = {}
                    doc["recent_requests"] = {}
                    for player in doc["players"].values():
                        player["online"] = False
                        player.pop("connection_id", None)
                    SESSIONS[doc["id"]] = doc
            except (OSError, ValueError, KeyError):
                continue
        prune_failed()


def prune_failed():
    folder = ROOT / "failed"
    folder.mkdir(parents=True, exist_ok=True)
    files = sorted(folder.glob("*.bin"), key=lambda p: p.stat().st_mtime, reverse=True)
    for stale in files[3:]:
        stale.unlink(missing_ok=True)


def begin_upload():
    with GUARD:
        upload_id = str(uuid.uuid4())
        token = secrets.token_urlsafe(32)
        UPLOADS[upload_id] = {"token_hash": token_digest(token), "size": 0, "started": time.monotonic()}
        return {"upload_id": upload_id, "upload_token": token, "chunk_size": MAX_CHUNK}


def get_upload(uid, token):
    with GUARD:
        record = UPLOADS.get(uid)
        require(record is not None, "Upload no longer exists", 404)
        require(hmac.compare_digest(record["token_hash"], token_digest(token)), "Unauthorized", 403)
        return record


def upload_chunk(uid, token, offset, content):
    with GUARD:
        record = get_upload(uid, token)
        require(len(content) > 0 and len(content) <= MAX_CHUNK, "Invalid chunk size")
        require(offset == record["size"], "Unexpected upload offset", 409)
        require(record["size"] + len(content) <= MAX_SAVE, "Save exceeds maximum size", 413)
        path = ROOT / "uploads" / (uid + ".part")
        with open(path, "ab") as out:
            out.write(content)
            out.flush()
            os.fsync(out.fileno())
        record["size"] += len(content)
        return {"received": record["size"]}


def cancel_upload(uid, token):
    with GUARD:
        get_upload(uid, token)
        UPLOADS.pop(uid)
        (ROOT / "uploads" / (uid + ".part")).unlink(missing_ok=True)
        return {"cancelled": True}


def display_name(value, fallback):
    name = str(value or '').strip()
    if not name: return fallback
    require(re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9 _-]{0,23}', name) is not None, 'Invalid player name')
    return name


def player_name(session, pid):
    return session['players'].get(pid, {}).get('name', 'Player') if pid else None


def finish_upload(uid, token, expected_sha, name='Host'):
    with GUARD:
        get_upload(uid, token)
        source = ROOT / "uploads" / (uid + ".part")
        require(source.is_file(), "No save was uploaded")
        data = source.read_bytes()
        sha = save_valid(data, expected_sha)
        sid = str(uuid.uuid4())
        host_token = secrets.token_urlsafe(32)
        host_id = str(uuid.uuid4())
        session = {
            "id": sid, "code": code_new(), "status": "running",
            "created": time.time(), "updated": time.time(),
            "host": host_id, "revision": 0, "save_sha": sha,
            "players": {host_id: {"token_hash": token_digest(host_token), "host": True, "online": False, "name": display_name(name, "Host")}},
            "objects": {}, "exit_ticket": "", "exit_started": 0,
            "locks": {}, "poses": {}, "recent_requests": {},
        }
        atomic(session_path(sid) / "save.bin", data)
        try:
            persist(session)
        except Exception:
            shutil.rmtree(session_path(sid), ignore_errors=True)
            raise
        SESSIONS[sid] = session
        UPLOADS.pop(uid)
        source.unlink(missing_ok=True)
        return {"session_id": sid, "player_id": host_id, "token": host_token,
                "invite_code": session["code"], "save_sha256": sha,
                "revision": 0, "max_players": MAX_PLAYERS}


def session_get(sid):
    session = SESSIONS.get(sid)
    require(session is not None, "Session not found", 404)
    return session


def authenticate(sid, token):
    with GUARD:
        session = session_get(sid)
        hashed = token_digest(token)
        for pid, player in session["players"].items():
            if hmac.compare_digest(player["token_hash"], hashed):
                return session, pid
        raise SessionError("Unauthorized", 403)


def host_only(sid, token):
    session, pid = authenticate(sid, token)
    require(pid == session["host"], "Host permissions required", 403)
    return session, pid


def join(sid, code, ip="unknown", name=""):
    with GUARD:
        session = session_get(sid)
        now = time.monotonic()
        key = str(ip)[:128]
        history = [t for t in ATTEMPTS.get(key, []) if now - t < 60]
        require(len(history) < 8, "Too many join attempts; retry later", 429)
        history.append(now)
        ATTEMPTS[key] = history
        require(session["status"] == "running", "Session closed", 409)
        require(hmac.compare_digest(session["code"], str(code).upper()), "Invalid invite code", 403)
        require(len(session["players"]) < MAX_PLAYERS, "Session is full", 409)
        pid = str(uuid.uuid4())
        token = secrets.token_urlsafe(32)
        session["players"][pid] = {"token_hash": token_digest(token), "host": False, "online": False, "name": display_name(name, "Guest " + str(len(session["players"])))}
        session["updated"] = time.time()
        persist(session)
        return {"session_id": sid, "player_id": pid, "token": token,
                "invite_code": session["code"], "revision": session["revision"],
                "save_sha256": session["save_sha"]}


def join_by_code(code, ip="unknown", name=""):
    with GUARD:
        matches = [s["id"] for s in SESSIONS.values()
                   if s["status"] == "running" and
                   hmac.compare_digest(s["code"], str(code).upper())]
        # Avoid disclosing whether a particular code exists.
        require(bool(matches), "Invalid invite code", 403)
        return join(matches[0], code, ip, name)


def snapshot(sid, token):
    with GUARD:
        session, pid = authenticate(sid, token)
        expire_leases(session)
        return {"session_id": sid, "player_id": pid, "host_id": session["host"],
                "invite_code": session["code"], "status": session["status"],
                "revision": session["revision"], "objects": session["objects"],
                "locks": session["locks"], "poses": session["poses"],
                "players": {key: {"name": p.get("name", "Player"), "online": p["online"], "host": p["host"]} for key, p in session["players"].items()},
                "save_sha256": session["save_sha"]}


def expire_leases(session):
    expired = []
    now = time.monotonic()
    for rid, lock in list(session["locks"].items()):
        if lock["until"] <= now:
            session["locks"].pop(rid, None)
            expired.append(rid)
    return expired


def expire_session_locks(sid):
    with GUARD:
        return expire_leases(session_get(sid))


def rename(sid, token, name):
    with GUARD:
        session, pid = authenticate(sid, token)
        clean = display_name(name, player_name(session, pid))
        session["players"][pid]["name"] = clean
        for lock in session["locks"].values():
            if lock["owner"] == pid: lock["owner_name"] = clean
        persist(session)
        return {"type": "player_name", "player_id": pid, "name": clean}


def grant(sid, token, rid, request_id):
    with GUARD:
        session, pid = authenticate(sid, token)
        require(session["status"] == "running", "Session not running", 409)
        require(RESOURCE.fullmatch(rid) is not None, "Invalid resource identifier")
        require(bool(re.fullmatch(r"[a-zA-Z0-9-]{8,80}", request_id)), "Invalid request identifier")
        expire_leases(session)
        key = pid + ":" + request_id
        cached = session["recent_requests"].get(key)
        if cached is not None:
            # A replay after release must never resurrect an old permission.
            previous = session["locks"].get(rid)
            if cached["granted"] and (previous is None or previous["owner"] != pid):
                return {**cached, "granted": False, "used_by": previous["owner"] if previous else None,
                        "owner_name": previous["owner_name"] if previous else None,
                        "lease_seconds": 0, "expired": True}
            return cached
        lock = session["locks"].get(rid)
        allowed = lock is None or lock["owner"] == pid
        if allowed:
            session["locks"][rid] = {"owner": pid, "owner_name": player_name(session, pid), "until": time.monotonic() + LEASE_SECONDS}
        result = {"type": "claim_result", "resource": rid, "request_id": request_id,
                  "granted": allowed, "used_by": pid if allowed else lock["owner"],
                  "owner_name": player_name(session, pid) if allowed else lock["owner_name"],
                  "lease_seconds": LEASE_SECONDS if allowed else 0}
        session["recent_requests"][key] = result
        if len(session["recent_requests"]) > 1000:
            session["recent_requests"].pop(next(iter(session["recent_requests"])))
        return result


def renew(sid, token, rid):
    with GUARD:
        session, pid = authenticate(sid, token)
        expire_leases(session)
        lock = session["locks"].get(rid)
        require(lock is not None and lock["owner"] == pid, "Lease not held", 409)
        lock["until"] = time.monotonic() + LEASE_SECONDS
        return {"type": "lease_renewed", "resource": rid, "lease_seconds": LEASE_SECONDS}


def update_object(sid, token, rid, expected_revision, value, release_after=False):
    # A commit+release is atomic: nobody can claim before the state is stored.
    with GUARD:
        session, pid = authenticate(sid, token)
        require(session['status'] == 'running', 'Session not running', 409)
        expire_leases(session)
        lock = session['locks'].get(rid)
        require(lock is not None and lock['owner'] == pid, 'Lease not held', 409)
        require(isinstance(value, dict) and len(json.dumps(value)) <= 1024 * 1024, 'Invalid object state')
        old = session['objects'].get(rid, {'revision': 0, 'state': {}})
        require(old['revision'] == expected_revision, 'Stale object revision', 409)
        record = {'revision': old['revision'] + 1, 'state': value}
        session['revision'] += 1
        record['session_revision'] = session['revision']
        session['objects'][rid] = record
        session['updated'] = time.time()
        persist(session)
        if release_after:
            session['locks'].pop(rid)
        return {'type': 'object_state', 'resource': rid, 'owner': pid,
                'revision': record['revision'], 'session_revision': session['revision'],
                'state': value, 'released': bool(release_after)}


def release(sid, token, rid):
    with GUARD:
        session, pid = authenticate(sid, token)
        lock = session["locks"].get(rid)
        require(lock is not None and lock["owner"] == pid, "Lease not held", 409)
        session["locks"].pop(rid)
        return {"type": "released", "resource": rid, "player_id": pid}


def disconnect(sid, token, connection_id=None):
    with GUARD:
        session, pid = authenticate(sid, token)
        player = session['players'][pid]
        if connection_id is not None and player.get('connection_id') != connection_id:
            return None, []  # superseded WebSocket; preserve newer session leases
        player['online'] = False
        player.pop('connection_id', None)
        released = []
        for rid, lock in list(session['locks'].items()):
            if lock['owner'] == pid:
                session['locks'].pop(rid)
                released.append(rid)
        session['poses'].pop(pid, None)
        return pid, released


def online(sid, token, connection_id=None):
    with GUARD:
        session, pid = authenticate(sid, token)
        session['players'][pid]['online'] = True
        if connection_id is not None:
            session['players'][pid]['connection_id'] = connection_id
        return pid


def verify_connection(sid, token, connection_id):
    with GUARD:
        session, pid = authenticate(sid, token)
        require(session['players'][pid].get('connection_id') == connection_id,
                'Stale WebSocket connection', 409)
        return pid


def move(sid, token, sequence, pose):
    with GUARD:
        session, pid = authenticate(sid, token)
        require(session["status"] == "running", "Session closing", 409)
        require(isinstance(sequence, int) and sequence >= 0, "Invalid movement sequence")
        require(isinstance(pose, dict), "Invalid pose")
        keys = ("x", "y", "z", "yaw", "pitch")
        require(all(k in pose and isinstance(pose[k], (int, float)) and
                    not isinstance(pose[k], bool) and math.isfinite(pose[k]) and
                    abs(pose[k]) < 1000000 for k in keys), "Invalid position")
        now = time.monotonic()
        previous = session["poses"].get(pid)
        if previous:
            require(sequence > previous["seq"], "Out-of-order movement", 409)
            dt = max(0.0, min(1.0, now - previous["time"]))
            distance = math.dist([pose[k] for k in ("x", "y", "z")],
                                 [previous[k] for k in ("x", "y", "z")])
            require(distance <= 350 * dt + 65, "Movement exceeds speed limit", 409)
        session["poses"][pid] = {**{k: float(pose[k]) for k in keys},
                                  "seq": sequence, "time": now}
        return {"type": "player_pose", "player_id": pid, "seq": sequence,
                "pose": {k: float(pose[k]) for k in keys}}


def checkpoint(sid, token, data, expected_sha, revision):
    with GUARD:
        session, _ = host_only(sid, token)
        require(session["status"] == "running", "Session closing", 409)
        require(isinstance(revision, int) and revision >= session["revision"], "Stale save revision", 409)
        sha = save_valid(data, expected_sha)
        atomic(session_path(sid) / "save.bin", data)
        session["save_sha"] = sha
        session["revision"] = revision
        session["updated"] = time.time()
        persist(session)
        return {"saved": True, "sha256": sha, "revision": revision}


def prepare_exit(sid, token):
    with GUARD:
        session, _ = host_only(sid, token)
        require(session["status"] in ("running", "closing"), "Invalid session status", 409)
        if session["status"] == "running":
            session["status"] = "closing"
            session["exit_ticket"] = secrets.token_urlsafe(24)
            session["exit_started"] = time.time()
            persist(session)
        return {"ticket": session["exit_ticket"], "sha256": session["save_sha"],
                "size": (session_path(sid) / "save.bin").stat().st_size}


def download_exit(sid, token, ticket):
    with GUARD:
        session, _ = host_only(sid, token)
        require(session["status"] == "closing" and
                hmac.compare_digest(session["exit_ticket"], ticket), "Invalid exit ticket", 403)
        data = (session_path(sid) / "save.bin").read_bytes()
        require(digest(data) == session["save_sha"], "Server save corrupted", 500)
        return data


def acknowledge_exit(sid, token, ticket, checksum, persisted):
    with GUARD:
        session, _ = host_only(sid, token)
        require(session["status"] == "closing", "Session is not closing", 409)
        require(hmac.compare_digest(session["exit_ticket"], ticket), "Invalid exit ticket", 403)
        require(persisted is True and hmac.compare_digest(session["save_sha"], str(checksum).lower()),
                "Client save verification failed", 409)
        SESSIONS.pop(sid)
        shutil.rmtree(session_path(sid))
        return {"saved": True, "closed": True}


def cancel_exit(sid, token):
    with GUARD:
        session, _ = host_only(sid, token)
        require(session["status"] == "closing", "Session is not closing", 409)
        session["status"] = "running"
        session["exit_ticket"] = ""
        session["exit_started"] = 0
        persist(session)
        return {"cancelled": True}


def archive_unconfirmed(sid):
    """Explicit administrative expiration: preserve only three unacknowledged saves."""
    with GUARD:
        session = session_get(sid)
        data = (session_path(sid) / "save.bin").read_bytes()
        require(digest(data) == session["save_sha"], "Corrupted save", 500)
        atomic(ROOT / "failed" / (sid + ".bin"), data)
        prune_failed()
        SESSIONS.pop(sid)
        shutil.rmtree(session_path(sid))
        return {"archived": True}


def sweep():
    """Expire abandoned partial uploads and close saves that were never acknowledged."""
    with GUARD:
        now = time.time()
        for sid, session in list(SESSIONS.items()):
            if (session["status"] == "closing" and session["exit_started"] and
                    now - session["exit_started"] > 30 * 60):
                archive_unconfirmed(sid)
        for uid, record in list(UPLOADS.items()):
            if time.monotonic() - record["started"] > 15 * 60:
                UPLOADS.pop(uid, None)
                (ROOT / "uploads" / (uid + ".part")).unlink(missing_ok=True)
        prune_failed()


def _janitor():
    while True:
        time.sleep(60)
        try:
            sweep()
        except Exception:
            # One failed cleanup pass must never terminate the service janitor.
            import logging
            logging.exception("Silicon Envy session cleanup failed")


load()
if os.environ.get("ENVY_ENABLE_JANITOR", "1") == "1":
    threading.Thread(target=_janitor, name="envy-session-janitor", daemon=True).start()
