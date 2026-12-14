#include "adventure.h"

const Product stock[STOCK_COUNT] = {
    [BACKPACK] = {"Advanced Backpack",12,PACK_PRIZE,
        "Hand-stitched from the hides of seven legendary beasts.\n\nApple capacity increased from 12 to 13."},
    [SHOES] = {"Running Shoes",24,SHOES_PRIZE,
        "Your walking speed has increased. Running speed remains unchanged."},
    [GRIP] = {"Sustained Grip",200,GLOVE_PRIZE,
        "Your finger has grown stronger."},
    [LICENCE] = {"Commercial Loading Licence",250,PERMIT_PRIZE,
        "Certified for continuous loading of Class A fruit."},
    [REVERSE_SHOES] = {"Running Shoes II",1000,SHOES_PRIZE,
        "At last, you can run at full speed without holding Shift.\n\nBackwards."}
};

bool owns_upgrade(const Game *g, Upgrade item) {
    switch (item) {
        case BACKPACK: return g->pack;
        case SHOES: return g->shoes;
        case GRIP: return g->grip;
        case LICENCE: return g->licence;
        case REVERSE_SHOES: return g->reverse_shoes;
        default: return false;
    }
}

bool buy_upgrade(Game *g, Upgrade item) {
    if ((unsigned)item>=STOCK_COUNT || owns_upgrade(g,item) || g->coins<stock[item].price) return false;
    switch (item) {
        case BACKPACK: g->pack=true; lesson_queue(g,19); break;
        case SHOES: g->shoes=true; break;
        case GRIP: g->grip=true; break;
        case LICENCE: g->licence=true; break;
        case REVERSE_SHOES: g->reverse_shoes=true; break;
        default: return false;
    }
    g->coins-=stock[item].price;
    g->dirty=true;
    return true;
}

Vector3 coin_spot(int slot) {
    return Vector3Add(landmark(ALTAR),Vector3Scale(facing(slot*2*PI/COIN_SPOTS),2.55f));
}

// A flight is shorter than one offering. Count the coin at its destination
// immediately so a save in midair never loses it or pays it twice.
void pay_tribute_coin(Game *g) {
    Vector3 d=Vector3Subtract(g->player,landmark(ALTAR));
    int front=(int)roundf(atan2f(d.x,-d.z)*COIN_SPOTS/(2*PI));
    int side=GetRandomValue(1,2)*(GetRandomValue(0,1) ? 1 : -1);
    g->coin_slot=(front+side+COIN_SPOTS)%COIN_SPOTS;
    g->coin_piles[g->coin_slot]++;
    g->coin_flight=.001f;
}

void coins_step(Game *g, float dt) {
    g->coin_flash=fmaxf(0,g->coin_flash-dt);
    if (g->coin_flight>0) {
        g->coin_flight+=dt/.68f;
        if (g->coin_flight>=1) g->coin_flight=0;
    }
    if (g->flight || g->drowning) return;
    for (int i=0;i<COIN_SPOTS;i++) {
        int landed=g->coin_piles[i]-(g->coin_flight>0 && i==g->coin_slot);
        if (landed<=0 || !near_point(g->player,coin_spot(i),.83f)) continue;
        g->coin_piles[i]-=landed;
        g->coins+=landed;
        g->coin_flash=.38f;
        g->cue=COIN;
        g->dirty=true;
    }
}
