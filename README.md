<div align="center">

# Bonda 💧

**A tiny desk pet that gets thirsty when its human forgets to drink water.**

<img src="docs/img/mood-full.png" width="230" alt="Bonda, happy, eyes full of water"> <img src="docs/img/mood-hint.png" width="230" alt="Bonda looking unimpressed, half empty"> <img src="docs/img/mood-heart.png" width="230" alt="Bonda with heart eyes after petting">

[**Open the app**](https://pr8teen.github.io/bonda-app/)

</div>

Bonda's eyes are two glasses of water. They slowly drain, and one sip fills them back up. When the
bottle is empty, Bonda calls a friend's phone for a refill.

## Where do I start?

| I want to... | Read |
|---|---|
| Know why Bonda exists | [1. The story](docs/1-story.md) |
| **Build it, flash it and test it** | [2. Setup](docs/2-setup.md) |
| Run Bonda as the refill person | [3a. Admin guide](docs/3a-admin-guide.md) |
| Look after Bonda on my desk | [3b. Bonda's human guide](docs/3b-user-guide.md) |
| See how everything fits together | [4. User flow](docs/4-user-flow.md) |
| Fix something | [5. Troubleshooting](docs/5-troubleshooting.md) |
| Change its words, timings or face | [6. Customise](docs/6-customise.md) |

## What's in here

| Path | What it is |
|---|---|
| [`firmware/bonda/`](firmware/bonda) | The code that runs on the ESP32-C3 |
| `index.html`, `sw.js`, `manifest.webmanifest`, `icons/` | The phone app. Installs to the home screen |
| `mqtt.min.js` | [MQTT.js](https://github.com/mqttjs/MQTT.js) (MIT), used by the app to send messages |
| [`docs/`](docs) | All the guides |

## Keep it safe

`config.h` holds the Wi-Fi password, message server login and room code. It stays on your computer, and `.gitignore` keeps
it out of git. This repository is public, so don't upload that file through the website either.

## Thanks

The hardware and wiring come from DeskBuddy by
[Edison Science Corner](https://www.youtube.com/@EDISON_SCIENCE_CORNER).
