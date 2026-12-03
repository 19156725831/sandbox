#pragma once
#include "raylib.h"
#include "rlgl.h"
#include <vector>
#include <functional>
#include <string>

struct WorldConfig {
    float gravity = 10.0f;
    float groundAngleDeg = 0.0f;
    float muBoxBox = 0.5f;
    float muBoxGround = 0.5f;
    float muBoxTable = 0.5f;
    float muBoxBoard = 0.5f;
    float restitution = 0.6f;
};

enum EntityType { TYPE_BOX, TYPE_ANCHOR, TYPE_SPRING_HOOK, TYPE_TABLE, TYPE_BALL, TYPE_BOARD, TYPE_FORCE_METER };
enum ItemType { ITEM_SPRING, ITEM_BOX, ITEM_TABLE, ITEM_BALL, ITEM_BOARD, ITEM_ROPE, ITEM_HOOK, ITEM_METER };

struct ItemDef { const char* name; ItemType type; };
struct ForceVisual { float magnitude; Vector2 dir; Color color; };
struct FlashEffect { Vector2 pos; float timer; };

struct Entity {
    int id;
    EntityType type;
    Vector2 pos;
    Vector2 vel;
    float mass;
    float width, height;
    float radius;
    float angle;
    bool isStatic;
    Color color;
    bool isDragging;
    float pushForce[3];
    float pushAngleDeg[3];
    float extFx = 0.0f;
    float mu = 0.5f;
    int attachedBoardId = -1;
    std::vector<ForceVisual> forces;
    float meterReading = 0.0f;   // spring force meter reading, newtons
};

struct Spring { int idA; int idB; float k; float restLength; float damping; };

// A rope end is no longer glued to a board. It can hang free (held by the
// mouse) or hook onto a force meter or onto the end of a different rope.
enum RopeAnchorKind { ANCHOR_NONE = 0, ANCHOR_METER, ANCHOR_ROPE };
struct RopeEnd {
    int kind = ANCHOR_NONE;
    int targetId = -1;   // ANCHOR_METER: meter entity id; ANCHOR_ROPE: rope id
    int targetEnd = 0;   // ANCHOR_ROPE only: which end (0/1) of the target rope
};

// A rope: a chain of nodes kept at a fixed distance from each other,
// with a fixed initial length. Ends hook to meters / other ropes, never boards.
struct Rope {
    int id = 0;
    float length = 3.0f;        // initial (rest) length, metres
    float segLen = 0.2f;        // current distance kept between two nodes
    float stickRadius = 0.22f;  // how close an end must get to hook something
    bool active = false;        // becomes dynamic once an end is hooked
    RopeEnd ends[2];
    std::vector<Vector2> pos;
    std::vector<Vector2> prev;
    std::vector<float> segLambda;   // XPBD constraint multiplier per segment (tension source)
    std::vector<float> segTension;  // measured tension per segment, newtons
    float solvedTension = 0.0f;     // network solution: tension of this whole rope
    bool touching = false;          // 本帧是否压在地面/木板/方块上（压着就不能用自由悬挂解）
    float endLock[2] = { 0.0f, 0.0f };  // 刚被拉开的那一头，短时间内不许重新粘上去
    float knotWindow[2] = { 0.0f, 0.0f };  // 绳头刚被松手的一小段时间内才允许和别的绳头打死结
    std::vector<Vector2> lastFrame;     // 上一次物理步开始时的节点位置，用来限制一帧内的位移
};

// A hook weight (钩码) that can hang on a rope.
struct HookWeight {
    int id = 0;
    Vector2 pos = { 0.0f, 0.0f };   // hook tip / hanging point
    Vector2 vel = { 0.0f, 0.0f };
    float mass = 2.0f;
    float radius = 0.13f;
    float bodyH = 0.34f;
    float stemLen = 0.09f;
    int ropeId = -1;                // rope it hangs on, -1 = free
    float u = 0.5f;                 // where it sits along the rope, 0..1 (it can slide)
    float vu = 0.0f;                // sliding speed along the rope, 1/s
    bool dragging = false;
};

struct InputBox {
    Rectangle rect;
    char text[32];
    bool isActive;
    float* valuePtr;
    const char* label;
};

class GameApp {
public:
    GameApp();
    ~GameApp();
    void Run();
private:
    void Update(float dt, float playAreaRight);
    void Draw(float playAreaRight);
    void UpdatePhysics(float dt, float playAreaRight);
    void DrawScene(float playAreaRight, float scrH, Vector2 mouse);
    void DrawUI(float playAreaRight, float scrH, Vector2 mouse);
    float DistanceToSegment(Vector2 p, Vector2 a, Vector2 b);
    void DrawSpringOnly(Vector2 start, Vector2 end, float thick, Color color);
    void DrawForceDot(Font font, Vector2 center, ForceVisual f, int slot, int slotCount);
    void UpdateInputBox(InputBox& box, Vector2 mouse);

    // --- rope / hook weight / force meter ---
    Entity* FindEntityById(int id);
    Rope* FindRopeById(int id);
    HookWeight* FindHookById(int id);
    Vector2 BoardLocalToWorld(const Entity& b, Vector2 local);
    Vector2 BoardWorldToLocal(const Entity& b, Vector2 world);
    bool TryHookRopeEnd(int ropeIdx, int endIdx, bool allowRopeKnot = true);
    void BreakKnotEnd(int ropeIdx, int endIdx);   // 把绳端从死结里松开（双方都要松开）
    void ClampMeterToRopes(int meterId);
    Vector2 RopeAnchorPos(const RopeEnd& e, bool* valid);
    // 注意：已删除 ComputeRopeEndTension 的声明（死代码清理）
    void SolveRopeNetwork();
    void ApplyIdealHanging(float dt);
    void UpdateMeterReadings();
    bool FindRopePoint(Vector2 p, float maxDist, int* ropeId, int* seg, float* t, Vector2* closest);
    void ResampleRope(Rope& r, int segs);
    void ClampRopeLengths(Rope& r);
    void ClampAllRopes();
    bool RopeIsSlack(const Rope& r);
    void UpdateRopes(float dt);
    void StepRope(int ropeIdx, float dt);
    void SolveKnots(int passes = 6);
    void UpdateHooks(float dt);
    void ClearSelection();

    WorldConfig world;
    Font font;
    InputBox* activeInput = nullptr;

    std::vector<Entity> entities;
    std::vector<Spring> springs;
    std::vector<Rope> ropes;
    std::vector<HookWeight> hookWeights;
    std::vector<FlashEffect> flashes;
    int nextId = 1;

    int selectedEntityId = -1;
    int selectedSpringIdx = -1;
    int selectedRopeId = -1;
    int selectedHookId = -1;
    int selectedItemIndex = 0;
    float itemListScroll = 0.0f;
    bool isDraggingItem = false;
    Vector2 dragStartPos = { 0, 0 };
    Vector2 meterGrabOffset = { 0, 0 };   // keep the grabbed point fixed when dragging a force meter
    std::vector<ItemDef> itemList;
    int lastSelectedId = -999;
    int lastRopeId = -999;
    int lastHookId = -999;

    int ropeDragRopeIdx = -1;   // index into ropes[] currently being dragged
    int ropeDragNodeIdx = -1;   // node index being dragged
    Vector2 ropeDragWorld = { 0, 0 };
    Vector2 hookDragOffset = { 0, 0 };

    float editMass = 1.0f;
    float editForce[3] = { 0.0f, 0.0f, 0.0f };
    float editAngle[3] = { 0.0f, 0.0f, 0.0f };
    float editTableHeight = 3.0f;
    float editK = 20.0f;
    float editL0 = 1.0f;
    float editDamp = 1.0f;
    float editBoardAngle = 90.0f;
    float editBoardLen = 2.5f;
    float editBoardMu = 0.5f;
    float editRopeLen = 3.0f;
    float editRopeStick = 0.22f;
    float editHookMass = 2.0f;

    bool showEnv = true;
    const float PPM = 80.0f;
    const int SELECT_GROUND = -2;
    const float GROUND_THICK = 22.0f;

    Rectangle btnEnvToggle = { 0, 0, 130.0f, 26.0f };
    float envBaseY = 340.0f;
    float selBaseY = 0;

    InputBox envAngle, envGravity, envMuBB, envMuBG, envMuBT, envMuBBd, envRest;
    InputBox selMass, selK, selL0, selDamp, selTableHeight, selBoardAngle, selBoardLen, selBoardMu;
    InputBox selRopeLen, selRopeStick, selHookMass;
    InputBox selForce[3], selAngle[3];
};