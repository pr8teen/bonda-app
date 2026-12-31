// Everything the pet says. Edit freely!
// The screen fits 10 letters x 4 lines, so keep these under ~35 letters. No emoji.
#pragma once

#define LINES(name) static const char *const name[]

LINES(HELLO)   = { "Morning!", "Oh. You again.", "Missed me? Obviously." };
LINES(HINT)    = { "Psst... sip?", "Paani break!", "Eyes going dry here", "Bottle. Mouth. Go." };
LINES(PUPPY)   = { "Sip pls?", "I'm a lil thirsty", "My sprout is sad" };
LINES(DRAMA)   = { "Tell my sprout I tried", "A cactus drinks more", "I see a white light", "404 water not found" };
LINES(SULK)    = { "Hmph.", "Not talking to you", "(drink pls)", "Blocked. Till you sip." };
LINES(DRANK)   = { "Gulp!", "Finally!", "Hydrated!", "Cheeks: glowing" };
LINES(PETTED)  = { "Hehe", "Squish!", "My cheeks!!", "Ok 1 more" };
LINES(RARE)    = { "Achievement: water legend", "10/10 cheeks, would squish" };
LINES(FULL)    = { "Tummy full!", "Easy, tiger. Later!" };

// Sent to the admin phone when she taps Poke.
LINES(POKES)   = { "Poke!", "Bonda is bored. Entertain.", "Poke poke poke", "Hello?? Refill guy??" };

// Shown by the long hold on days without a note from the admin phone.
LINES(NERDY) = {
  "My day compiles only after coffee and you",
  "sudo smile. See? Works every time",
  "You had me at Hello World",
  "You're my favourite notification",
};
#undef LINES
#define COUNT(a) (int)(sizeof(a) / sizeof(a[0]))
