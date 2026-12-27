import hashlib
import importlib
import os
from pathlib import Path
import tempfile
import threading
import unittest

os.environ["ENVY_ENABLE_JANITOR"] = "0"
import authority


def sample(version=b"first"):
    return b"SENV" + version + b"\0" * 80


class AuthorityTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        os.environ["ENVY_DATA_DIR"] = self.temp.name
        self.store = importlib.reload(authority)

    def tearDown(self):
        self.temp.cleanup()

    def create(self, value=b"first"):
        data = sample(value)
        start = self.store.begin_upload()
        uid, credential = start["upload_id"], start["upload_token"]
        for position in range(0, len(data), 23):
            self.store.upload_chunk(uid, credential, position, data[position:position+23])
        return self.store.finish_upload(uid, credential, self.store.digest(data)), data

    def test_only_one_player_can_enter_same_workbench_concurrently(self):
        host, _ = self.create()
        guests = [self.store.join(host["session_id"], host["invite_code"])
                  for _ in range(3)]
        participants = [host] + guests
        barrier = threading.Barrier(4)
        responses = []

        def attempt(i):
            barrier.wait()
            responses.append(self.store.grant(host["session_id"],
                participants[i]["token"], "bench:main", f"request-{i:08d}"))

        threads = [threading.Thread(target=attempt, args=(i,)) for i in range(4)]
        for thread in threads: thread.start()
        for thread in threads: thread.join(timeout=3)
        self.assertEqual(sum(r["granted"] for r in responses), 1)
        self.assertEqual(len(self.store.SESSIONS[host["session_id"]]["locks"]), 1)

    def test_duplicate_claim_cannot_create_second_entry(self):
        host, _ = self.create()
        sid = host["session_id"]
        a = self.store.grant(sid, host["token"], "computer:one", "req-a1234567")
        b = self.store.grant(sid, host["token"], "computer:one", "req-a1234567")
        self.assertEqual(a, b)
        guest = self.store.join(sid, host["invite_code"])
        blocked = self.store.grant(sid, guest["token"], "computer:one", "req-b1234567")
        self.assertFalse(blocked["granted"])
        self.store.release(sid, host["token"], "computer:one")
        accepted = self.store.grant(sid, guest["token"], "computer:one", "req-c1234567")
        self.assertTrue(accepted["granted"])

    def test_object_state_requires_lease_and_matching_revision(self):
        host, _ = self.create()
        sid = host["session_id"]
        guest = self.store.join(sid, host["invite_code"])
        with self.assertRaises(self.store.SessionError):
            self.store.update_object(sid, guest["token"], "box:one", 0, {"open": 1})
        self.store.grant(sid, guest["token"], "box:one", "claim-1234567")
        updated = self.store.update_object(sid, guest["token"], "box:one", 0, {"open": 1})
        self.assertEqual(updated["revision"], 1)
        with self.assertRaises(self.store.SessionError):
            self.store.update_object(sid, guest["token"], "box:one", 0, {"open": 2})
        self.assertEqual(self.store.snapshot(sid, host["token"])["objects"]["box:one"]["state"]["open"], 1)

    def test_exit_requires_verified_ack_before_deleting(self):
        host, original = self.create()
        sid = host["session_id"]
        ticket = self.store.prepare_exit(sid, host["token"])["ticket"]
        self.assertEqual(self.store.download_exit(sid, host["token"], ticket), original)
        with self.assertRaises(self.store.SessionError):
            self.store.acknowledge_exit(sid, host["token"], ticket, "bad", True)
        self.assertTrue((Path(self.temp.name) / "sessions" / sid / "save.bin").exists())
        self.assertTrue(self.store.acknowledge_exit(
            sid, host["token"], ticket, hashlib.sha256(original).hexdigest(), True)["closed"])
        self.assertNotIn(sid, self.store.SESSIONS)

    def test_server_returns_latest_checkpoint_not_original(self):
        host, _ = self.create()
        sid = host["session_id"]
        update = sample(b"changed")
        result = self.store.checkpoint(sid, host["token"], update, self.store.digest(update), 1)
        self.assertEqual(result["revision"], 1)
        ticket = self.store.prepare_exit(sid, host["token"])["ticket"]
        self.assertEqual(self.store.download_exit(sid, host["token"], ticket), update)

    def test_cancel_upload_removes_incomplete_file(self):
        begin = self.store.begin_upload()
        uid, token = begin["upload_id"], begin["upload_token"]
        self.store.upload_chunk(uid, token, 0, b"partial")
        self.store.cancel_upload(uid, token)
        self.assertFalse((Path(self.temp.name) / "uploads" / (uid + ".part")).exists())
        with self.assertRaises(self.store.SessionError):
            self.store.finish_upload(uid, token, "0" * 64)

    def test_join_limit_and_five_letter_pronounceable_code(self):
        host, _ = self.create()
        sid = host["session_id"]
        self.assertRegex(host["invite_code"], r"^[A-Z]{5}$")
        with self.assertRaises(self.store.SessionError):
            self.store.join(sid, "WRONG")
        for _ in range(3):
            self.store.join(sid, host["invite_code"])
        with self.assertRaises(self.store.SessionError):
            self.store.join(sid, host["invite_code"])

    def test_player_disconnect_releases_all_leases(self):
        host, _ = self.create()
        sid = host["session_id"]
        self.store.grant(sid, host["token"], "bench:main", "req-12345678")
        self.store.disconnect(sid, host["token"])
        self.assertEqual(self.store.snapshot(sid, host["token"])["locks"], {})

    def test_movement_rejects_replayed_and_impossible_positions(self):
        host, _ = self.create()
        sid = host["session_id"]
        self.store.move(sid, host["token"], 1, dict(x=0,y=0,z=0,yaw=0,pitch=0))
        with self.assertRaises(self.store.SessionError):
            self.store.move(sid, host["token"], 1, dict(x=0,y=0,z=0,yaw=0,pitch=0))
        with self.assertRaises(self.store.SessionError):
            self.store.move(sid, host["token"], 2, dict(x=100000,y=0,z=0,yaw=0,pitch=0))

    def test_only_three_unacknowledged_saves_retained(self):
        ids = []
        for index in range(4):
            host, _ = self.create(str(index).encode())
            ids.append(host["session_id"])
            self.store.archive_unconfirmed(host["session_id"])
        remaining = list((Path(self.temp.name) / "failed").glob("*.bin"))
        self.assertEqual(len(remaining), 3)

    def test_old_request_id_cannot_reanimate_released_item(self):
        host, _ = self.create()
        sid = host["session_id"]
        first = self.store.grant(sid, host["token"], "box:one", "req-12345678")
        self.assertTrue(first["granted"])
        self.store.release(sid, host["token"], "box:one")
        replay = self.store.grant(sid, host["token"], "box:one", "req-12345678")
        self.assertFalse(replay["granted"])
        self.assertTrue(replay["expired"])

    def test_stale_exit_is_archived_and_kept_to_three(self):
        import time
        host, _ = self.create()
        self.store.prepare_exit(host["session_id"], host["token"])
        self.store.SESSIONS[host["session_id"]]["exit_started"] = time.time() - 4000
        self.store.sweep()
        self.assertNotIn(host["session_id"], self.store.SESSIONS)
        self.assertEqual(len(list((Path(self.temp.name) / "failed").glob("*.bin"))), 1)

    def test_name_is_visible_in_locked_object_and_late_join_snapshot(self):
        host, _ = self.create()
        sid = host["session_id"]
        self.store.rename(sid, host["token"], "Alice")
        bob = self.store.join(sid, host["invite_code"], name="Bob")
        granted = self.store.grant(sid, host["token"], "computer:office", "alice-claim-01")
        self.assertEqual(granted["owner_name"], "Alice")
        blocked = self.store.grant(sid, bob["token"], "computer:office", "bob-claim-0001")
        self.assertFalse(blocked["granted"])
        self.assertEqual(blocked["owner_name"], "Alice")
        snap = self.store.snapshot(sid, bob["token"])
        self.assertEqual(snap["locks"]["computer:office"]["owner_name"], "Alice")
        self.assertEqual(snap["players"][host["player_id"]]["name"], "Alice")
        self.assertNotIn("token_hash", str(snap["players"]))

    def test_atomic_commit_release_updates_state_before_next_lease(self):
        host, _ = self.create()
        sid = host["session_id"]
        bob = self.store.join(sid, host["invite_code"], name="Bob")
        self.store.grant(sid, host["token"], "bench:main", "alice-claim-01")
        committed = self.store.update_object(sid, host["token"], "bench:main", 0,
                                             {"gpu": "ready"}, release_after=True)
        self.assertTrue(committed["released"])
        self.assertNotIn("bench:main", self.store.snapshot(sid, bob["token"])["locks"])
        self.assertEqual(self.store.snapshot(sid, bob["token"])["objects"]["bench:main"]["state"]["gpu"], "ready")
        self.assertTrue(self.store.grant(sid, bob["token"], "bench:main", "bob-claim-0001")["granted"])
        with self.assertRaises(self.store.SessionError):
            self.store.update_object(sid, host["token"], "bench:main", 1, {"gpu": "duplicate"})

    def test_disconnect_reports_released_resources(self):
        host, _ = self.create()
        sid = host["session_id"]
        self.store.online(sid, host["token"], "socket-1")
        self.store.grant(sid, host["token"], "box:inbound:1", "alice-claim-01")
        pid, releases = self.store.disconnect(sid, host["token"], "socket-1")
        self.assertEqual(pid, host["player_id"])
        self.assertEqual(releases, ["box:inbound:1"])
        self.assertFalse(self.store.snapshot(sid, host["token"])["locks"])

    def test_stale_disconnect_cannot_release_new_connection_lock(self):
        host, _ = self.create()
        sid = host["session_id"]
        self.store.online(sid, host["token"], "socket-1")
        self.store.grant(sid, host["token"], "computer:office", "alice-claim-01")
        self.store.online(sid, host["token"], "socket-2")
        self.assertEqual(self.store.disconnect(sid, host["token"], "socket-1"), (None, []))
        self.assertIn("computer:office", self.store.snapshot(sid, host["token"])["locks"])
        with self.assertRaises(self.store.SessionError):
            self.store.verify_connection(sid, host["token"], "socket-1")
        self.store.verify_connection(sid, host["token"], "socket-2")

    def test_lease_expiration_releases_orphaned_device(self):
        host, _ = self.create()
        sid = host["session_id"]
        bob = self.store.join(sid, host["invite_code"], name="Bob")
        self.store.grant(sid, host["token"], "box:shipping:0", "alice-claim-01")
        self.store.SESSIONS[sid]["locks"]["box:shipping:0"]["until"] = 0
        self.assertEqual(self.store.expire_session_locks(sid), ["box:shipping:0"])
        self.assertTrue(self.store.grant(sid, bob["token"], "box:shipping:0", "bob-claim-0001")["granted"])

    def test_name_changes_update_existing_lock_owner(self):
        host, _ = self.create()
        sid = host["session_id"]
        self.store.grant(sid, host["token"], "bench:main", "alice-claim-01")
        event = self.store.rename(sid, host["token"], "Charlie")
        self.assertEqual(event["name"], "Charlie")
        self.assertEqual(self.store.snapshot(sid, host["token"])["locks"]["bench:main"]["owner_name"], "Charlie")

    def test_full_view_is_stored_once_at_exit_and_replayed_on_late_join(self):
        host, _ = self.create()
        sid = host["session_id"]
        self.store.grant(sid, host["token"], "bench:main", "req-12345678")
        state = {"company_state_b64": "A" * 180000, "stage": "complete"}
        committed = self.store.update_object(sid, host["token"], "bench:main", 0,
                                             state, release_after=True)
        self.assertEqual(committed["session_revision"], 1)
        late = self.store.join(sid, host["invite_code"], name="Late")
        snapshot = self.store.snapshot(sid, late["token"])
        obj = snapshot["objects"]["bench:main"]
        self.assertEqual(obj["state"], state)
        self.assertEqual(obj["session_revision"], 1)
        self.assertNotIn("bench:main", snapshot["locks"])

    def test_restart_drops_ephemeral_leases_preserves_save(self):
        host, _ = self.create()
        self.store.grant(host["session_id"], host["token"], "bench:one", "req-12345678")
        restarted = importlib.reload(authority)
        self.assertEqual(restarted.snapshot(host["session_id"], host["token"])["locks"], {})
        self.assertEqual(restarted.snapshot(host["session_id"], host["token"])["invite_code"],
                         host["invite_code"])


if __name__ == "__main__":
    unittest.main()
