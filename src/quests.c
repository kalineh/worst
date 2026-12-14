#include "adventure.h"
#include <stdio.h>

static int closest_apple(const Game *g, float range) {
    int best=-1;
    for (int i=0;i<g->count;i++) {
        float d=Vector3Distance(g->player,g->fruit[i].pos);
        if (d<range) { range=d; best=i; }
    }
    return best;
}

static bool at(const Game *g, Landmark id) {
    return near_point(g->player,landmark(id),id==ALTAR ? 2.8f : 2.25f);
}

static bool at_cart(const Game *g) {
    return g->cart && near_point(g->wagon,landmark(ALTAR),5);
}

const char *objective(const Game *g) {
    if (g->won) return "The kingdom is saved";
    if (g->gold) return "Carry the relic to the altar";
    if (g->escort) return "Walk Greg home";
    if (g->bag>=12+g->pack || (!g->pack && g->bag+g->tribute>=12) || g->cargo==CART_CAP)
        return "Return to the altar";
    if (!g->pack) return "Offer 12 apples at the altar";
    if (!g->met_farmer) return "Speak to the farmer";
    if (!g->cart) return "Find Greg by the east road";
    if (!g->compass) return "Inspect the village well";
    if (!g->glove) return "Climb the spiral mountain";
    if (!g->swim) return "Take swimming lessons";
    if (!g->relic) return "Reach the golden apple";
    if (!g->royal && g->tribute>=50) return "Petition the king";
    if (!g->royal) return "Offer 50 for a royal audience";
    if (g->bag || g->cargo) return "Deliver apples to the altar";
    return "Harvest the royal orchard";
}

Vector3 destination(const Game *g) {
    if (g->won || g->gold) return landmark(ALTAR);
    if (g->escort) return g->greg;
    if (g->bag>=12+g->pack || (!g->pack && g->bag+g->tribute>=12) || g->cargo==CART_CAP)
        return landmark(ALTAR);
    if (!g->pack) {
        int apple=closest_apple(g,200);
        if (apple>=0) return g->fruit[apple].pos;
        return landmark(ORCHARD);
    }
    if (!g->met_farmer) return landmark(FARM);
    if (!g->cart) return g->greg;
    if (!g->compass) return landmark(WELL);
    if (!g->glove) return landmark(SUMMIT);
    if (!g->swim) return landmark(SWIM);
    if (!g->relic) return landmark(RUINS);
    if (!g->royal && g->tribute>=50) return landmark(CASTLE);
    if (g->bag || g->cargo) return landmark(ALTAR);
    return landmark(g->royal ? ROYAL : ORCHARD);
}

static void panel(Game *g, Modal modal, const char *speaker, const char *title, const char *message) {
    g->modal=modal;
    g->speaker=speaker;
    g->heading_text=title;
    g->message=message;
    g->cue=modal==REWARD || modal==ENDING ? TRIUMPH : PAGE;
}

void tutorial_open(Game *g) {
    g->hold=0;
    panel(g,TUTORIAL,"Tutorial 1 of 147","Understanding the Apple Counter",
        "You have acquired an apple. Please take this opportunity to acquaint yourself with the Apple Counter, "
        "an on-screen numerical representation of the number of apples presently in your possession.\n\n"
        "Upon the successful acquisition of one (1) apple, the number displayed by the Apple Counter will "
        "increase by one (1). For instance, if you possess zero (0) apples and obtain one (1) apple, you will "
        "observe that the Apple Counter, which previously read zero (0), now reads one (1).\n\n"
        "This principle also applies to subsequent apples. An apple which you can see but have yet to acquire "
        "is, for counting purposes, somebody else's apple. Looking at an apple twice does not constitute "
        "acquiring it twice.\n\n"
        "To determine how many apples you have, consult the Apple Counter.");
}

static void journal(Game *g) {
    static const char *const titles[]={
        "The levy of two thousand","The Shepherd of Fading Twilight","The hand that moves mountains",
        "A brief dominion over water","The fruit of the ancients","A petition most humble","The royal accounts"
    };
    static const char *const entries[]={
        ("Lo, the crown hath entrusted thee alone with the preservation of every living soul. Let two thousand fruits be laid upon the altar ere His Infernal Majesty groweth peckish.\n\n"
        "Pick up apples with E. Offer them at the village altar. The western orchard grows more every 24 seconds."),
        "Lo, upon the weathered stones there abideth a venerable soul, whose many winters hath rendered infirm the instruments of his earthly passage. By thy steadfast companionship shall he once more behold the threshold of his ancestral dwelling.\n\nEscort Greg. Find him east of the altar. Stay within earshot.",
        "Ascend thou the winding road of the eastern mount. There lieth a gauntlet forged of the very mettle with which the first gods did rearrange the continents.\n\nEnter on the west side of the mountain. Follow the path clockwise. Take the Power Glove.",
        "Attend the mistress of the tide, that she may teach thee the ancient art by which all fish are spared the indignity of perishing in a pond.\n\nSpeak to the instructor on the near bank, west of the closed bridge. Inspect the village well for map improvements.",
        "Seek ye the sun made flesh, borne aloft where once the southern temple stood. Bear it high above thy mortal brow and approach the altar in reverence.\n\nStart at the lowest column in the south. Run east. Tap Shift repeatedly and jump with Space near each edge.",
        "Whosoever wouldst partake of His Gracious Majesty's personal windfalls shall first have rendered unto the realm four dozen fruits, and a further two fruits.\n\nOffer 50 apples. Cross the river by the western bridge. Speak to the king at the castle for access to the royal orchard."
    };
    static const char *const pages[]={"I / VII","II / VII","III / VII","IV / VII","V / VII","VI / VII","VII / VII"};
    snprintf(g->copy,sizeof g->copy,
        "Apples offered    %d / 2,000\nApples eaten    %d\nDrownings    %d\nDistance in reverse    %.0f m\nTrees shaken    %d\n\n"
        "Backpack   %d     Glove   %s     Swimming   %s\nCart   %s     Relic delivered   %s     Royal writ   %s",
        g->tribute,g->eaten,g->deaths,g->backwards,g->shakes,12+g->pack,g->glove?"Yes":"No",
        g->swim?"3 sec":"No",g->cart?"Yes":"No",g->relic?"Yes":"No",g->royal?"Yes":"No");
    int i=g->book_page;
    panel(g,BOOK,pages[i],titles[i],i==6 ? g->copy : entries[i]);
}

void modal_input(Game *g, Input input, float dt) {
    if (g->modal==BOOK) {
        if (input.journal || input.use) g->modal=NONE;
        else if (input.choice) {
            g->book_page=(g->book_page+input.choice+7)%7;
            journal(g);
        }
    } else if (g->modal==TUTORIAL) {
        g->hold=input.held ? g->hold+dt : 0;
        if (g->hold>=7.999f) {
            g->hold=8;
            g->repeat=true;
            panel(g,REVIEW,"Department of Education","Are you quite sure?","Would you like to review this information again?");
        }
    } else if (g->modal==REVIEW) {
        if (input.choice) g->repeat=!g->repeat;
        if (input.use) {
            if (g->repeat) tutorial_open(g);
            else { g->tutorial=true; g->modal=NONE; g->dirty=true; }
        }
    } else if (input.use) {
        g->modal=NONE;
        g->cue=PAGE;
    }
}

static void offer(Game *g) {
    int delivered=g->bag+(at_cart(g) ? g->cargo : 0);
    if (g->gold) {
        g->gold=false;
        g->relic=true;
        delivered=1;
    } else if (delivered) {
        g->bag=0;
        if (at_cart(g)) g->cargo=0;
    } else {
        panel(g,TALK,"Royal decree","The end is nigh",
            "We need 2,000 apples or the Demon King will kill us all. Drop them here. The first twelve qualify you for a larger bag. Please hurry.");
        return;
    }
    g->tribute+=delivered;
    if (g->tribute>=GOAL) {
        g->tribute=GOAL;
        g->won=true;
        g->demon_time=8;
        panel(g,ENDING,"The Demon King","The kingdom is saved",
            "Two thousand. Brilliant. The recipe says to peel them.\n\nOh, look at your face. I'm kidding. Go home. I'll do it.\n\nTHE END");
    } else if (g->tribute>=12 && !g->pack) {
        g->pack=true;
        panel(g,REWARD,"Maximum upgrade","Advanced Backpack",
            "Hand-stitched from the hides of seven legendary beasts.\n\nApple capacity increased from 12 to 13.");
    } else if (g->tribute>=36 && !g->shoes) {
        g->shoes=true;
        panel(g,REWARD,"Royal athletics programme","Running Shoes","Your walking speed has increased. Running speed remains unchanged.");
    } else notify(g,COIN,"Altar   +%d   |   %d / 2,000",delivered,g->tribute);
    g->dirty=true;
}

static void talk(Game *g, Landmark id) {
    switch (id) {
    case FARM:
        g->met_farmer=true;
        panel(g,TALK,"Elsie","The orchard keeper",g->cart ?
            "Dad's home, thanks. He says you stole his cart. He says that about everyone. Even the cart." :
            "Take all the apples you want. Could you walk Dad home? He's by the east road. He'll give you his cart. Don't ask about the soil.");
        break;
    case SWIM:
        if (!g->swim) {
            g->swim=true;
            panel(g,REWARD,"Swimming lesson complete","Master of the Deep",
                "Take a deep breath. Good. Hold it.\n\nYou can now survive in water for three seconds.");
        } else panel(g,TALK,"Doris","Swimming instructor","The river takes four seconds to cross. I teach an advanced class on Thursdays. Today isn't Thursday.");
        break;
    case WELL:
        if (!g->compass) {
            g->compass=true;
            panel(g,REWARD,"Map improved","Compass",
                "The top of your map has always been west.\n\nFast travel unlocked. Press T beside this well or in the centre of the western orchard.");
        } else panel(g,TALK,"Well","Municipal transport","Express service to the orchard. All stops. Press T at the well to depart.");
        break;
    case SUMMIT:
        g->glove=true;
        panel(g,REWARD,"Relic of unimaginable strength","Power Glove",
            "The five titans once wore this gauntlet to wrench the very mountains from the earth.\n\nYou can now shake apple trees.");
        break;
    case RUINS:
        g->gold=true;
        g->pulling=false;
        panel(g,REWARD,"Priceless treasure","The Golden Apple",
            "The last fruit of the first tree. Bear it above your head until you reach the altar. Leave both hands free for the duration of the miracle.");
        break;
    case CASTLE:
        if (g->tribute<50)
            panel(g,TALK,"His Majesty","The king","I can get you into the royal orchard. First, prove you can get 50 apples without access to the royal orchard.");
        else if (!g->royal) {
            g->royal=true;
            g->harvest=0;
            panel(g,REWARD,"By royal assent","Orchard permit","The eastern garden gate is open. There are sixty apples on the ground and a perfectly good road. You deserve this.");
        } else panel(g,TALK,"His Majesty","The king","I've done everything in my power. I signed a piece of paper. I had to get up to find a pen.");
        break;
    case ROYAL:
        panel(g,TALK,"Royal notice","Private orchard","Access requires written permission from His Majesty. Ask him in person at the castle to the west.");
        break;
    default: break;
    }
}

typedef enum { NOTHING, DEPOSIT, PICK_UP, SPEAK, WALK, SHAKE, BRIDGE } Action;
typedef struct { Action action; int id; const char *label; } Target;

static Target target(const Game *g) {
    if (at(g,ALTAR) && !g->won && (g->bag || g->gold || (at_cart(g) && g->cargo)))
        return (Target){DEPOSIT,0,g->gold ? "Offer the Golden Apple" : "Offer apples"};
    if (near_point(g->player,g->greg,2.3f)) return (Target){WALK,0,"Talk to Greg"};
    if (at(g,RUINS) && !g->relic && !g->gold && g->player.y>4.8f) return (Target){SPEAK,RUINS,"Lift the Golden Apple"};
    if (at(g,SUMMIT) && !g->glove) return (Target){SPEAK,SUMMIT,"Claim the ancient relic"};
    if (at(g,FARM)) return (Target){SPEAK,FARM,"Talk to Elsie"};
    if (at(g,SWIM)) return (Target){SPEAK,SWIM,"Swimming lessons"};
    if (at(g,CASTLE)) return (Target){SPEAK,CASTLE,"Petition the king"};
    if (!g->royal && at(g,ROYAL)) return (Target){SPEAK,ROYAL,"Read the gate notice"};
    int i=closest_apple(g,1.85f);
    if (i>=0 && !g->gold && g->bag<12+g->pack) return (Target){PICK_UP,i,"Pick up apple"};
    if (at(g,WELL)) return (Target){SPEAK,WELL,"Inspect the well"};
    if (at(g,ALTAR) && !g->won) return (Target){DEPOSIT,0,"Read the decree"};
    if (fabsf(g->player.x)<3 && fabsf(g->player.z+32)<5) return (Target){BRIDGE,0,"Inspect bridge"};
    for (int t=0;t<tree_count();t++)
        if (near_point(g->player,tree_pos(t),2.3f)) return (Target){SHAKE,t,"Shake tree"};
    return (Target){0};
}

void quest_prompt(Game *g) {
    Target t=target(g);
    const char *other="";
    if (g->cart && near_point(g->player,g->wagon,3))
        other=g->pulling ? "Q  Load    R  Release" : fabsf(g->tilt)>1 ? "R  Right cart" : "Q  Load    R  Pull cart";
    else if (g->compass && (at(g,WELL)||at(g,ORCHARD))) other="T  Fast travel";
    else if (g->bag==12+g->pack) other="Bag full";
    if (g->flight) snprintf(g->prompt,sizeof g->prompt,"Fast travel in progress");
    else if (t.action) snprintf(g->prompt,sizeof g->prompt,"E  %s%s%s",t.label,*other ? "     " : "",other);
    else snprintf(g->prompt,sizeof g->prompt,"%s",other);
}

static const char *const monologues[]={
    "They resurfaced this road in May. Or was it the other May?",
    "See that soil? You'd call it brown. That's where you'd be wrong.",
    "I've got to stop. My good knee's started doing the bad one.",
    "My neighbour had a pear once. Kept it in a drawer.",
    "You know who'd know the year? Alan. Dead now, of course.",
    "There used to be a gate here. Same fence. Different gate.",
    "Give me a minute. I need both hands to show you how wide it was.",
    "The trick with porridge is to start on Tuesday.",
    "I knew a fellow with two left boots. Two right ones as well.",
    "Hang on. I'm trying to remember if I've told you this.",
    "We had a stool with a very similar grain. Three legs. Then two.",
    "You don't see a lot of that particular shade of string anymore.",
    "That reminds me. Nothing to do with that. Where was I?",
    "In my day the walk home was uphill both ways. Council fixed it.",
    "I bought this stick off a man who'd finished walking.",
    "I once waited here so long I forgot which way I was going."
};

static const char *ramble(Game *g) {
    return monologues[g->greg_line++ % (sizeof monologues/sizeof *monologues)];
}

void quest_input(Game *g, Input input) {
    if (input.journal) { journal(g); return; }
    if (input.eat && g->bag && !g->gold) {
        g->bag--;
        g->eaten++;
        notify(g,CRUNCH,g->eaten==100 ? "Achievement: An honest mistake" : "Ate an apple. Health was already full.");
        g->dirty=true;
        return;
    }
    if (!g->grounded || g->breath>=0) return;
    cart_input(g,input);
    if (input.travel && g->compass && !g->gold && !g->pulling && (at(g,WELL)||at(g,ORCHARD))) {
        g->flight=at(g,WELL) ? 1 : -6;
        g->velocity=Vector3Zero();
        notify(g,COIN,"Express service departing immediately.");
        return;
    }
    if (!input.use || g->bend>0) return;
    Target t=target(g);
    switch (t.action) {
    case PICK_UP:
        apple_remove(g,t.id);
        g->bag++;
        g->bend=.36f;
        notify(g,PICK,"Apple +1   |   %d / %d",g->bag,12+g->pack);
        if (!g->tutorial) tutorial_open(g);
        break;
    case DEPOSIT: offer(g); break;
    case SPEAK: talk(g,(Landmark)t.id); break;
    case WALK:
        if (!g->cart && !g->escort) {
            g->escort=g->met_farmer=true;
            g->greg_step=1;
            panel(g,TALK,"Greg","Could you walk me home?","I'll give you my cart. Stay close. My legs aren't what they were. Funny thing about legs, actually.");
        } else panel(g,TALK,"Greg","One more thing",ramble(g));
        break;
    case BRIDGE:
        panel(g,TALK,"Department of crossings","Closed for maintenance","We are currently maintaining the closure. Please use the bridge to the west.");
        break;
    case SHAKE:
        if (!g->glove) { notify(g,BUMP,"You need the Power Glove from the mountain."); break; }
        if (g->shake>0 || g->gold) break;
        g->shaking_tree=t.id;
        g->shake=1;
        g->shakes++;
        if (g->shakes%10==0 && g->count+g->cargo<MAX_FRUIT) {
            Vector3 p=Vector3Lerp(tree_pos(t.id),g->player,.75f);
            p.y+=3;
            apple_drop(g,p,Vector3Zero());
            notify(g,TRIUMPH,"A miracle! One apple.");
        } else notify(g,BUMP,"The tree shook.");
        break;
    case NOTHING: return;
    }
    g->dirty=true;
}

static void escort(Game *g,float dt) {
    if (!g->escort || !near_point(g->player,g->greg,7)) return;
    g->rest=fmaxf(0,g->rest-dt);
    g->ramble-=dt;
    if (g->ramble<=0) {
        if (g->greg_line%4==2) g->rest=4.5f;
        notify(g,PAGE,"Greg: %s",ramble(g));
        g->ramble=3.6f;
    }
    if (g->rest>0) return;
    Vector3 next=greg_point(g->greg_step);
    g->greg_yaw=atan2f(next.x-g->greg.x,g->greg.z-next.z);
    g->greg=Vector3MoveTowards(g->greg,next,dt*.79f);
    if (near_point(g->greg,next,.05f) && ++g->greg_step==greg_count()) {
        g->cart=true;
        g->escort=false;
        g->dirty=true;
        panel(g,REWARD,"The Shepherd of Fading Twilight","Greg's apple cart",
            "It's yours. It's just west of the house. Press R to pull or release it, Q to load one apple. Steering is reversed. The brakes were on the other cart.");
    }
}

void quest_step(Game *g,float dt) {
    escort(g,dt);
    g->demon_time=fmaxf(0,g->demon_time-dt);
    if (g->won) return;
    g->visit-=dt;
    if (g->visit<=0 && g->notice_time<=0 && g->modal==NONE) {
        static const char *const lines[]={
            "Demon King: Where are my fucking apples?",
            "Demon King: Just checking in. How are the apples coming along?",
            "Demon King: Do I have to come down there and count them myself?",
            "Demon King: I can see you eating them.",
            "Demon King: The oven's been on for three hours."
        };
        int i=g->chatter++%5;
        if (i==3 && !g->eaten) i=1;
        notify(g,GROWL,"%s",lines[i]);
        g->notice_time=g->demon_time=5;
        g->visit=105;
    }
}
