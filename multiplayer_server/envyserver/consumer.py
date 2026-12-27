"""WebSocket transport for authority acknowledgments, state changes and poses.

Protocol:
  client -> {"type":"auth","token":"..."}
  client -> {"type":"claim","resource":"bench:main","request_id":"uuid"}
  server -> {"type":"claim_result","granted":true,...}
  client -> {"type":"object_state","resource":"bench:main","expected_revision":0,"state":{...}}
  client -> {"type":"release","resource":"bench:main"}
  client -> {"type":"renew","resource":"bench:main"} (at least once every 5 s)
  client -> {"type":"pose","sequence":1,"pose":{"x":0,"y":0,"z":0,"yaw":0,"pitch":0}}
Snapshots and lease changes are broadcast to everyone in the room. The client
must not start an interaction until claim_result granted==true.
"""
import asyncio
import time

from channels.generic.websocket import AsyncJsonWebsocketConsumer

import authority as core


class SessionConsumer(AsyncJsonWebsocketConsumer):
    async def connect(self):
        self.sid = self.scope["url_route"]["kwargs"]["sid"]
        self.group = "session_" + self.sid.replace("-", "")
        self.token = ""
        self.player_id = ""
        self.last_pose_sent = 0.0
        self.lease_task = None
        self.authorize_deadline = asyncio.get_running_loop().call_later(
            10.0, lambda: asyncio.create_task(self.close(code=4401)) if not self.player_id else None)
        await self.accept()

    async def expire_loop(self):
        while True:
            await asyncio.sleep(1.0)
            try:
                for rid in core.expire_session_locks(self.sid):
                    await self.broadcast({"type": "lease_update", "resource": rid,
                                          "used_by": None, "owner_name": None})
            except core.SessionError:
                break

    async def disconnect(self, code):
        self.authorize_deadline.cancel()
        if self.lease_task is not None:
            self.lease_task.cancel()
        if self.player_id:
            try:
                pid, released = core.disconnect(self.sid, self.token, self.channel_name)
                if pid:
                    for rid in released:
                        await self.broadcast({"type": "lease_update", "resource": rid,
                                              "used_by": None, "owner_name": None})
                    await self.broadcast({"type": "player_left", "player_id": pid})
            except core.SessionError:
                pass
            await self.channel_layer.group_discard(self.group, self.channel_name)

    async def receive_json(self, content, **kwargs):
        try:
            core.require(isinstance(content, dict), "Message must be an object")
            kind = content.get("type")
            if not self.player_id:
                core.require(kind == "auth", "Authenticate first", 401)
                self.token = str(content.get("token", ""))
                self.player_id = core.online(self.sid, self.token, self.channel_name)
                await self.channel_layer.group_add(self.group, self.channel_name)
                self.lease_task = asyncio.create_task(self.expire_loop())
                await self.send_json({"type": "snapshot", **core.snapshot(self.sid, self.token)})
                await self.channel_layer.group_send(self.group, {
                    "type": "room_message",
                    "payload": {"type": "player_joined", "player_id": self.player_id},
                })
                return

            core.verify_connection(self.sid, self.token, self.channel_name)
            if kind == "set_name":
                event = core.rename(self.sid, self.token, str(content.get("name", "")))
                await self.broadcast(event)
                for rid, lock in core.snapshot(self.sid, self.token)["locks"].items():
                    if lock["owner"] == self.player_id:
                        await self.broadcast({"type": "lease_update", "resource": rid,
                                              "used_by": self.player_id,
                                              "owner_name": lock["owner_name"]})
                return

            if kind == "ping":
                await self.send_json({"type": "pong"})
                return

            if kind == "claim":
                rid = str(content.get("resource", ""))
                response = core.grant(self.sid, self.token, rid,
                                      str(content.get("request_id", "")))
                await self.send_json(response)
                if response["granted"]:
                    await self.broadcast({"type": "lease_update",
                                          "resource": rid, "used_by": self.player_id,
                                          "owner_name": response["owner_name"]})
                return

            if kind == "renew":
                response = core.renew(self.sid, self.token, str(content.get("resource", "")))
                await self.send_json(response)
                return

            if kind == "release":
                response = core.release(self.sid, self.token, str(content.get("resource", "")))
                await self.broadcast({"type": "lease_update", "resource": response["resource"],
                                      "used_by": None, "owner_name": None})
                return

            if kind == "object_state" or kind == "commit_release":
                response = core.update_object(self.sid, self.token,
                    str(content.get("resource", "")), content.get("expected_revision", -1),
                    content.get("state"), release_after=kind == "commit_release")
                await self.broadcast(response)
                if response["released"]:
                    await self.broadcast({"type": "lease_update", "resource": response["resource"],
                                          "used_by": None, "owner_name": None})
                return

            if kind == "pose":
                response = core.move(self.sid, self.token,
                    content.get("sequence", -1), content.get("pose"))
                # 12.5 outgoing position snapshots per second, per player.
                now = time.monotonic()
                if now - self.last_pose_sent >= 0.08:
                    self.last_pose_sent = now
                    await self.broadcast(response)
                return

            if kind == "refresh":
                await self.send_json({"type": "snapshot", **core.snapshot(self.sid, self.token)})
                return

            raise core.SessionError("Unknown message type")
        except core.SessionError as error:
            await self.send_json({"type": "error", "message": str(error), "status": error.status,
                                  "request_id": content.get("request_id", "") if isinstance(content, dict) else ""})

    async def broadcast(self, payload):
        await self.channel_layer.group_send(self.group, {
            "type": "room_message", "payload": payload,
        })

    async def room_message(self, event):
        await self.send_json(event["payload"])
