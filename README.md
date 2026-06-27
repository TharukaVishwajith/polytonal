# ESP32 Poly Tunnel MQTT Control

Personal-use poly tunnel control system using:

- ESP32
- EMQX Cloud MQTT
- MQTT over TLS for ESP32
- MQTT over secure WebSocket for the browser control page
- Relay outputs for a valve and motor

## Architecture

```text
HTML control page
  -> MQTT over WebSocket TLS
EMQX Cloud MQTT broker
  -> MQTT over TLS
ESP32
  -> Relay module
  -> Valve / Motor
```

## Broker

- Host: `k0761227.ala.asia-southeast1.emqxsl.com`
- ESP32 MQTT TLS port: `8883`
- Browser WebSocket TLS URL: `wss://k0761227.ala.asia-southeast1.emqxsl.com:8084/mqtt`

## Topics

- Commands: `polytunnel/001/command`
- Status: `polytunnel/001/status`
- Acknowledgements: `polytunnel/001/ack`
- Sensors: `polytunnel/001/sensors`

## Browser Control Page

Open [index.html](./index.html) in a browser. GitHub Pages serves this file as the public site home page.

The page connects directly to EMQX Cloud using MQTT over secure WebSocket. Enter MQTT client credentials in the connection panel, then click **Connect**. Credentials are kept in browser memory only and are not written into the file.

Important: EMQX Deployment API **App ID/App Secret** are not MQTT client credentials. They authenticate HTTP Deployment API requests only. If you use them in MQTT.js or PubSubClient, EMQX returns `Connection refused: Not authorized`.

Create MQTT credentials in EMQX Cloud:

1. Open the deployment.
2. Go to **Access Control -> Authentication**.
3. Click **Add**.
4. Enter a username and password for this device/app.
5. Use those values in the browser page and ESP32 sketch.

Commands are published as JSON:

```json
{
  "device": "valve",
  "action": "on",
  "timestamp": 1710000000000
}
```

## ESP32 Firmware

The Arduino sketch is in [esp32_poly_tunnel/esp32_poly_tunnel.ino](./esp32_poly_tunnel/esp32_poly_tunnel.ino).

Required Arduino libraries:

- `PubSubClient`
- `ArduinoJson`

Before uploading, edit these values in the sketch:

- `WIFI_SSID`
- `WIFI_PASSWORD`
- `MQTT_USERNAME`
- `MQTT_PASSWORD`

Default relay pins:

- Valve relay: `GPIO 26`
- Motor relay: `GPIO 27`

Adjust the pins and `RELAY_ON` / `RELAY_OFF` values if your relay module uses different wiring or active-high logic.

## Security

Do not publish a control page with real MQTT credentials. Do not commit WiFi or MQTT secrets to GitHub.

Because the control page is intended for GitHub Pages, it does not store credentials in the repository. Enter the MQTT username/password in the browser when you connect.

## GitHub Pages

After pushing this repository to GitHub, enable Pages from:

```text
Settings -> Pages -> Build and deployment -> Source: Deploy from a branch
Branch: main
Folder: / (root)
```

The public URL will be:

```text
https://<github-username>.github.io/<repository-name>/
```
