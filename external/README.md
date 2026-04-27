# PoC1 External API Server

This is a dependency-free local API server for `games/game2`.

Run it with:

```sh
node external/server.js
```

Endpoints:

```text
GET http://127.0.0.1:9001/api/fortune?choice=7
WS  ws://127.0.0.1:9001/ws
```

The server intentionally sets permissive CORS headers because the platform-side
`welib` consent layer is the PoC control point being tested.
