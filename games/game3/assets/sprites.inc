#ifndef GAME3_SPRITES_INC
#define GAME3_SPRITES_INC

#define SPRITE_SIZE 16

static const char *player_sprite[SPRITE_SIZE] = {
    "................",
    "......CC........",
    ".....CWWC.......",
    "....CWWWWC......",
    "...BBCCCCBB.....",
    "..BCCCCCCCCB....",
    ".BCCCBBBBCCCB...",
    "BCCCBBCCBBCCCB..",
    ".BCCCBBBBCCCB...",
    "..BCCCCCCCCB....",
    "...BBCCCCBB.....",
    "....P.PP.P......",
    "...P..PP..P.....",
    "......PP........",
    ".....P..P.......",
    "................",
};

static const char *star_sprite[SPRITE_SIZE] = {
    "................",
    ".......Y........",
    ".......Y........",
    "......YYY.......",
    "...Y..YYY..Y....",
    "....YYYYYYY.....",
    ".....YYYYY......",
    "..YYYYYYYYYYY...",
    "....OYYYYYO.....",
    ".....YYYYY......",
    "....YYY.YYY.....",
    "...YY.....YY....",
    "..Y.........Y...",
    "................",
    "................",
    "................",
};

static const char *drone_sprite[SPRITE_SIZE] = {
    "................",
    "..D..........D..",
    ".DDD........DDD.",
    "..D....RR....D..",
    ".....RRRRRR.....",
    "...GGRRRRRRGG...",
    "..GGRRDDRRDDGG..",
    "..GGRRRRRRRRGG..",
    "...GGRRRRRRGG...",
    ".....RRRRRR.....",
    "..D....RR....D..",
    ".DDD........DDD.",
    "..D..........D..",
    "................",
    "................",
    "................",
};

static const char *cloud_sprite[SPRITE_SIZE] = {
    "................",
    "................",
    ".....WWWW.......",
    "...WWWWWWWW.....",
    "..WWWWWWWWWW....",
    ".WWWWWWWWWWWW...",
    ".WWWWWWWWWWWW...",
    "..WWWWWWWWWWWW..",
    "...WWWWWWWWWW...",
    ".....WWWWWW.....",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
};

#endif
