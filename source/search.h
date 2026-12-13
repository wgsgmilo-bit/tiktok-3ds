// On-screen search for the feed. Opens the 3DS keyboard, finds the first post
// whose author or caption holds the text, and jumps to it.
#pragma once
#include "app.h"

// 1 = moved to a match, 0 = cancelled, -1 = nothing matched
int search_posts(App *app);
