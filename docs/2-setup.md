# 2. Setup: hardware and software

[← Story](1-story.md) · [Home](../README.md) · Next: [Admin guide →](3a-admin-guide.md)

For the person building Bonda. There are four parts: **the pet**, **messages**, **the app** and **notifications**.
Do Part B before you upload, so you only upload once.

## Part A: the pet

### You need
- ESP32-C3 board and a USB cable that carries data
- 1.3" 128×64 OLED with the **SH1106** driver, I²C
- TTP223 touch sensor

### Wiring

| Part | Pin | ESP32-C3 |
|---|---|---|
| OLED | SDA | GPIO 8 |
| OLED | SCL | GPIO 9 |
| OLED | VCC / GND | 3.3V / GND |
| Touch | SIG (or I/O) | GPIO 7 |
| Touch | VCC / GND | 3.3V / GND |

Unplug USB while you change wires.

### Step 1: get the code
Put everything in one folder named exactly **`bonda`**:

`bonda.ino` · `config.h` · `face.h` · `gesture.h` · `lines.h` · `net.h` · `screen.h`

- **Have the private `bonda.zip`?** Unzip it. Its `config.h` has your Wi-Fi and room code. Add your message server login (Part B).
- **Starting from this repository?** Press **Code > Download ZIP**, open `firmware/bonda`, copy
  `config.example.h`, name the copy `config.h`, and fill in your Wi-Fi, message server login and a room code.

The ESP32-C3 only joins **2.4 GHz** Wi-Fi with a normal password. It can't use a login page.

### Step 2: prepare Arduino IDE (once)
1. **File > Preferences > Additional boards manager URLs**, add:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
2. **Tools > Board > Boards Manager**: search `esp32`, install **esp32 by Espressif Systems**, version **3.x**.
   Version 2 won't work.
3. **Tools > Manage Libraries**: install these three. If it offers to install dependencies, choose **Install all**.
   - `Adafruit GFX Library`
   - `Adafruit SH110X`
   - `Arduino_JSON` by Arduino (with the underscore)

### Step 3: choose the board
Open `bonda.ino`, then in **Tools** set:

| Setting | Value |
|---|---|
| Board | ESP32C3 Dev Module |
| Port | The one that appears when you plug the board in |
| USB CDC On Boot | **Enabled** (needed to see messages in Step 5) |
| Partition Scheme | **Huge APP (3MB No OTA/1MB SPIFFS)** |

### Step 4: upload
Press **Upload** (→). The first build takes a few minutes. It's done when you see
`Hard resetting`.

Upload can't connect? Hold **BOOT**, tap **RESET**, let go of **BOOT**, and upload again.

### Step 5: check that it's alive
Open **Tools > Serial Monitor**, set **115200 baud**, and tap **RESET**. You want to see:

```
[bonda] awake
[wifi] joining your-wifi-name
[wifi] connected
[mqtt] connected
```

On the screen, the eyes fill with water. During work hours Bonda may then fall asleep. That's normal:
each day starts with the first touch.

### Step 6: test the pet

| Do this | You should see |
|---|---|
| Touch it | It wakes up and greets you |
| Tap once | An instant squish and a smile |
| Keep tapping | Giggles, then heart eyes. 7 taps is a surprise. |
| Hold 1.5 seconds until "Let go!", then let go | The eyes fill, then "Gulp!" or similar. Again within 10 minutes: "Tummy full!" |
| Tap 3 times, wait | "Empty? Hold" |
| Do nothing | It goes away, and nothing is sent |
| Tap 3 times, wait, then hold until "Let go!" | "Refill called!" |
| Keep holding 8 seconds, past "Let go!" | A wink, then a note. Touch to hide it |

Once a minute, Serial Monitor also shows how smooth it is: `[screen] 62 pictures a second` is full speed.

**Don't want to wait 40 minutes to see it get thirsty?** In `config.h`, set `MIN_HINT 1`, `MIN_PUPPY 2`,
`MIN_DRAMA 3`, `MIN_SULK 4`, then upload. Put back `40`, `60`, `90`, `120` when you're done.

## Part B: messages (EMQX Cloud, free)

A message server passes messages between the pet and the phones. We use **EMQX Cloud Serverless**.

1. Sign up at [emqx.com](https://www.emqx.com/en/pricing) and create a **Serverless** deployment. Set the
   **spend limit to $0**, so it stops instead of charging you.
2. On its overview page, copy the **Address**. It ends in `.emqxsl.com`.
3. Open **Access Control > Authentication** and **add** a username and password. This is a new login for the
   pet and phones, not your website login.
4. Put them in `config.h`:
   ```cpp
   #define MQTT_HOST   "xxxx.emqxsl.com"
   #define MQTT_PORT   8883
   #define MQTT_USER   "the-username-you-added"
   #define MQTT_PASS   "the-password-you-added"
   ```
5. Upload. Serial Monitor should say `[mqtt] connected`.

You don't need to download the CA certificate. It's built in.

**Moving to another server later?** Any MQTT server with TLS and secure WebSockets (path `/mqtt`) works. Change
`MQTT_HOST` and `MQTT_PORT` here, and the server address in the app. If its WebSocket port isn't 8084, type it
after the address, like `server.com:8884`.

## Part C: the app

The page is hosted from this repository with **Settings > Pages** (branch `main`, folder `/ (root)`).

**Your phone first:**

| iPhone | Android |
|---|---|
| Open <https://pr8teen.github.io/bonda-app/> in **Safari** | Open it in **Chrome** |
| **Share > Add to Home Screen** | Tap **Install Bonda** |
| Open Bonda **from its new icon** | Open Bonda from its icon |

Then enter the room code, server address, username and password from `config.h`, and tap **Refill guy**.
On iPhone, install before you enter them: the installed app doesn't share settings with Safari.

**Her phone:** in your app, tap **Set up Asmi's phone** and send her the link privately. She opens it in
Chrome, everything is already filled in, and she taps **Install Bonda**.

That link contains the login. Delete the message once her phone is set up.

## Part D: notifications (admin's phone)

1. Install the free **ntfy** app from the App Store or Play Store and allow notifications.
2. Subscribe to your room code **plus `-alert`**, for example `pet-abc123-alert`.
3. Do the 3 taps and hold on the pet. Your phone should buzz.

## Change the Wi-Fi without a computer

1. Unplug Bonda and plug it back in.
2. **While its eyes are filling**, touch and hold for 2 seconds.
3. On your phone, join **`Bonda-Setup`**, password `12345678`.
4. Open `http://192.168.4.1`, enter the new Wi-Fi and save.

Wi-Fi saved this way wins over `config.h` from then on.

Stuck? See [Troubleshooting](5-troubleshooting.md).
