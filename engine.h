// engine.h
#pragma once
#include <stdint.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "ntdll.lib")
#pragma comment(lib, "userenv.lib")

typedef struct {
    double x;
    double y;
} Vec2;

typedef struct {
    Vec2 half_size;
} Collider;

typedef struct {
    Vec2     position;
    Vec2     velocity;
    Collider collider;
} Component;

typedef struct {
    double mass;
    double restitution;
} RigidBody;

typedef struct {
    Component ball;
    Component player1;
    Component player2;
    RigidBody ball_body;
} Scene;

typedef struct {
    Scene scene;
} Physics;

typedef struct {
    Physics physics;
    double  dt;
} Engine;

#ifdef __cplusplus
extern "C" {
#endif

    Engine* create(void);
    void    update(Engine* engine);

#ifdef __cplusplus
}
#endif