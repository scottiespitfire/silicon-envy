import hashlib
import importlib
import json
import os
import tempfile
import unittest

os.environ.setdefault("DJANGO_SETTINGS_MODULE", "envyserver.settings")

import django
django.setup()
from django.test import Client
import authority


class HttpTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        os.environ["ENVY_DATA_DIR"] = self.temp.name
        importlib.reload(authority)
        self.client = Client()

    def tearDown(self):
        self.temp.cleanup()

    def create_session(self):
        data = b"SENV" + b"\0" * 128
        sha = hashlib.sha256(data).hexdigest()
        create = self.client.post("/api/uploads/begin")
        self.assertEqual(create.status_code, 201, create.content)
        upload = create.json()
        uid, credential = upload["upload_id"], upload["upload_token"]
        headers = {"HTTP_AUTHORIZATION": "Bearer " + credential}
        written = self.client.put("/api/uploads/" + uid + "/chunk", data,
                                  content_type="application/octet-stream",
                                  HTTP_X_OFFSET="0", **headers)
        self.assertEqual(written.status_code, 200, written.content)
        finished = self.client.post("/api/uploads/" + uid + "/finish",
                                    HTTP_X_SAVE_SHA256=sha, **headers)
        self.assertEqual(finished.status_code, 201, finished.content)
        return finished.json(), data

    def test_health(self):
        response = self.client.get("/health")
        self.assertEqual(response.json()["ok"], True)

    def test_full_host_upload_join_and_exit(self):
        session, save = self.create_session()
        sid, token, code = (session["session_id"], session["token"], session["invite_code"])
        authorization = {"HTTP_AUTHORIZATION": "Bearer " + token}
        join = self.client.post("/api/sessions/" + sid + "/join",
            json.dumps({"invite_code": code}), content_type="application/json")
        self.assertEqual(join.status_code, 201)
        guest_token = join.json()["token"]
        snapshot = self.client.get("/api/sessions/" + sid + "/snapshot",
                                   HTTP_AUTHORIZATION="Bearer " + guest_token)
        self.assertEqual(snapshot.json()["invite_code"], code)
        initial = self.client.get("/api/sessions/" + sid + "/initial-save",
                                  HTTP_AUTHORIZATION="Bearer " + guest_token)
        self.assertEqual(initial.content, save)
        exit = self.client.post("/api/sessions/" + sid + "/exit/prepare", **authorization)
        self.assertEqual(exit.status_code, 200)
        ticket = exit.json()["ticket"]
        saved = self.client.get("/api/sessions/" + sid + "/exit/download/" + ticket,
                                **authorization)
        self.assertEqual(saved.content, save)
        bad = self.client.post("/api/sessions/" + sid + "/exit/ack",
            json.dumps({"ticket": ticket, "sha256": "bad", "persisted": True}),
            content_type="application/json", **authorization)
        self.assertEqual(bad.status_code, 409)
        good = self.client.post("/api/sessions/" + sid + "/exit/ack",
            json.dumps({"ticket": ticket, "sha256": hashlib.sha256(saved.content).hexdigest(),
                        "persisted": True}),
            content_type="application/json", **authorization)
        self.assertTrue(good.json()["closed"])

    def test_cancel_upload(self):
        create = self.client.post("/api/uploads/begin").json()
        result = self.client.delete("/api/uploads/" + create["upload_id"],
            HTTP_AUTHORIZATION="Bearer " + create["upload_token"])
        self.assertTrue(result.json()["cancelled"])


if __name__ == "__main__":
    unittest.main()
