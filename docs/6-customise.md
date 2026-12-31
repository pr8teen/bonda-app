# 6. Customise

[← Troubleshooting](5-troubleshooting.md) · [Home](../README.md)

Change a file, press **Upload**, done.

## Words: `lines.h`
Add or remove lines freely, up to 48 in a list. About 14 letters fit at once; longer lines slide past. Plain
letters only, no emoji.

| List | When |
|---|---|
| `INSIDE`, `RANDOM_LINES`, `CUTE` | By itself, every few minutes |
| `FAN` | By itself, about 1 line in 12 |
| `MONTH_END` | Sometimes, in the last 7 days of the month |
| `HINT`, `ROAST`, `SULK` | Getting thirsty |
| `NOTES` | The 8 second hold: between your own note, and on days without one |
| `JK_DAY`, `HER_DAY` | 1 September, and the birthday in `config.h` |

Names or jokes you don't want public belong only in your own copy, not in this repository.

## Timings: `config.h`

| Setting | Normal | Meaning |
|---|---|---|
| `MIN_HINT` / `MIN_PUPPY` / `MIN_DRAMA` / `MIN_SULK` | 40 / 60 / 90 / 120 | Minutes until each mood |
| `MIN_NUDGE_EVERY` | 10 | Minutes between wiggles |
| `MIN_CHAT` | 4 | Minutes between things it says by itself |
| `MIN_TUMMY_FULL` | 10 | Drinks closer together than this don't count |
| `MIN_NO_REPLY` | 10 | Minutes before it suggests a walk |
| `MAX_POKES_A_DAY` | 100 | Keeps room in ntfy's daily limit for bottle alerts |
| `MIN_REFILL_LOCK` | 45 | Minutes before an alert unlocks by itself |
| `WORK_START` / `WORK_END` | 9 / 19 | Awake hours |
| `WEEKEND_OFF` | true | Sleeps on Saturday and Sunday |

Changed `MIN_SULK`? The app's eyes use the same number: `SULK_MIN` in `index.html`.

## Touch: `gesture.h`
`HOLD_MS` is the drink hold and `SECRET_MS` the long hold. Too fussy with 3 taps? Raise `TAP_PAUSE_MS`.

## Face: `face.h`
Choose a face in the app. To change one, edit its line in `LOOKS`: distance between the eyes, width, height and
pupil size.

## The coaster
When it's ready, the coaster code only needs to call two functions in `bonda.ino`:

| When the coaster notices | Call |
|---|---|
| The bottle got lighter (a sip) | `drank()` |
| The bottle is empty | `bottleEmpty()` |

GPIO 8, 9 and 7 are taken by the screen and touch sensor.

## How privacy works
- Messages between the app and pet go through your own message server account, encrypted and behind a password.
- ntfy is a public service. It only sees "bottle empty", pokes and the three replies. Your notes never go there.
- The setup link holds the login, so send it privately and delete it afterwards.
