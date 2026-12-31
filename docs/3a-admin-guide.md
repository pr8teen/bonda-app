# 3a. Admin guide: the refill person

[← Setup](2-setup.md) · [Home](../README.md) · Next: [Bonda's human guide →](3b-user-guide.md)

<img src="img/app-admin.png" width="260" align="right" alt="Admin view of the app">

## Get in
1. Open the [app](https://pr8teen.github.io/bonda-app/) and enter the room code.
2. Tap **Refill guy**.
3. Browser menu > **Add to Home Screen**.
4. Subscribe to `<room code>-alert` in the **ntfy** app. The app shows what's happening; ntfy makes
   your phone buzz.

## When the bottle is empty
Your phone buzzes with three buttons. If you swiped it away, open the topic in ntfy; they're still there.

| Button | What Bonda does |
|---|---|
| **On my way** | Bounces and says "Refill incoming!" |
| **Not now** | Suggests a walk, so she can fill it herself |
| **Filled** | Celebrates, counts the bottle and unlocks the next alert |

Press **Filled** after you put the bottle back. If you forget, the alert unlocks by itself after 45 minutes,
but that bottle isn't counted. If you don't reply within 10 minutes, Bonda suggests a walk.

## Note of the day
1. Type it in **Secret note of the day** and tap **Copy note**. Up to 160 characters, no emoji.
2. Tap **Open ntfy**, paste, and send. The app says **"Bonda has your note"** when it arrives.
3. A tiny square appears in the corner of the pet's screen.
4. She keeps holding for 5 seconds to read it. Any touch hides it at once.

- Sent after 6 pm, it counts for tomorrow.
- A new note replaces the old one.
- No note today? Bonda picks a line of its own from `lines.h`.

## Make Bonda say it now
Works the same way: copy, open ntfy, paste, send. Up to 80 characters, straight onto the screen. **Anyone near the desk can read it.** Keep private things
in the note.

## Good to know
- You see the bottle, not her sips. That's on purpose.
- Pokes from her phone arrive in ntfy too. No, you can't turn off only the pokes.
- Buttons take up to about 15 seconds to reach the pet.
- Why the copy and paste? ntfy refuses messages sent from other web pages, but its own app and page work.

## Shortcut: skip the app
Send these straight to the `<room code>-cmd` topic in ntfy:

| Message | Does |
|---|---|
| `note\|your text` | Secret note |
| `say\|your text` | Bonda says it now |
| `omw` / `filled` / `cant` | Same as the three buttons |

Type a plain `|` with no spaces around it.

<br clear="right">
