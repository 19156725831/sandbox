#pragma once
#include "raylib.h"
#include <vector>
#include <string>
#include <functional>

#define PPM            60.0f
#define GROUND_THICK    14.0f
#define SELECT_GROUND  -2

#ifndef DEG2RAD
#define DEG2RAD  0.01745329252f
#endif

#ifndef ORANGE
#define ORANGE   Color{ 240, 150, 50, 255 }
#endif
#ifndef BROWN
#define BROWN    Color{ 139, 90, 43, 255 }
#endif
#ifndef DARKBROWN
#define DARKBROWN Color{ 92, 58, 26, 255 }
#endif
#ifndef PURPLE
#define PURPLE   Color{ 170, 90, 220, 255 }
#endif
#ifndef SKYBLUE
#define SKYBLUE  Color{ 100, 180, 255, 255 }
#endif
#ifndef YELLOW
#define YELLOW   Color{ 250, 210, 60, 255 }
#endif
#ifndef MAROON
#define MAROON   Color{ 120, 30, 40, 255 }
#endif
#ifndef DARKGREEN
#define DARKGREEN Color{ 30, 110, 60, 255 }
#endif

enum ItemType {
    ITEM_SPRING, ITEM_BOX, ITEM_TABLE, ITEM_BALL,
    ITEM_BOARD, ITEM_ROPE, ITEM_HOOK, ITEM_METER
};

enum EntityType {
    TYPE_BOX, TYPE_BALL, TYPE_TABLE, TYPE_BOARD,
    TYPE_ANCHOR, TYPE_SPRING_HOOK, TYPE_FORCE_METER
};

enum AnchorKind { ANCHOR_NONE, ANCHOR_METER, ANCHOR_ROPE };

struct World {
    float gravity = 10.0f;
    float groundAngleDeg = 0.0f;
    float muBoxBox = 0.5f;
    float muBoxGround = 0.5f;
    float muBoxBoard = 0.5f;
    float muBoardBoard = 0.5f;
    float muBoardGround = 0.5f;
    float restitution = 0.6f;
};

struct ForceVisual {
    float magnitude;
    Vector2 dir;
    Color color;
};

struct Entity {
    int id;
    int type;
    Vector2 pos;
    Vector2 vel;
    float mass;
    float width;
    float height;
    float radius;
    float angle;
    bool isStatic;
    Color color;
    bool isDragging;

    float pushForce[3] = { 0, 0, 0 };
    float pushAngleDeg[3] = { 0, 0, 0 };
    std::vector<ForceVisual> forces;
    float extFx = 0.0f;
    float meterReading = 0.0f;
    float mu = 0.5f;
};

struct Spring {
    int idA, idB;
    float k, restLength, damping;
};

struct RopeEnd {
    int kind = ANCHOR_NONE;
    int targetId = -1;
    int targetEnd = 0;
};

struct Rope {
    int id = -1;
    float length = 1.0f;
    float stickRadius = 0.45f;
    float segLen = 0.1f;
    std::vector<Vector2> pos, prev;
    RopeEnd ends[2];
    float endLock[2] = { 0, 0 };
    float knotWindow[2] = { 0, 0 };
    std::vector<float> segLambda, segTension;
    float solvedTension = 0.0f;
    bool touching = false;
    bool active = false;
    std::vector<Vector2> lastFrame;
};

struct HookWeight {
    int id = -1;
    float mass = 1.0f;
    Vector2 pos = { 0, 0 };
    Vector2 vel = { 0, 0 };
    int ropeId = -1;
    float u = 0.5f, vu = 0.0f;
    bool dragging = false;
    float radius = 0.11f;
    float stemLen = 0.10f;
    float bodyH = 0.24f;
};

struct InputBox {
    Rectangle rect;
    char text[32] = { 0 };
    bool isActive;
    float* valuePtr;
    std::string label;
};

struct ItemEntry { std::string name; int type; };

struct Flash {
    Vector2 pos;
    float timer;
};

class GameApp {
public:
    GameApp();
    ~GameApp();
    void Run();

private:
    void Draw(float playAreaRight);
    void DrawScene(float playAreaRight, float scrH, Vector2 mouse);
    void DrawUI(float playAreaRight, float scrH, Vector2 mouse);
    void DrawSpringOnly(Vector2 start, Vector2 end, float thick, Color color);
    void DrawForceDot(Font font, Vector2 center, ForceVisual f, int slot, int slotCount);
    float DistanceToSegment(Vector2 p, Vector2 a, Vector2 b);

    void Update(float dt, float playAreaRight);
    void UpdatePhysics(float dt, float playAreaRight);
    void UpdateInputBox(InputBox& box, Vector2 mouse);
    void UpdateMeterReadings();

    void UpdateRopes(float dt);
    void StepRope(int ropeIdx, float dt);
    void UpdateHooks(float dt);
    void SolveKnots(int passes);
    void SolveRopeNetwork();
    void ApplyIdealHanging(float dt);
    bool RopeIsSlack(const Rope& r);
    void ClampMeterToRopes(int meterId);
    void ClampRopeLengths(Rope& r);
    void ClampAllRopes();
    void ResampleRope(Rope& r, int segs);
    bool FindRopePoint(Vector2 p, float maxDist, int* ropeId, int* seg, float* t, Vector2* closest);
    bool TryHookRopeEnd(int ropeIdx, int endIdx, bool allowRopeKnot);
    void BreakKnotEnd(int ropeIdx, int endIdx);
    Vector2 RopeAnchorPos(const RopeEnd& e, bool* valid);
    Vector2 BoardLocalToWorld(const Entity& b, Vector2 local);
    Vector2 BoardWorldToLocal(const Entity& b, Vector2 world);

    void ClearSelection();
    Entity* FindEntityById(int id);
    Rope* FindRopeById(int id);
    HookWeight* FindHookById(int id);

    Font font;
    World world;
    std::vector<Entity> entities;
    std::vector<Spring> springs;
    std::vector<Rope> ropes;
    std::vector<HookWeight> hookWeights;
    std::vector<Flash> flashes;
    int nextId = 1;

    std::vector<ItemEntry> itemList;
    int selectedItemIndex = 0;
    bool isDraggingItem = false;
    Vector2 dragStartPos = { 0, 0 };

    InputBox envAngle, envGravity, envMuBG, envMuBB, envMuBBd, envMuBrdBrd, envMuBrdGnd, envRest, envGroundH;
    InputBox selMass, selK, selL0, selDamp;
    InputBox selTableHeight, selBoardAngle, selBoardLen, selBoardMu, selBoardMass;
    InputBox selRopeLen, selRopeStick, selHookMass;
    InputBox selForce[3], selAngle[3];
    InputBox* activeInput = nullptr;

    float editMass = 1.0f, editK = 20.0f, editL0 = 1.0f, editDamp = 1.0f;
    float editForce[3] = { 0, 0, 0 }, editAngle[3] = { 0, 0, 0 };
    float editTableHeight = 3.0f, editBoardAngle = 0.0f, editBoardLen = 2.5f, editBoardMu = 0.5f;
    float editBoardMass = 2.0f;
    float editRopeLen = 1.0f, editRopeStick = 0.45f, editHookMass = 1.0f;
    float editGroundH = -1.0f;

    const float envBaseY = 310.0f;
    float selBaseY = 330.0f;
    bool showEnv = true;
    float itemListScroll = 0.0f;
    Rectangle btnEnvToggle = { 0, 0, 0, 0 };

    int selectedEntityId = -1, selectedSpringIdx = -1, selectedRopeId = -1, selectedHookId = -1;
    int lastSelectedId = -1, lastRopeId = -1, lastHookId = -1;
    Vector2 meterGrabOffset = { 0, 0 };
    Vector2 hookDragOffset = { 0, 0 };
    int ropeDragRopeIdx = -1, ropeDragNodeIdx = -1;
    Vector2 ropeDragWorld = { 0, 0 };
};
