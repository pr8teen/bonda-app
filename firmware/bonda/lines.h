// Everything the pet says. Edit freely!
// Up to about 14 letters fit at once; longer lines slide past. Plain letters only, no emoji.
#pragma once

#define LINES(name) static const char *const name[]

LINES(HELLO)     = { "Morning!", "Oh. You again.", "Missed me? Obviously." };

// --- said by itself every few minutes ---
LINES(INSIDE)    = { "Your inside jokes go here", "Only you two get this one" };
LINES(MONTH_END) = { "Month end. Water is still free.", "Last week of the month!" };
LINES(RANDOM_LINES) = {
  "I forgot what I was mad about", "Do fish get thirsty?", "I just winked. You missed it.", "Blink if you like me",
  "Someone here has nice hair. You.", "I had a dream about samosa", "Plot twist: drink water", "What if I'm the human?",
  "I counted your sighs. 4.", "Shh. I'm pretending to work", "Is it Friday? Asking for me", "I named your bottle Raju",
  "Boop. Your turn.", "I know what you did. Nothing. Sip.", "Today's weather: you", "I practised this face for you",
  "Pizza is round. I'm round. Hmm.", "I sneezed. Say bless you.", "You looked at me! Best day.", "My only hobby is you",
  "Quick, act natural", "I'm not staring. You are.", "Wait. I had a joke. Gone.", "Psst. Nothing. Just psst.",
};
LINES(CUTE)      = { "Hi. You're cute. Continue.", "You blinked. Adorable.", "Tiny screen, big love" };
LINES(FAN)       = { "Your favourite star sips water too", "Sip now, scroll later" };

// --- when it gets thirsty ---
LINES(HINT)      = { "Psst... sip?", "Paani break?", "Raju the bottle feels ignored" };
LINES(ROAST)     = { "A cactus drinks more than you", "Drama queen? No, drought queen", "You had chai. That's not water." };
LINES(SULK)      = { "Hmph.", "Not talking to you", "I'm fine. (I'm not)" };

// --- reactions ---
LINES(DRANK)     = { "Gulp! Aaah", "Finally!", "Hydrated!", "Raju is proud" };
LINES(FULL)      = { "Tummy full!", "Bas bas, later!" };
LINES(PETTED)    = { "Hehe", "Squish!", "My cheeks!!", "Again again", "That tickles", "More. MORE." };

// --- sent to the admin phone when she taps Poke ---
LINES(POKES)     = { "Poke!", "Bonda is bored. Entertain.", "Poke poke poke", "Hello?? Refill guy??" };

// --- the 8 second secret: in between, and on days without a note from the app ---
LINES(NOTES)     = { "You're my favourite notification", "Your laugh is my best sound", "My day starts when you walk in" };

// --- special days ---
LINES(JK_DAY)    = { "Special day! Drink to that" };
LINES(HER_DAY)   = { "HAPPY BIRTHDAY!", "Cake for lunch today" };

#undef LINES
#define COUNT(a) (int)(sizeof(a) / sizeof(a[0]))
