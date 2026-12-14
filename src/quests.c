#include "adventure.h"
#include <stdio.h>
#include <string.h>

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

typedef struct { const char *text; Vector3 point; } Objective;

static Objective current(const Game *g) {
    Vector3 altar=landmark(ALTAR);
    if (g->won) return (Objective){"The kingdom is saved",altar};
    if (g->bridge_stage==LETTER_HELD) return (Objective){"Carry the letter to Bert",landmark(KEEPER)};
    if (g->gold) return (Objective){"Carry the relic to the altar",altar};
    if (g->fallen_gold) return (Objective){"Recover the golden apple",g->fruit[g->fallen_gold-1].pos};
    if (g->bridge_stage==LETTER_DOWN) return (Objective){"Pick up the letter",g->letter_pos};
    if (g->escort) return (Objective){"Walk Greg home",g->greg};
    if (g->bridge_stage==LETTER_WAITING) return (Objective){"Visit the windmill post office",landmark(MILL)};
    if ((g->bag || (at_cart(g) && g->cargo)) && at(g,ALTAR)) return (Objective){"Offer apples at the altar",altar};
    if (g->bag>=12+g->pack || g->cargo==CART_CAP) return (Objective){"Return to the altar",altar};
    if (!g->decree && !g->bag && !g->tribute) return (Objective){"Speak to the town crier",landmark(DECREE)};
    if (!g->pack) {
        if (g->coins>=stock[BACKPACK].price) return (Objective){"Visit the village shop",landmark(STALL)};
        if (!g->bag && !g->cargo)
            for (int i=0;i<COIN_SPOTS;i++)
                if (g->coin_piles[i]) return (Objective){"Collect the coins",coin_spot(i)};
    }
    if (g->tribute<12) {
        if (g->bag+g->tribute>=12) return (Objective){"Return to the altar",altar};
        int i=closest_apple(g,200);
        return (Objective){g->bag ? "Offer 12 apples at the altar" : "Find apples in the west",i>=0 ? g->fruit[i].pos : landmark(ORCHARD)};
    }
    if (!g->met_farmer) return (Objective){"Speak to the farmer",landmark(FARM)};
    if (!g->cart) return (Objective){"Find Greg by the east road",g->greg};
    if (!g->compass) return (Objective){"Inspect the village well",landmark(WELL)};
    if (!g->glove) return (Objective){"Climb the spiral mountain",landmark(SUMMIT)};
    if (g->bridge_stage!=BRIDGE_OPEN) return (Objective){"Speak to the bridge keeper",landmark(KEEPER)};
    if (!g->swim) return (Objective){"Take swimming lessons",landmark(SWIM)};
    if (!g->relic) return (Objective){"Reach the golden apple",landmark(RUINS)};
    if (!g->royal && g->tribute>=50) return (Objective){"Petition the king",landmark(CASTLE)};
    if (g->bag || g->cargo) return (Objective){"Deliver apples to the altar",altar};
    if (!g->royal) return (Objective){"Offer 50 for a royal audience",landmark(ORCHARD)};
    return (Objective){"Harvest the royal orchard",landmark(ROYAL)};
}

const char *objective(const Game *g) { return current(g).text; }
Vector3 destination(const Game *g) { return current(g).point; }

static void panel(Game *g, Modal modal, const char *speaker, const char *title, const char *message) {
    if (modal!=BOOK || g->modal!=BOOK) g->panel_open=0;
    if (g->modal==NONE) g->backdrop=0;
    g->closing=false;
    g->modal=modal;
    g->hold=g->dialogue_time=0;
    g->required_hold=(modal==TALK || modal==REWARD || modal==ENDING) ? .5f : 0;
    g->speaker=speaker;
    g->heading_text=title;
    g->message=message;
    g->cue=modal==REWARD || modal==ENDING ? TRIUMPH : PAGE;
}

static void reward(Game *g, enum Prize prize, const char *speaker, const char *title, const char *message) {
    g->prize=prize;
    g->ceremony=0;
    g->demon_time=0;
    panel(g,REWARD,speaker,title,message);
}

void lesson_queue(Game *g,int id) {
    if (!(g->lesson_mask & (1u<<id))) g->pending_lessons|=1u<<id;
}

static void lesson(Game *g,int id) {
    g->lesson_id=id;
    snprintf(g->lesson_name,sizeof g->lesson_name,"Tutorial %d of 147",id);
    panel(g,TUTORIAL,g->lesson_name,lesson_title(id),lesson_text(id));
    g->required_hold=id==5 ? 8 : (float)GetRandomValue(1,8);
}

void tutorial_open(Game *g) {
    lesson(g,1);
}

static void journal(Game *g) {
    static const char *const titles[]={
        "The levy of two thousand","The Shepherd of Fading Twilight","The hand that moves mountains",
        "A brief dominion over water","The fruit of the ancients","A petition most humble","The royal accounts"
    };
    static const char *const entries[]={
        ("Lo, the crown hath entrusted thee alone with the preservation of every living soul. Let two thousand fruits be laid upon the altar ere His Infernal Majesty groweth peckish.\n\n"
        "The levy is payable at the village altar in whole apples. Fractions shall be returned to the bearer."),
        "Lo, upon the weathered stones there abideth a venerable soul, whose many winters hath rendered infirm the instruments of his earthly passage. By thy steadfast companionship shall he once more behold the threshold of his ancestral dwelling.",
        "Ascend thou the winding road of the eastern mount. There lieth a gauntlet forged of the very mettle with which the first gods did rearrange the continents.",
        "Attend the mistress of the tide, that she may teach thee the ancient art by which all fish are spared the indignity of perishing in a pond.",
        "Seek ye the sun made flesh, borne aloft where once the southern temple stood. Bear it high above thy mortal brow and approach the altar in reverence.",
        "Whosoever wouldst partake of His Gracious Majesty's personal windfalls shall first have rendered unto the realm four dozen fruits, and a further two fruits."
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

static void open_shop(Game *g) {
    g->buying=false;
    panel(g,SHOP,"Morris","Village shop",NULL);
}

static void ask_review(Game *g) {
    // Column zero repeats on No, column one repeats on Yes.
    static const char *const questions[][2]={
        {"Did you understand everything?", "Would you like to read that again?"},
        {"Are you ready to proceed?", "Do you require any further explanation?"},
        {"Have you finished reading?", "Shall we go over that once more?"}
    };
    int roll=GetRandomValue(1,100);
    g->review_mode=roll<=45 ? REVIEW_ROW : roll<=75 ? REVIEW_COLUMN : roll<=85 ? REVIEW_WAIT : REVIEW_COUNT;
    g->yes_second=GetRandomValue(0,1);
    g->selected_second=false;
    g->repeat_yes=GetRandomValue(0,1);
    g->repetitions=1;
    g->reflection=(float)GetRandomValue(3,6);
    const char *question=questions[GetRandomValue(0,2)][g->repeat_yes];
    panel(g,REVIEW,"Department of Education","Are you quite sure?",question);
}

static bool repeat_requested(const Game *g) {
    if (g->review_mode==REVIEW_WAIT) return false;
    if (g->review_mode==REVIEW_COUNT) return g->repetitions>0;
    bool yes=g->selected_second==g->yes_second;
    return yes==g->repeat_yes;
}

static void finish_panel(Game *g) {
    g->closing=false;
    g->hold=g->required_hold=0;
    if (g->modal==BOOK) {
        g->modal=NONE;
        lesson_queue(g,10);
    } else if (g->modal==TUTORIAL || g->modal==REVIEW) {
        if (g->modal==TUTORIAL) {
            if (!g->repeats_left) { ask_review(g); return; }
            if (--g->repeats_left) { lesson(g,g->lesson_id); return; }
        } else if (repeat_requested(g)) {
            if (g->lesson_id!=25) lesson_queue(g,25);
            if (g->review_mode==REVIEW_COUNT) g->repeats_left=g->repetitions;
            lesson(g,g->lesson_id);
            return;
        }
        if (g->lesson_id==1) {
            g->tutorial=true;
            lesson_queue(g,16);
        }
        g->lesson_mask|=1u<<g->lesson_id;
        g->modal=NONE;
        g->dirty=true;
        g->lesson_delay=20;
    } else if (g->modal==TALK) {
        if (g->announcing) {
            g->announcing=false;
            panel(g,TALK,"Royal decree","The end is nigh",
                "The Demon King has demanded two thousand apples or he will kill us all. Please collect them as fast as you can.");
            g->dialogue_time=.72f;
            g->required_hold=2;
            return;
        }
        if (g->focus && near_point(g->subject,landmark(DECREE),.1f)) {
            g->decree=true;
            g->dirty=true;
            lesson_queue(g,15);
        }
        if (g->focus && g->bridge_stage==LETTER_HELD && near_point(g->subject,landmark(KEEPER),.1f)) {
            g->bridge_stage=BRIDGE_OPEN;
            g->dirty=true;
        }
        g->modal=NONE;
        if (g->focus) g->return_time=.42f;
        g->focus=false;
        if (g->grant) {
            g->grant=false;
            if (g->prize==SWIM_PRIZE) reward(g,SWIM_PRIZE,"Swimming lesson complete","Master of the Deep","You can now survive in water for three seconds.");
            else reward(g,PERMIT_PRIZE,"By royal assent","Orchard permit","The eastern garden gate is open.");
        }
    } else if (g->modal==SHOP) {
        if (g->buying) {
            const Product *item=&stock[g->shop_item];
            reward(g,item->prize,"Purchase complete",item->name,item->effect);
            g->dialogue_time=.72f;
        } else {
            g->modal=NONE;
            g->focus=false;
            g->return_time=.42f;
        }
    } else if (g->modal==REWARD && g->buying) {
        open_shop(g);
        g->dialogue_time=.72f;
    } else if (g->modal==REWARD || g->modal==ENDING) {
        g->modal=NONE;
        g->cue=PAGE;
    }
}

void modal_input(Game *g, Input input, float dt) {
    if (g->modal==REWARD) g->ceremony+=dt;
    if (g->modal==TALK || g->modal==SHOP) {
        g->dialogue_time+=dt;
        if (g->focus && !g->closing && g->dialogue_time<.72f) return;
    }
    if (g->closing) {
        g->panel_open=fmaxf(0,g->panel_open-dt/.16f);
        // Keep the background dimmed between two sheets of the same lesson.
        bool another=(g->modal==TUTORIAL && g->repeats_left!=1) ||
                     (g->modal==REVIEW && repeat_requested(g));
        if (!another) g->backdrop=g->panel_open;
        if (g->panel_open==0) finish_panel(g);
        return;
    }
    if (g->panel_open<1) {
        g->panel_open=fminf(1,g->panel_open+dt/.24f);
        g->backdrop=fmaxf(g->backdrop,g->panel_open);
        return;
    }
    if (g->modal==BOOK) {
        if (input.journal || input.use) g->closing=true;
        else if (input.choice) {
            g->book_page=(g->book_page+input.choice+7)%7;
            journal(g);
        }
    } else if (g->modal==SHOP) {
        if (input.vertical) {
            g->shop_item=(g->shop_item+input.vertical+STOCK_COUNT)%STOCK_COUNT;
            g->cue=PAGE;
        }
        if (input.use) {
            if (buy_upgrade(g,g->shop_item)) g->closing=g->buying=true;
            else g->cue=BUMP;
        }
    } else if (g->modal==REVIEW) {
        if (g->review_mode==REVIEW_WAIT) {
            if (input.use) {
                g->reflection+=2;
                g->cue=PAGE;
            }
            g->reflection=fmaxf(0,g->reflection-dt);
            g->closing=g->reflection<=0;
        } else {
            if (g->review_mode==REVIEW_COUNT) {
                g->repetitions=(int)Clamp(g->repetitions+input.choice,0,3);
            } else {
                int move=g->review_mode==REVIEW_COLUMN ? input.vertical : input.choice;
                if (move) g->selected_second=move>0;
            }
            g->closing=input.use;
        }
    } else {
        g->hold=input.held ? g->hold+dt : 0;
        g->closing=g->hold+.0001f>=g->required_hold;
    }
    if (g->closing && input.held) g->release_e=true;
}

// The hand animation and the loose fruit meet at the same point on the rim.
Vector3 offer_impact(const Game *g) {
    Vector3 p=landmark(ALTAR);
    if (g->miss_side) {
        float angle=atan2f(g->player.x-p.x,p.z-g->player.z)+g->miss_side*1.14f;
        p=Vector3Add(p,Vector3Scale(facing(angle),1.32f));
    }
    p.y=1.355f;
    return p;
}

// Commit a single delivery at impact. Closing mid-toss leaves it in its source.
static void deposit(Game *g) {
    bool relic=g->gold;
    if (relic) g->gold=false;
    else if (g->bag) g->bag--;
    else if (g->cargo) g->cargo--;
    else return;
    if (g->miss_side) {
        Vector3 p=offer_impact(g);
        Vector3 v=Vector3Subtract(p,landmark(ALTAR));
        v.y=.7f;
        apple_drop(g,p,v);
        if (relic) g->fallen_gold=g->count;
        g->miss_side=0;
        g->dirty=true;
        notify(g,BUMP,"Missed");
        return;
    }
    if (relic) g->relic=true;
    int previous=g->tribute++;
    pay_tribute_coin(g);
    if (g->tribute>=GOAL) {
        g->tribute=GOAL;
        g->won=true;
        g->demon_time=8;
        panel(g,ENDING,"The Demon King","The kingdom is saved",
            "Two thousand. Brilliant. The recipe says to peel them.\n\nOh, look at your face. I'm kidding. Go home. I'll do it.\n\nTHE END");
    } else if (g->tribute>=1900 && previous<1900) {
        g->demon_time=7;
        panel(g,TALK,"The Demon King","One small thing","I've just reread the recipe. It says pears.\n\nI'm fucking with you. Keep going.");
    } else if (g->tribute>=1000 && previous<1000)
        panel(g,TALK,"Royal accounting","Halfway there","We have finished counting the first thousand. Please place the next thousand in precisely the same place.");
    else if (g->tribute>=100 && previous<100) {
        g->demon_time=7;
        panel(g,TALK,"The Demon King","A personal message","A hundred already! That's five percent. I did the maths in my head while I was waiting.");
    } else notify(g,COIN,"Offered one apple");
    if (!previous && !(g->lesson_mask & (1u<<5))) g->first_offering=true;
    g->dirty=true;
}

// Commit the new stage on completion so a mid-lift save keeps the original location.
static void move_letter(Game *g) {
    if (g->bridge_stage==LETTER_HELD) {
        // Keep the envelope on reachable ground, even facing a wall or the river.
        g->letter_pos=g->player;
        g->letter_yaw=g->heading;
        for (int i=1;i<=5;i++) {
            Vector3 p=Vector3Add(g->player,Vector3Scale(facing(g->heading),.18f*i));
            p.y=ground_y(p.x,p.z);
            if (in_water(p.x,p.z) || fabsf(p.y-g->player.y)>.15f ||
                blocked(p.x,p.z,p.y,.38f,world_access(g))) break;
            g->letter_pos=p;
        }
    }
    g->letter_motion=.001f;
    g->pulling=g->jump=false;
    g->velocity=Vector3Zero();
    g->sprint=g->stride=0;
}

static void talk(Game *g, Landmark id) {
    if (id==DECREE || id==FARM || id==SWIM || id==CASTLE || id==KEEPER) focus_on(g,landmark(id));
    switch (id) {
    case STALL:
        focus_on(g,landmark(STALL));
        g->shop_item=0;
        open_shop(g);
        break;
    case DECREE:
        g->announcing=true;
        panel(g,TALK,"Oswald","Town crier",g->decree ?
            "You'd like me to read it again? Splendid. Nobody stayed for the second reading." :
            "You there. The King says everybody has to hear this. I did the whole square this morning and then he said individually.");
        break;
    case KEEPER:
        if (g->bridge_stage==LETTER_DOWN) {
            panel(g,TALK,"Bert","Bridge keeper","Has the post come yet? I'm expecting something from me.");
        } else if (g->bridge_stage==BRIDGE_CLOSED || g->bridge_stage==LETTER_WAITING) {
            g->bridge_stage=LETTER_WAITING;
            panel(g,TALK,"Bert","Bridge keeper","I can reopen it as soon as I receive written confirmation that it's closed. I posted it to myself on Monday. Would you mind picking it up for me?");
            lesson_queue(g,8);
        } else if (g->bridge_stage==LETTER_HELD) {
            panel(g,TALK,"Bert","Bridge keeper","Yes, that's my handwriting. And there's my signature. Good. That proves the bridge is closed. You can go across now.");
        } else panel(g,TALK,"Bert","Bridge keeper","I've written to myself to let me know it's open. I do hope it gets here before I go home.");
        break;
    case MILL:
        if (g->bridge_stage==LETTER_WAITING) {
            move_letter(g);
            g->lesson_delay=fmaxf(3,g->lesson_delay);
            lesson_queue(g,20);
            panel(g,TALK,"Post office","One undelivered letter","To Bert, Bridge Keeper, from Bert, Bridge Keeper.\n\nDelivery unsuccessful. Reason given by carrier: bridge closed.");
        } else panel(g,TALK,"Post office","Collection window","Please present a request for collection. Requests for collection are available on request.");
        break;
    case FARM:
        g->met_farmer=true;
        panel(g,TALK,"Elsie","The orchard keeper",g->cart ?
            "Dad's home, thanks. He says you stole his cart. He says that about everyone. Even the cart." :
            "Take all the apples you want. Would you walk Dad home? He went out to see if the road was still there. That was yesterday.");
        break;
    case SWIM:
        if (!g->swim) {
            g->swim=true;
            g->grant=true;
            g->prize=SWIM_PRIZE;
            panel(g,TALK,"Doris","Swimming instructor","Take a deep breath. Good. Now hold it. One, two, three. That's the end of the lesson.");
        } else panel(g,TALK,"Doris","Swimming instructor","The river takes four seconds to cross. I teach an advanced class on Thursdays. Today isn't Thursday.");
        break;
    case WELL:
        if (!g->compass) {
            g->compass=true;
            lesson_queue(g,21);
            reward(g,COMPASS_PRIZE,"Map improved","Compass",
                "The top of your map has always been west.");
        } else panel(g,TALK,"Well","Municipal transport","Express service to the orchard. All stops.");
        break;
    case SUMMIT:
        g->glove=true;
        reward(g,GLOVE_PRIZE,"Relic of unimaginable strength","Power Glove",
            "The five titans once wore this gauntlet to wrench the very mountains from the earth.\n\nYou can now shake apple trees.");
        break;
    case RUINS:
        g->gold=true;
        lesson_queue(g,22);
        g->pulling=false;
        reward(g,APPLE_PRIZE,"Priceless treasure","The Golden Apple",
            "The last fruit of the first tree. Every king since the beginning of recorded history has asked to hold it.");
        break;
    case CASTLE:
        if (g->tribute<50)
            panel(g,TALK,"His Majesty","The king",
                "When my father came to the throne there were two gates to the royal orchard. We used the one on the left. "
                "The other opened onto a ditch. I remember standing in that ditch with my brother, looking up at the gate. "
                "You could see daylight under it.\n\n"
                "Anyway, once you've offered fifty apples I'll let you in.");
        else if (!g->royal) {
            g->royal=true;
            g->harvest=0;
            g->grant=true;
            g->prize=PERMIT_PRIZE;
            panel(g,TALK,"His Majesty","The king",
                "Fifty already? My father had the ditch by the orchard filled in when I was nine. They brought the earth "
                "up from the river in a little green cart. I was allowed to sit in it on the way back down. "
                "Only on the empty trips, of course.\n\n"
                "There you are. You may use the royal orchard.");
        } else panel(g,TALK,"His Majesty","The king",
            "I asked my brother about that cart. He says it was blue. Well, the wheels were blue. I remember that "
            "perfectly well because I used to pick the paint off the spokes while they were loading it. "
            "I wrote to him on Thursday to say so.\n\n"
            "He's written back about the wheels. Nothing about the cart.");
        g->required_hold=2;
        break;
    case ROYAL:
        panel(g,TALK,"Royal notice","Private orchard","By order of His Majesty, all fallen fruit remains attached to the Crown.");
        break;
    default: break;
    }
}

typedef enum { NOTHING, DEPOSIT, PICK_UP, SPEAK, WALK, SHAKE, MOVE_LETTER, EAT } Action;
typedef struct { Action action; int id; const char *label; } Target;

static Target target(const Game *g) {
    if (g->bridge_stage==LETTER_HELD)
        return at(g,KEEPER) ? (Target){SPEAK,KEEPER,"Deliver"} : (Target){MOVE_LETTER,0,"Put down"};
    if (g->bridge_stage==LETTER_DOWN && !g->gold && near_point(g->player,g->letter_pos,1.65f))
        return (Target){MOVE_LETTER,0,"Lift"};
    if (g->fallen_gold && Vector3Distance(g->player,g->fruit[g->fallen_gold-1].pos)<1.85f)
        return (Target){PICK_UP,g->fallen_gold-1,"Lift"};
    if (at(g,ALTAR) && !g->won && (g->bag || g->gold || (at_cart(g) && g->cargo))) {
        // Step up to a loose apple to pick it up while still in offering range.
        if (!g->gold && g->bag<12+g->pack) {
            int i=closest_apple(g,1);
            if (i>=0) return (Target){PICK_UP,i,"Get"};
        }
        return (Target){DEPOSIT,0,"Offer"};
    }
    Vector3 shop=Vector3Subtract(g->player,landmark(STALL));
    if (fabsf(shop.x)<2.15f && shop.z>0 && shop.z<2.85f) return (Target){SPEAK,STALL,"Shop"};
    if (near_point(g->player,landmark(DECREE),2.05f)) return (Target){SPEAK,DECREE,"Talk"};
    if (near_point(g->player,g->greg,2.3f)) return (Target){WALK,0,"Talk"};
    if (at(g,RUINS) && !g->relic && !g->gold && !g->fallen_gold && g->player.y>4.8f) return (Target){SPEAK,RUINS,"Lift"};
    if (at(g,SUMMIT) && !g->glove) return (Target){SPEAK,SUMMIT,"Claim"};
    if (at(g,FARM)) return (Target){SPEAK,FARM,"Talk"};
    if (at(g,SWIM)) return (Target){SPEAK,SWIM,"Talk"};
    if (at(g,CASTLE)) return (Target){SPEAK,CASTLE,"Talk"};
    if (at(g,KEEPER)) return (Target){SPEAK,KEEPER,"Talk"};
    if (at(g,MILL) && !g->gold && g->bridge_stage!=LETTER_DOWN) return (Target){SPEAK,MILL,"Collect"};
    if (!g->royal && at(g,ROYAL)) return (Target){SPEAK,ROYAL,"Read"};
    int i=closest_apple(g,1.85f);
    if (i>=0 && !g->gold) return (Target){PICK_UP,i,"Get"};
    if (at(g,WELL)) return (Target){SPEAK,WELL,"Inspect"};
    for (int t=0;t<tree_count();t++)
        if (near_point(g->player,tree_pos(t),2.3f)) return (Target){SHAKE,t,"Shake"};
    if (g->bag && !g->gold) return (Target){EAT,0,"Eat"};
    return (Target){0};
}

void quest_prompt(Game *g) {
    g->prompt[0]=0;
    if (g->flight || g->drowning || g->letter_motion || g->eating || g->breath>=0 || !g->grounded || g->rest_progress) return;
    Target t=target(g);
    if (t.action) snprintf(g->prompt,sizeof g->prompt,"E %s",t.label);
    if (g->bridge_stage==LETTER_HELD) return;
    const char *other="";
    if (g->cart && !g->gold && (g->pulling || near_point(g->player,g->wagon,3))) {
        if (fabsf(g->tilt)>1) other="R Right";
        else if (g->bag && g->cargo<CART_CAP) {
            if (g->licence) other=g->pulling ? "Q Hold to load|R Release" : "Q Hold to load|R Pull";
            else other=g->pulling ? "Q Load|R Release" : "Q Load|R Pull";
        }
        else other=g->pulling ? "R Release" : "R Pull";
    } else if (g->compass && !g->gold && (at(g,WELL)||at(g,ORCHARD))) other="T Travel";
    if (!t.action && !*other) other="J Journal";
    if (*other) {
        size_t n=strlen(g->prompt);
        snprintf(g->prompt+n,sizeof g->prompt-n,"%s%s",n ? "|" : "",other);
    }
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
    bool carrying=g->bridge_stage==LETTER_HELD;
    if (!g->grounded || g->breath>=0) return;
    if (g->licence && input.loading && !g->bend && g->bag && g->cargo<CART_CAP) input.load=true;
    if (!carrying) cart_input(g,input);
    if (input.travel && !carrying && g->compass && !g->gold && !g->pulling && (at(g,WELL)||at(g,ORCHARD))) {
        g->safe=g->player;
        lesson_queue(g,23);
        g->flight=at(g,WELL) ? 1 : -6;
        g->velocity=Vector3Zero();
        notify(g,COIN,"Express service departing immediately.");
        return;
    }
    bool auto_pick=input.held && g->grip;
    if (g->bend>0 || (!input.use && !auto_pick)) return;
    Target t=target(g);
    if (!input.use && (t.action!=PICK_UP || g->bag>=12+g->pack)) return;
    switch (t.action) {
    case EAT: {
        g->eating=.001f;
        if (!g->demon_time) g->notice_time=0;
        float angle=g->yaw-g->heading;
        angle=atan2f(sinf(angle),cosf(angle));
        g->snack_turn=copysignf(fmaxf(0,2.42f-fabsf(angle)),angle);
        g->velocity=Vector3Zero();
        g->stride=g->sprint=0;
        g->jump=false;
        break;
    }
    case MOVE_LETTER: move_letter(g); break;
    case PICK_UP:
        if (g->bag>=12+g->pack && t.id+1!=g->fallen_gold) {
            g->reject=.001f;
            g->rejected=t.id;
            g->jump=false;
            g->velocity=Vector3Zero();
            g->stride=0;
            notify(g,BUMP,"Bag is full");
            lesson_queue(g,6);
            break;
        }
        g->picked=t.id;
        g->pickup=.001f;
        g->velocity=Vector3Zero();
        g->stride=0;
        g->jump=false;
        break;
    case DEPOSIT:
        // Roll once per throw. A normal apple already occupies an inventory slot.
        g->miss_side=0;
        if (GetRandomValue(1,10)==1 && g->count+g->bag+g->cargo+g->gold<=MAX_FRUIT)
            g->miss_side=GetRandomValue(0,1) ? 1 : -1;
        g->offer=.001f;
        g->jump=false;
        g->velocity=Vector3Zero();
        g->stride=0;
        break;
    case SPEAK: talk(g,(Landmark)t.id); break;
    case WALK:
        focus_on(g,g->greg);
        if (!g->cart && !g->escort) {
            g->escort=g->met_farmer=true;
            g->greg_step=1;
            panel(g,TALK,"Greg","Could you walk me home?","You can have my cart. I used to walk home in ten minutes. Nine if I didn't have to explain anything.");
        } else panel(g,TALK,"Greg","One more thing",ramble(g));
        break;
    case SHAKE:
        if (!g->glove) {
            notify(g,BUMP,"The tree did not move.");
            lesson_queue(g,27);
            break;
        }
        if (g->shake>0 || g->gold) break;
        g->shaking_tree=t.id;
        g->shake=1;
        g->shakes++;
        lesson_queue(g,11);
        if (g->shakes%10==0 && g->count+g->cargo+g->bag<MAX_FRUIT) {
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
    if (!g->escort || greg_excess_cm(g)) return;
    g->rest=fmaxf(0,g->rest-dt);
    g->ramble-=dt;
    if (g->ramble<=0) {
        if (g->greg_line==3 || g->greg_line==9) {
            bool soil=g->greg_line==3;
            g->greg_line++;
            g->rest=2.1f;
            g->ramble=5;
            focus_on(g,g->greg);
            panel(g,TALK,"Greg",soil ? "About that soil" : "Now, where was I?",
                soil ? "I took a jar of that soil to the council in 1983. Fellow at the desk said, 'That's brown.' I said, 'Hold it by the window.' So he did. We stood there until about quarter past four. Then he said, 'I see what you mean.'"
                     : "My sister used to put a saucer under the soap. Then one Christmas we got her a proper soap dish. Do you know what she did? Put the soap dish on the saucer. I still think about that when I wash my hands.");
            g->required_hold=2;
            return;
        }
        if (g->greg_line%4==2) {
            g->rest=4.5f;
            lesson_queue(g,12);
        }
        g->bubble=ramble(g);
        g->bubble_time=3.35f;
        g->ramble=3.6f;
    }
    if (g->rest>0) return;
    Vector3 next=greg_point(g->greg_step);
    g->greg_yaw=atan2f(next.x-g->greg.x,g->greg.z-next.z);
    g->greg=Vector3MoveTowards(g->greg,next,dt*.58f);
    if (near_point(g->greg,next,.05f) && ++g->greg_step==greg_count()) {
        g->cart=true;
        g->escort=false;
        g->dirty=true;
        reward(g,CART_PRIZE,"The Shepherd of Fading Twilight","Greg's apple cart",
            "Greg bought this cart in 1962. The man who sold it to him was facing the other way.");
    }
}

void quest_step(Game *g,float dt) {
    if (g->eating>0) {
        float before=g->eating;
        g->eating+=dt/5;
        for (int i=0;i<3;i++) {
            float bite=bite_time(i);
            if (before<bite && g->eating>=bite) {
                g->cue=CRUNCH;
                if (!i) {
                    g->bag--;
                    g->eaten++;
                    g->dirty=true;
                }
            }
        }
        if (g->eating>=1) {
            g->eating=0;
            notify(g,SILENT,g->eaten==100 ? "Achievement: An honest mistake" : "Ate one apple");
            lesson_queue(g,4);
        }
        return;
    }
    if (g->letter_motion>0) {
        bool lift=g->bridge_stage!=LETTER_HELD;
        g->letter_motion+=dt/(lift ? 1.35f : .8f);
        if (g->letter_motion>=1) {
            g->letter_motion=0;
            g->bridge_stage=lift ? LETTER_HELD : LETTER_DOWN;
            g->dirty=true;
            g->cue=lift ? PANT : BUMP;
        }
        return;
    }
    if (g->pickup>0) {
        g->pickup+=dt/.72f;
        if (g->pickup>=1) {
            g->pickup=0;
            bool relic=g->picked+1==g->fallen_gold;
            apple_remove(g,g->picked);
            g->dirty=true;
            if (relic) {
                g->gold=true;
                g->pulling=false;
                notify(g,PICK,"Got one apple");
                return;
            }
            g->bag++;
            notify(g,PICK,"Got one apple");
            if (!g->tutorial) tutorial_open(g);
            else if (g->bag==2) lesson_queue(g,17);
        }
        return;
    }
    if (g->offer>0) {
        g->offer+=dt/.82f;
        if (g->offer>=1) { g->offer=0; deposit(g); }
        return;
    }
    if (g->first_offering && (!g->coin_flight || g->tribute>1)) {
        g->first_offering=false;
        lesson(g,5);
        return;
    }
    g->bubble_time=fmaxf(0,g->bubble_time-dt);
    g->lesson_delay=fmaxf(0,g->lesson_delay-dt);
    g->still=Vector3LengthSqr(g->velocity)<.01f ? g->still+dt : 0;
    if (g->still>22) lesson_queue(g,14);
    if (g->pulling) lesson_queue(g,7);
    if (g->player.z<RIVER_NORTH) lesson_queue(g,13);
    if (!g->won && g->pending_lessons && g->lesson_delay<=0 && !g->flight && g->grounded && !g->bend && !g->sprint && !g->demon_time && !g->notice_time) {
        for (int id=2;id<=LESSON_COUNT;id++) {
            if (!(g->pending_lessons & (1u<<id))) continue;
            g->pending_lessons &= ~(1u<<id);
            lesson(g,id);
            return;
        }
    }
    escort(g,dt);
    g->demon_time=fmaxf(0,g->demon_time-dt);
    if (g->won) return;
    g->visit-=dt;
    if (g->visit<=0 && g->notice_time<=0 && !g->escort && g->modal==NONE) {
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
