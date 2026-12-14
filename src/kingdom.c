#include "kingdom.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stddef.h>

#define COUNT(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define RGB(c) ((Color){(c)>>16, ((c)>>8)&255, (c)&255, 255})
#define WOOD RGB(0x94502e)
#define BARK RGB(0x603644)
#define OAK RGB(0xd38a44)
#define BRASS RGB(0xffc03d)
#define CREAM RGB(0xffefbc)
#define STONE RGB(0xc8c0b4)
#define SLATE RGB(0x524864)
#define TEAL RGB(0x228680)
#define BERRY RGB(0xd13253)

static const Vector2 places[LANDMARK_COUNT] = {
    [ALTAR] = {0,-6}, [WELL] = {-6,-6}, [FARM] = {-20,-10}, [COTTAGE] = {24,10},
    [ORCHARD] = {-29,-2}, [SWIM] = {40,-37.5f}, [SUMMIT] = {36,-10}, [RUINS] = {17,26},
    [CASTLE] = {2,-53}, [ROYAL] = {24,-44}, [KEEPER] = {1.5f,-26.5f}, [MILL] = {-38,18.5f},
    [DECREE] = {-2.5f,-1.66f}, [STALL] = {5.65f,-5.4f}
};
static const Vector2 escort[] = {{17,-16},{16,-12},{15,-8},{15,-2},{19,0},{19,7.5f},{22,10},{24,10}};
static const Vector2 trees[] = {
    {-36,-9},{-29,-9},{-23,-8},{-39,-2},{-33,-2},{-25,1},{-36,5},{-29,6},
    {18,-48},{24,-49},{30,-48},{18,-56},{24,-57},{30,-56}
};
static const Vector2 shade_trees[] = {
    {-12,-2},{8,2},{13,-19},{-15,-20},{-4,10},{6,15},{-22,29},{-29,17},
    {32,13},{36,31},{-31,-38},{-35,-51},{-10,-46},{9,-40},{41,-53},{42,-24},
    {13.5f,-11.75f},{19,-18},{36,-42},{44,-39}
};
typedef struct { float x,z,size; unsigned roof; } House;
static const House houses[] = {
    {-9,-14,1.02f,0xe54736}, {8,-14,1.08f,0x177f98}, {-10,5,.92f,0xee9331},
    {14,7,.88f,0xcb3956}, {24,6,1,0xf06a29}, {-20,-17.5f,1.28f,0xbf3036},
    {-34,-20,.87f,0x238a97}, {-24,-50,.95f,0xe77838}, {34,24,.93f,0x497891}
};
typedef struct { float x,z, x2,z2; } Line;
static const Line fences[] = {
    {-39,-13,-26,-13}, {-42,-10,-42,7}, {-39,9,-36,9}, {-32,9,-23,9}, {-21,8,-21,2},
    {-15,-11,-15,-5}, {-8,-11,-4,-11}, {4,-11,8,-11}, {-8,1,-4,1}, {10,5,10,11},
    {20,4,20,7}, {28,4,28,10}, {-30,-21,-27,-21}, {-12,17,-7,17},
    {-2.2f,-35,-2.2f,-29}, {2.2f,-35,2.2f,-29}
};
static const Line garden[] = {
    {14,-44,22,-44}, {26,-44,34,-44}, {14,-61,14,-44}, {34,-61,34,-44}, {14,-61,34,-61}
};
static const Line roads[] = {
    {0,9,0,-29}, {-13,-8,15,-8}, {-13,-8,-13,-12}, {-13,-12,-17,-12}, {-17,-12,-19,-8},
    {-19,-8,-29,-2}, {-29,-2,-34,5}, {-34,5,-34,13}, {-34,13,-33,17},
    {-33,17,-35,19}, {-35,19,-38,18.5f}, {-20,13,-34,13},
    {-19,-8,-21,-11}, {-21,-11,-25,-12}, {-25,-12,-25,-22}, {-25,-22,-21,-24},
    {-21,-24,0,-24}, {-24,-47,-20,-43}, {-20,-43,-3,-43}, {-3,-43,2,-48}, {2,-48,2,-54},
    {2,-48,9,-42}, {9,-42,24,-41}, {24,-41,24,-45}, {0,-35,2,-48},
    {24,-41,31,-41}, {31,-41,35,-38}, {35,-38,40,-37.5f}, {17,-16,15,-8},
    {15,-8,26,-10}, {15,-8,15,-2}, {15,-2,19,0}, {19,0,19,7.5f}, {19,7.5f,23,10},
    {23,10,24,9}, {23,10,24,18}, {24,18,18,22}, {18,22,-7,22},
    {-7,22,-7,26}, {-7,22,0,10}, {-13,-7,-14,5}, {-14,5,-20,13}, {-20,13,-7,22},
    {-14,5,-13,8.5f}, {-13,8.5f,-7,8.5f}, {-7,8.5f,0,3},
    {0,3,7,7}, {7,7,9,12}, {9,12,19,11}, {19,11,23,10}
};
typedef struct { float x,z; const char *text; int arrow; } Sign;
enum { KEEPER_SIGN };
static const Sign signs[] = {
    [KEEPER_SIGN] = {-3.75f,-26.9f,"KEEPER",1},
    {-4.9f,-10.8f,"ORCHARD",-1}, {5.3f,-10.8f,"SUMMIT",1},
    {-30.3f,8.9f,"POST OFFICE",-1}, {29,-43,"LESSONS",1},
    {-9.7f,24.6f,"RUINS",1}, {22.4f,-12.1f,"SUMMIT",1},
};

static float sq(float a) { return a*a; }
static float dist2(float x, float z, Vector2 p) { return sq(x-p.x)+sq(z-p.y); }
static float line_dist2(float x, float z, Line line) {
    float dx = line.x2-line.x, dz = line.z2-line.z;
    float t = Clamp(((x-line.x)*dx + (z-line.z)*dz)/(dx*dx + dz*dz), 0, 1);
    return sq(x-line.x-t*dx)+sq(z-line.z-t*dz);
}

static float hill(float x, float z, float r) {
    return sq(fmaxf(0, 1-(x*x+z*z)/(r*r)));
}

static float field(float x, float z) {
    return 4.8f*hill(x+36,z+2,17) + 3.9f*hill(x+17,z-19,13) +
           2.3f*hill(x-35,z-25,13) + 2.6f*hill(x+38,z+54,12);
}

// The outer cliff narrows by the width of the trail over one turn.
static float rim(float turn) { return 11.5f - turn*4; }
static float climb(float turn) { return 10*Clamp((turn-.04f)/.90f,0,1); }
static float column_x(int i) { return -3+5*i; }

float ground_y(float x, float z) {
    if (fabsf(z-26) <= 1.6f)
        for (int i = 0; i < 5; i++)
            if (fabsf(x-column_x(i)) <= 1.6f) return (float)i+1;
    float d2 = dist2(x,z,places[SUMMIT]);
    if (d2 <= sq(rim(0))) {
        float turn = atan2f(-10-z,36-x)/(2*PI);
        if (turn < 0) turn++;
        if (d2 < sq(rim(turn)-4)) return 10;
        if (d2 <= sq(rim(turn))) return climb(turn);
    }
    return field(x,z);
}

bool in_water(float x, float z) {
    return z > RIVER_NORTH && z < RIVER_SOUTH && fabsf(x)>2.1f;
}

static Vector3 v(float x, float y, float z) { return (Vector3){x,y,z}; }
static Vector3 at(Vector2 p) { return v(p.x,ground_y(p.x,p.y),p.y); }
Vector3 landmark(Landmark id) { return at(places[id]); }
int tree_count(void) { return COUNT(trees); }
Vector3 tree_pos(int i) { return at(trees[i]); }
int greg_count(void) { return COUNT(escort); }
Vector3 greg_point(int i) { return at(escort[i]); }

static bool obstacle(float x, float z, float y, float r, unsigned access, bool camera) {
    if (x < WEST+r || x > EAST-r || z < NORTH+r || z > SOUTH-r) return true;
    if ((camera || y >= 0) && y+.2f < ground_y(x,z)) return true;
    if (!(access & OPEN_BRIDGE) && (!camera || y < 1.8f) && fabsf(x) < 2.3f+r && fabsf(z+32) < 3.2f+r) return true;
    if ((!(access & OPEN_ORCHARD) || (camera && y>2.9f)) && fabsf(x-24) < 2+r && fabsf(z+44) < .21f+r) return true;
    if (x > -7-r && x < 11+r && z < -55+r) return true;
    if (sq(x+38)+sq(z-15) < sq(2.55f+r)) return true;
    if ((!camera || y<3.1f) && fabsf(x-places[STALL].x)<1.65f+r && fabsf(z-places[STALL].y)<1+r) return true;
    // Low props stop the player and cart without pushing the camera in.
    if (!camera) {
        if (dist2(x,z,places[ALTAR]) < sq(1.05f+r)) return true;
        if (dist2(x,z,places[WELL]) < sq(1.1f+r)) return true;
        if (dist2(x,z,places[DECREE])<sq(.37f+r)) return true;
        for (int i = 0; i < COUNT(signs); i++)
            if (fabsf(x-signs[i].x) < r+1.25f && fabsf(z-signs[i].z) < r+.1f) return true;
        for (int i = 0; i < COUNT(fences); i++)
            if (line_dist2(x,z,fences[i]) < sq(r+.1f)) return true;
    }
    if (!camera || y < 2.1f)
        for (int i = 0; i < COUNT(garden); i++)
            if (line_dist2(x,z,garden[i]) < sq(r+.28f)) return true;
    for (int i = 0; i < COUNT(houses); i++) {
        House h = houses[i];
        if (fabsf(x-h.x) < h.size*2.6f+r && fabsf(z-h.z) < h.size*2.2f+r) return true;
    }
    float trunk = camera ? Lerp(.36f,2.57f,Clamp((y-field(x,z)-1.65f)/.85f,0,1)) : .36f;
    for (int i = 0; i < COUNT(trees); i++)
        if (dist2(x,z,trees[i]) < sq(trunk+r)) return true;
    for (int i = 0; i < COUNT(shade_trees); i++)
        if (dist2(x,z,shade_trees[i]) < sq(trunk+r)) return true;
    return false;
}

bool blocked(float x, float z, float y, float r, unsigned access) {
    return obstacle(x,z,y,r,access,false);
}

// Lift the view over smooth hills. Cliff faces and buildings still shorten the boom.
float camera_pitch_limit(Vector3 target, Vector3 forward, float reach) {
    float slope=-1;
    for (int i=1;i<=10;i++) {
        float d=reach*i/10;
        float floor=field(target.x-forward.x*d,target.z-forward.z*d);
        slope=fmaxf(slope,(floor+.42f-target.y)/d);
    }
    return -atanf(slope);
}

bool camera_blocked(Vector3 p, unsigned access) {
    return obstacle(p.x,p.z,p.y-.38f,.13f,access,true);
}

// Bake the landscape in one pass. Separate meshes move only when a tree is
// shaken, the orchard opens, or a breeze catches the sails and clouds.
static Mesh scenery, closure, gate, sails, clouds, crowns[COUNT(trees)];
static Material paint;
static Mesh batch;
static int capacity;
static Vector3 origin;
static float scale;
static unsigned seed;

static float random01(void) {
    seed = seed*1664525u + 1013904223u;
    return (float)(seed>>8)/16777216;
}

static void local(float x, float y, float z, float size) {
    origin = v(x,y,z);
    scale = size;
}

static void finish(Mesh *out) {
    batch.triangleCount = batch.vertexCount/3;
    UploadMesh(&batch,false);
    MemFree(batch.vertices);
    MemFree(batch.colors);
    batch.vertices = NULL;
    batch.colors = NULL;
    *out = batch;
    batch = (Mesh){0};
    capacity = 0;
}

static void vertex(Vector3 p, Color c) {
    if (batch.vertexCount == capacity) {
        capacity = capacity ? 2*capacity : 4096;
        batch.vertices = MemRealloc(batch.vertices,capacity*sizeof(Vector3));
        batch.colors = MemRealloc(batch.colors,capacity*sizeof(Color));
    }
    int i = batch.vertexCount++;
    ((Vector3*)batch.vertices)[i] = Vector3Add(origin,Vector3Scale(p,scale));
    ((Color*)batch.colors)[i] = c;
}

static Color tint(Color c, float light) {
    return (Color){fminf(255,c.r*light), fminf(255,c.g*light), fminf(255,c.b*(.4f+.6f*light)),255};
}

static Color light(Vector3 a, Vector3 b, Vector3 c, Color color) {
    Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b,a), Vector3Subtract(c,a)));
    float sun = fmaxf(0,-.54f*n.x+.78f*n.y+.42f*n.z);
    return tint(color,.76f+.36f*sun+.04f*n.y);
}

static void triangle(Vector3 a, Vector3 b, Vector3 c, Color color) {
    vertex(a,color); vertex(b,color); vertex(c,color);
}

static void face(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color color) {
    Color lit = light(a,b,c,color);
    triangle(a,b,c,lit);
    triangle(a,c,d,lit);
}

static void box(float x, float y, float z, float w, float h, float d, Color color) {
    float x0=x-w*.5f, x1=x+w*.5f, y0=y-h*.5f, y1=y+h*.5f, z0=z-d*.5f, z1=z+d*.5f;
    Vector3 a=v(x0,y0,z1), b=v(x1,y0,z1), c=v(x1,y1,z1), e=v(x0,y1,z1);
    Vector3 f=v(x0,y0,z0), g=v(x1,y0,z0), k=v(x1,y1,z0), m=v(x0,y1,z0);
    face(a,b,c,e,color); face(g,f,m,k,color);
    face(f,a,e,m,color); face(b,g,k,c,color);
    face(e,c,k,m,color); face(f,g,b,a,color);
}

// Rectangular timber along a segment, width perpendicular to its plan view.
static void beam(Vector3 a, Vector3 b, float w, float h, Color color) {
    Vector3 d = Vector3Normalize(Vector3Subtract(b,a));
    Vector3 u = fabsf(d.y)>.9999f ? v(0,0,1) : Vector3Normalize(v(-d.z,0,d.x));
    Vector3 n = Vector3Scale(Vector3CrossProduct(u,d),h*.5f);
    u = Vector3Scale(u,w*.5f);
    Vector3 p[] = {Vector3Add(u,n), Vector3Subtract(u,n), Vector3Negate(Vector3Add(u,n)), Vector3Subtract(n,u)};
    for (int i=0; i<4; i++) {
        int j = (i+1)%4;
        face(Vector3Add(a,p[i]),Vector3Add(a,p[j]),Vector3Add(b,p[j]),Vector3Add(b,p[i]),color);
    }
    face(Vector3Add(b,p[0]),Vector3Add(b,p[1]),Vector3Add(b,p[2]),Vector3Add(b,p[3]),color);
    face(Vector3Add(a,p[3]),Vector3Add(a,p[2]),Vector3Add(a,p[1]),Vector3Add(a,p[0]),color);
}

static Vector3 polar(float x, float y, float z, float rx, float rz, float a) {
    return v(x+rx*cosf(a), y, z+rz*sinf(a));
}

static void taper(float x, float y, float z, float r, float top, float h, int sides, Color c) {
    for (int i=0; i<sides; i++) {
        float a = i*(2*PI/sides), b = (i+1)*(2*PI/sides);
        Vector3 p = polar(x,y,z,r,r,a), q = polar(x,y,z,r,r,b);
        Vector3 u = polar(x,y+h,z,top,top,a), t = polar(x,y+h,z,top,top,b);
        face(p,u,t,q,c);
        triangle(v(x,y+h,z),t,u,tint(c,1.08f));
        triangle(v(x,y,z),p,q,tint(c,.68f));
    }
}

static void orb(float x, float y, float z, float rx, float ry, float rz, Color color) {
    const int sides = 7;
    const float radii[] = {.0001f,.78f,1,.78f,.0001f}, heights[] = {-1,-.62f,0,.62f,1};
    for (int i=0; i<4; i++) {
        float bottom = y+heights[i]*ry, top = y+heights[i+1]*ry;
        float r = radii[i], t = radii[i+1];
        for (int j=0; j<sides; j++) {
            float a = j*(2*PI/sides), b = (j+1)*(2*PI/sides);
            face(polar(x,bottom,z,rx*r,rz*r,a), polar(x,top,z,rx*t,rz*t,a),
                 polar(x,top,z,rx*t,rz*t,b), polar(x,bottom,z,rx*r,rz*r,b),color);
        }
    }
}

static float path(float x, float z) {
    float d2 = 25;
    for (int i=0; i<COUNT(roads); i++) d2 = fminf(d2,line_dist2(x,z,roads[i]));
    float edge = sqrtf(d2)-1.5f;
    edge = fminf(edge,sqrtf(dist2(x,z,places[ALTAR]))-4.5f);
    edge = fminf(edge,sqrtf(dist2(x,z,places[CASTLE]))-4);
    edge = fminf(edge,sqrtf(dist2(x,z,places[FARM]))-3);
    edge = fminf(edge,sqrtf(dist2(x,z,places[COTTAGE]))-2.8f);
    edge = fminf(edge,sqrtf(dist2(x,z,places[MILL]))-2.45f);
    edge = fminf(edge,sqrtf(dist2(x,z,places[SWIM]))-3.28f);
    return edge+.14f*sinf(1.6f*x+.9f*z)+.12f*cosf(.6f*x-2*z);
}

static float shade(float x, float z) {
    float o = 1;
    for (int i=0; i<COUNT(trees); i++) {
        o = fminf(o,.45f+.33f*dist2(x,z,trees[i]));
        o = fminf(o,.59f+.05f*dist2(x-1.2f,z+1,trees[i]));
    }
    for (int i=0; i<COUNT(shade_trees); i++) {
        o = fminf(o,.46f+.26f*dist2(x,z,shade_trees[i]));
        o = fminf(o,.59f+.044f*dist2(x-1.2f,z+1,shade_trees[i]));
    }
    for (int i=0; i<COUNT(houses); i++) {
        House h = houses[i];
        float edge = fmaxf(fabsf(x-h.x-.55f)-3*h.size, fabsf(z-h.z+.44f)-2.6f*h.size);
        o = fminf(o,.6f+.4f*Clamp(edge,0,1));
    }
    for (int i=0; i<COUNT(fences); i++) o = fminf(o,.68f+line_dist2(x-.25f,z+.1f,fences[i]));
    for (int i=0; i<COUNT(garden); i++) o = fminf(o,.58f+line_dist2(x-.3f,z+.15f,garden[i]));
    for (int i=0; i<5; i++) {
        float edge = fmaxf(fabsf(x-column_x(i)-i*.3f)-1.7f, fabsf(z-26+i*.27f)-1.7f);
        o = fminf(o,.6f+.5f*Clamp(edge,0,1));
    }
    o = fminf(o,.47f+.18f*dist2(x-.4f,z+.25f,places[ALTAR]));
    o = fminf(o,.53f+.28f*sq(x-places[DECREE].x-.23f)+.76f*sq(z-places[DECREE].y+.17f));
    o = fminf(o,.43f+.15f*dist2(x-.6f,z+.4f,places[WELL]));
    o = fminf(o,.41f+.037f*(sq(x+37)+sq(z-14)));
    return o;
}

static Color meadow(float x, float z) {
    float edge = path(x,z);
    float noise = .5f+.23f*sinf(.72f*x+.5f*z)+.19f*cosf(.74f*z-.46f*x)+.08f*sinf(2*z+x);
    Color grass = ColorLerp(RGB(0x75bd47),RGB(0xb1d64a),noise);
    if (z < RIVER_NORTH) grass = ColorLerp(RGB(0x4ab871),RGB(0x95d966),noise);
    Color c = tint(grass,(.963f+.074f*random01())*shade(x,z));
    // Interpolate distance to the path in the unused alpha channel. This
    // keeps the footpath crisp without needing a denser terrain mesh.
    c.a=(unsigned char)Clamp(127+edge*100,0,254);
    return c;
}

typedef struct { Vector3 pos; Color color; } Sample;
static void emit(Sample s) { vertex(s.pos,s.color); }

static void landscape(void) {
    // Sample shared vertices once so the mottled fields and soft shadows join seamlessly.
    enum { margin=4, width=2*(EAST-WEST+2*margin)+1 };
    Sample row[2][width];
    for (int j=0; j<=2*(SOUTH-NORTH+2*margin); j++) {
        float z = NORTH-margin+j*.5f;
        if (z > RIVER_NORTH && z < RIVER_SOUTH) continue;
        Sample *now = row[j%2], *prev = row[(j+1)%2];
        for (int i=0; i<width; i++) {
            float x = WEST-margin+i*.5f;
            now[i] = (Sample){v(x,field(x,z),z),meadow(x,z)};
            if (j && i && z != RIVER_SOUTH) {
                emit(prev[i-1]); emit(now[i-1]); emit(now[i]);
                emit(prev[i-1]); emit(now[i]); emit(prev[i]);
            }
        }
    }
    for (int i=0; i<4300; i++) {
        float x=WEST+random01()*(EAST-WEST), z=NORTH+random01()*(SOUTH-NORTH);
        if (fabsf(z+32)<3.1f || ground_y(x,z) > field(x,z)+.1f) continue;
        float edge=path(x,z);
        local(x,field(x,z),z,.45f+.7f*random01());
        if (edge<0) {
            Color c = random01()<.6f ? RGB(0xe8b36a) : RGB(0xffe296);
            face(v(-.16f,.014f,0),v(-.09f,.014f,.08f),v(.16f,.014f,.05f),v(.1f,.014f,-.07f),c);
        } else {
            Color c = random01()<.6f ? RGB(0x66ac38) : RGB(0xcdeb50);
            for (int j=-1; j<=1; j++) {
                float a=2.1f*j+x;
                Vector3 p = polar(0,-.025f,0,.1f,.1f,a);
                Vector3 q = polar(0,-.025f,0,.1f,.1f,a+1.8f);
                Vector3 tip = polar(0,.12f+.12f*random01(),0,.23f,.23f,a+1);
                triangle(p,tip,q,c); triangle(p,q,tip,c);
            }
        }
    }
    local(0,0,0,1);
}

static void flower_bed(float x, float z, int count, float radius, Color petals) {
    for (int i=0; i<count; i++) {
        float a = i*2.4f, r = radius*sqrtf((i+.25f)/count);
        float px=x+r*cosf(a), pz=z+r*sinf(a);
        local(px,field(px,pz),pz,.65f+.58f*random01());
        float h = .19f+.19f*random01();
        box(0,h*.5f,0,.035f,h,.035f,RGB(0x48853a));
        beam(v(0,.05f,0),v(.13f,.15f,.05f),.08f,.025f,RGB(0x73be32));
        box(0,h,0,.23f,.085f,.084f,petals);
        box(0,h,0,.09f,.22f,.08f,petals);
        box(0,h,.015f,.09f,.09f,.12f,BRASS);
    }
    local(0,0,0,1);
}

static Vector3 trail(float t, float edge, float y) {
    float r = rim(t)-edge;
    return polar(36,y,-10,-r,-r,t==1 ? 0 : 2*PI*t);
}

static Vector3 rock(float t, float edge, int layer, float low, float top) {
    float u=layer*.25f;
    if (layer>0 && layer<4) {
        float a=2*PI*t;
        u+=.049f*sinf(6*a+layer)+.021f*cosf(11*a);
        edge+=.165f*sinf(9*a+layer)+.12f*cosf(17*a);
    }
    return trail(t,edge,Lerp(low,top,u));
}

static void mountain(void) {
    const int steps = 100;
    for (int i=0; i<steps; i++) {
        float a=(float)i/steps, b=(float)(i+1)/steps;
        float ya=climb(a)+.005f, yb=climb(b)+.005f;
        float edges[] = {0,.57f,3.45f,4};
        Color grass = i<65 ? RGB(0xa4d54b) : RGB(0xc0e984);
        for (int j=0; j<3; j++) {
            float l=edges[j], r=edges[j+1];
            face(trail(a,l,ya),trail(a,r,ya),trail(b,r,yb),trail(b,l,yb),
                 j==1 ? tint(RGB(0xeabb73),.94f+.08f*random01()) : grass);
        }
        triangle(v(36,10,-10),trail(b,4,10),trail(a,4,10),grass);
        for (int side=0; side<=4; side+=4) {
            float topA=side?10:ya, topB=side?10:yb, lowA=side?ya:0, lowB=side?yb:0;
            float lipA = fmaxf(topA-.22f,lowA), lipB=fmaxf(topB-.22f,lowB);
            face(trail(a,side,lipA),trail(a,side,topA),trail(b,side,topB),trail(b,side,lipB),grass);
            if (topA-lowA>1 && i%4==1) {
                Vector3 p=trail(a,side,lipA-.29f);
                orb(p.x,p.y,p.z,.31f,.51f,.34f,RGB(0x83bc36));
            }
            for (int j=0; j<4; j++) {
                Color stone=tint(RGB(0xbc8265),.81f+j*.08f+.12f*random01());
                face(rock(a,side,j,lowA,lipA),rock(a,side,j+1,lowA,lipA),
                     rock(b,side,j+1,lowB,lipB),rock(b,side,j,lowB,lipB),stone);
            }
        }
        if (i%5==2) {
            Vector3 p=trail(a,.27f,ya);
            taper(p.x,p.y-.11f,p.z,.11f,.10f,.65f,6,WOOD);
            taper(p.x,p.y+.39f,p.z,.12f,.12f,.14f,6,BRASS);
        }
    }
    taper(36,10,-10,1.91f,1.91f,.021f,16,CREAM);
    taper(36,10.021f,-10,1.71f,1.71f,.014f,16,TEAL);
    taper(36,10.035f,-10,1.24f,1.24f,.012f,12,BRASS);
    for (int s=-1;s<=1;s+=2) {
        taper(36+s*1.78f,10,-11.45f,.34f,.27f,1.09f,6,SLATE);
        taper(36+s*1.78f,11,-11.45f,.39f,.36f,.24f,6,BRASS);
        orb(36+s*1.78f,11.51f,-11.45f,.28f,.31f,.28f,CREAM);
    }
}

static void ruins(void) {
    local(0,0,0,1);
    for (int i=0; i<5; i++) {
        float x=column_x(i), h=i+1;
        local(x,0,26,1);
        box(0,.16f,0,3.2f,.32f,3.2f,SLATE);
        box(0,h*.5f,0,2.82f,h-.18f,2.82f,RGB(0x62978a));
        for (int j=1;j<h;j++) box(0,j-.2f,0,2.88f,.1f,2.88f,RGB(0x357c74));
        box(0,h-.34f,0,3.03f,.25f,3.03f,SLATE);
        box(0,h-.19f,0,3.17f,.14f,3.17f,BRASS);
        box(0,h-.07f,0,3.2f,.14f,3.2f,CREAM);
        for (int s=-1;s<=1;s+=2) {
            box(s*1.23f,h*.5f,0,.26f,h-.36f,2.96f,RGB(0x8fc69b));
            if (i<4) beam(v(-.43f,h+.01f,s*.63f),v(.41f,h+.01f,0),.25f,.02f,TEAL);
        }
        if (i==4) {
            taper(0,h,0,1.38f,1.38f,.016f,12,BRASS);
            taper(0,h+.016f,0,1.13f,1.13f,.012f,12,TEAL);
        }
    }
    local(0,0,0,1);
}

static void roof(float w, float base, float rise, float depth, Color color) {
    for (int side=-1; side<=1; side+=2) {
        float x=side*w;
        beam(v(0,base+rise,0),v(x,base,0),depth,.23f,BARK);
        for (int i=0; i<6; i++) {
            float a=i/6.f, b=a+.18f;
            beam(v(x*a,base+rise*(1-a)+.21f,0),v(x*b,base+rise*(1-b)+.24f,0),
                 depth+.12f,.17f,tint(color,.92f+.12f*random01()));
        }
        for (int end=-1; end<=1; end+=2) {
            float z=end*(depth*.5f+.06f);
            beam(v(0,base+rise+.16f,z),v(x*1.04f,base+.05f,z),.16f,.23f,CREAM);
        }
    }
    box(0,base+rise+.27f,0,.38f,.27f,depth+.4f,tint(color,1.18f));
}

static void window_frame(float x, float y, float z, Color shutter) {
    box(x,y,z,1.1f,1.35f,.13f,BARK);
    box(x,y,z+.066f,.87f,1.13f,.02f,RGB(0x315470));
    box(x,y,z+.105f,.08f,1.2f,.06f,CREAM);
    box(x,y+.12f,z+.105f,.96f,.08f,.06f,CREAM);
    for (int s=-1;s<=1;s+=2) {
        box(x+s*.72f,y,z,.33f,1.29f,.11f,shutter);
        box(x+s*.72f,y+.38f,z+.06f,.33f,.08f,.06f,BARK);
        box(x+s*.72f,y-.38f,z+.06f,.33f,.08f,.06f,BARK);
    }
    box(x,y-.71f,z+.12f,1.32f,.21f,.35f,WOOD);
    for (int i=-2;i<=2;i++) {
        box(x+i*.23f,y-.52f,z+.27f,.26f,.22f,.24f,RGB(0x589944));
        box(x+i*.23f,y-.38f+(i%2)*.08f,z+.32f,.14f,.13f,.14f,i%2 ? CREAM : BERRY);
    }
}

static void house(House home) {
    float x=home.x,z=home.z,s=home.size;
    local(x,field(x,z),z,s);
    Color roof_color = RGB(home.roof);
    Color shutter = roof_color.r > 150 ? TEAL : RGB(0xe25830);
    box(0,.05f,0,5.25f,1.1f,4.45f,RGB(0xa88678));
    box(0,2,0,5.2f,2.88f,4.4f,CREAM);
    box(0,.58f,0,5.45f,.2f,4.58f,WOOD);
    box(0,3.3f,0,5.33f,.22f,4.59f,WOOD);
    for (int side=-1;side<=1;side+=2) {
        float front=side*2.2f;
        triangle(v(-2.6f*side,3.3f,front),v(2.6f*side,3.3f,front),v(0,5.91f,front),tint(CREAM,.9f));
        box(0,4.5f,front,.19f,2.63f,.18f,WOOD);
        box(0,4.3f,front,3.3f,.15f,.17f,WOOD);
        for (int j=-1;j<=1;j+=2) {
            box(j*2.55f,1.96f,front,.23f,2.67f,.21f,WOOD);
            beam(v(j*1.86f,3.35f,front),v(j*.22f,4.34f,front),.13f,.13f,WOOD);
            box(j*1.39f,1.73f,-2.21f,1.03f,1.29f,.1f,BARK);
            box(j*1.39f,1.73f,-2.27f,.86f,1.07f,.1f,RGB(0x416480));
            box(j*1.39f,1.73f,-2.33f,.11f,1.1f,.1f,CREAM);
        }
        box(2.6f*side,1.96f,0,.18f,2.7f,.19f,WOOD);
        for (int j=-1;j<=1;j+=2) {
            box(2.6f*side,1.76f,j*1.08f,.12f,1.41f,1.12f,BARK);
            box(2.67f*side,1.76f,j*1.08f,.06f,1.15f,.92f,RGB(0x3d5a79));
            box(2.71f*side,1.76f,j*1.08f,.06f,.09f,.92f,CREAM);
            box(2.71f*side,1.76f,j*1.08f,.06f,1.15f,.09f,CREAM);
        }
        window_frame(side*1.6f,1.86f,2.23f,shutter);
    }
    box(0,1.21f,2.27f,1.39f,2.45f,.17f,BARK);
    box(0,1.15f,2.36f,1.12f,2.28f,.13f,shutter);
    box(0,2.51f,2.45f,1.64f,.17f,.57f,WOOD);
    box(0,.08f,2.45f,1.74f,.16f,.83f,STONE);
    orb(.36f,1.13f,2.46f,.11f,.11f,.11f,BRASS);
    roof(3.2f,3.17f,2.71f,5.5f,roof_color);
    box(1.68f,5.08f,-.8f,.78f,2.42f,.77f,RGB(0xa75343));
    box(1.68f,6.19f,-.8f,.91f,.25f,.92f,CREAM);
    box(1.68f,6.32f,-.8f,.67f,.02f,.67f,BARK);
    for (int side=-1;side<=1;side+=2)
        flower_bed(x+side*1.93f*s,z+2.94f*s,7,.82f,side<0 ? PINK : CREAM);
}

static void trunk(void) {
    taper(0,-.45f,0,.51f,.3f,1.3f,7,WOOD);
    taper(0,.83f,0,.31f,.19f,2.72f,7,WOOD);
    for (int i=0;i<4;i++) {
        float a=i*1.57f+.32f;
        beam(polar(0,-.04f,0,.8f,.8f,a),v(0,.63f,0),.19f,.24f,WOOD);
        beam(v(0,1.7f+i*.15f,0),polar(0,3.2f,0,1.2f,1.2f,a),.24f,.25f,WOOD);
    }
}

static void crown(bool fruit, bool royal, Color leaf) {
    for (int i=0; i<5; i++) {
        float a=i*2*PI/5;
        orb(1.19f*cosf(a),3.55f+.2f*sinf(2*a),1.19f*sinf(a),1.36f,1.16f,1.3f,
            tint(leaf,.82f+.21f*random01()));
    }
    orb(-.18f,4.55f,.15f,1.83f,1.45f,1.77f,tint(leaf,1.16f));
    if (fruit) {
        for (int i=0;i<10;i++) {
            float a=i*PI*.2f, r=i%2?1.78f:2.3f;
            float x=r*cosf(a), y=2.82f+.36f*cosf(2*a), z=r*sinf(a);
            orb(x,y,z,.22f,.23f,.22f,royal?RGB(0xff425d):RGB(0xf63424));
            beam(v(x,y+.18f,z),v(x+.14f,y+.31f,z),.14f,.04f,RGB(0xbbdd34));
        }
    }
}

static void forest(void) {
    for (int i=0; i<COUNT(shade_trees); i++) {
        Vector3 p=at(shade_trees[i]);
        local(p.x,p.y,p.z,1.03f+.16f*random01());
        trunk();
        Color leaves[] = {RGB(0x6ab42c),RGB(0x47ad58),RGB(0xeea931),RGB(0x88c527)};
        crown(false,false,leaves[i%4]);
        flower_bed(p.x,p.z+1,7,1,i%2?CREAM:PINK);
    }
    for (int i=0; i<COUNT(trees); i++) {
        Vector3 p=tree_pos(i);
        local(p.x,p.y,p.z,1);
        trunk();
        if (i>=ROYAL_TREE) taper(0,.91f,0,.34f,.33f,.16f,7,BRASS);
    }
    local(0,0,0,1);
}

static void rail(Line l, bool stone) {
    float length = fabsf(l.x-l.x2)+fabsf(l.z-l.z2);
    int n = (int)ceilf(length/2.3f);
    Vector3 prev = {0};
    for (int i=0; i<=n; i++) {
        float t=(float)i/n;
        float x=Lerp(l.x,l.x2,t), z=Lerp(l.z,l.z2,t), y=field(x,z);
        if (stone) {
            box(x,y+1,z,.68f,2,.68f,STONE);
            box(x,y+2,z,.81f,.18f,.81f,CREAM);
            orb(x,y+2.27f,z,.22f,.24f,.22f,BRASS);
        } else {
            box(x,y+.54f,z,.21f,1.21f,.21f,WOOD);
            box(x,y+1.1f,z,.22f,.1f,.22f,OAK);
        }
        Vector3 p=v(x,y+.72f,z);
        if (i) {
            if (stone) {
                beam(prev,p,.51f,1.54f,RGB(0xd5caaf));
                beam(Vector3Add(prev,v(0,.79f,0)),Vector3Add(p,v(0,.79f,0)),.62f,.16f,TEAL);
            } else {
                for (float dy=-.32f;dy<.3f;dy+=.51f)
                    beam(Vector3Add(prev,v(0,dy,0)),Vector3Add(p,v(0,dy,0)),.115f,.17f,OAK);
            }
        }
        prev=p;
    }
}

static void mill(void) {
    local(-38,0,15,1);
    taper(0,-.1f,0,2.6f,1.74f,7.3f,12,CREAM);
    taper(0,0,0,2.65f,2.55f,.77f,12,STONE);
    taper(0,6.9f,0,2.22f,2.22f,.52f,12,WOOD);
    taper(0,7.38f,0,2.53f,.09f,2.58f,12,TEAL);
    box(0,8.05f,2,.38f,.38f,2,WOOD);
    box(0,1.19f,2.45f,1.52f,2.38f,.42f,BARK);
    box(0,1.11f,2.67f,1.24f,2.22f,.08f,TEAL);
    box(0,1.05f,2.73f,.57f,.17f,.06f,BRASS);
    box(0,1.06f,2.77f,.46f,.08f,.02f,SLATE);
    orb(.45f,.98f,2.75f,.09f,.1f,.09f,BRASS);
    box(0,2.68f,2.44f,3.32f,.81f,.41f,BRASS);
    box(0,2.68f,2.66f,3.18f,.68f,.07f,BERRY);
    // Envelope above the door.
    box(0,4.59f,2.05f,1.69f,1.13f,.21f,BERRY);
    box(0,4.59f,2.17f,1.51f,.95f,.05f,CREAM);
    for (int s=-1;s<=1;s+=2)
        beam(v(.78f*s,5.04f,2.22f),v(0,4.46f,2.22f),.06f,.08f,BERRY);
    orb(0,4.46f,2.26f,.14f,.14f,.07f,BRASS);
    local(0,0,0,1);
}

static void windmill_sails(void) {
    orb(0,0,.18f,.51f,.51f,.32f,BRASS);
    for (int i=0;i<4;i++) {
        float a=i*PI*.5f;
        Vector3 p=v(cosf(a),sinf(a),0), edge=v(-sinf(a)*1.12f,cosf(a)*1.12f,0);
        Vector3 tip=Vector3Scale(p,4.74f);
        Vector3 end=Vector3Add(tip,edge), inner=Vector3Add(p,Vector3Scale(edge,.6f));
        face(p,tip,end,inner,CREAM);
        face(inner,end,tip,p,CREAM);
        beam(v(0,0,.12f),Vector3Add(tip,v(0,0,.12f)),.15f,.18f,WOOD);
        for (int j=0;j<5;j++) {
            float t=j*.25f;
            beam(Vector3Add(Vector3Lerp(p,tip,t),v(0,0,.02f)),
                 Vector3Add(Vector3Lerp(inner,end,t),v(0,0,.02f)),.07f,.1f,OAK);
        }
    }
}

static void pennant(float x, float y, float z, float size) {
    float s=size;
    taper(x,y,z,.065f*s,.05f*s,2.2f*s,6,WOOD);
    orb(x,y+2.21f*s,z,.13f*s,.13f*s,.13f*s,BRASS);
    Vector3 p=v(x,y+2*s,z), q=v(x,y+.85f*s,z), r=v(x+1.99f*s,y+1.39f*s,z+.18f*s);
    triangle(p,q,r,BERRY);
    triangle(p,r,q,BERRY);
}

static void tower(float x, float z, float r, float h, Color roof_tint) {
    taper(x,0,z,r,r,h,12,RGB(0xffe9ce));
    taper(x,.1f,z,r+.12f,r+.12f,1.2f,12,STONE);
    taper(x,h-.59f,z,r,r+.35f,.61f,12,STONE);
    taper(x,h,z,r+.35f,r+.35f,.49f,12,CREAM);
    taper(x,h+.46f,z,r+.38f,r+.38f,.19f,12,BRASS);
    for (int i=0; r>1 && i<12; i+=2) {
        float a=(i+.5f)*PI/6;
        Vector3 p=polar(x,h-2.2f,z,r*.965f,r*.965f,a);
        float size=fminf(1,.56f*r);
        orb(p.x,p.y,p.z,.22f*size,.81f*size,.22f*size,SLATE);
    }
    float rise=r*2.25f;
    for (int j=0;j<4;j++) {
        float base=h+.65f+rise*j*.25f;
        float width=(r+.75f)*(4-j)*.25f;
        float top=(r+.75f)*(3-j)*.25f;
        taper(x,base,z,width,top*.88f+.001f,.25f*rise,12,tint(roof_tint,.9f+.065f*j));
    }
    orb(x,h+.65f+rise,z,.3f,.38f,.3f,BRASS);
    pennant(x,h+.76f+rise,z,.9f);
}

static void banner(float x, float y, float z) {
    box(x,y+1.62f,z,1.62f,.16f,.18f,BRASS);
    box(x,y,z,1.23f,3.2f,.1f,BERRY);
    triangle(v(x-.62f,y-1.59f,z+.05f),v(x,y-2.17f,z+.05f),v(x+.62f,y-1.59f,z+.05f),BERRY);
    box(x,y-.13f,z+.06f,.77f,.28f,.03f,BRASS);
    for (int i=-1;i<=1;i++)
        triangle(v(x+i*.26f-.135f,y,z+.08f),v(x+i*.26f+.135f,y,z+.08f),
                 v(x+i*.34f,y+(i?.37f:.6f),z+.08f),BRASS);
}

static void palace(void) {
    local(2,0,-55,1);
    Color blue=RGB(0x4169bc);
    box(0,3.21f,-3.66f,15.1f,6.42f,7.1f,RGB(0xffe7c9));
    box(0,.51f,-3.61f,15.4f,1.03f,7.19f,STONE);
    box(0,6.3f,-3.66f,15.6f,.47f,7.54f,STONE);
    for (int j=-7;j<=7;j++) box(j,6.86f,-.15f,.51f,.76f,.61f,CREAM);
    tower(0,-6.42f,3.1f,13.15f,blue);
    for (int s=-1;s<=1;s+=2) {
        tower(s*4.41f,-6.21f,1.44f,10.4f,RGB(0x7647a7));
        tower(s*6.8f,-2.62f,2.12f,8.24f,blue);
        banner(s*3.6f,4.39f,.06f);
        pennant(s*2.3f,6.43f,-.12f,1.17f);
        box(2.31f*s,1.62f,.03f,.48f,3.25f,.44f,STONE);
    }
    box(0,1.66f,-.02f,4.23f,3.35f,.23f,BARK);
    for (int i=0;i<13;i++) {
        float x=(i-6)*.313f;
        float height=3.13f+sqrtf(4-x*x);
        box(x,height*.5f,.03f,.304f,height,.24f,WOOD);
    }
    for (int i=0;i<14;i++) {
        float a=(float)i*PI/14, b=(float)(i+1)*PI/14;
        beam(v(2.31f*cosf(a),3.22f+2.31f*sinf(a),.08f),v(2.31f*cosf(b),3.22f+2.31f*sinf(b),.08f),
             .57f,.64f,i%2?STONE:CREAM);
    }
    box(0,.71f,.17f,4.15f,.23f,.15f,BARK);
    box(0,2.86f,.17f,4.15f,.23f,.15f,BARK);
    for (int s=-1;s<=1;s+=2) {
        orb(.43f*s,1.66f,.28f,.16f,.16f,.12f,BRASS);
        box(s*1.35f,.018f,3.72f,.15f,.024f,7.36f,BRASS);
    }
    box(0,.01f,3.72f,2.63f,.02f,7.36f,BERRY);
    local(0,0,0,1);
    for (int i=0;i<COUNT(garden);i++) rail(garden[i],true);
    for (int s=-1;s<=1;s+=2) {
        float x=24+2.11f*s;
        tower(x,-44,.59f,3.45f,TEAL);
        flower_bed(x+s*1.1f,-42.95f,10,.83f,PINK);
    }
    box(24,3.51f,-44,4.2f,.59f,.51f,TEAL);
    box(24,3.85f,-44,4.2f,.15f,.61f,BRASS);
    for (int s=-1;s<=1;s+=2) {
        box(24,3.51f,-44+s*.99f,3.88f,.7f,.17f,BRASS);
        box(24,3.51f,-44+s*1.02f,3.75f,.59f,.18f,TEAL);
    }
}

static void shop_stall(void) {
    Vector2 p=places[STALL];
    local(p.x,0,p.y,1);
    // Raised wooden counter with a green cloth runner.
    box(0,.07f,0,3.34f,.14f,2.07f,BARK);
    for (int i=-5;i<=5;i++) box(.282f*i,.49f,.75f,.274f,.82f,.45f,WOOD);
    box(0,.27f,.99f,3.2f,.1f,.09f,BARK);
    box(0,.9f,.74f,3.48f,.15f,.72f,BARK);
    box(0,.986f,.74f,3.42f,.045f,.71f,OAK);
    box(0,1.02f,.76f,.94f,.033f,.77f,TEAL);
    box(0,.72f,1.13f,.94f,.62f,.04f,TEAL);
    box(0,.43f,1.16f,.94f,.07f,.035f,BRASS);
    orb(0,.75f,1.16f,.203f,.203f,.052f,BRASS);
    orb(0,.75f,1.21f,.14f,.14f,.022f,RGB(0xffe278));
    for (int s=-1;s<=1;s+=2) {
        for (int j=-1;j<=1;j+=2) {
            box(s*1.53f,1.28f,j*.84f,.144f,2.56f,.144f,BARK);
            box(s*1.53f,1.21f,j*.84f,.19f,.13f,.19f,BRASS);
        }
        box(s*1.53f,2.45f,0,.16f,.17f,2.44f,WOOD);
        beam(v(s*1.53f,1.94f,.84f),v(s*1.04f,2.43f,.84f),.117f,.12f,WOOD);
        orb(s*1.53f,2.65f,0,.14f,.22f,.14f,BRASS);
    }
    // Striped canvas, scalloped edge and brass-framed hanging sign.
    for (int i=-4;i<=4;i++) {
        Color c=i%2 ? CREAM : TEAL;
        float x=i*.406f;
        for (int s=-1;s<=1;s+=2)
            beam(v(x,2.99f,0),v(x,2.48f,1.27f*s),.409f,.099f,c);
        box(x,2.39f,1.26f,.407f,.22f,.09f,c);
        orb(x,2.29f,1.26f,.206f,.133f,.055f,c);
    }
    box(0,2.72f,1.29f,1.99f,.64f,.14f,BARK);
    box(0,2.72f,1.369f,1.91f,.56f,.04f,BRASS);
    box(0,2.72f,1.4f,1.82f,.48f,.04f,BERRY);
    for (int s=-1;s<=1;s+=2) orb(s*.79f,2.72f,1.436f,.055f,.055f,.027f,CREAM);
    for (int i=0;i<3;i++) for (int j=0;j<3+i*2;j++)
        taper(.84f+.176f*i,1.01f+j*.05f,.69f+.13f*(i%2),.107f,.107f,.047f,10,j%2?BRASS:RGB(0xffda56));
    box(-.95f,1.135f,.73f,.57f,.26f,.41f,BARK);
    box(-.95f,1.32f,.73f,.58f,.13f,.43f,WOOD);
    for (int s=-1;s<=1;s+=2) box(-.95f+s*.18f,1.2f,.73f,.066f,.397f,.45f,BRASS);
    box(-.95f,1.24f,.962f,.103f,.143f,.05f,BRASS);
    local(0,0,0,1);
}

static void altar(void) {
    local(0,0,-6,1);
    taper(0,.006f,0,1.43f,1.24f,.12f,12,SLATE);
    taper(0,.124f,0,1.25f,1.25f,.09f,12,BRASS);
    taper(0,.211f,0,1.22f,.95f,.23f,12,RGB(0x6b425d));
    taper(0,.435f,0,.96f,.83f,.48f,12,SLATE);
    taper(0,.91f,0,1.1f,1.1f,.11f,12,BRASS);
    taper(0,1.018f,0,1.07f,1.07f,.12f,12,SLATE);
    taper(0,1.138f,0,.95f,.95f,.006f,12,BRASS);
    taper(0,1.14f,0,.86f,.86f,.025f,12,RGB(0xcf2838));
    for (int i=0;i<12;i++) {
        float a=i*PI/6;
        Vector3 p=polar(0,.67f,0,.88f,.88f,a);
        orb(p.x,p.y,p.z,.08f,.17f,.08f,i%2?BRASS:BERRY);
    }
    for (int s=-1;s<=1;s+=2) {
        beam(v(.78f*s,.53f,-.34f),v(1.37f*s,1.27f,-.34f),.32f,.35f,SLATE);
        taper(1.35f*s,1.19f,-.34f,.25f,.02f,.69f,7,BRASS);
    }
    orb(0,.69f,.98f,.37f,.37f,.14f,BRASS);
    orb(0,.69f,1.04f,.29f,.29f,.092f,BARK);
    for (int s=-1;s<=1;s+=2) orb(.055f*s,.64f,1.13f,.126f,.142f,.026f,BRASS);
    beam(v(0,.78f,1.14f),v(.13f,.89f,1.14f),.03f,.073f,BRASS);
    local(-6,0,-6,1);
    taper(0,0,0,1.13f,1.07f,.88f,12,RGB(0xa19eaa));
    taper(0,.85f,0,1.19f,1.19f,.23f,12,STONE);
    taper(0,1.08f,0,.92f,.92f,.02f,12,RGB(0x24556b));
    for (int s=-1;s<=1;s+=2) {
        box(s,1.94f,0,.2f,2.14f,.26f,WOOD);
        beam(v(s,1.88f,0),v(s*.44f,2.49f,0),.17f,.13f,WOOD);
    }
    box(0,2.24f,0,2.41f,.15f,.15f,BARK);
    box(.09f,1.84f,0,.035f,.81f,.035f,OAK);
    taper(.08f,1.24f,0,.23f,.27f,.35f,8,OAK);
    taper(.08f,1.51f,0,.28f,.28f,.06f,8,SLATE);
    roof(1.53f,2.54f,.9f,2.3f,TEAL);
    local(0,0,0,1);
}

static void river(void) {
    const int span = 86;
    for (int s=-1; s<=1; s+=2) {
        float z=-32+s*3;
        box(0,-.6f,z+s*.2f,2*span,1.17f,.38f,RGB(0xb87b59));
        box(0,-.086f,z+s*.18f,2*span,.17f,.41f,RGB(0x8dc84b));
        for (int i=-span; i<span; i++) {
            float size=.16f+.49f*random01();
            float x=i+random01();
            if (fabsf(x)>2.6f && random01()<.65f)
                orb(x,-.42f,z-s*.17f,size,size*.89f,size*.84f,RGB(0x9d8a84));
        }
    }
    // Shallow turquoise banks, deeper blue channel, long horizontal glints.
    for (int j=0;j<12;j++) {
        float z=-35+j*.5f;
        Color water=ColorLerp(RGB(0x2a9dd4),RGB(0x64ecdf),sq((j-5.5f)/5.5f));
        face(v(-span,-.42f,z),v(-span,-.42f,z+.5f),v(span,-.42f,z+.5f),v(span,-.42f,z),water);
    }
    for (int i=0;i<190;i++) {
        float x=-70+140*random01(), z=-34.95f+random01()*5.9f;
        float w=.1f+.52f*random01();
        face(v(x-w,-.407f,z),v(x-w,-.407f,z+.04f),v(x+w,-.407f,z+.04f),v(x+w,-.407f,z),
             i%3 ? RGB(0x75dded) : RGB(0xc3f7ef));
    }
    box(0,-.24f,-32,3.92f,.43f,6.38f,BARK);
    for (int i=0;i<18;i++) {
        box(0,-.05f,-35.4f+i*.4f,4.25f,.15f,.374f,tint(OAK,.81f+.24f*random01()));
        for (int s=-1;s<=1;s+=2) box(s*1.8f,.03f,-35.4f+i*.4f,.07f,.012f,.07f,SLATE);
    }
}

static void barricades(void) {
    for (int s=-1;s<=1;s+=2) {
        float z=-32+s*3.13f;
        for (int j=-1;j<=1;j+=2) box(j*1.46f,.79f,z,.16f,1.63f,.26f,BARK);
        box(0,.67f,z,4.15f,.36f,.18f,CREAM);
        for (int i=-3;i<=3;i++)
            beam(v(i*.57f-.1f,.49f,z),v(i*.57f+.1f,.85f,z),.21f,.26f,BERRY);
        box(0,1.35f,z,3.66f,.75f,.2f,BERRY);
    }
}

static Font lettering;

static void signposts(void) {
    for (int i=0;i<COUNT(signs);i++) {
        Sign s=signs[i];
        local(s.x,field(s.x,s.z),s.z,1);
        box(0,.84f,0,.21f,1.79f,.18f,WOOD);
        box(0,1.57f,0,2.58f,.67f,.19f,BARK);
        box(0,1.57f,0,2.47f,.54f,.21f,RGB(0x794334));
        for (int side=-1;side<=1;side+=2)
            beam(v(1.24f*s.arrow,1.57f+side*.26f,0),v(1.72f*s.arrow,1.57f,0),.19f,.17f,BRASS);
    }
    local(0,0,0,1);
}

static void label(const char *text, float x, float y, float z, float width, int side) {
    Vector2 size = MeasureTextEx(lettering,text,64,1);
    float s = fminf(width/size.x,.0084f);
    rlPushMatrix();
    rlTranslatef(x,y,z);
    rlScalef(side*s,-s,0); // Flatten raylib's 2D batch depth onto the sign.
    DrawTextEx(lettering,text,(Vector2){-size.x*.5f,-size.y*.5f},64,1,CREAM);
    rlPopMatrix();
}

static void labels(Vector3 eye, unsigned access) {
    Vector2 shop=places[STALL];
    if (eye.z>shop.y+1.43f && dist2(eye.x,eye.z,shop)<sq(36))
        label("SHOP",shop.x,2.72f,shop.y+1.43f,1.32f,1);
    for (int i=0;i<COUNT(signs);i++) {
        Sign sign=signs[i];
        if (sq(sign.x-eye.x)+sq(sign.z-eye.z)>sq(36)) continue;
        int side=eye.z>sign.z ? 1 : -1;
        if (i==KEEPER_SIGN && (access & OPEN_BRIDGE)) sign.text="PALACE";
        label(sign.text,sign.x,field(sign.x,sign.z)+1.57f,sign.z+.119f*side,2.18f,side);
    }
    int side=eye.z>-32 ? 1 : -1;
    if (!(access & OPEN_BRIDGE)) label("CLOSED",0,1.35f,-32+side*3.24f,3.26f,side);
    side=eye.z>-44 ? 1 : -1;
    label("ROYAL ORCHARD",24,3.51f,-44+side*1.12f,3.34f,side);
    if (eye.z>17.7f) label("POST OFFICE",-38,2.68f,17.71f,2.98f,1);
}

static void borders(void) {
    const Line limits[] = {
        {WEST,NORTH,EAST,NORTH},{WEST,SOUTH,EAST,SOUTH},
        {WEST,NORTH,WEST,RIVER_NORTH},{EAST,NORTH,EAST,RIVER_NORTH},
        {WEST,RIVER_SOUTH,WEST,SOUTH},{EAST,RIVER_SOUTH,EAST,SOUTH}
    };
    box(0,-1.03f,-12,180,.75f,180,RGB(0x559f54));
    for (int i=0;i<COUNT(limits);i++) rail(limits[i],false);
    for (int i=0;i<330;i++) {
        float a=i*.17f;
        float d=(54+random01()*6)/fmaxf(fabsf(sinf(a)),fabsf(cosf(a)));
        float x=d*cosf(a), z=-12+d*sinf(a);
        if (fabsf(z+32)<3) continue;
        float s=.6f+random01()*1.2f;
        local(x,0,z,s);
        taper(0,-.2f,0,.35f,.17f,3,6,WOOD);
        Color leaf=ColorLerp(RGB(0x22896e),RGB(0x65b34e),random01());
        for (int j=0;j<3;j++)
            taper(0,1+j*1.34f,0,1.96f-.38f*j,.012f,2.56f,7,tint(leaf,.91f+j*.09f));
    }
    local(0,0,0,1);
    for (int i=0;i<39;i++) {
        float a=i*2*PI/39;
        float r=(78+random01()*15)/fmaxf(fabsf(cosf(a)),fabsf(sinf(a)));
        float x=r*cosf(a), z=-12+r*sinf(a);
        float h=11+random01()*24;
        float w=10+random01()*12;
        taper(x,-4,z,w,w*.29f,h*.8f,8,RGB(0x518aa0));
        taper(x,h*.8f-4,z,w*.29f,.07f,h*.25f,8,RGB(0xe1f3ff));
        orb(x*.86f,0,z*.86f,16,6+12*random01(),14,RGB(0x3c9f77));
    }
}

static void skyline(void) {
    for (int i=0;i<17;i++) {
        float a=i*2*PI/17;
        float h=14+random01()*29;
        local(cosf(a)*100,h,sinf(a)*100,1+random01());
        orb(0,0,0,7,2.1f,4,WHITE);
        orb(-1,1.67f,-.38f,3.97f,3.3f,3.25f,WHITE);
        orb(3,.9f,.4f,2.87f,2.46f,2.63f,WHITE);
    }
    local(0,0,0,1);
}

static void meadow_details(void) {
    for (int i=0;i<88;i++) {
        float x=WEST+5+random01()*(EAST-WEST-10);
        float z=NORTH+5+random01()*(SOUTH-NORTH-10);
        if (fabsf(z+32)<5 || path(x,z)<1.3f || blocked(x,z,field(x,z),1,OPEN_ORCHARD)) continue;
        Color colors[]={CREAM,PINK,RGB(0xff9046),RGB(0xda82ff)};
        flower_bed(x,z,5,.82f,colors[i%4]);
    }
    for (int s=-1;s<=1;s+=2) {
        flower_bed(s>0?2.68f:-3.64f,-1.22f,12,.87f,s>0?PINK:CREAM);
        flower_bed(4.17f*s,-5.2f,9,.74f,s>0?CREAM:PINK);
        flower_bed(3.67f*s,-10,9,.76f,CREAM);
        flower_bed(2+4.21f*s,-53,11,.91f,BERRY);
        flower_bed(s*4,-27.6f,9,.91f,PINK);
        flower_bed(-38+s*1.81f,17.32f,9,.72f,s>0?CREAM:BERRY);
    }
}

static void swimming_lesson(void) {
    // A striped towel and a life ring mark the little beach.
    for (int i=0;i<7;i++) box(41.8f,.015f,-38+i*.31f,1.11f,.025f,.31f,i%2 ? CREAM : TEAL);
    for (int i=0;i<16;i++) {
        float a=i*PI/8;
        Vector3 p=polar(41.81f,.14f,-37.18f,.39f,.39f,a);
        Vector3 q=polar(41.81f,.14f,-37.18f,.39f,.39f,a+PI/8);
        beam(p,q,.22f,.19f,i%4 ? BERRY : CREAM);
    }
}

static void bunting(float x, float z, float end) {
    for (int i=0;i<2;i++) {
        float post=i ? end : x;
        box(post,2.41f,z,.14f,4.82f,.14f,WOOD);
        orb(post,4.89f,z,.155f,.155f,.155f,BRASS);
    }
    Color flags[]={BERRY,BRASS,TEAL,CREAM};
    for (int i=0;i<14;i++) {
        float a=i/14.f, b=(i+1)/14.f;
        Vector3 p=v(Lerp(x,end,a),4.55f-.78f*sinf(a*PI),z);
        Vector3 q=v(Lerp(x,end,b),4.55f-.78f*sinf(b*PI),z);
        Vector3 tip=Vector3Add(Vector3Lerp(p,q,.5f),v(0,-.54f,.12f));
        beam(p,q,.047f,.047f,BARK);
        Vector3 a1=Vector3Lerp(p,q,.13f), b1=Vector3Lerp(p,q,.87f);
        triangle(a1,tip,b1,flags[i%4]); triangle(b1,tip,a1,flags[i%4]);
    }
}

void kingdom_init(void) {
    // The terrain encodes its path edge in alpha. Everything else is opaque.
    const char *vs =
        "#version 330\n"
        "in vec3 vertexPosition; in vec4 vertexColor; uniform mat4 mvp; out vec4 color; out float mist;\n"
        "void main() {\n"
        "  gl_Position = mvp*vec4(vertexPosition,1.0);\n"
        "  mist = smoothstep(9.0,112.0,gl_Position.w);\n"
        "  color = vertexColor;\n"
        "}";
    const char *fs =
        "#version 330\n"
        "in vec4 color; in float mist; out vec4 finalColor;\n"
        "void main() {\n"
        "  vec3 c = color.rgb;\n"
        "  if (color.a < .999) {\n"
        "    float edge = color.a-.5;\n"
        "    vec3 path = mix(vec3(1.,.86,.54),vec3(.88,.61,.32),smoothstep(-.21,.01,edge));\n"
        "    c = mix(path*min(c.g*1.26,1.02),c,smoothstep(-.011,.011,edge));\n"
        "  }\n"
        "  finalColor=vec4(mix(c,vec3(.749,.902,.933),mist*.89),1.0);\n"
        "}";
    paint=LoadMaterialDefault();
    paint.shader=LoadShaderFromMemory(vs,fs);
    lettering=LoadFontEx("assets/ui/Barlow-SemiBold.ttf",64,NULL,0);
    if (IsFontValid(lettering)) {
        GenTextureMipmaps(&lettering.texture);
        SetTextureFilter(lettering.texture,TEXTURE_FILTER_TRILINEAR);
    }
    seed=42;
    local(0,0,0,1);
    landscape();
    mountain();
    ruins();
    river();
    palace();
    altar();
    shop_stall();
    for (int i=0;i<COUNT(houses);i++) house(houses[i]);
    for (int i=0;i<COUNT(fences);i++) rail(fences[i],false);
    forest();
    mill();
    meadow_details();
    swimming_lesson();
    signposts();
    bunting(-4,-11,4);
    borders();
    finish(&scenery);
    barricades();
    finish(&closure);

    for (int i=0;i<COUNT(trees);i++) {
        bool royal=i>=ROYAL_TREE;
        Color c=royal?RGB(0xe89337):RGB(0x7bbc28);
        crown(true,royal,tint(c,.95f+random01()*.12f));
        finish(&crowns[i]);
    }
    for (int i=-5;i<=5;i++) {
        box(24+i*.32f,1.36f,-44,.13f,2.72f,.14f,SLATE);
        taper(24+i*.32f,2.71f,-44,.15f,.01f,.35f,6,BRASS);
    }
    box(24,.43f,-44,3.75f,.14f,.2f,BRASS);
    box(24,2.03f,-44,3.75f,.14f,.2f,BRASS);
    finish(&gate);
    windmill_sails();
    finish(&sails);
    skyline();
    finish(&clouds);
}

void draw_kingdom(Camera3D camera, float time, unsigned access, int shaking_tree, float shake) {
    Vector3 eye=camera.position;
    Matrix turn=MatrixRotateY(time*.008f);
    DrawMesh(clouds,paint,MatrixMultiply(turn,MatrixTranslate(eye.x,0,eye.z)));
    DrawMesh(scenery,paint,MatrixIdentity());
    if (!(access & OPEN_BRIDGE)) DrawMesh(closure,paint,MatrixIdentity());
    if (!(access & OPEN_ORCHARD)) DrawMesh(gate,paint,MatrixIdentity());
    for (int i=0;i<COUNT(trees);i++) {
        Vector3 p=tree_pos(i);
        if (shaking_tree==i) p.x+=.56f*shake*sinf(time*36);
        DrawMesh(crowns[i],paint,MatrixTranslate(p.x,p.y,p.z));
    }
    DrawMesh(sails,paint,MatrixMultiply(MatrixRotateZ(-time*.41f),MatrixTranslate(-38,8.05f,17.85f)));
    labels(eye,access);
    rlSetTexture(rlGetTextureIdDefault());
}

void kingdom_close(void) {
    UnloadMesh(scenery);
    UnloadMesh(gate);
    UnloadMesh(closure);
    UnloadMesh(sails);
    UnloadMesh(clouds);
    for (int i=0;i<COUNT(crowns);i++) UnloadMesh(crowns[i]);
    UnloadMaterial(paint);
    UnloadFont(lettering);
}
