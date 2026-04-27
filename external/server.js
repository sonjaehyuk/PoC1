#!/usr/bin/env node

const crypto = require("node:crypto");
const http = require("node:http");

const HOST = process.env.EXTERNAL_HOST || "127.0.0.1";
const PORT = Number(process.env.EXTERNAL_PORT || 9001);

function sendJson(response, status, payload) {
  const body = JSON.stringify(payload);
  response.writeHead(status, {
    "access-control-allow-origin": "*",
    "access-control-allow-methods": "GET, OPTIONS",
    "access-control-allow-headers": "content-type",
    "content-type": "application/json; charset=utf-8",
    "content-length": Buffer.byteLength(body),
  });
  response.end(body);
}

function websocketAcceptKey(key) {
  return crypto
    .createHash("sha1")
    .update(`${key}258EAFA5-E914-47DA-95CA-C5AB0DC85B11`)
    .digest("base64");
}

function websocketFrame(message) {
  const payload = Buffer.from(message);
  if (payload.length > 125) {
    throw new Error("This tiny PoC server only sends short websocket messages.");
  }

  return Buffer.concat([Buffer.from([0x81, payload.length]), payload]);
}

function readClientTextFrame(buffer) {
  if (buffer.length < 6) return null;

  const opcode = buffer[0] & 0x0f;
  const masked = (buffer[1] & 0x80) !== 0;
  const payloadLength = buffer[1] & 0x7f;
  if (opcode === 0x8) return "__close__";
  if (opcode !== 0x1 || !masked || payloadLength > 125) return null;

  const maskStart = 2;
  const payloadStart = maskStart + 4;
  if (buffer.length < payloadStart + payloadLength) return null;

  const mask = buffer.subarray(maskStart, payloadStart);
  const payload = buffer.subarray(payloadStart, payloadStart + payloadLength);
  const decoded = Buffer.alloc(payloadLength);
  for (let index = 0; index < payloadLength; index += 1) {
    decoded[index] = payload[index] ^ mask[index % 4];
  }
  return decoded.toString("utf8");
}

const server = http.createServer((request, response) => {
  if (request.method === "OPTIONS") {
    sendJson(response, 200, { ok: true });
    return;
  }

  const url = new URL(request.url, `http://${request.headers.host}`);
  if (url.pathname === "/health") {
    sendJson(response, 200, { ok: true, service: "poc1-external" });
    return;
  }

  if (url.pathname === "/api/fortune") {
    const choice = url.searchParams.get("choice") || "none";
    sendJson(response, 200, {
      ok: true,
      choice,
      message: `external api accepted choice ${choice}`,
      serverTime: new Date().toISOString(),
    });
    return;
  }

  sendJson(response, 404, { ok: false, error: "not-found" });
});

server.on("upgrade", (request, socket) => {
  const url = new URL(request.url, `http://${request.headers.host}`);
  if (url.pathname !== "/ws") {
    socket.destroy();
    return;
  }

  const key = request.headers["sec-websocket-key"];
  if (!key) {
    socket.destroy();
    return;
  }

  socket.write([
    "HTTP/1.1 101 Switching Protocols",
    "Upgrade: websocket",
    "Connection: Upgrade",
    `Sec-WebSocket-Accept: ${websocketAcceptKey(key)}`,
    "",
    "",
  ].join("\r\n"));
  socket.write(websocketFrame("external websocket ready"));

  socket.on("data", (buffer) => {
    const message = readClientTextFrame(buffer);
    if (message === "__close__") {
      socket.end();
      return;
    }
    if (!message) return;

    socket.write(websocketFrame(`external echo: ${message}`));
  });
});

server.listen(PORT, HOST, () => {
  console.log(`external API server listening on http://${HOST}:${PORT}`);
  console.log(`HTTP: http://${HOST}:${PORT}/api/fortune?choice=7`);
  console.log(`WS:   ws://${HOST}:${PORT}/ws`);
});

