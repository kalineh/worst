#include "cast.h"
#include "raymath.h"
#include "rlgl.h"

enum {
    ink = 0x2b2033, leather = 0x753c2b, boot = 0x4d2831, hide = 0xc67539,
    brass = 0xe68b29, sun = 0xffc536, cream = 0xfff3d0, white = 0xffffff,
    peach = 0xffb376, blush = 0xfa7259, hair = 0x76322b, scarlet = 0xf32c3b,
    wine = 0x951637, ocean = 0x196ccc, navy = 0x253d7a, steel = 0x8099bc,
    silver = 0xc3e5f5, mint = 0x37e6ce
};

static Vector3 v(float x, float y, float z) { return (Vector3){x,y,z}; }

static void joint(float x, float y, float z) {
    rlPushMatrix();
    rlTranslatef(x,y,z);
}

// Model space has the face on +Z. The sun stays fixed as the actor turns.
static void pose(Vector3 p, float yaw) {
    joint(p.x,p.y,p.z);
    rlRotatef(180 - yaw*RAD2DEG, 0,1,0);
    rlBegin(RL_QUADS);
}

static void finish(void) {
    rlEnd();
    rlPopMatrix();
}

static Vector3 light(void) {
    Matrix m = rlGetMatrixTransform();
    return Vector3Normalize(v(-.45f*m.m0 + .8f*m.m1 + .38f*m.m2,
                              -.45f*m.m4 + .8f*m.m5 + .38f*m.m6,
                              -.45f*m.m8 + .8f*m.m9 + .38f*m.m10));
}

static void facet(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 l, int rgb) {
    Vector3 n = Vector3CrossProduct(Vector3Subtract(c,a),Vector3Subtract(d,b));
    float s = Vector3DotProduct(Vector3Normalize(n),l);
    float shade = .79f + .21f*s;
    rlColor4ub((rgb>>16)*shade, ((rgb>>8)&255)*shade, (rgb&255)*(.88f + .12f*s), 255);
    rlVertex3f(a.x,a.y,a.z);
    rlVertex3f(b.x,b.y,b.z);
    rlVertex3f(c.x,c.y,c.z);
    rlVertex3f(d.x,d.y,d.z);
}

static void plank(float x, float y, float z, float w, float h, float d, int rgb) {
    Vector3 l = light();
    Vector3 a = v(x-w*.5f,y-h*.5f,z+d*.5f), b = v(a.x+w,a.y,a.z);
    Vector3 c = v(b.x,b.y+h,b.z), e = v(a.x,c.y,c.z);
    Vector3 f = v(a.x,a.y,a.z-d), g = v(b.x,b.y,b.z-d);
    Vector3 i = v(c.x,c.y,c.z-d), j = v(e.x,e.y,e.z-d);
    facet(a,b,c,e,l,rgb);
    facet(g,f,j,i,l,rgb);
    facet(b,g,i,c,l,rgb);
    facet(f,a,e,j,l,rgb);
    facet(e,c,i,j,l,rgb);
    facet(f,g,b,a,l,rgb);
}

// Revolve a cross section. Octagons leave a flat panel at the front for faces.
typedef struct { float radius, height; } Ring;

static void turn(Vector3 center, Vector3 x, Vector3 y, Vector3 z,
                 const Ring *rings, int count, int rgb, int stripe) {
    static const Vector2 circle[] = {
        { .4142f, 1},{ 1, .4142f},{ 1,-.4142f},{ .4142f,-1},
        {-.4142f,-1},{-1,-.4142f},{-1, .4142f},{-.4142f, 1}
    };
    Vector3 l = light(), prev[8], next[8], dirs[8];
    for (int i=0; i<8; ++i)
        dirs[i] = Vector3Add(Vector3Scale(x,circle[i].x),Vector3Scale(z,circle[i].y));
    for (int k=0; k<count; ++k) {
        Vector3 origin = Vector3Add(center,Vector3Scale(y,rings[k].height));
        for (int i=0; i<8; ++i)
            next[i] = Vector3Add(origin,Vector3Scale(dirs[i],rings[k].radius));
        if (k) for (int i=0; i<8; ++i) {
            int j = (i+1)%8;
            facet(prev[i],prev[j],next[j],next[i],l,(stripe && i%2)?stripe:rgb);
        }
        for (int i=0; i<8; ++i) prev[i] = next[i];
    }
}

static void oval(float x, float y, float z, float rx, float ry, float rz, int rgb) {
    static const Ring curve[] = {{0,-1},{.70f,-.79f},{1,-.32f},{1,.32f},{.70f,.79f},{0,1}};
    turn(v(x,y,z),v(rx,0,0),v(0,ry,0),v(0,0,rz),curve,6,rgb,0);
}

static void pipe3(Vector3 a, Vector3 b, float start, float end, int rgb) {
    Vector3 y = Vector3Subtract(b,a);
    Vector3 x = Vector3Normalize(Vector3Perpendicular(y));
    Vector3 z = Vector3Normalize(Vector3CrossProduct(x,y));
    Ring rings[] = {{0,0},{start,0},{end,1},{0,1}};
    turn(a,x,y,z,rings,end == 0 ? 3 : 4,rgb,0);
}

static void band(float y, float top, float r, float r2, int rgb) {
    pipe3(v(0,y,0),v(0,top,0),r,r2,rgb);
}

static void gem(float x, float y, float z, float size, int rgb) {
    joint(x,y,z);
    rlRotatef(45,0,0,1);
    plank(0,0,0,size,size,size*.5f,rgb);
    rlPopMatrix();
}

static void boot_at(float side, Vector3 ankle, float tilt) {
    joint(ankle.x,ankle.y-.033f,ankle.z);
    rlRotatef(10*side,0,1,0);
    rlRotatef(tilt,1,0,0);
    oval(0,-.055f,.048f,.126f,.052f,.19f,ink);
    oval(0,.003f,.052f,.121f,.088f,.183f,leather);
    band(.02f,.12f,.1f,.108f,boot);
    band(.088f,.14f,.119f,.123f,hide);
    rlPopMatrix();
}

static void shoe(float side, float step, float lift, int color) {
    Vector3 ankle=v(side*.149f,.14f+lift,step);
    pipe3(v(ankle.x,.42f,0),ankle,.098f,.082f,color);
    boot_at(side,ankle,-step*77);
}

static void sit_down(int side, float t) {
    Vector3 hip=v(side*.149f,.42f-.29f*t,0);
    Vector3 knee=v(side*(.149f+.13f*t),.28f+.011f*t,.265f*t);
    Vector3 ankle=v(side*(.149f+.107f*t),.14f+.08f*t,.565f*t);
    pipe3(hip,knee,.098f,.094f,navy);
    oval(knee.x,knee.y,knee.z,.098f,.095f,.091f,navy);
    pipe3(knee,ankle,.095f,.082f,navy);
    boot_at(side,ankle,-61*t);
}

static void eyes(float time, float x, float y, float z, float size, float angle) {
    bool blink = fmodf(time+1.3f,3.87f)<.11f;
    for (int s=-1; s<=1; s+=2) {
        joint(s*x,y,z);
        oval(0,0,0,.037f*size,(blink?.012f:.076f)*size,.023f*size,ink);
        if (!blink) oval(-.008f,.031f*size,.022f,.013f,.015f,.007f,white);
        rlRotatef(s*angle,0,0,1);
        plank(0,.106f,0,.13f*size,.03f,.03f,ink);
        rlPopMatrix();
    }
}

static void backpack(void) {
    oval(0,.58f,-.249f,.263f,.217f,.155f,boot);
    plank(0,.59f,-.33f,.44f,.318f,.198f,hide);
    plank(0,.67f,-.437f,.47f,.13f,.046f,leather);
    plank(0,.59f,-.451f,.068f,.18f,.035f,boot);
    plank(0,.58f,-.475f,.099f,.07f,.021f,sun);
    pipe3(v(-.34f,.807f,-.34f),v(.34f,.807f,-.34f),.086f,.086f,cream);
    for (int s=-1; s<=1; s+=2) {
        float x = s*.166f;
        pipe3(v(x,.807f,-.34f),v(x+s*.062f,.807f,-.34f),.092f,.092f,leather);
        pipe3(v(s*.34f,.807f,-.34f),v(s*.35f,.807f,-.34f),.054f,.054f,hide);
    }
}

static void helmet(float time, float run, float pant) {
    // Hair and ears peek out below the oversized, slightly crooked helmet.
    oval(0,.004f,-.044f,.367f,.296f,.329f,hair);
    oval(0,-.045f,.056f,.32f,.26f,.295f,peach);
    for (int s=-1; s<=1; s+=2) {
        oval(s*.326f,-.067f,.088f,.075f,.092f,.057f,peach);
        oval(s*.212f,-.127f,.310f,.071f,.034f,.028f,blush);
        oval(s*.266f,.021f,.18f,.058f,.126f,.082f,hair);
    }
    eyes(time,.122f,-.047f,.354f,1,9);
    if (pant>0) oval(0,-.17f,.326f,.055f,.02f+.047f*pant,.022f,ink);
    else plank(.018f,-.17f,.326f,.082f,.022f,.024f,ink);
    pipe3(v(-.075f,.131f,.328f),v(-.163f,.018f,.367f),.058f,0,hair);
    pipe3(v(.023f,.134f,.34f),v(-.02f,.062f,.363f),.058f,0,hair);

    rlRotatef(-6,1,0,0);
    rlRotatef(-4,0,0,1);
    static const Ring cap[] = {{0,.066f},{1,.066f},{.975f,.205f},{.82f,.296f},{.52f,.355f},{0,.38f}};
    turn(v(0,0,0),v(.409f,0,0),v(0,1,0),v(0,0,.404f),cap,6,steel,0);
    band(.059f,.1f,.426f,.42f,navy);
    band(.097f,.154f,.43f,.418f,silver);
    for (int s=-1; s<=1; s+=2) {
        pipe3(v(s*.34f,.025f,.005f),v(s*.419f,.025f,.005f),.137f,.104f,navy);
        pipe3(v(s*.413f,.025f,.005f),v(s*.442f,.025f,.005f),.084f,.076f,sun);
        oval(s*.292f,.124f,.318f,.024f,.025f,.026f,brass);
        oval(s*.292f,.124f,-.318f,.024f,.025f,.026f,brass);
    }
    gem(0,.13f,.434f,.129f,sun);
    gem(0,.13f,.474f,.078f,scarlet);
    band(.347f,.425f,.112f,.085f,brass);
    joint(0,.416f,0);
    rlRotatef(6*sinf(4*time)+9*run*sinf(13*time),0,0,1);
    rlRotatef(-8*run+7*sinf(5*time),1,0,0);
    pipe3(v(0,0,0),v(0,.137f,-.19f),.058f,.129f,wine);
    oval(0,.128f,-.178f,.13f,.133f,.219f,scarlet);
    pipe3(v(.018f,.122f,-.25f),v(.087f,-.05f,-.531f),.122f,0,scarlet);
    pipe3(v(-.023f,.141f,-.265f),v(-.108f,.026f,-.457f),.08f,0,wine);
    rlPopMatrix();
}

static void apple(bool gold, int color, bool covered) {
    // Broad shoulders and a recessed calyx keep the fruit distinct from a ball.
    static const Ring fruit[] = {
        {0,-.126f},{.105f,-.169f},{.169f,-.076f},{.181f,.055f},
        {.145f,.14f},{.08f,.163f},{0,.105f}
    };
    turn(v(0,0,0),v(1,0,0),v(0,1,0),v(0,0,1),fruit,7,gold?sun:color,0);
    if (covered) return;
    pipe3(v(0,.115f,0),v(-.037f,.235f,0),.021f,.014f,leather);
    Vector3 stem = v(-.017f,.179f,0), tip = v(.154f,.244f,.035f);
    Vector3 a = v(.049f,.258f,-.027f), b = v(.067f,.171f,.071f);
    facet(stem,b,tip,a,light(),gold?mint:0x90eb25);
    facet(stem,a,tip,b,light(),gold?mint:0x77bf24);
    facet(v(-.055f,.062f,.182f),v(-.029f,.099f,.166f),
          v(-.046f,.13f,.153f),v(-.067f,.097f,.167f),light(),gold?white:0xffc3a2);
    if (gold) {
        gem(.245f,.135f,0,.075f,cream);
        gem(-.222f,-.068f,.113f,.038f,sun);
    }
}

void draw_letter(LetterPose letter) {
    pose(letter.center,letter.yaw+PI);
    rlRotatef(-90-letter.tilt,1,0,0);
    plank(0,0,0,1.24f,.75f,.06f,leather);
    plank(0,0,0,1.2f,.71f,.07f,cream);
    // The triangular flap and the wax seal echo the post office sign.
    for (int s=-1;s<=1;s+=2) {
        pipe3(v(s*.59f,.345f,.037f),v(0,-.085f,.037f),.022f,.022f,leather);
        pipe3(v(s*.59f,-.345f,.036f),v(s*.22f,.05f,.036f),.012f,.012f,hide);
    }
    oval(0,-.07f,.054f,.126f,.126f,.036f,wine);
    oval(0,-.07f,.076f,.102f,.102f,.032f,scarlet);
    gem(0,-.07f,.109f,.087f,sun);
    finish();
}

void draw_coin(Vector3 center, float angle) {
    pose(center,angle);
    rlRotatef(90,1,0,0);
    band(-.045f,.045f,.27f,.27f,boot);
    band(-.053f,.053f,.245f,.245f,sun);
    for (int s=-1;s<=1;s+=2) {
        joint(0,0,0);
        if (s<0) rlRotatef(180,1,0,0);
        band(.05f,.061f,.216f,.216f,0xffef89);
        band(.061f,.065f,.18f,.18f,brass);
        rlRotatef(45,0,1,0);
        plank(0,.075f,0,.165f,.03f,.165f,0xffee78);
        rlPopMatrix();
    }
    finish();
}

void draw_apple(Vector3 center, float roll, bool gold) {
    pose(center,PI);
    rlRotatef(roll*RAD2DEG,.8f,0,.6f);
    apple(gold,0xff2632,false);
    finish();
}

void draw_glove(Vector3 center, float time) {
    center.y += .073f*sinf(3*time);
    pose(center,PI+time);
    rlRotatef(-13,0,0,1);
    band(-.31f,-.151f,.206f,.159f,brass);
    band(-.342f,-.294f,.222f,.222f,sun);
    band(-.189f,-.143f,.177f,.173f,cream);
    oval(0,-.034f,0,.18f,.193f,.119f,sun);
    gem(0,-.036f,.122f,.137f,brass);
    gem(0,-.036f,.146f,.092f,mint);
    for (int i=0; i<4; ++i) {
        float x = (i-1.5f)*.084f;
        float h = .288f-.036f*fabsf(i-1.f);
        pipe3(v(x,.084f,0),v(x*1.26f,h,-.034f),.049f,.041f,sun);
        oval(x*1.26f,h,-.034f,.042f,.056f,.047f,cream);
    }
    pipe3(v(-.129f,-.079f,0),v(-.256f,.088f,-.053f),.075f,.053f,sun);
    oval(-.256f,.088f,-.053f,.051f,.064f,.056f,cream);
    gem(-.293f,.233f,.02f,.068f+.024f*sinf(5*time),cream);
    gem(.298f,-.115f,.02f,.052f+.019f*cosf(5*time),sun);
    finish();
}

static void sleeve(Vector3 shoulder, Vector3 elbow, Vector3 hand, int cloth, int cuff, int skin) {
    pipe3(shoulder,elbow,.116f,.092f,cloth);
    oval(elbow.x,elbow.y,elbow.z,.095f,.087f,.095f,cloth);
    pipe3(elbow,hand,.087f,.08f,cloth);
    pipe3(Vector3Lerp(elbow,hand,.46f),Vector3Lerp(elbow,hand,.77f),.107f,.109f,cuff);
    oval(hand.x,hand.y,hand.z,.105f,.114f,.107f,skin);
}

static float ease(float time, float start, float end) {
    float u=Clamp((time-start)/(end-start),0,1);
    return u*u*(3-2*u);
}

static void reject_apple(float t, Vector3 *elbow, Vector3 *hand) {
    // Inspect, draw the arm back, flick the apple away, then relax.
    Vector3 grip=Vector3Lerp(v(-.267f,.588f,.379f),v(-.651f,.978f,.25f),ease(t,.18f,.38f));
    grip=Vector3Lerp(grip,v(-.596f,.662f,-.24f),ease(t,.69f,.785f));
    grip=Vector3Lerp(grip,v(-.7f,1.1f,.4f),ease(t,.785f,.86f));
    grip=Vector3Lerp(grip,v(-.651f,1.194f,.526f),ease(t,.86f,.895f));
    float weight=ease(t,0,.13f)*(1-ease(t,.895f,1));
    *hand=Vector3Lerp(*hand,grip,weight);
    *elbow=Vector3Lerp(*elbow,v(-.471f,.281f+.454f*grip.y,grip.z*.41f),weight);
    if (t>=.13f && t<.86f) {
        joint(hand->x,hand->y+.2f,hand->z);
        apple(false,0xff2632,false);
        rlPopMatrix();
    }
}

static void offer_apple(float t, bool gold, int side, Vector3 *elbow, Vector3 *hand) {
    // Both hands follow the fruit. At .45 the altar takes over its flight.
    Vector3 start=gold?v(0,1.848f,.298f):v(0,.73f,.423f);
    Vector3 windup=gold?v(0,1.787f,.159f):v(0,.586f,.489f);
    Vector3 release=v(0,gold?1.93f:1.25f,.85f);
    Vector3 p=Vector3Lerp(start,windup,ease(t,.12f,.27f));
    float push=Clamp((t-.27f)/.18f,0,1);
    p=Vector3Lerp(p,release,push*push*(2-push));
    float follow=ease(t,.45f,.56f);
    float weight=(gold?1:ease(t,0,.13f))*(1-ease(t,.56f,.95f));
    Vector3 grip=v(side*(.167f+.197f*follow),p.y-.115f+.122f*follow,p.z+.057f*follow);
    *hand=Vector3Lerp(*hand,grip,weight);
    *elbow=Vector3Lerp(*elbow,v(side*.481f,p.y*.57f,.152f+p.z*.436f),weight);
    if (side<0 && t<.45f) {
        joint(p.x,p.y,p.z);
        apple(gold,0xff2632,false);
        rlPopMatrix();
    }
}

static void eat_apple(float t, int side, Vector3 *elbow, Vector3 *hand) {
    float raise=0, size=ease(t,.15f,.23f);
    for (int i=0;i<3;i++) {
        float bite=bite_time(i);
        raise+=ease(t,bite-.085f,bite)-ease(t,bite+.012f,bite+.092f);
        size-=(i==2 ? .5f : .25f)*ease(t,bite,bite+.025f);
    }
    float grip=ease(t,.1f,.23f)-ease(t,.76f,.88f);
    Vector3 p=Vector3Lerp(v(-.3f,.54f,.16f),v(0,.675f,.51f),ease(t,.12f,.23f));
    p=Vector3Lerp(p,v(0,.915f,.37f+.13f*size),raise);
    *elbow=Vector3Lerp(*elbow,v(side*.419f,.492f+.16f*raise,.225f),grip);
    *hand=Vector3Lerp(*hand,v(p.x+side*(.126f+.081f*size),p.y-.086f,p.z),grip);
    if (side<0 && size>.001f) {
        joint(p.x,p.y,p.z);
        rlScalef(size,size,size);
        rlRotatef(-21*raise,1,0,0);
        apple(false,0xff2632,false);
        rlPopMatrix();
    }
}

static void hero_arm(int s, float swing, float air, float bend, bool gold, bool glove,
                     bool cart, float reject, float offer, float brace, float eating, const LetterPose *letter) {
    Vector3 shoulder = v(s*.248f,.727f,0);
    Vector3 elbow = v(s*.36f,.592f+.103f*fabsf(swing),swing*.206f);
    Vector3 hand = v(s*.385f,.454f+.183f*fabsf(swing),.064f+swing*.374f);
    if (cart) {
        elbow = v(s*.377f,.612f,-.122f);
        hand = v(s*.388f,.502f,-.252f);
    } else if (gold && !offer) {
        elbow = v(s*.495f,1.08f,.291f);
        hand = v(s*.168f,1.733f,.298f);
    } else {
        elbow = Vector3Lerp(elbow,v(s*.473f,.75f,-.081f),air);
        hand = Vector3Lerp(hand,v(s*.643f,.9f,.073f),air);
        elbow = Vector3Lerp(elbow,v(s*.331f,.52f,.199f),bend);
        hand = Vector3Lerp(hand,v(s*.195f,.474f,.531f),bend);
    }
    if (brace>0 && !gold) {
        elbow=Vector3Lerp(elbow,v(s*.405f,.59f,-.065f),brace);
        hand=Vector3Lerp(hand,v(s*.25f,.507f,.072f),brace);
    }
    if (s<0 && reject>0) reject_apple(reject,&elbow,&hand);
    if (offer>0) offer_apple(offer,gold,s,&elbow,&hand);
    if (eating>0) eat_apple(eating,s,&elbow,&hand);
    if (letter) {
        // Keep the hands under the paper while the body leans back and sways.
        Vector3 grip=Vector3Add(letter->center,v(-s*.64f*cosf(letter->yaw),-.055f,-s*.64f*sinf(letter->yaw)));
        grip=Vector3Transform(grip,MatrixInvert(rlGetMatrixTransform()));
        hand=Vector3Lerp(hand,grip,letter->grip);
        elbow=Vector3Lerp(elbow,v(s*.52f,grip.y*.55f+.085f,grip.z*.42f),letter->grip);
    }
    bool fancy = glove && s<0;
    sleeve(shoulder,elbow,hand,ocean,fancy?brass:cream,fancy?sun:boot);
    joint(hand.x,hand.y,hand.z);
    if (fancy) {
        oval(0,0,0,.135f,.145f,.133f,sun);
        joint(-.132f,0,0);
        rlRotatef(-90,0,1,0);
        gem(0,0,0,.094f,mint);
        rlPopMatrix();
    }
    oval(-s*.084f,.032f,.034f,.052f,.063f,.069f,fancy?cream:leather);
    rlPopMatrix();
}

void draw_hero(Vector3 feet, float yaw, float time, float stride, float airborne, float bend,
               bool pack, bool glove, bool gold, bool pulling, float reject, float offer, float rest, float eating,
               const LetterPose *letter) {
    float motion=1-ease(reject,0,.13f)+ease(reject,.895f,1);
    if (offer>0) {
        motion=1-ease(offer,0,.13f)+ease(offer,.895f,1);
        bend=.24f*(ease(offer,0,.25f)-ease(offer,.25f,.45f));
    }
    if (reject>0) bend=.88f*(ease(reject,0,.14f)-ease(reject,.14f,.37f));
    float sit=ease(eating,.045f,.2f)-ease(eating,.8f,.955f);
    float chew=0;
    if (eating>0) {
        bend=.33f*(ease(eating,0,.09f)-ease(eating,.09f,.21f)+ease(eating,.79f,.91f)-ease(eating,.91f,1));
        float phase=fmaxf(0,eating-bite_time(0));
        chew=(.5f-.5f*cosf(phase*30*PI))*(1-ease(eating,.79f,.85f));
    }
    float brace=ease(rest,0,.16f)-ease(rest,.84f,1);
    float pant=brace*(.5f-.5f*cosf(6*PI*rest));
    if (rest>0) bend=.68f*brace+.21f*pant;
    stride*=motion;
    airborne*=motion;
    float run = Clamp(fabsf(stride)*.24f,0,1);
    float air = airborne!=0;
    float strain=letter ? letter->strain : 0;
    if (letter) {
        bend=letter->grip-strain;
        run=Clamp(fabsf(stride)*.52f,0,1);
        pant=strain*(.55f+.4f*sinf(6*time));
    }
    float cycle = time*(letter ? 7 : 13);
    float swing = sinf(cycle)*run*(stride<0?-1:1);
    float bounce = .073f*fabsf(swing) + .015f*sinf(4*time)*(1-run)*motion;
    pose(feet,yaw);
    for (int s=-1; s<=1; s+=2) {
        float step = s*Lerp(.248f*swing,.226f,air);
        float lift = air ? .09f-.061f*s : fmaxf(0,s*cosf(cycle)*run)*.147f;
        if (sit>0) sit_down(s,sit);
        else shoe(s,step,lift,navy);
        if (brace>0) {
            Vector3 knee=v(s*(.149f+.08f*brace),.245f,.107f*brace);
            pipe3(v(s*.149f,.14f,0),knee,.082f,.1f,navy);
            oval(knee.x,knee.y,knee.z,.104f,.094f,.1f,navy);
        }
    }

    joint(.025f*swing,.391f+bounce*(1-air)-.13f*bend-.29f*sit,0);
    rlRotatef(52*bend + run*8 - airborne*1.5f - 19*strain - 7*sit,1,0,0);
    rlRotatef(-5*swing,0,0,1);
    rlRotatef(9*swing,0,1,0);
    rlTranslatef(0,-.391f,0);

    oval(0,.483f,0,.285f,.184f,.211f,navy);
    band(.338f,.389f,.288f,.284f,sun);
    band(.387f,.77f,.291f,.23f,ocean);
    band(.477f,.562f,.292f,.29f,boot);
    plank(0,.522f,.295f,.124f,.106f,.031f,sun);
    plank(0,.523f,.309f,.071f,.052f,.018f,boot);
    if (pack) backpack();
    for (int s=-1; s<=1; s+=2)
        hero_arm(s,-s*swing,air,bend,gold,glove,pulling,reject,offer,brace,eating,letter);

    // The two scarf ends stream behind the player at speed.
    float flap = .045f*sinf(time*7) + .041f*swing;
    pipe3(v(.181f,.803f,-.15f),v(.425f,.612f+.215f*run+flap,-.493f-.274f*run),.092f,.058f,scarlet);
    pipe3(v(.181f,.798f,-.15f),v(.512f,.691f+.142f*run-flap,-.361f-.28f*run),.081f,.047f,wine);
    oval(0,.807f,0,.34f,.111f,.315f,wine);
    oval(0,.84f,.038f,.343f,.108f,.312f,scarlet);
    oval(.203f,.772f,.265f,.098f,.099f,.087f,scarlet);
    if (gold && !offer) {
        joint(0,1.848f,.298f);
        rlRotatef(time*114,0,1,0);
        apple(true,sun,false);
        rlPopMatrix();
    }
    joint(0,1.122f,.031f);
    rlRotatef(-24*(ease(offer,.31f,.57f)-ease(offer,.57f,.98f)),1,0,0);
    float shake=Clamp((reject-.32f)/.51f,0,1);
    rlRotatef(-47*sinf(4*PI*shake)*sinf(PI*shake),0,1,0);
    rlRotatef(4*swing + 3*sinf(time*2),0,0,1);
    rlRotatef(-12*swing + 9*sinf(time*2.5f)*(1-run),0,1,0);
    rlRotatef(-5*run-12*bend,1,0,0);
    rlRotatef(-25*brace+7*pant+20*strain,1,0,0);
    rlRotatef(10*sit+6*chew,1,0,0);
    helmet(time,run,pant+chew);
    rlPopMatrix();
    rlPopMatrix();
    finish();
}

static void crown(float y) {
    joint(0,y,0);
    band(-.04f,.187f,.301f,.326f,wine);
    band(-.042f,.082f,.35f,.347f,sun);
    band(-.057f,-.014f,.365f,.365f,brass);
    for (int i=0; i<8; ++i) {
        rlRotatef(45,0,1,0);
        float h = i%2?.291f:.216f;
        pipe3(v(0,.055f,.302f),v(0,h,.368f),.119f,0,sun);
        oval(0,h,.368f,.041f,.041f,.041f,sun);
        gem(0,.04f,.406f,.075f,i%2?scarlet:mint);
    }
    rlPopMatrix();
}

static void glasses(bool swim) {
    for (int s=-1; s<=1; s+=2) {
        float x = s*.147f;
        pipe3(v(x,.001f,.29f),v(x,.001f,.365f),.132f,.132f,swim?sun:ink);
        pipe3(v(x,.001f,.364f),v(x,.001f,.376f),.108f,.108f,swim?ocean:0xd5f6fa);
        pipe3(v(s*.249f,.009f,.314f),v(s*.364f,.041f,-.062f),.026f,.032f,ink);
    }
    plank(0,.016f,.352f,.162f,.036f,.034f,ink);
}

static void hard_hat(void) {
    joint(0,.062f,0);
    oval(0,.186f,0,.412f,.252f,.397f,sun);
    band(.142f,.21f,.422f,.421f,brass);
    band(.126f,.176f,.473f,.458f,sun);
    gem(0,.253f,.399f,.108f,navy);
    gem(0,.253f,.43f,.065f,cream);
    for (int s=-1;s<=1;s+=2) {
        pipe3(v(s*.351f,.023f,0),v(s*.43f,.023f,0),.143f,.127f,ink);
        pipe3(v(s*.425f,.023f,0),v(s*.481f,.023f,0),.108f,.095f,navy);
    }
    // His job requires a traffic cone at all times.
    plank(0,.435f,0,.316f,.042f,.316f,0xff5b12);
    band(.455f,.716f,.127f,.03f,0xff5b12);
    band(.533f,.608f,.105f,.076f,white);
    rlPopMatrix();
}

static void villager_face(Actor actor, float time, float talk) {
    bool old = actor==GREG, farmer = actor==FARMER, king = actor==KING;
    int skin = farmer?0xd98253:peach;
    int fuzz = old ? white : king ? 0xc95a21 : boot;
    oval(0,.008f,-.066f,.37f,.348f,.316f,old?cream:fuzz);
    oval(0,0,.018f,.344f,.346f,.316f,skin);
    if (old || actor==TEACHER) glasses(!old);
    eyes(time,.143f,.005f,old||actor==TEACHER?.38f:.336f,old?.82f:1,king||actor==WARDEN?17:-9);
    for (int s=-1; s<=1; s+=2) {
        oval(s*.352f,-.061f,.074f,.082f,.099f,.060f,skin);
        oval(s*.242f,-.114f,.268f,.069f,.046f,.036f,blush);
    }
    if (old || king) {
        oval(0,-.215f,.146f,.307f,.241f,.214f,fuzz);
        for (int s=-1; s<=1; s+=2) {
            oval(s*.325f,.034f,.009f,.074f,.201f,.148f,fuzz);
            pipe3(v(s*.144f,-.294f,.22f),v(s*.075f,-.52f,.29f),.146f,0,fuzz);
            if (old) oval(s*.128f,.141f,.317f,.133f,.041f,.046f,cream);
        }
    }
    oval(0,-.21f,.351f,.079f,.023f+talk*.054f,.042f,ink);
    if (talk>.35f) oval(0,-.23f,.391f,.042f,.02f*talk,.01f,blush);
    if (actor==WARDEN) {
        plank(0,-.149f+.015f*talk,.359f,.341f,.085f,.086f,ink);
        hard_hat();
    } else if (actor!=TEACHER) for (int s=-1; s<=1; s+=2) {
        oval(s*.11f,-.149f+talk*.019f,.352f,.13f,.063f,.079f,fuzz);
        pipe3(v(s*.133f,-.145f,.35f),v(s*.333f,king?-.054f:-.21f,.282f),.071f,0,fuzz);
    }
    oval(0,-.085f,.383f,old?.11f:.08f,old?.1f:.079f,.083f,old?blush:skin);
    if (old) {
        oval(0,.148f,0,.332f,.243f,.306f,peach);
        pipe3(v(0,.374f,-.036f),v(.163f,.475f,-.064f),.027f,0,white);
        pipe3(v(.023f,.371f,-.029f),v(-.018f,.519f,-.137f),.025f,0,white);
    } else if (king) {
        crown(.224f);
    } else if (farmer) {
        pipe3(v(-.054f,-.217f,.36f),v(-.446f,-.27f,.503f),.009f,.007f,sun);
        pipe3(v(-.387f,-.263f,.482f),v(-.533f,-.25f,.511f),.035f,0,sun);
        rlRotatef(-6,0,0,1);
        band(.154f,.202f,.563f,.582f,sun);
        band(.202f,.415f,.334f,.281f,0xffd063);
        band(.203f,.278f,.344f,.331f,wine);
    } else if (actor==MERCHANT) {
        band(.16f,.21f,.45f,.45f,ink);
        band(.21f,.57f,.29f,.34f,0x285456);
        band(.222f,.31f,.31f,.316f,sun);
        gem(0,.27f,.313f,.074f,wine);
        pipe3(v(.142f,.005f,.349f),v(.142f,.005f,.383f),.119f,.119f,sun);
        oval(.142f,.005f,.391f,.094f,.094f,.024f,cream);
        oval(.142f,.005f,.413f,.031f,.058f,.012f,ink);
    } else if (actor==CRIER) {
        band(.145f,.198f,.506f,.5f,brass);
        band(.19f,.42f,.348f,.305f,navy);
        band(.205f,.279f,.358f,.352f,scarlet);
        gem(0,.265f,.353f,.095f,sun);
        pipe3(v(.253f,.29f,.152f),v(.49f,.65f,.034f),.045f,.064f,cream);
        pipe3(v(.49f,.65f,.034f),v(.7f,.72f,-.05f),.064f,0,cream);
    } else if (actor==TEACHER) {
        oval(0,.148f,-.046f,.389f,.27f,.361f,scarlet);
        band(.094f,.127f,.391f,.389f,white);
        pipe3(v(-.323f,.027f,.154f),v(-.424f,.53f,.1f),.035f,.037f,sun);
        pipe3(v(-.424f,.526f,.1f),v(-.444f,.617f,.092f),.043f,.043f,wine);
    }
}

static void life_ring(float y) {
    static const Ring floatie[] = {
        {.444f,-.114f},{.536f,-.082f},{.57f,0},{.536f,.082f},{.444f,.114f},
        {.355f,.082f},{.32f,0},{.355f,-.082f},{.444f,-.114f}
    };
    turn(v(0,y,0),v(1,0,0),v(0,1,0),v(0,0,1),floatie,9,scarlet,white);
}

static void sneakers(void) {
    for (int s=-1; s<=1; s+=2) {
        joint(s*.215f,s*.081f,-.066f);
        rlRotatef(18*s,0,1,0);
        rlRotatef(16*s,1,0,0);
        oval(0,-.158f,.067f,.167f,.065f,.27f,cream);
        oval(0,-.076f,.073f,.163f,.118f,.257f,scarlet);
        band(-.074f,.132f,.159f,.138f,wine);
        band(.081f,.152f,.156f,.166f,sun);
        band(.15f,.16f,.122f,.122f,ink);
        for (int i=0;i<3;++i)
            plank(0,.037f+i*.028f,.183f-i*.015f,.152f,.014f,.035f,white);
        for (int i=0;i<2;++i)
            pipe3(v(s*.149f,.012f,.029f),v(s*.157f,.079f+i*.143f,-.263f),.06f,0,cream);
        rlPopMatrix();
    }
}

static void compass(float time) {
    pipe3(v(0,0,-.051f),v(0,0,.051f),.324f,.324f,brass);
    pipe3(v(0,0,-.059f),v(0,0,.059f),.294f,.294f,sun);
    pipe3(v(0,0,-.064f),v(0,0,.064f),.265f,.265f,navy);
    for (int i=0;i<8;++i) {
        rlRotatef(45,0,0,1);
        plank(0,.229f,0,.018f,i%2?.063f:.027f,.138f,cream);
    }
    rlRotatef(-32+9*sinf(time*5),0,0,1);
    for (int s=-1;s<=1;s+=2) {
        pipe3(v(0,0,s*.084f),v(0,.237f,s*.084f),.058f,0,scarlet);
        pipe3(v(0,0,s*.084f),v(0,-.237f,s*.084f),.058f,0,white);
        oval(0,0,s*.139f,.042f,.042f,.026f,sun);
    }
}

static void permit(void) {
    plank(0,0,0,.478f,.55f,.034f,cream);
    gem(0,.18f,0,.099f,brass);
    for (int i=0;i<3;++i)
        plank(-.017f*i,.092f-.064f*i,0,.327f-i*.034f,.018f,.041f,leather);
    for (int s=-1;s<=1;s+=2) {
        pipe3(v(-.283f,s*.275f,0),v(.283f,s*.275f,0),.058f,.058f,0xffda92);
        pipe3(v(-.304f,s*.275f,0),v(.304f,s*.275f,0),.034f,.034f,brass);
        pipe3(v(.113f,-.162f,0),v(.113f,-.162f,s*.072f),.101f,.101f,wine);
        pipe3(v(.113f,-.162f,s*.071f),v(.113f,-.162f,s*.085f),.084f,.084f,scarlet);
        gem(.113f,-.162f,s*.089f,.068f,sun);
    }
}

void draw_prize(enum Prize prize, Vector3 center, float time) {
    center.y+=.028f*sinf(time*3);
    pose(center,PI+time*.96f);
    rlRotatef(7*sinf(time*2),0,0,1);
    switch (prize) {
        case PACK_PRIZE:
            rlRotatef(180,0,1,0);
            rlScalef(1.26f,1.26f,1.26f);
            rlTranslatef(0,-.632f,.293f);
            backpack();
            for (int s=-1;s<=1;s+=2)
                plank(s*.115f,.582f,-.093f,.064f,.304f,.065f,hide);
            break;
        case SHOES_PRIZE: sneakers(); break;
        case COMPASS_PRIZE: compass(time); break;
        case SWIM_PRIZE:
            rlRotatef(68,1,0,0);
            rlScalef(.62f,.62f,.62f);
            life_ring(0);
            break;
        case PERMIT_PRIZE: permit(); break;
        case GLOVE_PRIZE: draw_glove(Vector3Zero(),0); break;
        case APPLE_PRIZE:
            rlScalef(1.72f,1.72f,1.72f);
            apple(true,sun,false);
            break;
        case CART_PRIZE:
            rlScalef(.28f,.28f,.28f);
            draw_cart(v(0,-.75f,0),-.7f,0,0,18);
            break;
    }
    finish();
}

static void safety_vest(void) {
    band(.31f,.558f,.395f,.434f,navy);
    band(.48f,.994f,.448f,.369f,0xff6918);
    band(.554f,.636f,.446f,.434f,0xeeff78);
    for (int s=-1;s<=1;s+=2) {
        pipe3(v(s*.196f,.63f,.398f),v(s*.214f,.985f,.326f),.052f,.046f,0xeeff78);
        pipe3(v(s*.196f,.63f,-.398f),v(s*.214f,.985f,-.326f),.052f,.046f,0xeeff78);
    }
    pipe3(v(0,.723f,.417f),v(0,.987f,.373f),.065f,.035f,navy);
    gem(0,.958f,.396f,.082f,navy);
    gem(-.196f,.824f,.434f,.097f,sun);
}

static Vector3 paperwork(int side, float time, bool talking) {
    if (side>0) {
        joint(.362f,.722f,.494f);
        rlRotatef(-9,0,0,1);
        plank(0,0,0,.417f,.548f,.052f,leather);
        plank(0,0,.032f,.359f,.481f,.015f,cream);
        plank(0,.231f,.048f,.187f,.089f,.048f,steel);
        for (int i=0;i<3;++i) {
            float y=.105f-i*.118f;
            plank(-.109f,y,.044f,.053f,.054f,.015f,scarlet);
            plank(.044f,y,.044f,.189f,.022f,.015f,ink);
        }
        rlPopMatrix();
        return v(.569f,.657f,.472f);
    }
    Vector3 hand=v(-.541f,.783f+(talking?.101f*sinf(7*time):0),.37f);
    joint(hand.x,hand.y,hand.z);
    rlRotatef(14+(talking?13:4)*sinf(7*time),0,0,1);
    band(-.212f,.376f,.055f,.055f,sun);
    band(-.241f,-.178f,.06f,.06f,silver);
    band(-.299f,-.237f,.055f,.055f,blush);
    band(.375f,.491f,.055f,.014f,cream);
    band(.485f,.537f,.017f,0,ink);
    rlPopMatrix();
    return hand;
}

static void costume(Actor actor) {
    if (actor==KING) {
        oval(0,.635f,-.182f,.512f,.59f,.342f,wine);
        band(.3f,1,.438f,.323f,0x7c36b4);
        band(.288f,.338f,.45f,.45f,sun);
        oval(0,.965f,0,.531f,.157f,.38f,cream);
        for (int i=0; i<10; ++i) {
            float a = i*2*PI/10;
            oval(.48f*sinf(a),.914f,.365f*cosf(a),.032f,.044f,.032f,ink);
        }
        gem(0,.824f,.384f,.183f,sun);
        gem(0,.824f,.441f,.108f,scarlet);
    } else if (actor==TEACHER) {
        band(.32f,.593f,.336f,.29f,scarlet);
        band(.583f,1.025f,.273f,.392f,peach);
        for (int s=-1; s<=1; s+=2)
            pipe3(v(s*.22f,1.02f,.253f),v(0,.805f,.36f),.019f,.019f,ink);
        pipe3(v(0,.826f,.372f),v(0,.754f,.383f),.027f,.045f,silver);
        life_ring(.546f);
    } else if (actor==CRIER) {
        band(.29f,.96f,.4f,.306f,wine);
        band(.29f,.35f,.415f,.409f,sun);
        band(.4f,.54f,.39f,.378f,navy);
        oval(0,.95f,0,.42f,.12f,.365f,cream);
        for (int i=0;i<3;i++) plank(0,.61f+i*.1f,.357f-i*.013f,.344f,.038f,.046f,sun);
    } else if (actor==MERCHANT) {
        band(.3f,.98f,.41f,.342f,0x23877a);
        for (int s=-1;s<=1;s+=2) {
            oval(.107f*s,.92f,.336f,.111f,.073f,.055f,wine);
            oval(.09f*s,.726f,.359f,.038f,.04f,.017f,sun);
        }
        gem(0,.92f,.393f,.05f,sun);
    } else if (actor==WARDEN) {
        safety_vest();
    } else {
        bool farmer = actor==FARMER;
        band(.345f,.96f,.344f,.286f,farmer?scarlet:0x498b75);
        if (farmer) {
            band(.332f,.645f,.351f,.328f,navy);
            plank(0,.697f,.318f,.335f,.307f,.054f,ocean);
            for (int s=-1; s<=1; s+=2) {
                pipe3(v(s*.12f,.781f,.323f),v(s*.234f,.996f,.045f),.058f,.053f,navy);
                oval(s*.116f,.804f,.368f,.027f,.027f,.018f,sun);
            }
        } else {
            band(.425f,.515f,.353f,.341f,boot);
            for (int i=0; i<3; ++i) oval(0,.604f+i*.089f,.318f-i*.008f,.03f,.031f,.024f,sun);
            oval(0,.955f,.041f,.335f,.089f,.308f,brass);
        }
    }
}

void draw_npc(Actor actor, Vector3 feet, float yaw, float time, bool walking, bool talking) {
    static const int fabric[] = {0x498b75,scarlet,0x7c36b4,peach,navy,wine,0x23877a};
    float cycle=time*(actor==GREG ? 5.1f : 10);
    float step = walking?sinf(cycle):0;
    float talk = talking?.5f+.5f*sinf(time*21):0;
    float idle = sinf(time*2.4f+actor);
    float bob = .054f*fabsf(step)+.016f*idle;
    DrawCylinder(Vector3Add(feet,v(0,.009f,0)),.55f,.55f,.003f,18,(Color){37,33,64,82});
    pose(feet,yaw);
    if (actor==KING) rlScalef(1.14f,1.14f,1.14f);
    for (int s=-1; s<=1; s+=2)
        shoe(s,s*.216f*step,walking?fmaxf(0,s*cosf(cycle)*.12f):0,actor==TEACHER?peach:boot);
    joint(0,bob,0);
    costume(actor);
    bool prop = actor==GREG || actor==KING;
    for (int s=-1; s<=1; s+=2) {
        Vector3 hand = v(s*.507f,.606f+.054f*idle,.202f-s*step*.211f);
        if (actor==WARDEN) {
            hand = paperwork(s,time,talking);
        } else if (actor==CRIER) {
            hand=v(.52f*s,.81f,.42f);
            if (s<0) {
                joint(-.35f,hand.y,.5f);
                rlRotatef(-9,0,0,1);
                permit();
            } else {
                hand.y+=.16f*sinf(time*(talking?8:2));
                joint(hand.x,hand.y,hand.z);
                rlRotatef(15*sinf(time*(talking?8:2)),0,0,1);
                band(-.11f,.15f,.042f,.042f,boot);
                band(-.325f,-.095f,.18f,.08f,brass);
                band(-.36f,-.32f,.208f,.19f,sun);
                oval(0,-.375f,0,.059f,.069f,.059f,ink);
            }
            rlPopMatrix();
        } else if (prop && s<0) {
            float lift=walking ? .07f*fmaxf(0,cosf(cycle)) : 0;
            hand = v(-.483f,.791f+lift,.439f+.16f*step);
            pipe3(v(hand.x,.01f-bob+lift,hand.z),hand,.039f,.044f,leather);
            if (actor==GREG) oval(-.492f,.887f+lift,hand.z+.005f,.081f,.058f,.13f,hide);
            else {
                pipe3(hand,v(-.483f,1.309f,.439f),.041f,.033f,brass);
                oval(-.483f,1.388f,.439f,.121f,.13f,.121f,sun);
                gem(-.483f,1.388f,.547f,.081f,scarlet);
            }
        } else if (talking) {
            hand = v(s*.604f,1.06f+.15f*sinf(6*time+s),.333f);
        }
        if (actor==TEACHER) hand.x = s*.654f;
        int skin = actor==FARMER?0xd98253:peach;
        sleeve(v(s*.313f,.936f,0),v(s*(actor==TEACHER?.571f:.453f),.793f,.049f),hand,
               fabric[actor],actor==KING?sun:cream,skin);
    }
    joint(0,actor==GREG?1.195f:1.271f,actor==GREG?.197f:.047f);
    rlRotatef(4*idle+7*talk,1,0,0);
    rlRotatef(6*idle,0,1,0);
    villager_face(actor,time,talk);
    rlPopMatrix();
    rlPopMatrix();
    finish();
}

static void demon_hand(int s, float wave) {
    joint(s*1.94f,-1.09f+.134f*wave,1.07f);
    rlRotatef(s*(15+8*wave),0,0,1);
    oval(0,0,0,.436f,.371f,.36f,0x7d2482);
    for (int k=-1; k<=1; ++k) {
        float h = .315f+.084f*wave-.083f*fabsf((float)k);
        Vector3 knuckle = v(k*.256f,h,.227f);
        Vector3 tip = v(k*.28f,h-.155f,.442f);
        pipe3(v(k*.14f,0,0),knuckle,.178f,.155f,0xa5419e);
        oval(knuckle.x,knuckle.y,knuckle.z,.16f,.158f,.159f,0xa5419e);
        pipe3(knuckle,tip,.142f,.122f,0x923795);
        pipe3(tip,v(k*.27f,h-.419f,.549f),.112f,0,cream);
    }
    pipe3(v(-s*.228f,-.134f,.094f),v(-s*.444f,-.24f,.283f),.192f,.132f,0x923795);
    pipe3(v(-s*.438f,-.24f,.283f),v(-s*.476f,-.15f,.534f),.12f,0,cream);
    rlPopMatrix();
}

static void demon_horn(int s) {
    Vector3 a = v(s*.732f,.518f,.042f);
    Vector3 b = v(s*1.227f,.74f,.074f);
    Vector3 c = v(s*1.496f,1.113f,.11f);
    pipe3(a,b,.354f,.282f,brass);
    oval(b.x,b.y,b.z,.284f,.281f,.28f,0xffc872);
    pipe3(b,c,.281f,.167f,0xffdc8a);
    oval(c.x,c.y,c.z,.166f,.171f,.168f,cream);
    pipe3(c,v(s*1.546f,1.849f,.112f),.171f,0,cream);
    pipe3(a,Vector3Lerp(a,b,.54f),.371f,.361f,sun);
    pipe3(v(s*.869f,.014f,.127f),v(s*1.593f,.399f,.202f),.33f,0,0x7f247c);
    pipe3(v(s*.889f,.018f,.315f),v(s*1.364f,.269f,.313f),.147f,0,0xd83179);
    oval(s*1.177f,-.043f,.326f,.086f,.142f,.095f,sun);
}

void draw_demon(Vector3 center, float yaw, float time, float scale) {
    float talk = .5f+.5f*sinf(time*14);
    pose(center,yaw);
    rlScalef(scale,scale,scale);
    rlTranslatef(0,.084f*sinf(time*2),0);
    oval(0,-1.147f,-.19f,1.614f,.854f,1.06f,0x382148);
    for (int s=-1; s<=1; s+=2) {
        pipe3(v(s*.762f,-.84f,0),v(s*1.981f,.24f,-.452f),.617f,0,wine);
        oval(s*1.472f,-.935f,-.099f,.831f,.649f,.891f,0x482461);
        pipe3(v(s*1.879f,-.574f,.018f),v(s*2.491f,.132f,.03f),.266f,0,cream);
        pipe3(v(s*2.049f,-.882f,.153f),v(s*2.621f,-.621f,.291f),.216f,0,cream);
        pipe3(v(s*.177f,-1.35f,.925f),v(s*1.386f,-.553f,.516f),.119f,.132f,sun);
        demon_hand(s,sinf(time*3+s));
    }
    gem(0,-1.285f,.997f,.497f,sun);
    gem(0,-1.285f,1.125f,.342f,scarlet);
    gem(-.081f,-1.199f,1.216f,.079f,white);

    joint(0,.018f,.158f);
    rlRotatef(6+5*talk,1,0,0);
    rlRotatef(8*sinf(time*1.48f),0,1,0);
    oval(0,.06f,-.232f,1.171f,1.047f,.935f,0x411944);
    oval(0,.026f,0,.999f,.943f,.807f,0xa23498);
    oval(0,-.548f-talk*.056f,.402f,.772f,.477f,.504f,0x872d86);
    oval(0,-.468f,.857f,.536f,.149f+.075f*talk,.094f,ink);
    oval(0,-.546f-.047f*talk,.941f,.237f,.049f,.021f,scarlet);
    for (int s=-1; s<=1; s+=2) {
        demon_horn(s);
        joint(s*.397f,.162f,.768f);
        rlRotatef(s*24,0,0,1);
        oval(0,0,0,.369f,.221f,.133f,ink);
        oval(0,-.019f,.059f,.287f,.15f,.128f,sun);
        oval(-s*.039f,-.021f,.19f,.053f,.139f,.028f,scarlet);
        pipe3(v(-s*.312f,.124f,.153f),v(s*.72f,.189f,-.109f),.134f,0,ink);
        rlPopMatrix();
        pipe3(v(s*.367f,-.317f,.916f),v(s*.304f,-.571f,.984f),.102f,0,cream);
        pipe3(v(s*.484f,-.608f,.899f),v(s*.491f,-.431f,.984f),.075f,0,cream);
    }
    oval(0,-.146f,.814f,.204f,.178f,.19f,0xd24792);
    for (int s=-1; s<=1; s+=2)
        oval(s*.082f,-.173f,.994f,.032f,.046f,.026f,ink);
    pipe3(v(0,-.859f,.753f),v(0,-1.163f,.988f),.195f,0,ink);
    rlScalef(2,2,2);
    crown(.407f);
    rlPopMatrix();
    finish();
}

static void wheel(float x, float roll) {
    joint(x,.49f,0);
    rlRotatef(roll*RAD2DEG,1,0,0);
    pipe3(v(-.138f,0,0),v(.138f,0,0),.146f,.146f,leather);
    pipe3(v(-.16f,0,0),v(.16f,0,0),.089f,.089f,sun);
    for (int i=0; i<12; ++i) {
        rlRotatef(30,1,0,0);
        plank(0,.447f,0,.167f,.073f,.256f,boot);
        plank(0,.407f,0,.176f,.087f,.223f,hide);
        if (i%2) plank(0,.239f,0,.086f,.313f,.062f,leather);
    }
    rlPopMatrix();
}

void draw_cart(Vector3 feet, float yaw, float roll, float tilt, int apples) {
    DrawCylinder(Vector3Add(feet,v(0,.009f,0)),1.05f,1.05f,.003f,18,(Color){37,33,64,71});
    pose(feet,yaw);
    // Pivot about the outer wheel edge, even when the whole load tips over.
    rlTranslatef(0,.49f*cosf(tilt)+1.079f*fabsf(sinf(tilt)),0);
    rlRotatef(tilt*RAD2DEG,0,0,1);
    rlTranslatef(0,-.49f,0);
    plank(0,.49f,0,2,.135f,.135f,boot);
    plank(0,.611f,0,1.69f,.129f,2.04f,leather);
    for (int s=-1; s<=1; s+=2) {
        wheel(s*.994f,roll);
        plank(s*.39f,.511f,.992f,.096f,.089f,1.409f,hide);
        plank(s*.39f,.511f,1.567f,.11f,.11f,.28f,boot);
        for (int row=0; row<3; ++row) {
            float h = .744f+.173f*row;
            int wood = row==1?0xcb7033:0xe78c41;
            plank(s*.802f,h,0,.069f,.153f,2.02f,wood);
            plank(0,h,s*.994f,1.666f,.153f,.071f,wood);
        }
        for (int end=-1; end<=1; end+=2) {
            plank(s*.779f,.905f,end*.976f,.155f,.672f,.161f,boot);
            for (int row=0; row<2; ++row)
                oval(s*.777f,.716f+row*.391f,end*1.059f,.034f,.034f,.02f,brass);
        }
    }
    // Pack five across to keep the hero visible over a full cart.
    const int skins[] = {0xf52a2a,0xfc4b1f,0xd91f37,0xff2632};
    for (int i=0; i<apples; ++i) {
        int layer = i/30;
        float x = ((i%5)-2)*.302f+.008f*sinf(i*15.0f);
        float z = ((i/5)%6-2.5f)*.316f+.011f*cosf(i*26.0f);
        joint(x,.811f+layer*.255f+.014f*cosf(i*8.0f),z);
        rlScalef(.8f,.8f,.8f);
        rlRotatef(137.5f*i,0,1,0);
        rlRotatef(19*sinf(i*7.0f),1,0,0);
        apple(false,skins[(i+i/7+i/3)%4],i+30<apples);
        rlPopMatrix();
    }
    finish();
}
