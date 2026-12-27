"""End-to-end ASGI lock broadcast tests without running Unreal."""
import importlib
import os
import tempfile
import unittest

os.environ["ENVY_ENABLE_JANITOR"] = "0"
os.environ.setdefault("DJANGO_SETTINGS_MODULE", "envyserver.settings")

from channels.testing import WebsocketCommunicator
from envyserver.asgi import application
import authority


class WebSocketLeaseTests(unittest.IsolatedAsyncioTestCase):
    def setUp(self):
        self.data = tempfile.TemporaryDirectory()
        os.environ["ENVY_DATA_DIR"] = self.data.name
        self.store = importlib.reload(authority)

    def tearDown(self):
        self.data.cleanup()

    def session(self):
        data = b"SENV" + b"0" * 72
        upload = self.store.begin_upload()
        self.store.upload_chunk(upload["upload_id"], upload["upload_token"], 0, data)
        return self.store.finish_upload(upload["upload_id"], upload["upload_token"],
                                        self.store.digest(data), "Alice")

    async def login(self, session_id, token):
        conn = WebsocketCommunicator(application, "/ws/sessions/" + session_id + "/")
        self.assertTrue((await conn.connect())[0])
        await conn.send_json_to({"type": "auth", "token": token})
        initial = await conn.receive_json_from(timeout=3)
        self.assertEqual(initial["type"], "snapshot")
        # Broadcast of the new player's own arrival.
        self.assertEqual((await conn.receive_json_from(timeout=3))["type"], "player_joined")
        return conn, initial

    async def test_named_claim_denial_broadcast_and_atomic_unlock(self):
        host = self.session()
        sid = host["session_id"]
        alice, _ = await self.login(sid, host["token"])
        try:
            guest = self.store.join(sid, host["invite_code"], name="Bob")
            bob, _ = await self.login(sid, guest["token"])
            try:
                self.assertEqual((await alice.receive_json_from(timeout=3))["type"], "player_joined")
                await alice.send_json_to({"type": "claim", "resource": "bench:main",
                                          "request_id": "req-0000001"})
                reply = await alice.receive_json_from(timeout=3)
                self.assertTrue(reply["granted"])
                self.assertEqual(reply["owner_name"], "Alice")
                broadcast = await bob.receive_json_from(timeout=3)
                self.assertEqual(broadcast["type"], "lease_update")
                self.assertEqual(broadcast["owner_name"], "Alice")
                self.assertEqual((await alice.receive_json_from(timeout=3))["type"], "lease_update")
                await bob.send_json_to({"type": "claim", "resource": "bench:main",
                                        "request_id": "req-0000002"})
                denied = await bob.receive_json_from(timeout=3)
                self.assertFalse(denied["granted"])
                self.assertEqual(denied["owner_name"], "Alice")
                late = self.store.join(sid, host["invite_code"], name="Charlie")
                charlie, snap = await self.login(sid, late["token"])
                try:
                    self.assertEqual(snap["locks"]["bench:main"]["owner_name"], "Alice")
                finally:
                    await charlie.disconnect()
                await alice.send_json_to({"type": "commit_release",
                    "resource": "bench:main", "expected_revision": 0,
                    "state": {"gpu": "built"}})
                # Alice and Bob each receive the commit before the unlock.
                # Drain Charlie's departure on Alice and Bob first.
                for peer in (alice, bob):
                    self.assertEqual((await peer.receive_json_from(timeout=3))["type"], "player_joined")
                    self.assertEqual((await peer.receive_json_from(timeout=3))["type"], "player_left")
                    self.assertEqual((await peer.receive_json_from(timeout=3))["type"], "object_state")
                    self.assertEqual((await peer.receive_json_from(timeout=3))["type"], "lease_update")
                await bob.send_json_to({"type": "claim", "resource": "bench:main",
                                        "request_id": "req-0000003"})
                self.assertTrue((await bob.receive_json_from(timeout=3))["granted"])
            finally:
                await bob.disconnect()
        finally:
            await alice.disconnect()

    async def test_disconnect_releases_lock_for_other_player(self):
        host = self.session()
        sid = host["session_id"]
        alice, _ = await self.login(sid, host["token"])
        guest = self.store.join(sid, host["invite_code"], name="Bob")
        bob, _ = await self.login(sid, guest["token"])
        try:
            await alice.receive_json_from(timeout=3)  # guest joined
            await alice.send_json_to({"type": "claim", "resource": "computer:office",
                                      "request_id": "req-0000001"})
            self.assertTrue((await alice.receive_json_from(timeout=3))["granted"])
            await alice.receive_json_from(timeout=3)  # lease_update
            await bob.receive_json_from(timeout=3)  # lease_update
            await alice.disconnect()
            self.assertEqual((await bob.receive_json_from(timeout=3))["type"], "lease_update")
            self.assertEqual((await bob.receive_json_from(timeout=3))["type"], "player_left")
            await bob.send_json_to({"type": "claim", "resource": "computer:office",
                                    "request_id": "req-0000002"})
            self.assertTrue((await bob.receive_json_from(timeout=3))["granted"])
        finally:
            await bob.disconnect()


if __name__ == "__main__":
    unittest.main()
