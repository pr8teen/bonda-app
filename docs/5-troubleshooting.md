# 5. Troubleshooting

[← User flow](4-user-flow.md) · [Home](../README.md) · Next: [Customise →](6-customise.md)

First, open **Tools > Serial Monitor** at **115200 baud**. Bonda says what it's doing.

## Building and uploading

| Problem | Fix |
|---|---|
| `config.h: No such file` | Copy `config.example.h` and name the copy `config.h`. |
| `NetworkClientSecure.h: No such file` | Your esp32 boards package is version 2. Install 3.x. |
| `Adafruit_SH110X.h` or `Arduino_JSON.h: No such file` | Install the missing library ([Setup, Step 2](2-setup.md)). |
| `Sketch too big` | Tools > Partition Scheme > **Huge APP**. |
| No port appears | Try another USB cable. Many only charge. |
| Can't connect while uploading | Hold **BOOT**, tap **RESET**, let go of **BOOT**, upload again. |
| Serial Monitor is empty | Tools > USB CDC On Boot > **Enabled**, then upload again. |

## The pet

| Problem | Fix |
|---|---|
| Screen is black | Outside work hours it sleeps with the screen off. Touch it. Still black? Check SDA 8, SCL 9 and power. |
| `[screen] not found` | Wiring, or the screen uses address `0x3D`. Change `0x3C` in `bonda.ino`. |
| Picture is shifted or has noisy edges | The screen probably has an SSD1306 driver, not SH1106. |
| Touch does nothing, no `[touch]` lines | Check the signal wire on GPIO 7. |
| It acts touched all the time | Keep the wires away from the pad and unplug it for a moment. The sensor adjusts itself at power-on. |
| 3 taps does nothing | Tap a little quicker, then pause. 4 taps is petting. |
| "Already called!" | An alert is open. Press **Filled** or **Not now** in the app or on the notification, or wait 45 minutes. |

## Wi-Fi and messages

| Problem | Fix |
|---|---|
| `[wifi] not connected yet` keeps repeating | Check the name and password. It must be 2.4 GHz with no login page. A phone hotspot is a good test. |
| Changing Wi-Fi in `config.h` has no effect | Wi-Fi saved from the setup page wins. Use the setup page again. |
| `[mqtt] refused` | Wrong `MQTT_USER` or `MQTT_PASS`. Use the ones you added under **Authentication**, not your website login. |
| `[mqtt] cannot reach the server` | Check `MQTT_HOST` (no `https://`). The office network may block port 8883. Try a hotspot. |
| `[net] alert sent, result 429` | ntfy's free daily limit is used up. Everyone on the same internet connection shares it. Alerts retry; pokes don't. |
| `[net] alert sent, result -1` or another negative number | No connection to ntfy.sh. Try a hotspot. |
| App stays on "Connecting..." | Wrong server address in **Change phone settings**, or the network blocks port 8084. Try mobile data. |
| It all worked, then stopped after a long holiday | EMQX may pause a deployment after about 30 days with nothing connected. Start it again in the EMQX console. |
| App says the username or password was refused | Fix it in **Change phone settings**. |
| App says "Bonda is off or offline" | The pet is unplugged or has no `[mqtt] connected`. |
| iPhone app asks for setup again | Set it up from the home screen icon, not in Safari. |
| Alert sent, phone silent | In ntfy, check the topic is the room code plus `-alert`, and that notifications are allowed. |
| App says "Waiting for Bonda..." | The pet has never connected, or the room codes differ. |
| App page says 404 | Turn on GitHub Pages ([Setup, Part B](2-setup.md)) and wait a couple of minutes. |

## Someone else has the login
In EMQX, under **Access Control > Authentication**, delete the old login and add a new one. Make a new room code too. Update `config.h`, upload,
then change the settings on both phones and the topic in ntfy.

## Stray dots or lines on the screen
The wire to the screen runs fast to keep the movement smooth. If your screen can't keep up, add
`#define SCREEN_HZ 400000` to `config.h` and upload again.
