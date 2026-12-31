# 4. User flow

[← Bonda's human guide](3b-user-guide.md) · [Home](../README.md) · Next: [Troubleshooting →](5-troubleshooting.md)

## The big picture

```mermaid
flowchart LR
  H["Bonda's human"] -- touch --> P["Bonda<br>ESP32-C3"]
  H -- app buttons --> M(("Message server"))
  A["Refill person"] -- app buttons, notes --> M
  M <--> P
  P -- bottle empty, pokes --> N(("ntfy"))
  N -- phone buzzes --> A
```

The message server (EMQX) carries messages between the app and the pet. ntfy only makes the phone buzz, and carries the three
reply buttons on the notification.

## A day with Bonda

```mermaid
flowchart TD
  S[Asleep] -- first touch --> G["Good morning<br>eyes full"]
  G --> F[Happy]
  F -- 40 min --> J[Judging you]
  J -- 60 min --> U[Puppy eyes]
  U -- 90 min --> D[Full drama]
  D -- 2 hours --> K[Sulking]
  J & U & D & K -- a sip --> F
  F -- after work, untouched for 10 min --> S
```

Times count from the last sip. A thirsty Bonda wiggles every 10 minutes. In between,
it yawns, winks, sings or hops every 10 to 20 seconds and says something every 4 to 5 minutes.

## The refill

```mermaid
sequenceDiagram
  participant H as Bonda's human
  participant B as Bonda
  participant A as Refill person
  H->>B: 3 taps
  B->>H: Empty? Hold
  alt holds
    H->>B: hold and let go
    B->>A: phone buzzes
    Note over B: Locked, no more alerts
    alt On my way
      A->>B: On my way
      B->>H: Refill incoming!
      A->>B: Filled
      B->>H: Full bottle! Cheers
    else Not now
      A->>B: Not now
      B->>H: He's busy. Walk time?
    else no reply for 10 min
      B->>H: No reply. Walk time?
    end
  else taps, or does nothing for 7 seconds
    B->>H: cancelled, nothing sent
  end
```

## What a touch means

```mermaid
flowchart TD
  T[Touch] --> Q{How long?}
  Q -- quick tap --> C{How many in a row?}
  C -- exactly 3 --> E["Empty? Hold"]
  C -- any other number --> L[Petting]
  Q -- 1.5 to 5 seconds --> W[I drank]
  Q -- 5 seconds or more --> O[Note of the day]
```

If Bonda is asleep, the first touch only wakes it. If the note of the day is showing, a touch hides it.

## When the internet is down
Bonda stays a pet: moods, petting and drinks still work. A bottle alert waits and is sent when Wi-Fi
returns, unless Bonda is unplugged first.
