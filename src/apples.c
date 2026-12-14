#include "adventure.h"
#include "box3d/box3d.h"

static void body_create(Game *g, int i) {
    Apple a = g->fruit[i];
    b3BodyDef def = b3DefaultBodyDef();
    def.type = b3_dynamicBody;
    def.position = (b3Pos){a.pos.x,a.pos.y,a.pos.z};
    def.linearVelocity = (b3Vec3){a.velocity.x,a.velocity.y,a.velocity.z};
    g->bodies[i] = b3CreateBody(g->world,&def);
    b3Sphere sphere = {.radius=.19f};
    b3ShapeDef shape = b3DefaultShapeDef();
    b3CreateSphereShape(g->bodies[i],&shape,&sphere);
}

void apple_drop(Game *g, Vector3 p, Vector3 velocity) {
    if (g->count + g->cargo + g->bag >= MAX_FRUIT) return;
    int i = g->count++;
    g->fruit[i] = (Apple){p,velocity,0};
    body_create(g,i);
}

void apple_remove(Game *g, int i) {
    b3DestroyBody(g->bodies[i]);
    if (g->fallen_gold==i+1) g->fallen_gold=0;
    else if (g->fallen_gold==g->count) g->fallen_gold=i+1;
    g->count--;
    g->fruit[i] = g->fruit[g->count];
    g->bodies[i] = g->bodies[g->count];
}

void apple_toss(Game *g) {
    Apple *a=&g->fruit[g->rejected];
    Vector3 dir=facing(g->heading);
    Vector3 side=facing(g->heading+PI/2);
    Vector3 p=Vector3Add(g->player,Vector3Add(Vector3Scale(dir,.4f),Vector3Scale(side,.7f)));
    if (blocked(p.x,p.z,g->player.y,.2f,world_access(g)) || in_water(p.x,p.z)) p=g->player;
    p.y+=1.3f;
    Vector3 v=Vector3Add(Vector3Scale(dir,1.95f),Vector3Scale(side,.8f));
    v.y=.68f;
    a->pos=p;
    a->velocity=v;
    b3BodyId body=g->bodies[g->rejected];
    b3Body_SetTransform(body,(b3Pos){p.x,p.y,p.z},b3Quat_identity);
    b3Body_SetLinearVelocity(body,(b3Vec3){v.x,v.y,v.z});
    g->rejected=-1;
    g->cue=BUMP;
}

static void plant(Game *g, float x, float z) {
    // Leave room for the Golden Apple if it comes off the rim mid-harvest.
    if (g->gold && g->count+g->bag+g->cargo+1>=MAX_FRUIT) return;
    float y = ground_y(x,z);
    if (!blocked(x,z,y,.25f,world_access(g)))
        apple_drop(g,(Vector3){x,y+.19f,z},Vector3Zero());
}

// Replenish the source, never delete spilled apples to make room for a crop.
static void harvest(Game *g) {
    int regular = 0, royal = 0;
    for (int i=0; i<g->count; i++) {
        Vector3 p = g->fruit[i].pos;
        if (p.x < -19 && p.z > -14 && p.z < 11) regular++;
        if (p.x > 14 && p.z < -44) royal++;
    }
    for (int i=0; i<tree_count(); i++) {
        bool premium = i >= ROYAL_TREE;
        if (premium ? (!g->royal || royal >= 60) : regular >= 24) continue;
        Vector3 tree = tree_pos(i);
        int n = premium ? 10 : 3;
        for (int j=0; j<n; j++) {
            float a = 2*PI*j/n + i*1.6f + g->time;
            float r = 1.3f + .55f*(j%3);
            plant(g,tree.x+r*cosf(a),tree.z+r*sinf(a));
        }
    }
    g->harvest = 24;
}

void apples_init(Game *g, bool restore) {
    b3WorldDef def = b3DefaultWorldDef();
    def.gravity = (b3Vec3){0};
    g->world = b3CreateWorld(&def);
    if (restore) {
        for (int i=0; i<g->count; i++) body_create(g,i);
        return;
    }
    // Windfalls hint at the orchard. Keep the village square clear.
    plant(g,-13,-6);
    plant(g,-17,-9);
    plant(g,-18,-8);
    plant(g,-14,9);
    plant(g,-18,15);
    plant(g,22,14);
    harvest(g);
}

static Vector3 slope(Vector3 p) {
    const float d = .08f;
    float dx = ground_y(p.x-d,p.z) - ground_y(p.x+d,p.z);
    float dz = ground_y(p.x,p.z-d) - ground_y(p.x,p.z+d);
    return (Vector3){Clamp(dx/(2*d),-1,1),0,Clamp(dz/(2*d),-1,1)};
}

// Box3D handles collisions between loose fruit. Resolve the terrain heightfield
// separately, so a hundred stationary apples don't need a mesh under each one.
void apples_step(Game *g, float dt) {
    g->harvest -= dt;
    if (g->harvest <= 0) harvest(g);
    b3World_Step(g->world,dt,2);
    for (int i=0; i<g->count; i++) {
        b3BodyId body = g->bodies[i];
        if (!b3Body_IsAwake(body)) continue;
        b3Pos p = b3Body_GetPosition(body);
        b3Vec3 vel = b3Body_GetLinearVelocity(body);
        Apple *a = &g->fruit[i];
        Vector3 pos = {p.x,p.y,p.z}, v = {vel.x,vel.y,vel.z};
        if (blocked(p.x,p.z,p.y,.18f,world_access(g)) || in_water(p.x,p.z)) {
            pos.x = a->pos.x;
            pos.z = a->pos.z;
            v.x *= -.45f;
            v.z *= -.45f;
        }
        float y = ground_y(pos.x,pos.z)+.19f;
        if (pos.y <= y+.018f && v.y <= 0) {
            pos.y = y;
            v.y = v.y < -1.3f ? -.36f*v.y : 0;
            v = Vector3Add(v,Vector3Scale(slope(pos),dt*8));
            v.x *= 1-dt*1.55f;
            v.z *= 1-dt*1.55f;
            a->roll += Vector3Distance(a->pos,pos)/.19f;
        } else v.y -= dt*16;
        if (pos.y != p.y || pos.x != p.x || pos.z != p.z)
            b3Body_SetTransform(body,(b3Pos){pos.x,pos.y,pos.z},b3Quat_identity);
        if (pos.y == y && Vector3LengthSqr(v) < .001f) v = Vector3Zero();
        b3Body_SetLinearVelocity(body,(b3Vec3){v.x,v.y,v.z});
        a->pos = pos;
        a->velocity = v;
    }
}

static void spill(Game *g, int count) {
    for (int i=0; i<count; i++) {
        float angle = i*2.4f + g->wheel;
        Vector3 dir = facing(angle);
        Vector3 p = Vector3Add(g->wagon,Vector3Scale(dir,.14f*sqrtf(i)));
        p.y += 1 + .45f*(i/12);
        if (blocked(p.x,p.z,p.y,.19f,world_access(g)) || in_water(p.x,p.z)) p = Vector3Add(g->wagon,(Vector3){0,1+i*.1f,0});
        Vector3 v = Vector3Scale(dir,2+i%6);
        v.y = 2 + i%4;
        g->cargo--;
        apple_drop(g,p,v);
    }
    notify(g,SPILL,"Achievement: Local distribution  |  %d loose apples",count);
}

void cart_input(Game *g, Input input) {
    if (!g->cart) return;
    bool close = near_point(g->player,g->wagon,3);
    if (input.hitch) {
        if (g->pulling) {
            g->pulling = false;
            g->cue=BUMP;
        } else if (g->gold) notify(g,BUMP,"Hands full");
        else if (!close) return;
        else if (fabsf(g->tilt) > 1) {
            g->tilt=0;
            g->cue=BUMP;
        } else {
            // Face away from the cart when taking the handles, even when
            // the player approached it from behind.
            Vector3 axis=Vector3Subtract(g->player,g->wagon);
            if (Vector3LengthSqr(axis)>.01f) {
                float yaw=atan2f(axis.x,-axis.z);
                g->yaw+=yaw-g->heading;
                g->heading=yaw;
            }
            g->pulling=true;
            g->drift=Vector3Zero();
            g->cue=COIN;
        }
    }
    if (input.load && close && !g->gold && fabsf(g->tilt) < 1) {
        if (g->cargo == CART_CAP) notify(g,BUMP,"The cart is full.");
        else if (!g->bag) notify(g,BUMP,"Bag is empty");
        else {
            g->bag--;
            g->cargo++;
            lesson_queue(g,24);
            g->bend=.32f;
            notify(g,PICK,"Loaded one apple");
        }
    }
}

void cart_step(Game *g, float dt, float turn) {
    if (!g->cart || fabsf(g->tilt) > 1) return;
    Vector3 p = g->wagon;
    Vector3 downhill = slope(p);
    if (g->pulling) {
        Vector3 hitch = Vector3Subtract(g->player,Vector3Scale(facing(g->heading),1.85f));
        Vector3 error = Vector3Subtract(hitch,p);
        error.y = 0;
        Vector3 pull=Vector3Add(Vector3Scale(error,8),(Vector3){g->velocity.x,0,g->velocity.z});
        g->drift = Vector3Lerp(g->drift,pull,dt*10);
        Vector3 axis = Vector3Subtract(g->player,p);
        g->wagon_yaw = atan2f(axis.x,-axis.z);
        if (Vector3Length(error)>3.2f) {
            g->pulling=false;
            g->cue=BUMP;
        }
    }
    g->drift = Vector3Add(g->drift, Vector3Scale(downhill,dt*12));
    g->drift = Vector3Scale(g->drift,1-dt*.95f);
    float speed = Vector3Length(g->drift);
    Vector3 next = Vector3Add(p,Vector3Scale(g->drift,dt));
    bool hit = blocked(next.x,next.z,p.y,.68f,world_access(g)) || in_water(next.x,next.z);
    if (hit) g->drift = Vector3Scale(g->drift,-.26f);
    else {
        next.y = ground_y(next.x,next.z);
        g->wagon = next;
        g->wheel += dt*Vector3DotProduct(g->drift,facing(g->wagon_yaw))/.42f;
    }
    float lean = g->pulling ? turn*speed*.09f : 0;
    g->tilt = Lerp(g->tilt,lean,dt*5);
    if ((hit && speed>4.5f) || (fabsf(g->tilt)>.54f && g->cargo>10)) {
        g->pulling=false;
        g->tilt=copysignf(1.42f,g->tilt);
        g->drift=Vector3Zero();
        if (g->cargo) spill(g,g->cargo);
        else g->cue=SPILL;
    } else if (hit && speed>2.8f && g->cargo) spill(g,1);
}
