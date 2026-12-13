// Real rows from datasocial/tiktok-5.6B-videos (file data/2026-10.parquet).
// Caption, likes, comments, shares and length come from that file. The file has
// no author name, so the name says "archive".
#include "feed.h"

const Post feed_posts[] = {
    { "archive", "stop the wedding #marriage",
      "post 682254 - archive", 1220124L, 580L, 41544L, 0x18E3, 0xF800, 0, 6.0f },
    { "archive", "Car has no thought #catsoftiktok",
      "post 395794 - archive", 944343L, 3816L, 193354L, 0x0010, 0x0310, 1, 14.0f },
    { "archive", "I love lady Gaga #impression #news #australia #ladygaga",
      "post 557441 - archive", 941014L, 2894L, 206706L, 0x4800, 0x9000, 2, 14.5f },
    { "archive", "When musical theatre kids become parents",
      "post 125281 - archive", 680873L, 1843L, 52821L, 0x6000, 0x2000, 3, 15.0f },
    { "archive", "Cooking stir fried crab and eat recipe",
      "post 734994 - archive", 579629L, 6311L, 35775L, 0x0810, 0x1808, 4, 15.0f },
    { "archive", "new genre just dropped called geometric horror #skit #comedy",
      "post 666260 - archive", 499633L, 7624L, 145873L, 0x0014, 0x4000, 0, 15.0f },
    { "archive", "WAKE UP!! #firstofthemonth #wakeupitsthefirstofthemonth #dancingcows #fyp #edit #barnyard",
      "post 514055 - archive", 407312L, 2534L, 246497L, 0x5009, 0x2808, 1, 15.0f },
    { "archive", "W DAD AYYYYY #theaguilars #sister #girl",
      "post 632478 - archive", 393538L, 606L, 1012L, 0x1880, 0x00A0, 2, 15.0f },
    { "archive", "we all experience these things every day",
      "post 699533 - archive", 360207L, 2579L, 2777L, 0x18E3, 0xF800, 3, 15.0f },
    { "archive", "I love the dances rarrrr #evan #heeseung #yeonjun",
      "post 852685 - archive", 315912L, 1195L, 6675L, 0x0010, 0x0310, 4, 11.8f },
    { "archive", "We fell in love october. #notricwrz #lyrics",
      "post 539591 - archive", 314220L, 571L, 13784L, 0x4800, 0x9000, 0, 15.0f },
    { "archive", "did I win this trend? #fyp #nataliereynolds",
      "post 580639 - archive", 312660L, 6876L, 3150L, 0x6000, 0x2000, 1, 11.0f },
    { "archive", "We should be in the next Fnaf movie @LouisAyy @Nick Wilkins",
      "post 962015 - archive", 311554L, 13547L, 29553L, 0x0810, 0x1808, 2, 11.1f },
    { "archive", "guys u need to listennnnn",
      "post 600470 - archive", 303628L, 2059L, 6335L, 0x0014, 0x4000, 3, 15.0f },
    { "archive", "Oh okay! #TEO #funny #fyp #foryoupage #humor",
      "post 869140 - archive", 294292L, 477L, 16501L, 0x5009, 0x2808, 4, 15.0f },
    { "archive", "vampires in california? #vampires #news #sinners #california #californianews",
      "post 219220 - archive", 289091L, 1548L, 9970L, 0x1880, 0x00A0, 0, 15.0f },
    { "archive", "No doubt #fyp #kaspahon",
      "post 713428 - archive", 286073L, 1256L, 52115L, 0x18E3, 0xF800, 1, 14.0f },
    { "archive", "The Sift better be useful..  #carterpcs #tech #thesift #Minecraft #gaming",
      "post 859615 - archive", 283738L, 4669L, 3453L, 0x0010, 0x0310, 2, 15.0f },
};

const int feed_post_count = (int)(sizeof(feed_posts) / sizeof(feed_posts[0]));
