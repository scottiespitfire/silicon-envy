# Silicon Envy OCI multiplayer service (experimental)

This branch adds a single-process Django Channels authority. It is not a
completed, playable co-op replacement for the existing Tailscale prototype.
The original solo and private co-op game paths remain untouched.

## OCI deployment

Install Docker on an OCI instance. From the multiplayer_server directory:

    docker compose up --build -d
    curl http://127.0.0.1:8765/health

Set OCI security-list / network-security-group and instance firewall rules
for the chosen service port (TCP 8765 in this example). A public deployment
should terminate HTTPS and WSS at a reverse proxy with a trusted certificate.
Configure ENVY_ALLOWED_HOSTS for the expected host rather than *.

Only one ASGI worker/process is supported: locks, session registry, and the
Channels broadcast layer are process-local. Multiworker deployment requires
shared transactional state and a shared channel layer.

## Session lifecycle

1. Host enters server IPv4 address and optional port in the pause menu.
2. Test connection calls GET /health.
3. Upload begins at POST /api/uploads/begin.
4. PUT /api/uploads/{upload_id}/chunk with bearer upload token, X-Offset
   and <=256 KiB raw chunk bytes. DELETE /api/uploads/{upload_id} aborts.
5. POST /api/uploads/{upload_id}/finish with X-Save-SHA256 creates session;
   the service checks SENV save magic and SHA256, returns bearer token,
   session ID, and random five-letter CVCVC invitation code.
6. Guest enters IP and code; POST /api/join returns session credentials.
   Guest downloads GET /api/sessions/{session_id}/initial-save.
7. Connected clients authenticate to WS /ws/sessions/{session_id}/ and
   exchange snapshots, exclusive leases, object changes, and movement.
8. Host exit PUTs final save to /api/sessions/{id}/checkpoint, POSTs to
   /exit/prepare, downloads /exit/download/{ticket}, writes/reads/verifies
   a local save, then POSTs /exit/ack. Only accepted ACK deletes server save.
9. Failed ACK retains save; after 30 min an abandoned closing session is
   archived. At most three failed-ACK saves are preserved. Partial uploads
   expire after 15 min.

Host and guests can choose display names (up to 24 safe characters). Lock events
include owner_name so clients show "Alice is currently using this." When another
player joins, the initial state snapshot contains all active locks and names.

Invites are pronounceable generated CVCVC syllables rather than dictionary
words. Possession of a code permits joining, but all further requests use
separate opaque bearer tokens. Maximum four players including host.

## Live authority protocol

Immediately after connecting the WebSocket send:
    {"type":"auth","token":"opaque player bearer token"}

Claim a device:
    {"type":"claim","resource":"bench:main","request_id":"unique request id"}
Wait for claim_result with granted=true before showing the interaction.
Renew held locks at least every 5 seconds; leases expire after 10 seconds.
The server broadcasts every granted claim, committed release, socket-disconnect
release, and lease timeout, including the occupying player name.
On station exit publish revised state under the lease:
    {"type":"object_state","resource":"bench:main",
     "expected_revision":0,"state":{"...":"..."}}
Use commit_release instead of separate object_state + release when leaving:
    {"type":"commit_release","resource":"bench:main",
     "expected_revision":0,"state":{"gpu":"built"}}
The server atomically saves the state and releases the lease before broadcasting
object_state with released=true, then lease_update with used_by=null.
No second player can acquire the interactable between the save and release.
An explicit release is reserved for abandoned, unmodified interactions:
    {"type":"release","resource":"bench:main"}

Send poses with monotonic sequence numbers and x/y/z/yaw/pitch. Unreal sends
at most 20 Hz; the service broadcasts up to 12.5 Hz per client. Remote
founders are interpolated with a 100 ms jitter window.

## Regression tests

    python -m pip install -r requirements.txt
    python manage.py check
    python -m unittest discover -s tests -v

The branch's GitHub Actions workflow runs these Python tests on pushes.

## Remaining blockers / limitations

- This is a transport and UI foundation, not a full live multiplayer build.
- The Django service does NOT run the Unreal company simulation. Only some
  room/carton fields have client-side replication; full graphics-card assembly,
  orders, purchasing, inventory and decoration state still require a single
  game-authoritative command path and robust snapshot reconciliation.
- The server checks save header and SHA256, not the full Unreal format and
  semantics. The game performs local decode/readback verification.
- C++ was not compiled here; a Windows Unreal 5.9 editor/package and the
  local licensed content from REPOSITORY.md are needed.
- Dynamic host reconnection, network-outage resync and fully validated
  player movement require live testing and further implementation.
- Do not deploy multiworker production infrastructure on the in-memory
  authority, and do not merge before gameplay acceptance tests pass.
