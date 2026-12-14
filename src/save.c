#include "adventure.h"
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
__declspec(dllimport) int __stdcall MoveFileExA(const char *,const char *,unsigned long);
#endif

enum { SAVE_V1=offsetof(Game,lesson_mask)-offsetof(Game,player),
       SAVE_V2=offsetof(Game,fallen_gold)-offsetof(Game,player), SAVE_V3=SAVE_V2+sizeof(int),
       SAVE_V4=offsetof(Game,letter_pos)-offsetof(Game,player),
       SAVE_SIZE=offsetof(Game,letter_yaw)-offsetof(Game,player)+sizeof(float) };

static size_t payload_size(unsigned version) {
    return version==1 ? SAVE_V1 : version==2 ? SAVE_V2 : version==3 ? SAVE_V3 :
           version==4 ? SAVE_V4 : SAVE_SIZE;
}
typedef struct {
    unsigned version, checksum;
    char name[64];
    unsigned char bytes[SAVE_SIZE];
} Save;

static unsigned checksum(const Save *s) {
    unsigned hash=2166136261u;
    for (size_t i=0;i<payload_size(s->version);i++) hash=(hash^s->bytes[i])*16777619u;
    return hash;
}

static bool save_file(Game *g,bool manual) {
    if (!g->save_dir || g->page==TITLE) return false;
    Save s={.version=5};
    memcpy(s.bytes,&g->player,SAVE_SIZE);
    // A traveller can pass through scenery. Resume at the departure point.
    if (g->flight || g->drowning) memcpy(s.bytes,&g->safe,sizeof g->safe);
    s.checksum=checksum(&s);
    if (manual) snprintf(s.name,sizeof s.name,"%s",g->save_name);
    char path[1024],tmp[1032];
    snprintf(path,sizeof path,"%s/%s.bin",g->save_dir,manual?"manual":"autosave");
    snprintf(tmp,sizeof tmp,"%s.tmp",path);
    FILE *f=fopen(tmp,"wb");
    if (!f) return false;
    bool ok=fwrite(&s,1,sizeof s,f)==sizeof s;
    if (fclose(f)!=0 || !ok) return false;
#ifdef _WIN32
    return MoveFileExA(tmp,path,1|8)!=0; // Replace the old file only after closing the new one.
#else
    return rename(tmp,path)==0;
#endif
}

void game_save(Game *g) {
    if (!g->save_dir || g->page==TITLE) return;
    if (save_file(g,false)) g->has_save=true;
    else notify(g,BUMP,"Autosave failed. Check the save folder.");
    g->dirty=false;
    g->autosave=0;
}

void save_update(Game *g,float dt) {
    if (g->page!=PLAY || !g->save_dir || g->free_camera) return;
    g->autosave+=dt;
    if (g->autosave>=10 || (g->dirty && g->autosave>=1)) game_save(g);
}

static bool read_slot(Game *g,bool manual,bool restore) {
    if (!g->save_dir) return false;
    char path[1024];
    snprintf(path,sizeof path,"%s/%s.bin",g->save_dir,manual?"manual":"autosave");
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    Save s={0};
    size_t bytes=fread(&s,1,sizeof s,f);
    bool valid=bytes==offsetof(Save,bytes)+payload_size(s.version) && fgetc(f)==EOF;
    fclose(f);
    if (!valid || (s.version<1 || s.version>5) || s.checksum!=checksum(&s)) return false;
    Game loaded={0};
    memcpy(&loaded.player,s.bytes,SAVE_SIZE);
    if (loaded.count<0 || loaded.cargo<0 || loaded.cargo>CART_CAP || loaded.count>MAX_FRUIT-loaded.cargo ||
        loaded.fallen_gold<0 || loaded.fallen_gold>loaded.count || (loaded.fallen_gold && (loaded.gold || loaded.relic)) ||
        loaded.bag<0 || loaded.bag>13 || loaded.tribute<0 || loaded.tribute>GOAL ||
        loaded.greg_step<0 || (loaded.escort && loaded.greg_step>=greg_count()) ||
        !isfinite(loaded.player.x) || !isfinite(loaded.player.y) || !isfinite(loaded.player.z)) return false;
    if (loaded.bridge_stage>LETTER_DOWN || !isfinite(loaded.letter_yaw) ||
        !isfinite(loaded.letter_pos.x) || !isfinite(loaded.letter_pos.y) || !isfinite(loaded.letter_pos.z)) return false;
    int unspent=loaded.coins;
    if (unspent<0 || unspent>GOAL) return false;
    for (int i=0;i<COIN_SPOTS;i++) {
        if (loaded.coin_piles[i]<0 || loaded.coin_piles[i]>GOAL-unspent) return false;
        unspent+=loaded.coin_piles[i];
    }
    if (manual) snprintf(g->manual_name,sizeof g->manual_name,"%.63s",s.name);
    if (!restore) return true;
    game_title(g);
    memcpy(&g->player,s.bytes,SAVE_SIZE);
    g->page=PLAY;
    if (s.version<4) {
        // Credit earlier deliveries, treating old automatic upgrades as paid for.
        g->grip=g->tribute>=250;
        g->licence=g->tribute>=500;
        g->reverse_shoes=g->tribute>=1500;
        g->coins=g->tribute;
        for (int i=0;i<STOCK_COUNT;i++)
            if (owns_upgrade(g,i)) g->coins-=stock[i].price;
        if (g->coins<0) g->coins=0;
    }
    // Earlier saves allowed passage over a second bridge. Keep those players
    // on the far bank from being stranded by the new closure.
    if (s.version==1) {
        g->bridge_stage=(g->player.z<RIVER_SOUTH || g->royal || g->swim) ? BRIDGE_OPEN : BRIDGE_CLOSED;
        if (!g->tribute && !g->bag && !g->tutorial) {
            // Migrate the old starting crop away from the altar.
            g->count=0;
            g->harvest=0;
        }
    }
    if (s.version<5 && g->bridge_stage==LETTER_HELD) {
        // Old letters occupied no hands. Leave incompatible loads intact.
        if (g->gold || g->pulling) {
            g->bridge_stage=LETTER_DOWN;
            g->letter_pos=g->safe;
        } else g->sprint=0;
    }
    if (in_water(g->safe.x,g->safe.z) || blocked(g->safe.x,g->safe.z,g->safe.y,.35f,world_access(g)))
        g->safe=Vector3Zero();
    if (blocked(g->player.x,g->player.z,g->player.y,.35f,world_access(g))) g->player=g->safe;
    g->lesson_delay=15;
    if (!g->escort && !g->cart) g->greg=greg_point(0);
    g->yaw=g->heading;
    g->pitch=-.31f;
    apples_init(g,true);
    quest_prompt(g);
    if (!g->tutorial && g->bag) tutorial_open(g);
    if (manual) game_save(g);
    return true;
}

void save_setup(Game *g,const char *dir) {
    g->save_dir=dir;
    if (!DirectoryExists(dir)) MakeDirectory(dir);
    g->has_save=read_slot(g,false,false);
    g->has_manual=read_slot(g,true,false);
}

void game_continue(Game *g) {
    if (!read_slot(g,false,true)) g->has_save=false;
}

void game_manual_continue(Game *g) {
    if (!read_slot(g,true,true)) g->has_manual=g->confirm_load=false;
}

void manual_save(Game *g) {
    g->naming=true;
    g->save_name[0]=0;
}

const char *save_rule(const Game *g) {
    bool upper=false,lower=false,digit=false,special=false;
    const unsigned char *s=(const unsigned char *)g->save_name;
    if (strlen(g->save_name)<36) return "Name must contain at least 36 characters.";
    while (*s) {
        upper|=isupper(*s)!=0;
        lower|=islower(*s)!=0;
        digit|=isdigit(*s)!=0;
        special|=ispunct(*s)!=0;
        s++;
    }
    if (!upper) return "Please include a capital letter.";
    if (!lower) return "Please include a lowercase letter.";
    if (!digit) return "Please include a number.";
    if (!special) return "Please include a special character.";
    return NULL;
}

void save_input(Game *g) {
    size_t n=strlen(g->save_name);
    for (int c=GetCharPressed();c;c=GetCharPressed())
        if (c>=32 && c<=126 && n<sizeof g->save_name-1) g->save_name[n++]=(char)c;
    if (n && (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))) n--;
    g->save_name[n]=0;
    if (IsKeyPressed(KEY_ENTER)) manual_confirm(g);
}

void manual_confirm(Game *g) {
    if (!g->naming || save_rule(g)) return;
    g->naming=false;
    g->page=PLAY;
    if (save_file(g,true)) {
        g->has_manual=true;
        snprintf(g->manual_name,sizeof g->manual_name,"%s",g->save_name);
        notify(g,COIN,"Game saved. Please remember your save name.");
    } else notify(g,BUMP,"Manual save failed. Check the save folder.");
}
