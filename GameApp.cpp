#define _CRT_SECURE_NO_WARNINGS
#include "GameApp.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>

GameApp::GameApp()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 768, "Physics Sandbox");
    SetTargetFPS(60);
    font = GetFontDefault();

    itemList = { { "Spring", ITEM_SPRING },{ "Box", ITEM_BOX },{ "Table", ITEM_TABLE },
                 { "Ball", ITEM_BALL },{ "Board", ITEM_BOARD },{ "Rope", ITEM_ROPE },
                 { "Hook", ITEM_HOOK },{ "Force Meter", ITEM_METER } };

    envAngle = { Rectangle{ 0, 0, 58.0f, 22.0f }, "0",   false, &world.groundAngleDeg, "Ground" };
    envGravity = { Rectangle{ 0, 0, 58.0f, 22.0f }, "10.0", false, &world.gravity, "Gravity" };
    envMuBB = { Rectangle{ 0, 0, 58.0f, 22.0f }, "0.5", false, &world.muBoxBox, "Mu Box-Box" };
    envMuBG = { Rectangle{ 0, 0, 58.0f, 22.0f }, "0.5", false, &world.muBoxGround, "Mu Box-Gnd" };
    envMuBT = { Rectangle{ 0, 0, 58.0f, 22.0f }, "0.5", false, &world.muBoxTable, "Mu Box-Tbl" };
    envMuBBd = { Rectangle{ 0, 0, 58.0f, 22.0f }, "0.5", false, &world.muBoxBoard, "Mu Box-Brd" };
    envRest = { Rectangle{ 0, 0, 58.0f, 22.0f }, "0.6", false, &world.restitution, "Restitution" };

    selMass = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editMass, "Mass" };
    selK = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editK, "Stiffness" };
    selL0 = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editL0, "Length(m)" };
    selDamp = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editDamp, "Damping" };
    selTableHeight = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editTableHeight, "Height(m)" };
    selBoardAngle = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editBoardAngle, "Angle(deg)" };
    selBoardLen = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editBoardLen, "Length(m)" };
    selBoardMu = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editBoardMu, "Friction" };
    selRopeLen = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editRopeLen, "Length(m)" };
    selRopeStick = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editRopeStick, "Stick R" };
    selHookMass = { Rectangle{ 0, 0, 80.0f, 25.0f }, "", false, &editHookMass, "Mass(kg)" };

    for (int i = 0; i < 3; i++) {
        selForce[i] = { Rectangle{ 0, 0, 50.0f, 25.0f }, "", false, &editForce[i], "Force" };
        selAngle[i] = { Rectangle{ 0, 0, 50.0f, 25.0f }, "", false, &editAngle[i], "Angle" };
    }
}

GameApp::~GameApp() { CloseWindow(); }

void GameApp::Run()
{
    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (dt > 0.033f) dt = 0.033f;
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();

        float scrW = (float)GetScreenWidth();
        float UI_RIGHT_WIDTH = 280.0f;
        float playAreaRight = scrW - UI_RIGHT_WIDTH;

        Update(dt, playAreaRight);
        Draw(playAreaRight);
    }
}

float GameApp::DistanceToSegment(Vector2 p, Vector2 a, Vector2 b)
{
    float l2 = (b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y);
    if (l2 == 0.0f) return sqrtf((p.x - a.x) * (p.x - a.x) + (p.y - a.y) * (p.y - a.y));
    float t = ((p.x - a.x) * (b.x - a.x) + (p.y - a.y) * (b.y - a.y)) / l2;
    t = fmaxf(0, fminf(1, t));
    Vector2 proj = Vector2{ a.x + t * (b.x - a.x), a.y + t * (b.y - a.y) };
    return sqrtf((p.x - proj.x) * (p.x - proj.x) + (p.y - proj.y) * (p.y - proj.y));
}

void GameApp::DrawSpringOnly(Vector2 start, Vector2 end, float thick, Color color)
{
    Vector2 dir = Vector2{ end.x - start.x, end.y - start.y };
    float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
    if (len < 0.1f) return;
    float px = -dir.y / len, py = dir.x / len;
    int coils = (int)(len / 15.0f);
    if (coils < 4) coils = 4;
    if (coils > 40) coils = 40;
    float coilWidth = 8.0f;
    Vector2 prev = start;
    for (int i = 1; i <= coils; i++)
    {
        float t = (float)i / coils;
        Vector2 cur = Vector2{ start.x + dir.x * t, start.y + dir.y * t };
        if (i < coils) {
            float offset = (i % 2 == 0 ? 1.0f : -1.0f) * coilWidth;
            cur.x += px * offset;
            cur.y += py * offset;
        }
        DrawLineEx(prev, cur, thick, color);
        prev = cur;
    }
}

static void DrawRopeShape(const std::vector<Vector2>& pts, bool selected)
{
    if (pts.size() < 2) return;
    Color edge = selected ? Color{ 255, 210, 150, 255 } : Color{ 92, 66, 30, 255 };
    Color core = selected ? Color{ 255, 248, 232, 255 } : Color{ 214, 178, 112, 255 };
    for (size_t i = 0; i + 1 < pts.size(); i++) {
        DrawLineEx(pts[i], pts[i + 1], selected ? 7.0f : 6.0f, edge);
        DrawLineEx(pts[i], pts[i + 1], selected ? 4.0f : 3.0f, core);
    }
}

void GameApp::DrawForceDot(Font font, Vector2 center, ForceVisual f, int slot, int slotCount)
{
    if (f.magnitude < 0.01f) return;
    float finalAngle = atan2f(f.dir.y, f.dir.x);
    float perpX = -sinf(finalAngle), perpY = cosf(finalAngle);
    float offset = ((float)slot - (float)(slotCount - 1) / 2.0f) * 12.0f;
    Vector2 origin2 = Vector2{ center.x + perpX * offset, center.y + perpY * offset };
    float lineLen = 18.0f + fminf(f.magnitude * 1.1f, 72.0f);
    Vector2 tip = Vector2{ origin2.x + cosf(finalAngle) * lineLen, origin2.y + sinf(finalAngle) * lineLen };
    DrawLineEx(origin2, tip, 3.0f, f.color);
    float headLen = 10.0f, headAng = 0.45f;
    Vector2 h1 = Vector2{ tip.x - headLen * cosf(finalAngle - headAng), tip.y - headLen * sinf(finalAngle - headAng) };
    Vector2 h2 = Vector2{ tip.x - headLen * cosf(finalAngle + headAng), tip.y - headLen * sinf(finalAngle + headAng) };
    DrawLineEx(tip, h1, 3.0f, f.color);
    DrawLineEx(tip, h2, 3.0f, f.color);
    DrawCircleV(origin2, 4.0f, f.color);
    char text[32];
    snprintf(text, sizeof(text), "%.1fN", f.magnitude);
    Vector2 textPos = Vector2{ tip.x + cosf(finalAngle) * 8.0f, tip.y + sinf(finalAngle) * 8.0f };
    Vector2 ts = MeasureTextEx(font, text, 15, 1);
    if (cosf(finalAngle) < -0.3f) textPos.x -= ts.x;
    if (sinf(finalAngle) < -0.3f) textPos.y -= ts.y;
    else if (sinf(finalAngle) > 0.3f) textPos.y += 2;
    DrawTextEx(font, text, Vector2{ textPos.x + 1, textPos.y + 1 }, 15, 1, BLACK);
    DrawTextEx(font, text, textPos, 15, 1, f.color);
}

static float SafeParseInputBox(const InputBox& box)
{
    float v = (float)atof(box.text);
    if (strstr(box.label, "Mass") && v <= 0.01f) v = 0.01f;
    if (strstr(box.label, "Gravity") && v < 0.0f) v = 0.0f;
    return v;
}

void GameApp::UpdateInputBox(InputBox& box, Vector2 mouse)
{
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        if (CheckCollisionPointRec(mouse, box.rect))
        {
            if (activeInput != &box) {
                if (activeInput && activeInput->valuePtr)
                    *(activeInput->valuePtr) = SafeParseInputBox(*activeInput);
                activeInput = &box;
                box.isActive = true;
                box.text[0] = '\0';
            }
        }
        else {
            if (box.isActive) {
                if (box.valuePtr) *(box.valuePtr) = SafeParseInputBox(box);
                box.isActive = false;
                if (activeInput == &box) activeInput = nullptr;
            }
        }
    }
    if (box.isActive)
    {
        int key = GetCharPressed();
        while (key > 0)
        {
            if ((key >= 32) && (key <= 125) && (strlen(box.text) < 30)) {
                int len = (int)strlen(box.text);
                box.text[len] = (char)key;
                box.text[len + 1] = '\0';
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE)) {
            int len = (int)strlen(box.text);
            if (len > 0) box.text[len - 1] = '\0';
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE)) {
            if (box.valuePtr) *(box.valuePtr) = SafeParseInputBox(box);
            box.isActive = false;
            if (activeInput == &box) activeInput = nullptr;
        }
    }
    else {
        if (box.valuePtr) {
            char temp[32];
            if (strstr(box.label, "Angle") || strstr(box.label, "Ground"))
                snprintf(temp, sizeof(temp), "%.0f", *(box.valuePtr));
            else if (strstr(box.label, "Stick"))
                snprintf(temp, sizeof(temp), "%.2f", *(box.valuePtr));
            else
                snprintf(temp, sizeof(temp), "%.1f", *(box.valuePtr));
            if (strcmp(box.text, temp) != 0) snprintf(box.text, sizeof(box.text), "%s", temp);
        }
    }
}

static inline Vector2 VAdd(Vector2 a, Vector2 b) { return Vector2{ a.x + b.x, a.y + b.y }; }
static inline Vector2 VSub(Vector2 a, Vector2 b) { return Vector2{ a.x - b.x, a.y - b.y }; }
static inline Vector2 VMul(Vector2 a, float s) { return Vector2{ a.x * s, a.y * s }; }
static inline float VLen(Vector2 a) { return sqrtf(a.x * a.x + a.y * a.y); }
static inline float VDot(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }

static const float ROPE_TOTAL_MASS = 0.05f;
static const float ROPE_NODE_RADIUS = 0.02f;
static const float HOOK_SNAP_RADIUS = 0.45f;
static const float ROPE_MAX_SPEED = 12.0f;
static const float ROPE_COMPLIANCE = 1.0e-7f;

static void RopeParam(const Rope& r, float u, int* seg, float* t)
{
    int n = (int)r.pos.size();
    if (n < 2) { *seg = 0; *t = 0.0f; return; }
    float f = u * (float)(n - 1);
    int s = (int)floorf(f);
    if (s < 0) s = 0;
    if (s > n - 2) s = n - 2;
    *seg = s;
    float tt = f - (float)s;
    if (tt < 0.0f) tt = 0.0f;
    if (tt > 1.0f) tt = 1.0f;
    *t = tt;
}

static bool SegmentEntersBoard(Vector2 a, Vector2 b, const Entity& board, Vector2* entry)
{
    float ang = board.angle * DEG2RAD;
    float ca = cosf(ang), sa = sinf(ang);
    Vector2 relA = { a.x - board.pos.x, a.y - board.pos.y };
    Vector2 relB = { b.x - board.pos.x, b.y - board.pos.y };
    Vector2 p0 = { relA.x * ca + relA.y * sa, -relA.x * sa + relA.y * ca };
    Vector2 p1 = { relB.x * ca + relB.y * sa, -relB.x * sa + relB.y * ca };

    float hw = board.width * 0.5f + ROPE_NODE_RADIUS;
    float hh = fmaxf(board.height * 0.5f, 0.1f) + ROPE_NODE_RADIUS;
    Vector2 d = { p1.x - p0.x, p1.y - p0.y };

    float t0 = 0.0f, t1 = 1.0f;

    if (fabsf(d.x) < 1e-9f) {
        if (p0.x < -hw || p0.x > hw) return false;
    }
    else {
        float ta = (-hw - p0.x) / d.x, tb = (hw - p0.x) / d.x;
        if (ta > tb) { float t = ta; ta = tb; tb = t; }
        if (ta > t0) t0 = ta;
        if (tb < t1) t1 = tb;
        if (t0 > t1) return false;
    }
    if (fabsf(d.y) < 1e-9f) {
        if (p0.y < -hh || p0.y > hh) return false;
    }
    else {
        float ta = (-hh - p0.y) / d.y, tb = (hh - p0.y) / d.y;
        if (ta > tb) { float t = ta; ta = tb; tb = t; }
        if (ta > t0) t0 = ta;
        if (tb < t1) t1 = tb;
        if (t0 > t1) return false;
    }

    if (t0 >= 1.0f) return false;
    if (entry) *entry = Vector2{ a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0 };
    return true;
}

void GameApp::ClearSelection()
{
    selectedEntityId = -1;
    selectedSpringIdx = -1;
    selectedRopeId = -1;
    selectedHookId = -1;
}

Entity* GameApp::FindEntityById(int id)
{
    if (id < 0) return nullptr;
    for (auto& e : entities) if (e.id == id) return &e;
    return nullptr;
}

Rope* GameApp::FindRopeById(int id)
{
    if (id < 0) return nullptr;
    for (auto& r : ropes) if (r.id == id) return &r;
    return nullptr;
}

HookWeight* GameApp::FindHookById(int id)
{
    if (id < 0) return nullptr;
    for (auto& h : hookWeights) if (h.id == id) return &h;
    return nullptr;
}

Vector2 GameApp::BoardLocalToWorld(const Entity& b, Vector2 local)
{
    float a = b.angle * DEG2RAD;
    float ca = cosf(a), sa = sinf(a);
    return Vector2{ b.pos.x + local.x * ca - local.y * sa,
                    b.pos.y + local.x * sa + local.y * ca };
}

Vector2 GameApp::BoardWorldToLocal(const Entity& b, Vector2 world)
{
    float a = b.angle * DEG2RAD;
    float ca = cosf(a), sa = sinf(a);
    Vector2 rel = Vector2{ world.x - b.pos.x, world.y - b.pos.y };
    return Vector2{ rel.x * ca + rel.y * sa, -rel.x * sa + rel.y * ca };
}

Vector2 GameApp::RopeAnchorPos(const RopeEnd& e, bool* valid)
{
    if (valid) *valid = false;
    if (e.kind == ANCHOR_METER)
    {
        Entity* m = FindEntityById(e.targetId);
        if (m && m->type == TYPE_FORCE_METER) {
            if (valid) *valid = true;
            return m->pos;
        }
    }
    else if (e.kind == ANCHOR_ROPE)
    {
        Rope* other = FindRopeById(e.targetId);
        if (other && other->pos.size() >= 2) {
            if (valid) *valid = true;
            return other->pos[e.targetEnd == 0 ? 0 : (int)other->pos.size() - 1];
        }
    }
    return Vector2{ 0.0f, 0.0f };
}

bool GameApp::TryHookRopeEnd(int ropeIdx, int endIdx, bool allowRopeKnot)
{
    if (ropeIdx < 0 || ropeIdx >= (int)ropes.size()) return false;
    Rope& r = ropes[ropeIdx];
    int n = (int)r.pos.size();
    if (n < 2) return false;
    if (r.ends[endIdx].kind != ANCHOR_NONE) return false;

    int idx = (endIdx == 0) ? 0 : n - 1;
    Vector2 p = r.pos[idx];

    float best = r.stickRadius;
    int bestKind = ANCHOR_NONE;
    int bestTargetId = -1;
    int bestEnd = 0;
    Vector2 bestPos = p;

    for (auto& m : entities)
    {
        if (m.type != TYPE_FORCE_METER) continue;
        float d = VLen(VSub(m.pos, p));
        if (d <= best) { best = d; bestKind = ANCHOR_METER; bestTargetId = m.id; bestEnd = 0; bestPos = m.pos; }
    }

    for (auto& other : ropes)
    {
        if (!allowRopeKnot) break;             // 拖动途中不许和别的绳头自动打结（松手时才打）
        if (other.id == r.id) continue;
        int on = (int)other.pos.size();
        if (on < 2) continue;
        for (int oe = 0; oe < 2; oe++)
        {
            Vector2 ep = other.pos[oe == 0 ? 0 : on - 1];
            float d = VLen(VSub(ep, p));
            if (d <= best) { best = d; bestKind = ANCHOR_ROPE; bestTargetId = other.id; bestEnd = oe; bestPos = ep; }
        }
    }

    if (bestKind == ANCHOR_NONE) return false;

    r.ends[endIdx].kind = bestKind;
    r.ends[endIdx].targetId = bestTargetId;
    r.ends[endIdx].targetEnd = bestEnd;
    if (bestKind == ANCHOR_ROPE)
    {
        // 死结必须是双向的：对方那一头也要记住“我系在这根绳的这一头”。
        // 否则结点分组里只有一头，另一端会被当成“钉死在半空的点”，绳子根本不受力。
        for (auto& o : ropes)
        {
            if (o.id != bestTargetId) continue;
            if (o.ends[bestEnd].kind == ANCHOR_NONE)
            {
                o.ends[bestEnd].kind = ANCHOR_ROPE;
                o.ends[bestEnd].targetId = r.id;
                o.ends[bestEnd].targetEnd = endIdx;
                o.endLock[bestEnd] = 0.0f;
            }
            break;
        }
    }
    flashes.push_back({ bestPos, 0.3f });
    return true;
}

// 解开一头死结：自己和对方那一头都松成自由端，并给一小段“别又粘回去”的时间
void GameApp::BreakKnotEnd(int ropeIdx, int endIdx)
{
    if (ropeIdx < 0 || ropeIdx >= (int)ropes.size()) return;
    Rope& r = ropes[ropeIdx];
    // 把“这一个结”里的所有绳头一起松开：结点是大家共用的一个点，
    // 只松开一头、别的头还指着这个点，那根绳就会吊在半空里。
    std::vector<int> gr, ge;
    gr.push_back(ropeIdx); ge.push_back(endIdx);
    bool grew = true;
    while (grew)
    {
        grew = false;
        for (int ri = 0; ri < (int)ropes.size(); ri++)
        {
            Rope& o = ropes[ri];
            for (int e = 0; e < 2; e++)
            {
                if (o.ends[e].kind != ANCHOR_ROPE) continue;
                bool inGroup = false;
                for (size_t k = 0; k < gr.size(); k++)
                    if (gr[k] == ri && ge[k] == e) { inGroup = true; break; }
                if (inGroup) continue;

                bool join = false;
                // 它指着的头已经在组里
                for (size_t k = 0; k < gr.size() && !join; k++)
                    if (o.ends[e].targetId == ropes[gr[k]].id && o.ends[e].targetEnd == ge[k]) join = true;
                // 或者组里的某个头指着它
                for (size_t k = 0; k < gr.size() && !join; k++)
                {
                    Rope& mr = ropes[gr[k]];
                    if (mr.ends[ge[k]].kind == ANCHOR_ROPE && mr.ends[ge[k]].targetId == o.id
                        && mr.ends[ge[k]].targetEnd == e) join = true;
                }
                if (join) { gr.push_back(ri); ge.push_back(e); grew = true; }
            }
        }
    }
    for (size_t k = 0; k < gr.size(); k++)
    {
        Rope& o = ropes[gr[k]];
        o.ends[ge[k]].kind = ANCHOR_NONE;
        o.ends[ge[k]].targetId = -1;
        o.ends[ge[k]].targetEnd = 0;
        o.endLock[ge[k]] = 0.45f;
        o.knotWindow[ge[k]] = 0.0f;
    }
}

void GameApp::ClampMeterToRopes(int meterId)
{
    Entity* m = FindEntityById(meterId);
    if (!m || m->type != TYPE_FORCE_METER) return;

    for (int pass = 0; pass < 4; pass++)
    {
        for (auto& r : ropes)
        {
            int myEnd = -1, otherEnd = -1;
            for (int e = 0; e < 2; e++)
            {
                if (r.ends[e].kind == ANCHOR_METER && r.ends[e].targetId == meterId)
                {
                    myEnd = e; otherEnd = 1 - e; break;
                }
            }
            if (myEnd < 0 || r.ends[otherEnd].kind != ANCHOR_METER) continue;

            bool valid = false;
            Vector2 anchor = RopeAnchorPos(r.ends[otherEnd], &valid);
            if (!valid) continue;

            Vector2 d = VSub(m->pos, anchor);
            float dist = VLen(d);
            float maxLen = r.length * 1.005f;
            if (dist > maxLen && dist > 1e-6f)
                m->pos = VAdd(anchor, VMul(d, maxLen / dist));
        }
    }
}

void GameApp::SolveRopeNetwork()
{
    const int cols = (int)ropes.size();
    for (auto& r : ropes) r.solvedTension = 0.0f;
    if (cols == 0) return;

    auto unit = [](Vector2 v) -> Vector2 {
        float l = VLen(v);
        return (l > 1e-6f) ? VMul(v, 1.0f / l) : Vector2{ 0.0f, 0.0f };
        };

    struct NetNode {
        std::vector<std::pair<int, Vector2>> coeff;
        Vector2 rhs = { 0.0f, 0.0f };
    };
    std::vector<NetNode> nodes;
    auto addNode = [&]() -> int { nodes.push_back(NetNode()); return (int)nodes.size() - 1; };

    // 绳 id -> 下标（rope 的 id 由 nextId 分配，和有绳数量无关，不能再拿 id 直接当下标）
    int maxRopeId = -1;
    for (auto& r : ropes) if (r.id > maxRopeId) maxRopeId = r.id;
    std::vector<int> ropeSlot((size_t)maxRopeId + 1, -1);
    for (int i = 0; i < cols; i++) ropeSlot[ropes[i].id] = i;
    auto ropeIndex = [&](int id) -> int {
        if (id < 0 || id > maxRopeId) return -1;
        return ropeSlot[id];
        };

    int M = cols * 2;
    std::vector<int> parent(M);
    for (int i = 0; i < M; i++) parent[i] = i;
    auto find = [&](int x) {
        while (parent[x] != x) { parent[x] = parent[parent[x]]; x = parent[x]; }
        return x;
        };
    auto unite = [&](int a, int b) { parent[find(a)] = find(b); };
    for (int ri = 0; ri < cols; ri++)
        for (int e = 0; e < 2; e++)
        {
            if (ropes[ri].ends[e].kind != ANCHOR_ROPE) continue;
            int other = ropeIndex(ropes[ri].ends[e].targetId);
            if (other < 0 || other == ri) continue;
            unite(ri * 2 + e, other * 2 + (ropes[ri].ends[e].targetEnd == 0 ? 0 : 1));
        }

    std::vector<std::vector<std::pair<int, int>>> groups(M);
    for (int ri = 0; ri < cols; ri++)
        for (int e = 0; e < 2; e++)
        {
            if (ropes[ri].ends[e].kind != ANCHOR_ROPE) continue;
            int other = ropeIndex(ropes[ri].ends[e].targetId);
            if (other < 0 || other == ri) continue;
            groups[find(ri * 2 + e)].push_back({ ri, e });
        }

    for (auto& g : groups)
    {
        if (g.size() < 2) continue;
        Vector2 kp = { 0.0f, 0.0f };
        int cnt = 0;
        for (auto& mem : g)
        {
            Rope& r = ropes[mem.first];
            int n = (int)r.pos.size();
            if (n < 2) continue;
            kp = VAdd(kp, r.pos[mem.second == 0 ? 0 : n - 1]);
            cnt++;
        }
        if (cnt < 2) continue;
        kp = VMul(kp, 1.0f / (float)cnt);
        int ni = addNode();
        // 死结：结点无质量，各绳对该结点的拉力矢量之和为零 Σ T·û = 0
        for (auto& mem : g)
        {
            Rope& r = ropes[mem.first];
            int n = (int)r.pos.size();
            if (n < 2) continue;
            if (RopeIsSlack(r)) continue;   // 松绳不出力，不能出现在结点方程里
            int far = (mem.second == 0) ? n - 1 : 0;
            // 轻绳绷紧时就是一条直线，它对结点的拉力方向就是“结点指向绳的另一端”。
            // 以前取的是挨着结点的那个节点方向，离散链略弯时方向就偏，解出的张力能差 10%。
            Vector2 dir = unit(VSub(r.pos[far], kp));
            if (VLen(dir) < 1e-6f) continue;
            nodes[ni].coeff.push_back({ mem.first, dir });
        }
        nodes[ni].rhs = { 0.0f, 0.0f };
    }

    // ---- 钩码挂点：理想轻绳张力处处相等，钩码处按矢量平衡确定张力 ----
    for (int ri = 0; ri < cols; ri++)
    {
        Rope& r = ropes[ri];
        int n = (int)r.pos.size();
        if (n < 2) continue;

        bool end0Sup = (r.ends[0].kind != ANCHOR_NONE);
        bool end1Sup = (r.ends[1].kind != ANCHOR_NONE);
        if (!end0Sup && !end1Sup) continue;   // 两端都没有固定点：轻绳不承力

        struct AttachPt { float u; Vector2 p; int hw; };
        std::vector<AttachPt> pts;
        if (end0Sup) pts.push_back({ 0.0f, r.pos[0], -1 });
        for (int hi = 0; hi < (int)hookWeights.size(); hi++)
        {
            HookWeight& h = hookWeights[hi];
            if (h.ropeId != r.id) continue;
            pts.push_back({ fmaxf(0.0f, fminf(1.0f, h.u)), h.pos, hi });
        }
        if (end1Sup) pts.push_back({ 1.0f, r.pos[n - 1], -1 });
        std::sort(pts.begin(), pts.end(), [](const AttachPt& a, const AttachPt& b) { return a.u < b.u; });

        for (size_t k = 0; k < pts.size(); k++)
        {
            if (pts[k].hw < 0) continue;
            HookWeight& h = hookWeights[pts[k].hw];
            Vector2 c = { 0.0f, 0.0f };
            int sides = 0;

            // 只有通向“已固定绳端”的一侧才有张力；自由下垂的那一侧张力为 0
            if (k > 0 && end0Sup)
            {
                Vector2 d = unit(VSub(pts[k - 1].p, pts[k].p));
                if (VLen(d) > 1e-6f) { c = VAdd(c, d); sides++; }
            }
            if (k + 1 < pts.size() && end1Sup)
            {
                Vector2 d = unit(VSub(pts[k + 1].p, pts[k].p));
                if (VLen(d) > 1e-6f) { c = VAdd(c, d); sides++; }
            }
            if (sides == 0) continue;

            // 平衡：T·(û₁+û₂) 必须竖直向上、大小等于钩码重力（绳自重为 0）
            int ni = addNode();
            nodes[ni].coeff.push_back({ ri, c });
            nodes[ni].rhs = { 0.0f, h.mass * world.gravity };
        }
    }

    if (nodes.empty()) return;

    std::vector<std::vector<double>> A(cols, std::vector<double>(cols, 0.0));
    std::vector<double> b(cols, 0.0);
    for (auto& nd : nodes)
    {
        for (auto& ca : nd.coeff)
            for (auto& cb : nd.coeff)
                A[ca.first][cb.first] += (double)(ca.second.x * cb.second.x + ca.second.y * cb.second.y);
        for (auto& ca : nd.coeff)
            b[ca.first] += (double)(ca.second.x * nd.rhs.x + ca.second.y * nd.rhs.y);
    }
    for (int i = 0; i < cols; i++) A[i][i] += 1e-6;

    for (int col = 0; col < cols; col++)
    {
        int piv = col;
        for (int r2 = col + 1; r2 < cols; r2++)
            if (fabs(A[r2][col]) > fabs(A[piv][col])) piv = r2;
        if (fabs(A[piv][col]) < 1e-12) continue;
        if (piv != col) { std::swap(A[piv], A[col]); std::swap(b[piv], b[col]); }
        double d = A[col][col];
        for (int j = col; j < cols; j++) A[col][j] /= d;
        b[col] /= d;
        for (int i = 0; i < cols; i++)
        {
            if (i == col) continue;
            double f = A[i][col];
            if (fabs(f) < 1e-15) continue;
            for (int j = col; j < cols; j++) A[i][j] -= f * A[col][j];
            b[i] -= f * b[col];
        }
    }
    for (int i = 0; i < cols; i++)
    {
        float T = (float)b[i];
        if (T < 0.0f) T = 0.0f;          // 绳只能拉、不能推
        if (T > 1.0e5f) T = 1.0e5f;
        ropes[i].solvedTension = T;
    }
}

// 理想模型：一根绳、一个钩码、两端都固定在测力计上时，平衡形状是唯一的——
// 钩码停在“以两测力计为焦点、绳长为长轴”的椭圆最低点，绳就是两条直线段。
// 直接把这一支精确解写回去，避免离散链把折角磨圆、让几何和示数都出现偏差。
void GameApp::ApplyIdealHanging(float dt)
{
    for (auto& r : ropes)
    {
        if (r.pos.size() < 2 || r.touching) continue;
        if (ropeDragRopeIdx >= 0 && ropeDragRopeIdx < (int)ropes.size() && &r == &ropes[ropeDragRopeIdx]) continue;
        if (r.ends[0].kind != ANCHOR_METER || r.ends[1].kind != ANCHOR_METER) continue;

        int hookCount = 0;
        HookWeight* hook = nullptr;
        for (auto& h : hookWeights)
        {
            if (h.ropeId != r.id) continue;
            hookCount++;
            hook = &h;
        }
        if (hookCount != 1 || !hook || hook->dragging) continue;

        Entity* m0 = FindEntityById(r.ends[0].targetId);
        Entity* m1 = FindEntityById(r.ends[1].targetId);
        if (!m0 || !m1) continue;

        Vector2 A = m0->pos, B = m1->pos;
        Vector2 ab = VSub(B, A);
        float span = VLen(ab);
        float L = r.length;
        if (span > L * 1.0005f) continue;

        Vector2 e1 = (span > 1e-6f) ? VMul(ab, 1.0f / span) : Vector2{ 1.0f, 0.0f };
        Vector2 e2 = Vector2{ -e1.y, e1.x };
        float a = L * 0.5f;
        float c = span * 0.5f;
        float b2 = a * a - c * c;
        if (b2 < 1.0e-6f) continue;   // 绳已被拉直，交给离散解
        float b = sqrtf(b2);
        Vector2 C = VMul(VAdd(A, B), 0.5f);

        // 椭圆参数点 P(θ) = C + a cosθ·e1 + b sinθ·e2，取 y 最小的那个（最低点）
        float th = atan2f(b * e2.y, a * e1.y);
        Vector2 P1 = VAdd(C, VAdd(VMul(e1, a * cosf(th)), VMul(e2, b * sinf(th))));
        Vector2 P2 = VAdd(C, VAdd(VMul(e1, -a * cosf(th)), VMul(e2, -b * sinf(th))));
        Vector2 P = (P1.y <= P2.y) ? P1 : P2;

        float l1 = VLen(VSub(P, A));
        float l2 = VLen(VSub(B, P));
        float total = l1 + l2;
        if (total < 1.0e-5f) continue;

        int n = (int)r.pos.size();
        Vector2 d1 = VMul(VSub(P, A), 1.0f / fmaxf(l1, 1.0e-6f));
        Vector2 d2 = VMul(VSub(B, P), 1.0f / fmaxf(l2, 1.0e-6f));
        // 折点处必须正好落一个节点，否则这条折线会被“削角”，绳长就短了一点点
        int n1 = (int)roundf((float)(n - 1) * (l1 / total));
        if (n1 < 1) n1 = 1;
        if (n1 > n - 2) n1 = n - 2;

        std::vector<Vector2> target(n);
        for (int k = 0; k <= n1; k++)
        {
            float s = l1 * (float)k / (float)n1;
            target[k] = VAdd(A, VMul(d1, s));
        }
        for (int k = n1; k < n; k++)
        {
            float s = l2 * (float)(k - n1) / (float)(n - 1 - n1);
            target[k] = VAdd(P, VMul(d2, s));
        }

        // 绳子刚挂上钩码时不要“瞬移”到位：离精确形状还很远就先走一小步，
        // 让绳子看起来是被钩码慢慢拽下去的；已经基本到位时再精确落位。
        float maxD = 0.0f;
        for (int k = 0; k < n; k++) maxD = fmaxf(maxD, VLen(VSub(target[k], r.pos[k])));
        bool settled = (maxD < 0.02f);
        // 移动速度封顶 3 m/s：离得再远也是一帧一帧被拽下去，不会瞬移
        float fRate = settled ? 1.0f : fminf(0.10f, 3.0f * dt / fmaxf(maxD, 1.0e-6f));
        for (int k = 0; k < n; k++)
        {
            Vector2 p = settled ? target[k] : VAdd(r.pos[k], VMul(VSub(target[k], r.pos[k]), fRate));
            r.pos[k] = p;
            r.prev[k] = p;
        }

        if (settled)
        {
            hook->pos = P;
            hook->u = l1 / total;
            hook->vu = 0.0f;
        }
        r.active = true;
    }
}

void GameApp::UpdateMeterReadings()
{
    SolveRopeNetwork();
    for (auto& m : entities)
    {
        if (m.type != TYPE_FORCE_METER) continue;

        // 测力计读数 = 绳作用在它上的合力大小（一根绳时就是该绳张力）
        Vector2 sum = { 0.0f, 0.0f };
        for (auto& r : ropes)
        {
            int n = (int)r.pos.size();
            if (n < 2) continue;
            for (int e = 0; e < 2; e++)
            {
                if (r.ends[e].kind != ANCHOR_METER || r.ends[e].targetId != m.id) continue;
                int in = (e == 0) ? 1 : n - 2;
                Vector2 d = VSub(r.pos[in], m.pos);
                float dl = VLen(d);
                if (dl < 1e-6f) continue;
                sum = VAdd(sum, VMul(d, r.solvedTension / dl));
            }
        }
        m.meterReading = VLen(sum);
    }
}

void GameApp::StepRope(int ropeIdx, float dt)
{
    if (ropeIdx < 0 || ropeIdx >= (int)ropes.size()) return;
    Rope& r = ropes[ropeIdx];
    int n = (int)r.pos.size();
    if (n < 2 || r.segLen <= 0.0001f) return;

    for (int e = 0; e < 2; e++)
    {
        r.endLock[e] = fmaxf(0.0f, r.endLock[e] - dt);
        r.knotWindow[e] = fmaxf(0.0f, r.knotWindow[e] - dt);
    }

    for (int e = 0; e < 2; e++)
    {
        if (r.ends[e].kind != ANCHOR_METER) continue;
        bool valid = false;
        Vector2 target = RopeAnchorPos(r.ends[e], &valid);
        if (!valid) { r.ends[e].kind = ANCHOR_NONE; r.ends[e].targetId = -1; continue; }
        int idx = (e == 0) ? 0 : n - 1;
        r.pos[idx] = target;
        r.prev[idx] = target;
    }

    bool attached = (r.ends[0].kind != ANCHOR_NONE || r.ends[1].kind != ANCHOR_NONE);
    r.active = attached;

    bool dragging = (ropeDragRopeIdx == ropeIdx && ropeDragNodeIdx >= 0 && ropeDragNodeIdx < n);
    if (!attached && !dragging) return;

    auto pinned = [&](int idx) -> bool {
        if (dragging && idx == ropeDragNodeIdx) return true;
        // 挂在弹簧测力计上、或钩在别的绳子结点上的这一端，位置由外部（表 / 结点）决定，
        // 不能自己漂移。以前只把测力计端钉住，结点端每帧被自己这根绳拽着跑，
        // 打结的两根绳就会被互相拽长、结点也被撕开。
        if (idx == 0 && (r.ends[0].kind == ANCHOR_METER || r.ends[0].kind == ANCHOR_ROPE)) return true;
        if (idx == n - 1 && (r.ends[1].kind == ANCHOR_METER || r.ends[1].kind == ANCHOR_ROPE)) return true;
        return false;
        };

    // ------------------------------------------------------------------
    // 理想轻绳的质量分布：绳子本身几乎无质量，钩码的质量集中在挂点节点上。
    // 以前每个绳节点都被当成 0.25 kg，一根 3 m 的绳自重就有 7.5 kg，
    // 于是绳既会被拉长，又会被自己压成一张大网 —— 这不是高中物理里的轻绳。
    // ------------------------------------------------------------------
    float ropeNodeMass = ROPE_TOTAL_MASS / (float)fmaxf(1.0f, (float)(n - 1));
    std::vector<float> nodeMass(n, ropeNodeMass);
    for (auto& h : hookWeights)
    {
        if (h.ropeId != r.id) continue;
        int seg; float t;
        RopeParam(r, h.u, &seg, &t);
        if (seg < 0 || seg + 1 >= n) continue;
        nodeMass[seg] += (1.0f - t) * h.mass;
        nodeMass[seg + 1] += t * h.mass;
    }

    // 质量倒数：测力计端点被固定住（质量倒数 0），钩码所在节点很“重”，
    // 解约束时几乎不动，轻的绳节点去适应它 —— 数值上极稳定，绳子不会被拉长。
    std::vector<float> invMass(n, 0.0f);
    for (int i = 0; i < n; i++)
    {
        if (pinned(i)) { invMass[i] = 0.0f; continue; }
        invMass[i] = 1.0f / fmaxf(nodeMass[i], 1.0e-7f);
    }

    // 位置预测：只受重力，没有任何摩擦力（理想轻绳）
    if (attached)
    {
        for (int i = 0; i < n; i++)
        {
            if (pinned(i)) { r.prev[i] = r.pos[i]; continue; }
            Vector2 p = r.pos[i];
            Vector2 v = VMul(VSub(p, r.prev[i]), 0.98f);
            float vl = VLen(v);
            float vmax = ROPE_MAX_SPEED * dt;
            if (vl > vmax && vl > 1e-6f) v = VMul(v, vmax / vl);
            v.y -= world.gravity * dt * dt;
            r.prev[i] = p;
            r.pos[i] = VAdd(p, v);
        }
    }
    if (dragging)
    {
        r.pos[ropeDragNodeIdx] = ropeDragWorld;
        r.prev[ropeDragNodeIdx] = ropeDragWorld;
    }

    if ((int)r.segLambda.size() != n - 1)  r.segLambda.assign(n - 1, 0.0f);
    if ((int)r.segTension.size() != n - 1) r.segTension.assign(n - 1, 0.0f);
    for (int s = 0; s + 1 < n; s++) r.segLambda[s] = 0.0f;

    float tanA = tanf(world.groundAngleDeg * DEG2RAD);
    const int ITER = 24;
    for (int it = 0; it < ITER; it++)
    {
        // ---- 绳长约束：刚性的位置投影（Δλ 不再累加，绳不可伸长） ----
        for (int i = 0; i + 1 < n; i++)
        {
            float wa = invMass[i];
            float wb = invMass[i + 1];
            float ws = wa + wb;
            if (ws <= 0.0f) continue;
            Vector2 d = VSub(r.pos[i + 1], r.pos[i]);
            float len = VLen(d);
            if (len < 1e-6f) continue;
            float C = len - r.segLen;
            if (fabsf(C) < 1.0e-7f) continue;
            Vector2 corr = VMul(d, C / (len * ws));
            if (wa > 0.0f) r.pos[i] = VAdd(r.pos[i], VMul(corr, wa));
            if (wb > 0.0f) r.pos[i + 1] = VSub(r.pos[i + 1], VMul(corr, wb));
        }

        for (int i = 0; i < n; i++)
        {
            if (pinned(i)) continue;

            float gy = r.pos[i].x * tanA;
            if (r.pos[i].y < gy + ROPE_NODE_RADIUS) { r.pos[i].y = gy + ROPE_NODE_RADIUS; r.touching = true; }

            for (auto& b : entities)
            {
                if (b.type == TYPE_BOARD)
                {
                    float hw = b.width * 0.5f;
                    float hh = fmaxf(b.height * 0.5f, 0.1f);
                    Vector2 loc = BoardWorldToLocal(b, r.pos[i]);
                    if (fabsf(loc.x) > hw + ROPE_NODE_RADIUS) continue;
                    if (fabsf(loc.y) > hh + ROPE_NODE_RADIUS) continue;

                    Vector2 prevLoc = BoardWorldToLocal(b, r.prev[i]);
                    bool prevOutsideY = (fabsf(prevLoc.y) > hh);
                    bool prevOutsideX = (fabsf(prevLoc.x) > hw);

                    Vector2 nl = Vector2{ 0.0f, 0.0f };
                    float depth = 0.0f;

                    if (prevOutsideY || !prevOutsideX)
                    {
                        float upDepth = (hh + ROPE_NODE_RADIUS) - loc.y;
                        float dnDepth = loc.y + (hh + ROPE_NODE_RADIUS);
                        if (prevOutsideY)
                        {
                            if (prevLoc.y >= 0.0f) { nl = Vector2{ 0.0f, 1.0f }; depth = upDepth; }
                            else { nl = Vector2{ 0.0f, -1.0f }; depth = dnDepth; }
                        }
                        else if (upDepth <= dnDepth) { nl = Vector2{ 0.0f, 1.0f }; depth = upDepth; }
                        else { nl = Vector2{ 0.0f, -1.0f }; depth = dnDepth; }
                    }
                    else
                    {
                        float rtDepth = (hw + ROPE_NODE_RADIUS) - loc.x;
                        float lfDepth = loc.x + (hw + ROPE_NODE_RADIUS);
                        if (prevLoc.x >= 0.0f) { nl = Vector2{ 1.0f, 0.0f }; depth = rtDepth; }
                        else { nl = Vector2{ -1.0f, 0.0f }; depth = lfDepth; }
                    }
                    if (depth <= 0.0f) continue;

                    float a = b.angle * DEG2RAD;
                    float ca = cosf(a), sa = sinf(a);
                    Vector2 nw = Vector2{ nl.x * ca - nl.y * sa, nl.x * sa + nl.y * ca };
                    r.pos[i] = VAdd(r.pos[i], VMul(nw, depth));
                    r.touching = true;
                }
                else if (b.type == TYPE_BOX || b.type == TYPE_TABLE)
                {
                    Vector2 c = b.pos;
                    float hw = b.width * 0.5f;
                    float hh;
                    if (b.type == TYPE_TABLE) {
                        hh = 0.1f;
                        c.y = b.pos.y + b.height * 0.5f - hh;
                    }
                    else {
                        hh = b.height * 0.5f;
                    }
                    Vector2 p = r.pos[i];
                    if (p.x < c.x - hw - ROPE_NODE_RADIUS || p.x > c.x + hw + ROPE_NODE_RADIUS) continue;
                    if (p.y < c.y - hh - ROPE_NODE_RADIUS || p.y > c.y + hh + ROPE_NODE_RADIUS) continue;
                    float cx = fmaxf(c.x - hw, fminf(c.x + hw, p.x));
                    float cy = fmaxf(c.y - hh, fminf(c.y + hh, p.y));
                    Vector2 d = Vector2{ p.x - cx, p.y - cy };
                    float dist = VLen(d);
                    if (dist > ROPE_NODE_RADIUS) continue;
                    if (dist > 1e-6f)
                        r.pos[i] = VAdd(Vector2{ cx, cy }, VMul(d, ROPE_NODE_RADIUS / dist));
                    else {
                        float left = p.x - (c.x - hw);
                        float right = (c.x + hw) - p.x;
                        float bottom = p.y - (c.y - hh);
                        float top = (c.y + hh) - p.y;
                        float m = fminf(fminf(left, right), fminf(bottom, top));
                        if (m == right) r.pos[i].x = c.x + hw + ROPE_NODE_RADIUS;
                        else if (m == left) r.pos[i].x = c.x - hw - ROPE_NODE_RADIUS;
                        else if (m == top) r.pos[i].y = c.y + hh + ROPE_NODE_RADIUS;
                        else r.pos[i].y = c.y - hh - ROPE_NODE_RADIUS;
                    }
                    r.touching = true;
                }
            }
        }
    }

    // ---- 兜底：任何一段都不允许超过原长（拖动等极端情况也拉不长绳） ----
    for (int pass = 0; pass < 3; pass++)
    {
        float maxSeg = r.segLen * 1.0005f;
        for (int i = 0; i + 1 < n; i++)
        {
            if (invMass[i + 1] <= 0.0f) continue;
            Vector2 d = VSub(r.pos[i + 1], r.pos[i]);
            float len = VLen(d);
            if (len > maxSeg && len > 1e-6f)
                r.pos[i + 1] = VAdd(r.pos[i], VMul(d, maxSeg / len));
        }
        for (int i = n - 2; i >= 0; i--)
        {
            if (invMass[i] <= 0.0f) continue;
            Vector2 d = VSub(r.pos[i + 1], r.pos[i]);
            float len = VLen(d);
            if (len > maxSeg && len > 1e-6f)
                r.pos[i] = VSub(r.pos[i + 1], VMul(d, maxSeg / len));
        }
    }

    // 张力（示数）不从这里取：刚性约束收敛后 λ→0，读数由静力平衡单独求解
    for (int i = 0; i + 1 < n; i++) r.segTension[i] = 0.0f;

    for (int e = 0; e < 2; e++)
    {
        if (r.ends[e].kind != ANCHOR_NONE) continue;
        if (r.endLock[e] > 0.0f) continue;   // 刚被拉开：给一点时间让它真的分开，别一松手又粘回去
        int idx = (e == 0) ? 0 : n - 1;
        if (dragging && ropeDragRopeIdx == ropeIdx && idx == ropeDragNodeIdx) continue;
        // 只有“刚松手”的那一小段时间才允许和别的绳头打死结：拉住这头往外拽，松手后就真的分开了。
        TryHookRopeEnd(ropeIdx, e, r.knotWindow[e] > 0.0f);
    }

    for (auto& h : hookWeights)
    {
        if (h.ropeId != r.id) continue;
        int seg; float t;
        RopeParam(r, h.u, &seg, &t);
        Vector2 a = r.pos[seg];
        Vector2 b = r.pos[seg + 1];
        h.pos = VAdd(a, VMul(VSub(b, a), t));

        if (!attached) continue;

        Vector2 d = VSub(b, a);
        float dl = VLen(d);
        if (dl < 1e-5f) continue;
        Vector2 T = VMul(d, 1.0f / dl);

        float aT = -world.gravity * T.y;
        float totalLen = r.segLen * (float)(n - 1);
        if (totalLen < 0.1f) totalLen = 0.1f;

        h.vu += aT / totalLen * dt;
        h.vu *= 0.990f;
        if (fabsf(h.vu) > 1.5f) h.vu = copysignf(1.5f, h.vu);
        if (fabsf(h.vu) < 0.01f && fabsf(aT) < 0.40f) h.vu = 0.0f;

        h.u += h.vu * dt;
        if (h.u <= 0.0f) { h.u = 0.0f; h.vu = 0.0f; }
        if (h.u >= 1.0f) { h.u = 1.0f; h.vu = 0.0f; }
    }
}

void GameApp::ResampleRope(Rope& r, int segs)
{
    if (segs < 2) segs = 2;
    if (r.pos.size() < 2) return;

    std::vector<Vector2> pts = r.pos;
    std::vector<float> acc(pts.size(), 0.0f);
    for (size_t i = 1; i < pts.size(); i++)
        acc[i] = acc[i - 1] + VLen(VSub(pts[i], pts[i - 1]));

    float total = acc.back();
    if (total < 1e-4f) return;

    std::vector<Vector2> out;
    out.reserve((size_t)segs + 1);
    size_t seg = 1;
    for (int k = 0; k <= segs; k++)
    {
        float target = total * (float)k / (float)segs;
        while (seg < pts.size() - 1 && acc[seg] < target) seg++;
        float s0 = acc[seg - 1], s1 = acc[seg];
        float f = (s1 - s0 > 1e-6f) ? (target - s0) / (s1 - s0) : 0.0f;
        f = fmaxf(0.0f, fminf(1.0f, f));
        out.push_back(VAdd(pts[seg - 1], VMul(VSub(pts[seg], pts[seg - 1]), f)));
    }
    r.pos = out;
    r.prev = out;
}

bool GameApp::FindRopePoint(Vector2 p, float maxDist, int* ropeId, int* seg, float* t, Vector2* closest)
{
    int bestRope = -1, bestSeg = -1;
    float bestT = 0.0f, bestDist = maxDist;
    Vector2 bestPoint = p;

    for (auto& r : ropes)
    {
        int n = (int)r.pos.size();
        for (int i = 0; i + 1 < n; i++)
        {
            Vector2 a = r.pos[i], b = r.pos[i + 1];
            Vector2 ab = VSub(b, a);
            float l2 = VDot(ab, ab);
            float tt = (l2 > 1e-9f) ? fmaxf(0.0f, fminf(1.0f, VDot(VSub(p, a), ab) / l2)) : 0.0f;
            Vector2 cp = VAdd(a, VMul(ab, tt));
            float dd = VLen(VSub(p, cp));
            if (dd < bestDist) { bestDist = dd; bestRope = r.id; bestSeg = i; bestT = tt; bestPoint = cp; }
        }
    }
    if (bestRope == -1) return false;
    if (ropeId) *ropeId = bestRope;
    if (seg) *seg = bestSeg;
    if (t) *t = bestT;
    if (closest) *closest = bestPoint;
    return true;
}

void GameApp::UpdateHooks(float dt)
{
    float tanA = tanf(world.groundAngleDeg * DEG2RAD);

    for (auto& h : hookWeights)
    {
        if (h.ropeId != -1)
        {
            Rope* r = FindRopeById(h.ropeId);
            if (!r) h.ropeId = -1;
            else continue;
        }
        if (h.dragging || dt <= 0.0f) continue;

        h.vel.y -= world.gravity * dt;
        float sp = VLen(h.vel);
        if (sp > 20.0f) h.vel = VMul(h.vel, 20.0f / sp);
        h.pos = VAdd(h.pos, VMul(h.vel, dt));

        float bottom = h.stemLen + h.bodyH;
        float gy = h.pos.x * tanA;
        if (h.pos.y - bottom < gy)
        {
            h.pos.y = gy + bottom;
            if (h.vel.y < 0.0f) h.vel.y = 0.0f;
        }

        Vector2 bc = Vector2{ h.pos.x, h.pos.y - bottom * 0.5f };
        for (auto& b : entities)
        {
            if (b.type != TYPE_BOARD) continue;
            float hw = b.width * 0.5f;
            float hh = fmaxf(b.height * 0.5f, 0.1f);
            Vector2 loc = BoardWorldToLocal(b, bc);
            float cx = fmaxf(-hw, fminf(hw, loc.x));
            float cy = fmaxf(-hh, fminf(hh, loc.y));
            Vector2 d = Vector2{ loc.x - cx, loc.y - cy };
            float dist = VLen(d);
            float rad = h.radius + 0.02f;
            if (dist > rad) continue;
            Vector2 nl;
            if (dist > 1e-6f) nl = VMul(d, 1.0f / dist);
            else {
                float px = hw - fabsf(loc.x);
                float py = hh - fabsf(loc.y);
                if (px < py) nl = Vector2{ (loc.x >= 0.0f) ? 1.0f : -1.0f, 0.0f };
                else nl = Vector2{ 0.0f, (loc.y >= 0.0f) ? 1.0f : -1.0f };
            }
            float a = b.angle * DEG2RAD;
            float ca = cosf(a), sa = sinf(a);
            Vector2 nw = Vector2{ nl.x * ca - nl.y * sa, nl.x * sa + nl.y * ca };
            h.pos = VAdd(h.pos, VMul(nw, rad - dist));
            if (h.vel.y < 0.0f && nw.y > 0.3f) h.vel.y = 0.0f;
        }

        int bestRopeId = -1;
        int bestSeg = -1;
        float bestT = 0.0f;
        Vector2 bestPoint = h.pos;
        if (FindRopePoint(h.pos, HOOK_SNAP_RADIUS, &bestRopeId, &bestSeg, &bestT, &bestPoint))
        {
            Rope* r = FindRopeById(bestRopeId);
            if (r && r->pos.size() >= 2)
            {
                h.ropeId = bestRopeId;
                h.u = ((float)bestSeg + bestT) / (float)((int)r->pos.size() - 1);
                h.vu = 0.0f;
                h.vel = Vector2{ 0.0f, 0.0f };
                h.pos = bestPoint;
                flashes.push_back({ h.pos, 0.3f });
            }
        }
    }
}

void GameApp::SolveKnots(int passes)
{
    int total = (int)ropes.size() * 2;
    if (total == 0) return;

    std::vector<int> parent(total);
    for (int i = 0; i < total; i++) parent[i] = i;
    std::function<int(int)> find = [&](int x) {
        while (parent[x] != x) { parent[x] = parent[parent[x]]; x = parent[x]; }
        return x;
        };
    auto unite = [&](int a, int b) { int ra = find(a), rb = find(b); if (ra != rb) parent[ra] = rb; };

    std::vector<int> slotOfId;
    int maxId = -1;
    for (auto& r : ropes) maxId = (maxId < r.id) ? r.id : maxId;
    slotOfId.assign(maxId + 1, -1);
    for (int i = 0; i < (int)ropes.size(); i++) slotOfId[ropes[i].id] = i;

    for (int ri = 0; ri < (int)ropes.size(); ri++)
    {
        Rope& r = ropes[ri];
        for (int e = 0; e < 2; e++)
        {
            if (r.ends[e].kind != ANCHOR_ROPE) continue;
            if (r.ends[e].targetId < 0 || r.ends[e].targetId > maxId) continue;
            int ti = slotOfId[r.ends[e].targetId];
            if (ti < 0 || ti == ri) continue;
            if (ropes[ti].pos.size() < 2) continue;
            int a = ri * 2 + e;
            int b = ti * 2 + (r.ends[e].targetEnd == 0 ? 0 : 1);
            unite(a, b);
        }
    }

    std::vector<std::vector<int>> groups(total);
    for (int ri = 0; ri < (int)ropes.size(); ri++)
    {
        Rope& r = ropes[ri];
        for (int e = 0; e < 2; e++)
            if (r.ends[e].kind == ANCHOR_ROPE) groups[find(ri * 2 + e)].push_back(ri * 2 + e);
    }

    for (auto& g : groups)
    {
        if (g.size() < 2) continue;

        int cnt = 0;
        Vector2 K = { 0.0f, 0.0f };
        for (auto& node : g)
        {
            int ri = node / 2, e = node % 2;
            Rope& r = ropes[ri];
            int n = (int)r.pos.size();
            if (n < 2) continue;
            K = VAdd(K, r.pos[e == 0 ? 0 : n - 1]);
            cnt++;
        }
        if (cnt < 2) continue;
        K = VMul(K, 1.0f / (float)cnt);

        // 结点是无质量的点：它会被重物一直往下拽，直到被“绳不可伸长”卡住，
        // 所以平衡位置就是“所有绳长都容得下的最低点”。这里用“往下走一步 + 投影回
        // 各绳的圆盘内”反复做，得到的就是那个最低点（两根绳时正是两圆的交点）。
        // 另一头只是自由悬着的绳不参与约束：它的末端本来就跟着结点跑。
        int iters = (passes >= 4) ? 60 : 40;
        int constrained = 0;
        for (auto& node : g)
        {
            int ri = node / 2, e = node % 2;
            Rope& r = ropes[ri];
            if (r.ends[e == 0 ? 1 : 0].kind != ANCHOR_NONE) constrained++;
        }
        if (constrained == 0) iters = 0;   // 这几根绳全都没挂住东西：结点没有约束，别往下掉
        for (int it = 0; it < iters; it++)
        {
            K.y -= 0.02f;
            for (int pp = 0; pp < 4; pp++)
            {
                for (auto& node : g)
                {
                    int ri = node / 2, e = node % 2;
                    Rope& r = ropes[ri];
                    int n = (int)r.pos.size();
                    if (n < 2) continue;
                    int otherEnd = (e == 0) ? 1 : 0;
                    if (r.ends[otherEnd].kind == ANCHOR_NONE) continue;   // 自由端不约束结点
                    Vector2 Q = r.pos[e == 0 ? n - 1 : 0];
                    Vector2 d = VSub(K, Q);
                    float dl = VLen(d);
                    float lim = r.length * 1.0005f;
                    if (dl <= lim || dl < 1e-6f) continue;
                    K = VAdd(Q, VMul(d, lim / dl));
                }
            }
        }

        for (auto& node : g)
        {
            int ri = node / 2, e = node % 2;
            Rope& r = ropes[ri];
            int n = (int)r.pos.size();
            if (n < 2) continue;
            int idx = (e == 0) ? 0 : n - 1;
            Vector2 delta = VSub(K, r.pos[idx]);
            r.pos[idx] = K;
            r.prev[idx] = VAdd(r.prev[idx], delta);
        }
    }
}

void GameApp::UpdateRopes(float dt)
{
    for (auto& r : ropes) { r.touching = false; r.lastFrame = r.pos; }
    for (int ri = 0; ri < (int)ropes.size(); ri++) StepRope(ri, dt);

    // 绳结是质量为 0 的一个点：要让它去适应绳长，而不是让绳去适应结点。
    // 只做一次“结点取平均”会把绳末端从邻近节点上硬拽出去，绳就被人为拉长，
    // 于是结节处的折角变平、解出来的张力离谱（截图里 168 N / 62.7 N 就是这么来的）。
    // 这里反复“结点归位 + 绳长夹回”，直到两者同时成立。
    for (int it = 0; it < 3; it++)
    {
        SolveKnots(1);
        ClampAllRopes();
    }

    ApplyIdealHanging(dt);
    UpdateHooks(dt);

    // 收尾：无论上面哪一步算了什么，绳节点的移动速度封顶 3 m/s（一帧约 5 cm）。
    // 挂上钩码时绳子是被“拽”下去的，一帧一帧地下去，不会瞬移。
    const float MAX_STEP = 3.0f * dt;
    for (int ri = 0; ri < (int)ropes.size(); ri++)
    {
        Rope& r = ropes[ri];
        int n = (int)r.pos.size();
        if ((int)r.lastFrame.size() != n) continue;
        for (int i = 0; i < n; i++)
        {
            if (ropeDragRopeIdx == ri && i == ropeDragNodeIdx) continue;   // 鼠标拖着的那一节点不受限
            Vector2 d = VSub(r.pos[i], r.lastFrame[i]);
            float dl = VLen(d);
            if (dl <= MAX_STEP || dl < 1e-6f) continue;
            r.pos[i] = VAdd(r.lastFrame[i], VMul(d, MAX_STEP / dl));
            r.prev[i] = r.pos[i];
        }
    }
}

// 把每一段夹回原长；锚在测力计/绳结上的端点不动（它们的位置由别人决定），
// 让相邻的自由节点去吸收这一小段误差，绳长因此永远守恒。
void GameApp::ClampRopeLengths(Rope& r)
{
    int n = (int)r.pos.size();
    if (n < 2) return;
    float maxSeg = r.segLen * 1.0005f;

    auto movable = [&](int idx) -> bool {
        if (idx == 0 && r.ends[0].kind != ANCHOR_NONE) return false;
        if (idx == n - 1 && r.ends[1].kind != ANCHOR_NONE) return false;
        return true;
        };

    auto moveTo = [&](int idx, Vector2 target) {
        Vector2 delta = VSub(target, r.pos[idx]);
        r.pos[idx] = target;
        r.prev[idx] = VAdd(r.prev[idx], delta);
        };

    for (int pass = 0; pass < 2; pass++)
    {
        for (int i = 0; i + 1 < n; i++)
        {
            Vector2 d = VSub(r.pos[i + 1], r.pos[i]);
            float len = VLen(d);
            if (len <= maxSeg || len < 1e-6f) continue;
            if (movable(i + 1)) moveTo(i + 1, VAdd(r.pos[i], VMul(d, maxSeg / len)));
            else if (movable(i)) moveTo(i, VSub(r.pos[i + 1], VMul(d, maxSeg / len)));
        }
        for (int i = n - 2; i >= 0; i--)
        {
            Vector2 d = VSub(r.pos[i + 1], r.pos[i]);
            float len = VLen(d);
            if (len <= maxSeg || len < 1e-6f) continue;
            if (movable(i)) moveTo(i, VSub(r.pos[i + 1], VMul(d, maxSeg / len)));
            else if (movable(i + 1)) moveTo(i + 1, VAdd(r.pos[i], VMul(d, maxSeg / len)));
        }
    }
}

void GameApp::ClampAllRopes()
{
    for (auto& r : ropes) ClampRopeLengths(r);
}

bool GameApp::RopeIsSlack(const Rope& r)
{
    int n = (int)r.pos.size();
    if (n < 2) return true;
    for (auto& h : hookWeights) if (h.ropeId == r.id) return false;
    float chord = VLen(VSub(r.pos[n - 1], r.pos[0]));
    return chord < r.length * 0.98f;
}

void GameApp::Update(float dt, float playAreaRight)
{
    Vector2 mouse = GetMousePosition();
    float scrH = (float)GetScreenHeight();

    selBaseY = showEnv ? (envBaseY + 170.0f) : (envBaseY + 20.0f);
    int itemRows = (int)((itemList.size() + 1) / 2);
    if (mouse.x > playAreaRight) {
        float w = GetMouseWheelMove();
        if (w != 0.0f) {
            float maxScroll = fmaxf(0.0f, (float)itemRows * 45.0f - 260.0f);
            itemListScroll = fmaxf(0.0f, fminf(maxScroll, itemListScroll - w * 45.0f));
        }
    }

    btnEnvToggle = Rectangle{ playAreaRight + 130.0f, envBaseY + 2.0f, 130.0f, 26.0f };
    envAngle.rect = Rectangle{ playAreaRight + 100.0f, envBaseY + 34.0f,  58.0f, 22.0f };
    envGravity.rect = Rectangle{ playAreaRight + 218.0f, envBaseY + 34.0f,  58.0f, 22.0f };
    envMuBB.rect = Rectangle{ playAreaRight + 100.0f, envBaseY + 62.0f,  58.0f, 22.0f };
    envMuBG.rect = Rectangle{ playAreaRight + 218.0f, envBaseY + 62.0f,  58.0f, 22.0f };
    envMuBT.rect = Rectangle{ playAreaRight + 100.0f, envBaseY + 90.0f,  58.0f, 22.0f };
    envMuBBd.rect = Rectangle{ playAreaRight + 218.0f, envBaseY + 90.0f,  58.0f, 22.0f };
    envRest.rect = Rectangle{ playAreaRight + 100.0f, envBaseY + 118.0f, 58.0f, 22.0f };

    selMass.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 22.0f, 100.0f, 25.0f };
    for (int i = 0; i < 3; i++) {
        selForce[i].rect = Rectangle{ playAreaRight + 50.0f,  selBaseY + 48.0f + i * 26.0f, 60.0f, 25.0f };
        selAngle[i].rect = Rectangle{ playAreaRight + 190.0f, selBaseY + 48.0f + i * 26.0f, 60.0f, 25.0f };
    }
    selK.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 22.0f, 100.0f, 25.0f };
    selL0.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 48.0f, 100.0f, 25.0f };
    selDamp.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 74.0f, 100.0f, 25.0f };
    selTableHeight.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 22.0f, 100.0f, 25.0f };
    selBoardAngle.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 22.0f, 100.0f, 25.0f };
    selBoardLen.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 48.0f, 100.0f, 25.0f };
    selBoardMu.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 74.0f, 100.0f, 25.0f };
    selRopeLen.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 22.0f, 100.0f, 25.0f };
    selRopeStick.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 48.0f, 100.0f, 25.0f };
    selHookMass.rect = Rectangle{ playAreaRight + 100.0f, selBaseY + 22.0f, 100.0f, 25.0f };

    Rectangle btnApply = Rectangle{ playAreaRight + 10.0f,  scrH - 42.0f, 125.0f, 32.0f };
    Rectangle btnDelete = Rectangle{ playAreaRight + 145.0f, scrH - 42.0f, 125.0f, 32.0f };

    Vector2 origin = Vector2{ 0.0f, scrH - GROUND_THICK };
    Vector2 mouseWorld = Vector2{ (mouse.x - origin.x) / PPM, -(mouse.y - origin.y) / PPM };

    for (int i = (int)flashes.size() - 1; i >= 0; i--) {
        flashes[i].timer -= dt;
        if (flashes[i].timer <= 0.0f) flashes.erase(flashes.begin() + i);
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouse, btnEnvToggle))
        showEnv = !showEnv;

    if (selectedEntityId != lastSelectedId)
    {
        lastSelectedId = selectedEntityId;
        if (selectedEntityId > 0) {
            for (auto& ent : entities) if (ent.id == selectedEntityId) {
                editMass = ent.mass;
                for (int i = 0; i < 3; i++) {
                    editForce[i] = ent.pushForce[i];
                    editAngle[i] = ent.pushAngleDeg[i];
                }
                editTableHeight = ent.height;
                editBoardAngle = ent.angle;
                editBoardLen = ent.width;
                editBoardMu = ent.mu;
                break;
            }
        }
        else if (selectedSpringIdx != -1 && selectedSpringIdx < springs.size()) {
            editK = springs[selectedSpringIdx].k;
            editL0 = springs[selectedSpringIdx].restLength;
            editDamp = springs[selectedSpringIdx].damping;
        }
    }

    if (selectedRopeId != lastRopeId)
    {
        lastRopeId = selectedRopeId;
        Rope* r = FindRopeById(selectedRopeId);
        if (r) { editRopeLen = r->length; editRopeStick = r->stickRadius; }
    }

    if (selectedHookId != lastHookId)
    {
        lastHookId = selectedHookId;
        HookWeight* h = FindHookById(selectedHookId);
        if (h) editHookMass = h->mass;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && mouse.x > playAreaRight)
    {
        for (int i = 0; i < itemList.size(); i++) {
            int col = i % 2, row = i / 2;
            Rectangle cellRect = Rectangle{ playAreaRight + 6.0f + col * 136.0f, 40.0f + row * 45.0f - itemListScroll, 132.0f, 40.0f };
            if (CheckCollisionPointRec(mouse, cellRect) && mouse.y < 300.0f) {
                selectedItemIndex = i;
                isDraggingItem = true;
                dragStartPos = mouse;
                break;
            }
        }
    }

    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
    {
        if (isDraggingItem && mouse.x < playAreaRight)
        {
            if (mouse.y > origin.y) mouseWorld.y = 0.4f;
            ItemType type = itemList[selectedItemIndex].type;
            if (type == ITEM_BOX) {
                Entity e = { nextId++, TYPE_BOX, mouseWorld, Vector2{ 0,0 }, 1.0f, 0.8f, 0.8f, 0, 0, false, ORANGE, false };
                for (int i = 0; i < 3; i++) { e.pushForce[i] = 0.0f; e.pushAngleDeg[i] = 0.0f; }
                entities.push_back(e);
                ClearSelection();
                selectedEntityId = e.id;
            }
            else if (type == ITEM_BALL) {
                Entity e = { nextId++, TYPE_BALL, mouseWorld, Vector2{ 0,0 }, 1.0f, 0, 0, 0.4f, 0, false, Color{ 230, 60, 60, 255 }, false };
                for (int i = 0; i < 3; i++) { e.pushForce[i] = 0.0f; e.pushAngleDeg[i] = 0.0f; }
                entities.push_back(e);
                ClearSelection();
                selectedEntityId = e.id;
            }
            else if (type == ITEM_BOARD) {
                Entity e = { nextId++, TYPE_BOARD, mouseWorld, Vector2{ 0,0 }, 99999.0f, 2.5f, 0.15f, 0, 90.0f, true, Color{ 200, 180, 140, 255 }, false };
                for (int i = 0; i < 3; i++) { e.pushForce[i] = 0.0f; e.pushAngleDeg[i] = 0.0f; }
                entities.push_back(e);
                ClearSelection();
                selectedEntityId = e.id;
            }
            else if (type == ITEM_TABLE) {
                float tableH = 3.0f;
                Vector2 tablePos = Vector2{ mouseWorld.x, tableH / 2.0f };
                Entity e = { nextId++, TYPE_TABLE, tablePos, Vector2{ 0,0 }, 99999.0f, 3.0f, tableH, 0, 0, true, BROWN, false };
                for (int i = 0; i < 3; i++) { e.pushForce[i] = 0.0f; e.pushAngleDeg[i] = 0.0f; }
                entities.push_back(e);
                ClearSelection();
                selectedEntityId = e.id;
            }
            else if (type == ITEM_SPRING) {
                Vector2 topW = Vector2{ mouseWorld.x, mouseWorld.y + 0.5f };
                Vector2 bottomW = Vector2{ mouseWorld.x, mouseWorld.y - 0.5f };
                Entity a = { nextId++, TYPE_ANCHOR, topW, Vector2{ 0,0 }, 99999.0f, 0, 0, 0.15f, 0, true, RED, false };
                Entity b = { nextId++, TYPE_SPRING_HOOK, bottomW, Vector2{ 0,0 }, 0.2f, 0, 0, 0.15f, 0, false, GREEN, false };
                for (int i = 0;i < 3;i++) { a.pushForce[i] = 0; a.pushAngleDeg[i] = 0; b.pushForce[i] = 0; b.pushAngleDeg[i] = 0; }
                entities.push_back(a);
                entities.push_back(b);
                springs.push_back({ a.id, b.id, 20.0f, 1.0f, 1.0f });
                Entity* target = nullptr;
                float minD = 2.0f;
                for (auto& e : entities) {
                    if (e.id == a.id || e.id == b.id) continue;
                    if (e.type != TYPE_BOX && e.type != TYPE_BALL && e.type != TYPE_SPRING_HOOK) continue;
                    float d = sqrtf((e.pos.x - bottomW.x) * (e.pos.x - bottomW.x) + (e.pos.y - bottomW.y) * (e.pos.y - bottomW.y));
                    if (d < minD) { minD = d; target = &e; }
                }
                if (target) {
                    if (target->type == TYPE_BOX || target->type == TYPE_BALL) {
                        entities[entities.size() - 2].pos = Vector2{ target->pos.x, target->pos.y + 1.2f };
                    }
                    springs.back().idB = target->id;
                    entities.pop_back();
                    flashes.push_back({ target->pos, 0.3f });
                }
                selectedSpringIdx = (int)springs.size() - 1;
                selectedEntityId = -1;
            }
            else if (type == ITEM_ROPE) {
                Vector2 spawn = mouseWorld;
                if (spawn.y < 1.4f) spawn.y = 1.4f;
                Rope r;
                r.id = nextId++;
                float L = fmaxf(0.6f, fminf(14.0f, editRopeLen));
                r.length = L;
                r.stickRadius = fmaxf(0.08f, fminf(1.5f, editRopeStick));
                int segs = (int)roundf(L / 0.10f);
                if (segs < 10) segs = 10;
                if (segs > 160) segs = 160;
                r.segLen = L / (float)segs;
                float sag = L * 0.05f;
                for (int i = 0; i <= segs; i++) {
                    float u = (float)i / (float)segs;
                    float q = 2.0f * u - 1.0f;
                    Vector2 p = Vector2{ spawn.x - L * 0.5f + L * u, spawn.y - sag * (1.0f - q * q) };
                    r.pos.push_back(p);
                    r.prev.push_back(p);
                }
                ropes.push_back(r);
                int ri = (int)ropes.size() - 1;
                TryHookRopeEnd(ri, 0);
                TryHookRopeEnd(ri, 1);
                ClearSelection();
                selectedRopeId = ropes[ri].id;
            }
            else if (type == ITEM_HOOK) {
                Vector2 spawn = mouseWorld;
                if (spawn.y < 1.2f) spawn.y = 1.2f;
                HookWeight h;
                h.id = nextId++;
                h.mass = fmaxf(0.05f, fminf(50.0f, editHookMass));
                h.pos = spawn;
                h.vel = Vector2{ 0.0f, 0.0f };
                hookWeights.push_back(h);
                ClearSelection();
                selectedHookId = hookWeights.back().id;
            }
            else if (type == ITEM_METER) {
                Vector2 spawn = mouseWorld;
                if (spawn.y < 1.4f) spawn.y = 1.4f;
                Entity e = { nextId++, TYPE_FORCE_METER, spawn, Vector2{ 0,0 }, 0.0f,
                             0.34f, 0.9f, 0, 0, true, Color{ 90, 200, 250, 255 }, false };
                for (int i = 0; i < 3; i++) { e.pushForce[i] = 0.0f; e.pushAngleDeg[i] = 0.0f; }
                e.meterReading = 0.0f;
                entities.push_back(e);
                ClearSelection();
                selectedEntityId = e.id;
            }
        }
        isDraggingItem = false;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && mouse.x < playAreaRight)
    {
        bool hit = false;

        for (int i = (int)hookWeights.size() - 1; i >= 0 && !hit; i--)
        {
            HookWeight& h = hookWeights[i];
            Vector2 top = Vector2{ origin.x + h.pos.x * PPM, origin.y - h.pos.y * PPM };
            float drop = (h.stemLen + h.bodyH) * PPM;
            Rectangle bodyRect = Rectangle{ top.x - h.radius * PPM - 4.0f, top.y, h.radius * PPM * 2.0f + 8.0f, drop + 4.0f };
            if (CheckCollisionPointCircle(mouse, top, 12.0f) || CheckCollisionPointRec(mouse, bodyRect))
            {
                ClearSelection();
                selectedHookId = h.id;
                h.dragging = true;
                hookDragOffset = Vector2{ h.pos.x - mouseWorld.x, h.pos.y - mouseWorld.y };
                if (h.ropeId != -1) { h.ropeId = -1; h.vu = 0.0f; }
                hit = true;
            }
        }

        for (int ri = 0; ri < (int)ropes.size() && !hit; ri++)
        {
            Rope& r = ropes[ri];
            int n = (int)r.pos.size();
            for (int i = 0; i < n && !hit; i++)
            {
                Vector2 sp = Vector2{ origin.x + r.pos[i].x * PPM, origin.y - r.pos[i].y * PPM };
                float grab = (i == 0 || i == n - 1) ? 16.0f : 11.0f;
                if (CheckCollisionPointCircle(mouse, sp, grab))
                {
                    ClearSelection();
                    selectedRopeId = r.id;
                    ropeDragRopeIdx = ri;
                    ropeDragNodeIdx = i;
                    ropeDragWorld = r.pos[i];
                    if (i == 0) { BreakKnotEnd(ri, 0); }
                    if (i == n - 1) { BreakKnotEnd(ri, 1); }
                    hit = true;
                }
            }
        }

        for (int ri = (int)ropes.size() - 1; ri >= 0 && !hit; ri--)
        {
            Rope& r = ropes[ri];
            int n = (int)r.pos.size();
            for (int i = 0; i + 1 < n && !hit; i++)
            {
                Vector2 p1 = Vector2{ origin.x + r.pos[i].x * PPM, origin.y - r.pos[i].y * PPM };
                Vector2 p2 = Vector2{ origin.x + r.pos[i + 1].x * PPM, origin.y - r.pos[i + 1].y * PPM };
                if (DistanceToSegment(mouse, p1, p2) < 9.0f)
                {
                    ClearSelection();
                    selectedRopeId = r.id;
                    hit = true;
                }
            }
        }

        for (int i = (int)entities.size() - 1; i >= 0 && !hit; i--)
        {
            Entity& e = entities[i];
            Vector2 eScreen = Vector2{ origin.x + e.pos.x * PPM, origin.y - e.pos.y * PPM };
            bool isHit = false;
            if (e.type == TYPE_BOX || e.type == TYPE_TABLE) {
                isHit = CheckCollisionPointRec(mouse, Rectangle{ eScreen.x - e.width * PPM / 2, eScreen.y - e.height * PPM / 2, e.width * PPM, e.height * PPM });
            }
            else if (e.type == TYPE_BOARD) {
                float ca = cosf(e.angle * DEG2RAD), sa = sinf(e.angle * DEG2RAD);
                Vector2 rel = Vector2{ mouseWorld.x - e.pos.x, mouseWorld.y - e.pos.y };
                Vector2 l = Vector2{ rel.x * ca + rel.y * sa, -rel.x * sa + rel.y * ca };
                isHit = (fabsf(l.x) < e.width / 2 + 0.1f && fabsf(l.y) < 0.25f);
            }
            else if (e.type == TYPE_FORCE_METER) {
                float mw = fmaxf(e.width * PPM, 74.0f);
                isHit = CheckCollisionPointRec(mouse, Rectangle{ eScreen.x - mw / 2 - 6.0f,
                    eScreen.y - e.height * PPM - 22.0f, mw + 12.0f, e.height * PPM + 34.0f });
            }
            else {
                isHit = CheckCollisionPointCircle(mouse, eScreen, e.radius * PPM + 15);
            }
            if (isHit) {
                ClearSelection(); selectedEntityId = e.id;
                if (e.type == TYPE_FORCE_METER)
                    meterGrabOffset = VSub(e.pos, mouseWorld);
                e.isDragging = true; hit = true; break;
            }
        }
        if (!hit) {
            for (int i = 0; i < springs.size(); i++) {
                Entity* a = nullptr; Entity* b = nullptr;
                for (auto& e : entities) {
                    if (e.id == springs[i].idA) a = &e;
                    if (e.id == springs[i].idB) b = &e;
                }
                if (a && b) {
                    Vector2 p1 = Vector2{ origin.x + a->pos.x * PPM, origin.y - a->pos.y * PPM };
                    Vector2 p2 = Vector2{ origin.x + b->pos.x * PPM, origin.y - b->pos.y * PPM };
                    if (DistanceToSegment(mouse, p1, p2) < 10.0f) {
                        ClearSelection();
                        selectedSpringIdx = i;
                        hit = true;
                        break;
                    }
                }
            }
        }
        if (!hit) {
            float tanA = tanf(world.groundAngleDeg * DEG2RAD);
            float groundYAtMouse = mouseWorld.x * tanA;
            if (mouseWorld.y < groundYAtMouse) {
                ClearSelection();
                selectedEntityId = SELECT_GROUND;
            }
        }
    }

    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        for (auto& e : entities) {
            if (e.isDragging) {
                if (e.type == TYPE_FORCE_METER)
                {
                    Vector2 newPos = VAdd(mouseWorld, meterGrabOffset);

                    bool blocked = false;
                    for (auto& b : entities) {
                        if (b.type == TYPE_BOARD) {
                            Vector2 loc = BoardWorldToLocal(b, newPos);
                            if (fabsf(loc.x) < b.width / 2 + 0.1f && fabsf(loc.y) < b.height / 2 + 0.1f) {
                                blocked = true; break;
                            }
                        }
                    }

                    if (!blocked) {
                        e.pos = newPos;
                        ClampMeterToRopes(e.id);
                    }
                }
                else
                    e.pos = mouseWorld;
                if (e.type == TYPE_TABLE) e.pos.y = e.height / 2.0f;
                e.vel = Vector2{ 0,0 };
            }
        }

        if (ropeDragRopeIdx >= 0 && ropeDragRopeIdx < (int)ropes.size() &&
            ropeDragNodeIdx >= 0 && ropeDragNodeIdx < (int)ropes[ropeDragRopeIdx].pos.size())
        {
            Rope& r = ropes[ropeDragRopeIdx];
            Vector2 from = r.pos[ropeDragNodeIdx];
            Vector2 target = mouseWorld;

            for (auto& b : entities) {
                if (b.type != TYPE_BOARD) continue;
                Vector2 hit;
                if (!SegmentEntersBoard(from, target, b, &hit)) continue;
                Vector2 dir = VSub(target, from);
                float dl = VLen(dir);
                if (dl > 1e-5f) target = VSub(hit, VMul(dir, 0.01f / dl));
                else target = hit;
                break;
            }

            // 拖动任意一个绳节点时，都不能把它拉到超出绳长能到达的位置：
            // 该点离两端固定点的距离，分别不能超过它所分到的那一段绳长。
            int nn = (int)r.pos.size();
            if (nn >= 2)
            {
                float frac = (float)ropeDragNodeIdx / (float)(nn - 1);
                bool v0 = false, v1 = false;
                Vector2 a0 = RopeAnchorPos(r.ends[0], &v0);
                Vector2 a1 = RopeAnchorPos(r.ends[1], &v1);
                if (v0)
                {
                    Vector2 d = VSub(target, a0);
                    float dist = VLen(d);
                    float maxLen = r.length * frac * 1.002f;
                    if (dist > maxLen && dist > 1e-6f)
                        target = VAdd(a0, VMul(d, maxLen / dist));
                }
                if (v1)
                {
                    Vector2 d = VSub(target, a1);
                    float dist = VLen(d);
                    float maxLen = r.length * (1.0f - frac) * 1.002f;
                    if (dist > maxLen && dist > 1e-6f)
                        target = VAdd(a1, VMul(d, maxLen / dist));
                }
            }

            ropeDragWorld = target;
            r.pos[ropeDragNodeIdx] = target;
            r.prev[ropeDragNodeIdx] = target;

            if (ropeDragNodeIdx == 0 && r.ends[0].kind == ANCHOR_NONE) {
                if (TryHookRopeEnd(ropeDragRopeIdx, 0, false)) { ropeDragRopeIdx = -1; ropeDragNodeIdx = -1; }
            }
            else if (ropeDragNodeIdx == (int)r.pos.size() - 1 && r.ends[1].kind == ANCHOR_NONE) {
                if (TryHookRopeEnd(ropeDragRopeIdx, 1, false)) { ropeDragRopeIdx = -1; ropeDragNodeIdx = -1; }
            }
        }

        for (auto& h : hookWeights) {
            if (!h.dragging) continue;
            h.pos = Vector2{ mouseWorld.x + hookDragOffset.x, mouseWorld.y + hookDragOffset.y };
            h.vel = Vector2{ 0,0 };
        }
    }

    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
    {
        if (ropeDragRopeIdx >= 0 && ropeDragRopeIdx < (int)ropes.size())
        {
            Rope& r = ropes[ropeDragRopeIdx];
            int n = (int)r.pos.size();
            // 松手这一刻才允许打死结：把绳头拖到另一根绳的头上、松手，就算系上了
            if (ropeDragNodeIdx == 0) { r.knotWindow[0] = 0.30f; TryHookRopeEnd(ropeDragRopeIdx, 0); }
            else if (ropeDragNodeIdx == n - 1) { r.knotWindow[1] = 0.30f; TryHookRopeEnd(ropeDragRopeIdx, 1); }
        }
        ropeDragRopeIdx = -1;
        ropeDragNodeIdx = -1;

        for (auto& h : hookWeights) {
            if (!h.dragging) continue;
            h.dragging = false;
            h.vel = Vector2{ 0, 0 };
        }

        std::vector<int> toRemove;
        for (auto& e : entities)
        {
            if (e.isDragging && (e.type == TYPE_ANCHOR || e.type == TYPE_SPRING_HOOK))
            {
                Entity* target = nullptr;
                float minD = 2.0f;
                for (auto& other : entities) {
                    if (other.id == e.id) continue;
                    if (other.type != TYPE_BOX && other.type != TYPE_BALL && other.type != TYPE_SPRING_HOOK) continue;
                    float d = sqrtf((other.pos.x - e.pos.x) * (other.pos.x - e.pos.x) + (other.pos.y - e.pos.y) * (other.pos.y - e.pos.y));
                    if (d < minD) { minD = d; target = &other; }
                }
                if (target) {
                    for (auto& sp : springs) {
                        if (sp.idA == e.id) sp.idA = target->id;
                        if (sp.idB == e.id) sp.idB = target->id;
                    }
                    flashes.push_back({ target->pos, 0.3f });
                    toRemove.push_back(e.id);
                }
            }
        }
        for (int id : toRemove) {
            for (int i = 0; i < entities.size(); i++) {
                if (entities[i].id == id) { entities.erase(entities.begin() + i); break; }
            }
        }
        for (auto& e : entities) e.isDragging = false;
    }

    std::vector<int> hooksToRemove;
    for (size_t i = 0; i < entities.size(); i++)
    {
        if (entities[i].type != TYPE_SPRING_HOOK || entities[i].isDragging) continue;
        for (size_t j = i + 1; j < entities.size(); j++)
        {
            if (entities[j].type != TYPE_SPRING_HOOK || entities[j].isDragging) continue;
            bool isRemoved = false;
            for (int id : hooksToRemove) if (entities[j].id == id) isRemoved = true;
            if (isRemoved) continue;
            float dx = entities[i].pos.x - entities[j].pos.x;
            float dy = entities[i].pos.y - entities[j].pos.y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist < 1.5f) {
                int keepId = entities[i].id;
                int delId = entities[j].id;
                for (auto& sp : springs) {
                    if (sp.idA == delId) sp.idA = keepId;
                    if (sp.idB == delId) sp.idB = keepId;
                }
                hooksToRemove.push_back(delId);
                flashes.push_back({ entities[i].pos, 0.3f });
            }
        }
    }
    for (int id : hooksToRemove) {
        for (int k = 0; k < entities.size(); k++) {
            if (entities[k].id == id) { entities.erase(entities.begin() + k); break; }
        }
    }

    if (showEnv) {
        UpdateInputBox(envAngle, mouse);
        UpdateInputBox(envGravity, mouse);
        UpdateInputBox(envMuBB, mouse);
        UpdateInputBox(envMuBG, mouse);
        UpdateInputBox(envMuBT, mouse);
        UpdateInputBox(envMuBBd, mouse);
        UpdateInputBox(envRest, mouse);
    }

    if (selectedEntityId > 0)
    {
        Entity* selE = nullptr;
        for (auto& e : entities) if (e.id == selectedEntityId) selE = &e;
        if (selE) {
            if (selE->type == TYPE_BOX || selE->type == TYPE_BALL) {
                UpdateInputBox(selMass, mouse);
                for (int i = 0; i < 3; i++) {
                    UpdateInputBox(selForce[i], mouse);
                    UpdateInputBox(selAngle[i], mouse);
                }
            }
            else if (selE->type == TYPE_TABLE) {
                UpdateInputBox(selTableHeight, mouse);
            }
            else if (selE->type == TYPE_BOARD) {
                UpdateInputBox(selBoardAngle, mouse);
                UpdateInputBox(selBoardLen, mouse);
                UpdateInputBox(selBoardMu, mouse);
            }
        }
    }
    else if (selectedRopeId > 0) {
        UpdateInputBox(selRopeLen, mouse);
        UpdateInputBox(selRopeStick, mouse);
    }
    else if (selectedHookId > 0) {
        UpdateInputBox(selHookMass, mouse);
    }
    else if (selectedSpringIdx != -1 && selectedSpringIdx < springs.size()) {
        UpdateInputBox(selK, mouse);
        UpdateInputBox(selL0, mouse);
        UpdateInputBox(selDamp, mouse);
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouse, btnApply))
    {
        if (selectedRopeId > 0) {
            Rope* r = FindRopeById(selectedRopeId);
            if (r && r->pos.size() >= 2) {
                float L = fmaxf(0.5f, fminf(20.0f, editRopeLen));
                r->length = L;
                int segs = (int)roundf(L / 0.10f);
                if (segs < 10) segs = 10;
                if (segs > 160) segs = 160;
                if (segs != (int)r->pos.size() - 1) ResampleRope(*r, segs);
                r->segLen = L / (float)segs;
                r->stickRadius = fmaxf(0.08f, fminf(1.5f, editRopeStick));
            }
        }
        else if (selectedHookId > 0) {
            HookWeight* h = FindHookById(selectedHookId);
            if (h) {
                h->mass = fmaxf(0.05f, fminf(50.0f, editHookMass));
            }
        }
        else if (selectedEntityId > 0) {
            Entity* selE = nullptr;
            for (auto& e : entities) if (e.id == selectedEntityId) selE = &e;
            if (selE) {
                if (selE->type == TYPE_BOX || selE->type == TYPE_BALL) {
                    selE->mass = editMass;
                    for (int i = 0; i < 3; i++) {
                        selE->pushForce[i] = editForce[i];
                        selE->pushAngleDeg[i] = editAngle[i];
                    }
                }
                else if (selE->type == TYPE_TABLE) {
                    selE->height = editTableHeight;
                    selE->pos.y = selE->height / 2.0f;
                }
                else if (selE->type == TYPE_BOARD) {
                    selE->angle = editBoardAngle;
                    selE->width = editBoardLen;
                    selE->mu = editBoardMu;
                }
            }
        }
        else if (selectedSpringIdx != -1 && selectedSpringIdx < springs.size()) {
            springs[selectedSpringIdx].k = editK;
            springs[selectedSpringIdx].restLength = editL0;
            springs[selectedSpringIdx].damping = editDamp;
        }
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouse, btnDelete))
    {
        if (selectedRopeId > 0) {
            for (int i = (int)ropes.size() - 1; i >= 0; i--) {
                if (ropes[i].id != selectedRopeId) continue;
                int goneId = ropes[i].id;
                for (auto& h : hookWeights) {
                    if (h.ropeId == goneId) { h.ropeId = -1; h.vu = 0.0f; h.vel = Vector2{ 0, 0 }; }
                }
                for (auto& other : ropes) {
                    for (int e = 0; e < 2; e++) {
                        if (other.ends[e].kind == ANCHOR_ROPE && other.ends[e].targetId == goneId) {
                            other.ends[e].kind = ANCHOR_NONE;
                            other.ends[e].targetId = -1;
                        }
                    }
                }
                ropes.erase(ropes.begin() + i);
                break;
            }
            ropeDragRopeIdx = -1;
            ropeDragNodeIdx = -1;
            selectedRopeId = -1;
        }
        else if (selectedHookId > 0) {
            for (int i = (int)hookWeights.size() - 1; i >= 0; i--) {
                if (hookWeights[i].id == selectedHookId) { hookWeights.erase(hookWeights.begin() + i); break; }
            }
            selectedHookId = -1;
        }
        else if (selectedEntityId > 0) {
            int goneId = selectedEntityId;
            for (int i = (int)springs.size() - 1; i >= 0; i--) {
                if (springs[i].idA == goneId || springs[i].idB == goneId)
                    springs.erase(springs.begin() + i);
            }
            for (auto& r : ropes) {
                for (int e = 0; e < 2; e++) {
                    if (r.ends[e].kind == ANCHOR_METER && r.ends[e].targetId == goneId) {
                        r.ends[e].kind = ANCHOR_NONE;
                        r.ends[e].targetId = -1;
                    }
                }
            }
            for (int i = 0; i < entities.size(); i++) {
                if (entities[i].id == goneId) { entities.erase(entities.begin() + i); break; }
            }
            selectedEntityId = -1;
        }
        else if (selectedSpringIdx != -1 && selectedSpringIdx < springs.size()) {
            springs.erase(springs.begin() + selectedSpringIdx);
            selectedSpringIdx = -1;
        }
    }

    UpdatePhysics(dt, playAreaRight);
    UpdateMeterReadings();
}

void GameApp::UpdatePhysics(float dt, float playAreaRight)
{
    float scrH = (float)GetScreenHeight();
    Vector2 origin = Vector2{ 0.0f, scrH - GROUND_THICK };
    float rad = world.groundAngleDeg * DEG2RAD;
    Vector2 n = Vector2{ -sinf(rad), cosf(rad) };
    Vector2 t = Vector2{ cosf(rad), sinf(rad) };

    std::function<bool(Entity&, int)> isSupportedRec = [&](Entity& b, int depth) -> bool {
        if (depth > 50) return false;

        float nd = b.pos.x * n.x + b.pos.y * n.y - b.height / 2;
        if (nd <= 0.03f) return true;
        for (auto& tb : entities) {
            if (tb.type != TYPE_TABLE) continue;
            float tt = tb.pos.y + tb.height / 2;
            if (fabsf((b.pos.y - b.height / 2) - tt) < 0.03f &&
                b.pos.x > tb.pos.x - tb.width / 2 - 0.05f &&
                b.pos.x < tb.pos.x + tb.width / 2 + 0.05f) return true;
        }
        for (auto& pb : entities) {
            if (pb.type != TYPE_BOX || pb.id == b.id || pb.isDragging) continue;
            float pbTop = pb.pos.y + pb.height / 2;
            if (fabsf(pbTop - (b.pos.y - b.height / 2)) < 0.03f) {
                float ov = fminf(b.pos.x + b.width / 2, pb.pos.x + pb.width / 2) - fmaxf(b.pos.x - b.width / 2, pb.pos.x - pb.width / 2);
                if (ov > 0.02f && isSupportedRec(pb, depth + 1)) return true;
            }
        }
        return false;
        };

    std::function<float(Entity&, int)> loadAbove = [&](Entity& base, int depth) -> float {
        if (depth > 50) return 0.0f;

        float total = 0.0f;
        float baseTop = base.pos.y + ((base.type == TYPE_BOX) ? base.height / 2 : base.radius);
        for (auto& ob : entities) {
            if (ob.id == base.id || ob.isDragging) continue;
            if (ob.type != TYPE_BOX && ob.type != TYPE_BALL) continue;
            float obBottom = ob.pos.y - ((ob.type == TYPE_BOX) ? ob.height / 2 : ob.radius);
            if (fabsf(obBottom - baseTop) < 0.08f) {
                float halfA = (base.type == TYPE_BOX) ? base.width / 2 : base.radius;
                float halfB = (ob.type == TYPE_BOX) ? ob.width / 2 : ob.radius;
                float ov = fminf(base.pos.x + halfA, ob.pos.x + halfB) - fmaxf(base.pos.x - halfA, ob.pos.x - halfB);
                if (ov > 0.02f) total += ob.mass * world.gravity + loadAbove(ob, depth + 1);
            }
        }
        return total;
        };

    const int SUB_STEPS = 4;
    float sub_dt = dt / SUB_STEPS;

    for (int step = 0; step < SUB_STEPS; step++)
    {
        for (auto& e : entities) e.extFx = 0.0f;

        for (size_t i = 0; i < entities.size(); i++)
        {
            Entity& e = entities[i];
            if (step == 0) e.forces.clear();
            if (e.isStatic || e.isDragging) continue;
            if (e.mass <= 0.001f) continue;
            if (e.mass < 0.01f) e.mass = 0.01f;

            Vector2 totalActiveForce = Vector2{ 0, 0 };
            totalActiveForce.y -= world.gravity * e.mass;
            if (step == 0) e.forces.push_back({ e.mass * world.gravity, Vector2{ 0, 1 }, RED });

            for (int k = 0; k < 3; k++) {
                if (e.pushForce[k] != 0.0f) {
                    float pRad = e.pushAngleDeg[k] * DEG2RAD;
                    Vector2 forceVec = Vector2{ e.pushForce[k] * cosf(pRad), e.pushForce[k] * sinf(pRad) };
                    totalActiveForce.x += forceVec.x;
                    totalActiveForce.y += forceVec.y;
                    if (step == 0) e.forces.push_back({ e.pushForce[k], Vector2{ forceVec.x, -forceVec.y }, SKYBLUE });
                }
            }

            for (auto& sp : springs)
            {
                if (sp.idA != e.id && sp.idB != e.id) continue;
                Entity* other = nullptr;
                bool isA = (sp.idA == e.id);
                for (auto& o : entities) if (o.id == (isA ? sp.idB : sp.idA)) other = &o;
                if (other) {
                    Vector2 d = Vector2{ other->pos.x - e.pos.x, other->pos.y - e.pos.y };
                    float len = sqrtf(d.x * d.x + d.y * d.y);
                    if (len < 0.1f) len = 0.1f;
                    float extension = len - sp.restLength;
                    Vector2 dir = Vector2{ d.x / len, d.y / len };
                    Vector2 relVel = Vector2{ other->vel.x - e.vel.x, other->vel.y - e.vel.y };
                    float vRel = relVel.x * dir.x + relVel.y * dir.y;
                    vRel = fmaxf(-20.0f, fminf(20.0f, vRel));
                    float fSpring = sp.k * extension + sp.damping * vRel;
                    fSpring = fmaxf(-2000.0f, fminf(2000.0f, fSpring));
                    totalActiveForce.x += dir.x * fSpring;
                    totalActiveForce.y += dir.y * fSpring;
                    if (step == 0) e.forces.push_back({ fabsf(fSpring), Vector2{ dir.x, -dir.y }, PURPLE });
                }
            }

            for (auto& other : entities)
            {
                if (other.id == e.id || other.isDragging) continue;
                bool eBox = (e.type == TYPE_BOX), oBox = (other.type == TYPE_BOX);
                bool eBall = (e.type == TYPE_BALL), oBall = (other.type == TYPE_BALL);
                if (!(eBox || eBall) || !(oBox || oBall)) continue;

                if (eBox && oBox)
                {
                    if (other.id < e.id) continue;
                    float exL = e.pos.x - e.width / 2, exR = e.pos.x + e.width / 2;
                    float eyB = e.pos.y - e.height / 2, eyT = e.pos.y + e.height / 2;
                    float oxL = other.pos.x - other.width / 2, oxR = other.pos.x + other.width / 2;
                    float oyB = other.pos.y - other.height / 2, oyT = other.pos.y + other.height / 2;
                    float overlapX = fminf(exR, oxR) - fmaxf(exL, oxL);
                    float overlapY = fminf(eyT, oyT) - fmaxf(eyB, oyB);
                    if (overlapX > 0 && overlapY > -0.005f)
                    {
                        bool eOnTopPre = (e.pos.y >= other.pos.y);
                        Entity& upperPre = eOnTopPre ? e : other;
                        Entity& lowerPre = eOnTopPre ? other : e;
                        float gapY = (lowerPre.pos.y + lowerPre.height / 2) - (upperPre.pos.y - upperPre.height / 2);
                        bool restingOnTop = (fabsf(gapY) < 0.08f && overlapX > 0.02f);

                        if (restingOnTop || overlapY <= overlapX)
                        {
                            bool eOnTop = (e.pos.y >= other.pos.y);
                            Entity& upper = eOnTop ? e : other;
                            Entity& lower = eOnTop ? other : e;
                            if (isSupportedRec(lower, 0)) {
                                upper.pos.y = lower.pos.y + (lower.height + upper.height) / 2.0f;
                                float vRel = upper.vel.y - lower.vel.y;
                                if (vRel < 0) {
                                    float rest = (vRel < -1.0f) ? 0.2f : 0.0f;
                                    upper.vel.y = -rest * vRel;
                                }
                                if (fabsf(upper.vel.y) < 0.25f) upper.vel.y = 0;
                            }
                            else {
                                float half = overlapY * 0.5f;
                                e.pos.y += (eOnTop ? half : -half);
                                other.pos.y += (eOnTop ? -half : half);
                                float s = eOnTop ? 1.0f : -1.0f;
                                float vClose = (e.vel.y - other.vel.y) * s;
                                if (vClose < 0) {
                                    float rest = (vClose < -1.0f) ? 0.2f : 0.0f;
                                    float j = -(1.0f + rest) * vClose / 2.0f;
                                    e.vel.y += j * s;
                                    other.vel.y -= j * s;
                                }
                                if (fabsf(e.vel.y) < 0.25f) e.vel.y = 0;
                                if (fabsf(other.vel.y) < 0.25f) other.vel.y = 0;
                            }
                            float mu = world.muBoxBox;
                            float Nc = upper.mass * world.gravity + loadAbove(upper, 0);
                            float maxF = mu * Nc;
                            float drive = 0;
                            for (int k = 0; k < 3; k++) drive += upper.pushForce[k] * cosf(upper.pushAngleDeg[k] * DEG2RAD);
                            float vt = upper.vel.x - lower.vel.x;
                            float fric;
                            if (fabsf(vt) < 0.05f && fabsf(drive) <= maxF) fric = -drive;
                            else fric = -copysignf(maxF, (fabsf(vt) >= 0.05f) ? vt : drive);
                            upper.extFx += fric;
                            lower.extFx -= fric;
                        }
                        else {
                            bool eRight = (e.pos.x >= other.pos.x);
                            float half = overlapX * 0.5f;
                            if (eRight) { e.pos.x += half; other.pos.x -= half; }
                            else { e.pos.x -= half; other.pos.x += half; }
                            float s = eRight ? 1.0f : -1.0f;
                            float vClose = (e.vel.x - other.vel.x) * s;
                            if (vClose < 0) {
                                float rest = (vClose < -1.0f) ? 0.2f : 0.0f;
                                float j = -(1.0f + rest) * vClose / 2.0f;
                                e.vel.x += j * s;
                                other.vel.x -= j * s;
                            }
                        }
                    }
                }
                else
                {
                    if (other.id < e.id) continue;
                    float rE = eBox ? e.width / 2.0f : e.radius;
                    float rO = oBox ? other.width / 2.0f : other.radius;
                    Vector2 diff = Vector2{ other.pos.x - e.pos.x, other.pos.y - e.pos.y };
                    float d = sqrtf(diff.x * diff.x + diff.y * diff.y);
                    float minDist = rE + rO;
                    if (d < minDist && d > 0.001f) {
                        float overlap = minDist - d;
                        Vector2 normal = Vector2{ diff.x / d, diff.y / d };
                        e.pos.x -= normal.x * overlap * 0.5f;
                        e.pos.y -= normal.y * overlap * 0.5f;
                        other.pos.x += normal.x * overlap * 0.5f;
                        other.pos.y += normal.y * overlap * 0.5f;
                        float relVel = (other.vel.x - e.vel.x) * normal.x + (other.vel.y - e.vel.y) * normal.y;
                        if (relVel < 0) {
                            float j = -(1.0f + world.restitution) * relVel / 2.0f;
                            e.vel.x -= j * normal.x;
                            e.vel.y -= j * normal.y;
                            other.vel.x += j * normal.x;
                            other.vel.y += j * normal.y;
                        }
                    }
                }
            }

            totalActiveForce.x += e.extFx;

            float stackLoad = (e.type == TYPE_BOX || e.type == TYPE_BALL) ? loadAbove(e, 0) : 0.0f;
            bool onTable = false;
            bool onBoard = false;
            Vector2 boardN = Vector2{ 0, 1 };
            bool boardIntegrated = false;

            if (e.attachedBoardId != -1)
            {
                Entity* ab = nullptr;
                for (auto& b2 : entities) if (b2.id == e.attachedBoardId) { ab = &b2; break; }
                if (ab) {
                    float ba = ab->angle * DEG2RAD;
                    float ca = cosf(ba), sa = sinf(ba);
                    float hw = ab->width / 2.0f, hh = ab->height / 2.0f;
                    float r = (e.type == TYPE_BOX) ? e.width / 2.0f : e.radius;
                    Vector2 rel = Vector2{ e.pos.x - ab->pos.x, e.pos.y - ab->pos.y };
                    Vector2 local = Vector2{ rel.x * ca + rel.y * sa, -rel.x * sa + rel.y * ca };
                    float cx = fmaxf(-hw, fminf(hw, local.x));
                    float cy = fmaxf(-hh, fminf(hh, local.y));
                    Vector2 d = Vector2{ local.x - cx, local.y - cy };
                    float dist = sqrtf(d.x * d.x + d.y * d.y);
                    if (dist > r + 0.25f) e.attachedBoardId = -1;
                }
                else e.attachedBoardId = -1;
            }

            for (auto& table : entities)
            {
                if (table.type != TYPE_TABLE) continue;
                float thickness = 0.2f;
                float tLeft = table.pos.x - table.width / 2;
                float tRight = table.pos.x + table.width / 2;
                float tTop = table.pos.y + table.height / 2;
                float tBottom = tTop - thickness;
                float eHalf = (e.type == TYPE_BOX) ? e.height / 2.0f : e.radius;
                float eLeft = e.pos.x - eHalf;
                float eRight = e.pos.x + eHalf;
                float eBottom = e.pos.y - eHalf;
                float eTop = e.pos.y + eHalf;
                float tol = 0.02f;
                float eps = 0.01f;
                if (eRight > tLeft - tol && eLeft < tRight + tol && eTop > tBottom && eBottom < tTop + eps)
                {
                    e.pos.y = tTop + eHalf;
                    onTable = true;
                    float N = fmaxf(0.0f, -totalActiveForce.y) + stackLoad;
                    if (N > 0.01f) {
                        if (step == 0) e.forces.push_back({ N, Vector2{ 0, -1 }, GREEN });
                        totalActiveForce.y += N;
                    }
                    if (e.type == TYPE_BALL) {
                        if (e.vel.y < -0.3f) e.vel.y = -world.restitution * e.vel.y;
                        else e.vel.y = 0;
                        e.vel.x += totalActiveForce.x / e.mass * sub_dt;
                    }
                    else {
                        if (e.vel.y < 0) {
                            if (e.vel.y < -1.0f) e.vel.y = -0.2f * e.vel.y;
                            else e.vel.y = 0;
                        }
                        e.vel.y = 0;
                        float mu = world.muBoxTable;
                        float maxFric = mu * N;
                        float Ft = totalActiveForce.x;
                        float fric = 0;
                        bool canMove = true;
                        if (fabsf(Ft) <= maxFric && fabsf(e.vel.x) < 0.05f) {
                            fric = -Ft;
                            e.vel.x = 0;
                            canMove = false;
                        }
                        else {
                            fric = -copysignf(maxFric, e.vel.x);
                            if (fabsf(e.vel.x) < 0.05f) fric = -copysignf(maxFric, Ft);
                        }
                        if (fabsf(fric) > 0.001f)
                            if (step == 0) e.forces.push_back({ fabsf(fric), Vector2{ (fric > 0 ? 1.0f : -1.0f), 0 }, YELLOW });
                        if (canMove) {
                            totalActiveForce.x += fric;
                            e.vel.x += totalActiveForce.x / e.mass * sub_dt;
                            if (fabsf(Ft) <= maxFric && e.vel.x * ((Ft > 0) ? 1.0f : -1.0f) <= 0) e.vel.x = 0;
                            if (fabsf(e.vel.x) < 0.005f && fabsf(Ft) <= maxFric) e.vel.x = 0;
                        }
                    }
                }
            }

            std::vector<Vector2> boardContacts;
            std::vector<float> boardMus;
            std::vector<float> boardAngles;
            for (auto& board : entities)
            {
                if (board.type != TYPE_BOARD) continue;
                float ba = board.angle * DEG2RAD;
                float ca = cosf(ba), sa = sinf(ba);
                float hw = board.width / 2.0f;
                float hh = board.height / 2.0f;
                float r = (e.type == TYPE_BOX) ? e.width / 2.0f : e.radius;
                Vector2 rel = Vector2{ e.pos.x - board.pos.x, e.pos.y - board.pos.y };
                Vector2 local = Vector2{ rel.x * ca + rel.y * sa, -rel.x * sa + rel.y * ca };
                float cx = fmaxf(-hw, fminf(hw, local.x));
                float cy = fmaxf(-hh, fminf(hh, local.y));
                Vector2 d = Vector2{ local.x - cx, local.y - cy };
                float dist = sqrtf(d.x * d.x + d.y * d.y);
                bool touching = (dist < r + 0.02f) || (e.attachedBoardId == board.id && dist < r + 0.25f);
                if (touching)
                {
                    Vector2 nLocal;
                    if (dist > 0.001f) nLocal = Vector2{ d.x / dist, d.y / dist };
                    else {
                        float px = hw - fabsf(local.x);
                        float py = hh - fabsf(local.y);
                        if (px < py) nLocal = Vector2{ (local.x > 0 ? 1.0f : -1.0f), 0 };
                        else nLocal = Vector2{ 0, (local.y > 0 ? 1.0f : -1.0f) };
                        dist = 0;
                    }
                    Vector2 nW = Vector2{ nLocal.x * ca - nLocal.y * sa, nLocal.x * sa + nLocal.y * ca };
                    float pen = r - dist;
                    e.pos.x += nW.x * pen;
                    e.pos.y += nW.y * pen;
                    float vn = e.vel.x * nW.x + e.vel.y * nW.y;
                    if (vn < 0) {
                        if (e.type == TYPE_BALL && vn < -0.3f) {
                            e.vel.x -= (1.0f + world.restitution) * vn * nW.x;
                            e.vel.y -= (1.0f + world.restitution) * vn * nW.y;
                        }
                        else {
                            e.vel.x -= vn * nW.x;
                            e.vel.y -= vn * nW.y;
                            onBoard = true;
                            boardN = nW;
                            boardContacts.push_back(nW);
                            boardMus.push_back(board.mu);
                            boardAngles.push_back(board.angle);
                        }
                    }
                    else {
                        onBoard = true;
                        boardN = nW;
                        boardContacts.push_back(nW);
                        boardMus.push_back(board.mu);
                        boardAngles.push_back(board.angle);
                    }
                }
            }

            if (!boardContacts.empty())
            {
                int m = (int)boardContacts.size();
                std::vector<float> lam(m, 0.0f);
                if (m == 1) {
                    lam[0] = fmaxf(0.0f, -(totalActiveForce.x * boardContacts[0].x + totalActiveForce.y * boardContacts[0].y));
                }
                else if (m == 2) {
                    float b = boardContacts[0].x * boardContacts[1].x + boardContacts[0].y * boardContacts[1].y;
                    float r1 = -(totalActiveForce.x * boardContacts[0].x + totalActiveForce.y * boardContacts[0].y);
                    float r2 = -(totalActiveForce.x * boardContacts[1].x + totalActiveForce.y * boardContacts[1].y);
                    float det = 1.0f - b * b;
                    if (fabsf(det) > 1e-4f) {
                        float l1 = (r1 - b * r2) / det;
                        float l2 = (r2 - b * r1) / det;
                        if (l1 >= 0 && l2 >= 0) { lam[0] = l1; lam[1] = l2; }
                        else if (l1 >= 0) { lam[0] = fmaxf(0.0f, r1); lam[1] = 0; }
                        else if (l2 >= 0) { lam[0] = 0; lam[1] = fmaxf(0.0f, r2); }
                        else { lam[0] = 0; lam[1] = 0; }
                    }
                    else {
                        lam[0] = fmaxf(0.0f, r1);
                        lam[1] = fmaxf(0.0f, r2);
                    }
                }
                else {
                    for (int pass = 0; pass < 60; pass++) {
                        for (int ci = 0; ci < m; ci++) {
                            float need = fmaxf(0.0f, -(totalActiveForce.x * boardContacts[ci].x + totalActiveForce.y * boardContacts[ci].y));
                            float dlt = need - lam[ci];
                            totalActiveForce.x += dlt * boardContacts[ci].x;
                            totalActiveForce.y += dlt * boardContacts[ci].y;
                            lam[ci] = need;
                        }
                    }
                }
                if (m <= 2) {
                    for (int ci = 0; ci < m; ci++) {
                        totalActiveForce.x += lam[ci] * boardContacts[ci].x;
                        totalActiveForce.y += lam[ci] * boardContacts[ci].y;
                    }
                }
                for (int ci = 0; ci < m; ci++)
                    if (lam[ci] > 0.01f)
                        if (step == 0) e.forces.push_back({ lam[ci], Vector2{ boardContacts[ci].x, -boardContacts[ci].y }, GREEN });

                if (e.type == TYPE_BOX && onBoard)
                {
                    for (int ci = 0; ci < m; ci++)
                    {
                        const Vector2& cn = boardContacts[ci];
                        Vector2 tanW = Vector2{ -cn.y, cn.x };
                        float muB = boardMus[ci];
                        float maxF = muB * lam[ci];
                        float Ft = totalActiveForce.x * tanW.x + totalActiveForce.y * tanW.y;
                        float vt = e.vel.x * tanW.x + e.vel.y * tanW.y;
                        float fric = 0;
                        if (fabsf(Ft) <= maxF && fabsf(vt) < 0.05f) fric = -Ft;
                        else fric = -copysignf(maxF, (fabsf(vt) >= 0.05f) ? vt : Ft);
                        totalActiveForce.x += fric * tanW.x;
                        totalActiveForce.y += fric * tanW.y;
                        if (fabsf(fric) > 0.001f)
                            if (step == 0) e.forces.push_back({ fabsf(fric), Vector2{ fric * tanW.x, -fric * tanW.y }, YELLOW });
                        if (m == 1) {
                            float accT = (totalActiveForce.x * tanW.x + totalActiveForce.y * tanW.y) / e.mass;
                            float vtNew = vt + accT * sub_dt;
                            if (fabsf(Ft) <= maxF && vt * vtNew < 0) vtNew = 0;
                            e.vel.x = vtNew * tanW.x;
                            e.vel.y = vtNew * tanW.y;
                            boardIntegrated = true;
                            e.angle = boardAngles[ci];
                        }
                    }
                    if (m == 1) {
                        for (auto& board : entities)
                            if (board.type == TYPE_BOARD && board.angle == boardAngles[0]) {
                                e.attachedBoardId = board.id;
                                break;
                            }
                    }
                    else e.attachedBoardId = -1;
                }
            }

            float normalDist = e.pos.x * n.x + e.pos.y * n.y;
            float halfHeight = (e.type == TYPE_BOX) ? (e.height / 2.0f) : e.radius;
            if (!onTable && normalDist <= halfHeight + 0.01f)
            {
                if (normalDist < halfHeight) {
                    float penetration = normalDist - halfHeight;
                    e.pos.x -= n.x * penetration;
                    e.pos.y -= n.y * penetration;
                }
                e.attachedBoardId = -1;
                float vn = e.vel.x * n.x + e.vel.y * n.y;
                if (vn < 0) {
                    if (e.type == TYPE_BALL) {
                        if (vn < -0.3f) {
                            e.vel.x -= (1.0f + world.restitution) * vn * n.x;
                            e.vel.y -= (1.0f + world.restitution) * vn * n.y;
                        }
                        else {
                            e.vel.x -= vn * n.x;
                            e.vel.y -= vn * n.y;
                        }
                    }
                    else {
                        if (vn < -1.0f) {
                            e.vel.x -= (1.0f + 0.2f) * vn * n.x;
                            e.vel.y -= (1.0f + 0.2f) * vn * n.y;
                        }
                        else {
                            e.vel.x -= vn * n.x;
                            e.vel.y -= vn * n.y;
                        }
                    }
                    vn = 0;
                }
                float Fn_down = -(totalActiveForce.x * n.x + totalActiveForce.y * n.y);
                float Ft = totalActiveForce.x * t.x + totalActiveForce.y * t.y;
                float N = fmaxf(0, Fn_down) + stackLoad;
                if (N > 0.01f) {
                    if (step == 0) e.forces.push_back({ N, Vector2{ n.x, -n.y }, GREEN });
                    totalActiveForce.x += n.x * N;
                    totalActiveForce.y += n.y * N;
                }
                if (e.type == TYPE_BALL) {
                    e.vel.x += totalActiveForce.x / e.mass * sub_dt;
                    e.vel.y += totalActiveForce.y / e.mass * sub_dt;
                }
                else {
                    float mu = world.muBoxGround;
                    float maxFriction = mu * N;
                    float vt = e.vel.x * t.x + e.vel.y * t.y;
                    float friction = 0;
                    if (fabsf(Ft) <= maxFriction && fabsf(vt) < 0.05f) { friction = -Ft; vt = 0; }
                    else {
                        friction = -copysignf(maxFriction, vt);
                        if (fabsf(vt) < 0.05f) friction = -copysignf(maxFriction, Ft);
                    }
                    if (fabsf(friction) > 0.001f) {
                        Vector2 worldFric = Vector2{ friction * t.x, friction * t.y };
                        if (step == 0) e.forces.push_back({ fabsf(friction), Vector2{ worldFric.x, -worldFric.y }, YELLOW });
                    }
                    totalActiveForce.x += friction * t.x;
                    totalActiveForce.y += friction * t.y;
                    float accT = (totalActiveForce.x * t.x + totalActiveForce.y * t.y) / e.mass;
                    float vtNew = vt + accT * sub_dt;
                    if (fabsf(Ft) <= maxFriction && vt * vtNew < 0) vtNew = 0;
                    e.vel.x = vtNew * t.x;
                    e.vel.y = vtNew * t.y;
                    if (e.type == TYPE_BOX) e.angle = world.groundAngleDeg;
                }
            }
            else if (!onTable)
            {
                if (onBoard) {
                    float fn = totalActiveForce.x * boardN.x + totalActiveForce.y * boardN.y;
                    if (fn < 0) {
                        totalActiveForce.x -= fn * boardN.x;
                        totalActiveForce.y -= fn * boardN.y;
                    }
                }
                if (!boardIntegrated) {
                    e.vel.x += totalActiveForce.x / e.mass * sub_dt;
                    e.vel.y += totalActiveForce.y / e.mass * sub_dt;
                }
                if (e.type == TYPE_BOX && !onBoard) e.angle = 0;
            }

            e.pos.x += e.vel.x * sub_dt;
            e.pos.y += e.vel.y * sub_dt;

            float rightBound = (playAreaRight - origin.x) / PPM - ((e.type == TYPE_BOX) ? e.width / 2 : e.radius);
            float leftBound = -origin.x / PPM + ((e.type == TYPE_BOX) ? e.width / 2 : e.radius);
            if (e.pos.x > rightBound + 2.0f) e.pos.x = leftBound - 1.0f;
            if (e.pos.x < leftBound - 2.0f) e.pos.x = rightBound + 1.0f;
        }

        for (size_t a = 0; a < entities.size(); a++)
        {
            for (size_t b = a + 1; b < entities.size(); b++)
            {
                Entity& A = entities[a];
                Entity& B = entities[b];
                bool aDyn = (A.type == TYPE_BOX || A.type == TYPE_BALL);
                bool bDyn = (B.type == TYPE_BOX || B.type == TYPE_BALL);
                if (!aDyn || !bDyn || A.isDragging || B.isDragging) continue;

                if (A.type == TYPE_BOX && B.type == TYPE_BOX)
                {
                    float axL = A.pos.x - A.width / 2, axR = A.pos.x + A.width / 2;
                    float ayB = A.pos.y - A.height / 2, ayT = A.pos.y + A.height / 2;
                    float bxL = B.pos.x - B.width / 2, bxR = B.pos.x + B.width / 2;
                    float byB = B.pos.y - B.height / 2, byT = B.pos.y + B.height / 2;
                    float oX = fminf(axR, bxR) - fmaxf(axL, bxL);
                    float oY = fminf(ayT, byT) - fmaxf(ayB, byB);
                    if (oX <= 0 || oY < -0.005f || oY > oX) continue;
                    bool aOnTop = (A.pos.y >= B.pos.y);
                    Entity& upper = aOnTop ? A : B;
                    Entity& lower = aOnTop ? B : A;
                    float Nc = upper.mass * world.gravity + loadAbove(upper, 0);
                    if (step == 0) upper.forces.push_back({ Nc, Vector2{ 0, -1 }, GREEN });
                    if (step == 0) lower.forces.push_back({ Nc, Vector2{ 0, 1 }, GREEN });
                    float mu = world.muBoxBox;
                    float maxF = mu * Nc;
                    float drive = 0;
                    for (int k = 0; k < 3; k++) drive += upper.pushForce[k] * cosf(upper.pushAngleDeg[k] * DEG2RAD);
                    float vt = upper.vel.x - lower.vel.x;
                    float fric;
                    if (fabsf(vt) < 0.05f && fabsf(drive) <= maxF) fric = -drive;
                    else fric = -copysignf(maxF, (fabsf(vt) >= 0.05f) ? vt : drive);
                    if (fabsf(fric) > 0.001f) {
                        if (step == 0) upper.forces.push_back({ fabsf(fric), Vector2{ (fric > 0 ? 1.0f : -1.0f), 0 }, YELLOW });
                        if (step == 0) lower.forces.push_back({ fabsf(fric), Vector2{ (fric > 0 ? -1.0f : 1.0f), 0 }, YELLOW });
                    }
                }
                else
                {
                    float rA = (A.type == TYPE_BOX) ? A.width / 2.0f : A.radius;
                    float rB = (B.type == TYPE_BOX) ? B.width / 2.0f : B.radius;
                    Vector2 diff = Vector2{ B.pos.x - A.pos.x, B.pos.y - A.pos.y };
                    float d = sqrtf(diff.x * diff.x + diff.y * diff.y);
                    float minDist = rA + rB;
                    if (d < minDist + 0.02f && d > 0.001f) {
                        Vector2 normal = Vector2{ diff.x / d, diff.y / d };
                        bool aAbove = (A.pos.y >= B.pos.y);
                        Entity& upperD = aAbove ? A : B;
                        float Nc = upperD.mass * world.gravity + loadAbove(upperD, 0);
                        if (step == 0) A.forces.push_back({ Nc, Vector2{ -normal.x, normal.y }, GREEN });
                        if (step == 0) B.forces.push_back({ Nc, Vector2{ normal.x, -normal.y }, GREEN });
                    }
                }
            }
        }

        UpdateRopes(sub_dt);
    }
}

void GameApp::Draw(float playAreaRight)
{
    float scrH = (float)GetScreenHeight();
    Vector2 mouse = GetMousePosition();
    BeginDrawing();
    ClearBackground(Color{ 15, 23, 42, 255 });
    BeginScissorMode(0, 0, (int)playAreaRight, (int)scrH);
    DrawScene(playAreaRight, scrH, mouse);
    EndScissorMode();
    DrawUI(playAreaRight, scrH, mouse);
    EndDrawing();
}

void GameApp::DrawScene(float playAreaRight, float scrH, Vector2 mouse)
{
    Vector2 origin = Vector2{ 0.0f, scrH - GROUND_THICK };
    bool groundSelected = (selectedEntityId == SELECT_GROUND);
    float tanA = tanf(world.groundAngleDeg * DEG2RAD);
    float worldLeft = (0 - origin.x) / PPM;
    float worldRight = (playAreaRight - origin.x) / PPM;
    Vector2 gL = Vector2{ 0, origin.y - worldLeft * tanA * PPM };
    Vector2 gR = Vector2{ playAreaRight, origin.y - worldRight * tanA * PPM };
    DrawTriangle(Vector2{ 0, scrH }, gL, gR, Color{ 30, 41, 59, 255 });
    DrawTriangle(Vector2{ 0, scrH }, gR, Vector2{ playAreaRight, scrH }, Color{ 30, 41, 59, 255 });
    DrawLineEx(gL, gR, (groundSelected ? 10.0f : 8.0f), groundSelected ? WHITE : LIGHTGRAY);

    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        for (auto& e : entities) {
            if (e.isDragging && (e.type == TYPE_ANCHOR || e.type == TYPE_SPRING_HOOK)) {
                for (auto& box : entities) {
                    if (box.id == e.id) continue;
                    if (box.type == TYPE_BOX || box.type == TYPE_BALL || box.type == TYPE_SPRING_HOOK) {
                        float d = sqrtf((box.pos.x - e.pos.x) * (box.pos.x - e.pos.x) + (box.pos.y - e.pos.y) * (box.pos.y - e.pos.y));
                        if (d < 1.5f) {
                            Vector2 bScreen = Vector2{ origin.x + box.pos.x * PPM, origin.y - box.pos.y * PPM };
                            if (box.type == TYPE_BOX)
                                DrawRectangleLinesEx(Rectangle{ bScreen.x - box.width * PPM / 2 - 5, bScreen.y - box.height * PPM / 2 - 5, box.width * PPM + 10, box.height * PPM + 10 }, 3.0f, GREEN);
                            else
                                DrawCircleLines((int)bScreen.x, (int)bScreen.y, box.radius * PPM + 8, GREEN);
                        }
                    }
                }
            }
        }
    }

    for (auto& e : entities)
    {
        if (e.type == TYPE_TABLE) {
            float screenX = origin.x + e.pos.x * PPM;
            float screenTopY = origin.y - (e.pos.y + e.height / 2) * PPM;
            float screenBottomY = origin.y - (e.pos.y - e.height / 2) * PPM;
            float thicknessPx = 0.2f * PPM;
            float tableWidthPx = e.width * PPM;
            Rectangle topRect = Rectangle{ screenX - tableWidthPx / 2, screenTopY, tableWidthPx, thicknessPx };
            DrawRectangleRec(topRect, e.color);
            DrawRectangleLinesEx(topRect, 2, (e.id == selectedEntityId) ? WHITE : DARKGRAY);
            float legWidthPx = 0.15f * PPM;
            float legTopY = screenTopY + thicknessPx;
            float legHeightPx = screenBottomY - legTopY;
            Rectangle leftLeg = Rectangle{ screenX - tableWidthPx / 2 + 0.2f * PPM, legTopY, legWidthPx, legHeightPx };
            DrawRectangleRec(leftLeg, DARKBROWN);
            Rectangle rightLeg = Rectangle{ screenX + tableWidthPx / 2 - 0.35f * PPM, legTopY, legWidthPx, legHeightPx };
            DrawRectangleRec(rightLeg, DARKBROWN);
        }
    }

    for (auto& e : entities)
    {
        if (e.type == TYPE_TABLE) continue;
        Vector2 screenPos = Vector2{ origin.x + e.pos.x * PPM, origin.y - e.pos.y * PPM };
        bool isSelected = (e.id == selectedEntityId);
        if (e.type == TYPE_BOX) {
            DrawRectanglePro(Rectangle{ screenPos.x, screenPos.y, e.width * PPM, e.height * PPM },
                Vector2{ e.width * PPM / 2, e.height * PPM / 2 }, -e.angle, e.color);
            if (isSelected) {
                rlPushMatrix();
                rlTranslatef(screenPos.x, screenPos.y, 0);
                rlRotatef(-e.angle, 0, 0, 1);
                DrawRectangleLinesEx(Rectangle{ -e.width * PPM / 2, -e.height * PPM / 2, e.width * PPM, e.height * PPM }, 2, WHITE);
                rlPopMatrix();
            }
            DrawTextEx(font, TextFormat("%.1fkg", e.mass), Vector2{ screenPos.x - 20, screenPos.y - 10 }, 20, 2, WHITE);
            int cnt = (int)e.forces.size();
            for (int fi = 0; fi < cnt; fi++) DrawForceDot(font, screenPos, e.forces[fi], fi, cnt);
        }
        else if (e.type == TYPE_BALL) {
            DrawCircleV(screenPos, e.radius * PPM, e.color);
            DrawCircleLines((int)screenPos.x, (int)screenPos.y, e.radius * PPM, isSelected ? WHITE : DARKGRAY);
            DrawTextEx(font, TextFormat("%.1fkg", e.mass), Vector2{ screenPos.x - 20, screenPos.y - 10 }, 20, 2, WHITE);
            int cnt = (int)e.forces.size();
            for (int fi = 0; fi < cnt; fi++) DrawForceDot(font, screenPos, e.forces[fi], fi, cnt);
        }
        else if (e.type == TYPE_BOARD) {
            DrawRectanglePro(Rectangle{ screenPos.x, screenPos.y, e.width * PPM, 0.2f * PPM },
                Vector2{ e.width * PPM / 2, 0.1f * PPM }, -e.angle, e.color);
            if (isSelected) {
                rlPushMatrix();
                rlTranslatef(screenPos.x, screenPos.y, 0);
                rlRotatef(-e.angle, 0, 0, 1);
                DrawRectangleLinesEx(Rectangle{ -e.width * PPM / 2, -0.1f * PPM, e.width * PPM, 0.2f * PPM }, 2, WHITE);
                rlPopMatrix();
            }
        }
        else if (e.type == TYPE_ANCHOR) {
            DrawCircleV(screenPos, e.radius * PPM, e.color);
            DrawCircleLines((int)screenPos.x, (int)screenPos.y, e.radius * PPM + 2, isSelected ? WHITE : LIGHTGRAY);
        }
        else if (e.type == TYPE_SPRING_HOOK) {
            DrawCircleLines((int)screenPos.x, (int)screenPos.y, e.radius * PPM + 4, GREEN);
            DrawCircleV(screenPos, e.radius * PPM, Fade(GREEN, 0.3f));
        }
        else if (e.type == TYPE_FORCE_METER) {
            float bodyW = fmaxf(e.width * PPM, 74.0f);
            float bodyH = e.height * PPM;
            Rectangle body = Rectangle{ screenPos.x - bodyW / 2.0f, screenPos.y - bodyH - 10.0f, bodyW, bodyH };
            DrawRingLines(Vector2{ screenPos.x, body.y - 8.0f }, 5.0f, 8.0f, 0.0f, 360.0f, 20,
                isSelected ? WHITE : LIGHTGRAY);
            DrawRectangleRounded(body, 0.14f, 6, Color{ 235, 240, 246, 255 });
            DrawRectangleRoundedLinesEx(body, 0.14f, 6, 2.0f, isSelected ? WHITE : Color{ 70, 110, 140, 255 });
            for (int k = 0; k <= 10; k++) {
                float ty = body.y + 44.0f + (body.height - 54.0f) * (float)k / 10.0f;
                float tw = (k % 5 == 0) ? 12.0f : 6.0f;
                DrawLineEx(Vector2{ body.x + body.width - 4.0f, ty }, Vector2{ body.x + body.width - 4.0f - tw, ty }, 1.5f, Color{ 90, 100, 115, 255 });
            }
            Rectangle win = Rectangle{ body.x + 5.0f, body.y + 6.0f, body.width - 10.0f, 32.0f };
            DrawRectangleRounded(win, 0.12f, 5, Color{ 14, 26, 38, 255 });
            DrawRectangleRoundedLinesEx(win, 0.12f, 5, 2.0f, Color{ 90, 210, 255, 255 });
            char reading[32];
            snprintf(reading, sizeof(reading), "%.1f", e.meterReading);
            int rfs = 19;
            Vector2 rs = MeasureTextEx(font, reading, rfs, 1);
            Vector2 un = MeasureTextEx(font, "N", 14, 1);
            float totalW = rs.x + 4.0f + un.x;
            float sx = win.x + (win.width - totalW) / 2.0f;
            DrawTextEx(font, reading, Vector2{ sx, win.y + 5.0f }, rfs, 1, Color{ 130, 240, 255, 255 });
            DrawTextEx(font, "N", Vector2{ sx + rs.x + 4.0f, win.y + 10.0f }, 14, 1, Color{ 130, 240, 255, 255 });
            DrawTextEx(font, "newton", Vector2{ body.x + 8.0f, body.y + 41.0f }, 11, 1, Color{ 110, 125, 140, 255 });
            DrawRingLines(screenPos, 5.0f, 8.0f, 0.0f, 360.0f, 20, isSelected ? WHITE : Color{ 205, 225, 245, 255 });
            DrawCircleV(screenPos, 2.0f, Color{ 205, 225, 245, 255 });
        }
    }

    for (int i = 0; i < springs.size(); i++)
    {
        Entity* a = nullptr;
        Entity* b = nullptr;
        for (auto& e : entities) {
            if (e.id == springs[i].idA) a = &e;
            if (e.id == springs[i].idB) b = &e;
        }
        if (a && b) {
            Vector2 p1 = Vector2{ origin.x + a->pos.x * PPM, origin.y - a->pos.y * PPM };
            Vector2 p2 = Vector2{ origin.x + b->pos.x * PPM, origin.y - b->pos.y * PPM };
            DrawSpringOnly(p1, p2, (i == selectedSpringIdx) ? 5.0f : 3.0f, (i == selectedSpringIdx) ? WHITE : PURPLE);
            float dx = b->pos.x - a->pos.x;
            float dy = b->pos.y - a->pos.y;
            float len = sqrtf(dx * dx + dy * dy);
            if (len > 0.01f) {
                float extension = len - springs[i].restLength;
                Vector2 dir = Vector2{ dx / len, dy / len };
                Vector2 relVel = Vector2{ b->vel.x - a->vel.x, b->vel.y - a->vel.y };
                float vRel = relVel.x * dir.x + relVel.y * dir.y;
                float fSpring = springs[i].k * extension + springs[i].damping * vRel;
                char forceText[32];
                snprintf(forceText, sizeof(forceText), "%.1fN", fabsf(fSpring));
                Vector2 midPos = Vector2{ (p1.x + p2.x) / 2.0f, (p1.y + p2.y) / 2.0f };
                Vector2 textSize = MeasureTextEx(font, forceText, 16, 1);
                DrawRectangle((int)(midPos.x - textSize.x / 2 - 4), (int)(midPos.y - textSize.y / 2 - 2), (int)(textSize.x + 8), (int)(textSize.y + 4), Fade(BLACK, 0.85f));
                DrawRectangleLines((int)(midPos.x - textSize.x / 2 - 4), (int)(midPos.y - textSize.y / 2 - 2), (int)(textSize.x + 8), (int)(textSize.y + 4), Fade(PURPLE, 0.8f));
                DrawTextEx(font, forceText, Vector2{ midPos.x - textSize.x / 2, midPos.y - textSize.y / 2 }, 16, 1, YELLOW);
            }
        }
    }

    for (auto& r : ropes)
    {
        int n = (int)r.pos.size();
        if (n < 2) continue;
        bool sel = (r.id == selectedRopeId);

        std::vector<Vector2> scr(n);
        for (int k = 0; k < n; k++)
            scr[k] = Vector2{ origin.x + r.pos[k].x * PPM, origin.y - r.pos[k].y * PPM };

        DrawRopeShape(scr, sel);

        for (int e = 0; e < 2; e++)
        {
            int idx = (e == 0) ? 0 : n - 1;
            Vector2 sp = scr[idx];
            if (r.ends[e].kind != ANCHOR_NONE) {
                Color hc = (r.ends[e].kind == ANCHOR_METER) ? Color{ 120, 205, 255, 255 } : Color{ 255, 200, 90, 255 };
                DrawCircleV(sp, 5.0f, RAYWHITE);
                DrawCircleLines((int)sp.x, (int)sp.y, 10.0f, hc);
            }
            else {
                DrawCircleV(sp, 3.0f, Fade(GREEN, 0.85f));
                DrawCircleLines((int)sp.x, (int)sp.y, 10.0f, Fade(GREEN, 0.55f));
            }
        }
        if (sel)
        {
            Vector2 mid = Vector2{ origin.x + r.pos[n / 2].x * PPM, origin.y - r.pos[n / 2].y * PPM };
            DrawTextEx(font, TextFormat("L0=%.2fm", r.length), Vector2{ mid.x + 12.0f, mid.y - 26.0f }, 16, 1, YELLOW);
        }
    }

    for (auto& h : hookWeights)
    {
        Vector2 top = Vector2{ origin.x + h.pos.x * PPM, origin.y - h.pos.y * PPM };
        float radPx = h.radius * PPM;
        float bodyPx = h.bodyH * PPM;
        Vector2 stemEnd = Vector2{ top.x, top.y + h.stemLen * PPM };
        bool sel = (h.id == selectedHookId);
        Color metal = Color{ 200, 210, 225, 255 };
        Color metalDark = Color{ 92, 102, 118, 255 };

        if (h.ropeId == -1)
        {
            int pr = -1, ps = -1;
            float pt = 0.0f;
            Vector2 cp = h.pos;
            if (FindRopePoint(h.pos, HOOK_SNAP_RADIUS, &pr, &ps, &pt, &cp))
            {
                Vector2 sp = Vector2{ origin.x + cp.x * PPM, origin.y - cp.y * PPM };
                DrawCircleLines((int)sp.x, (int)sp.y, 9.0f, Fade(GREEN, 0.9f));
                DrawCircleV(sp, 2.5f, GREEN);
            }
        }

        if (h.ropeId != -1)
        {
            Vector2 tang = Vector2{ 1.0f, 0.0f };
            Rope* rr = FindRopeById(h.ropeId);
            if (rr && rr->pos.size() >= 2) {
                int seg; float t;
                RopeParam(*rr, h.u, &seg, &t);
                Vector2 a = rr->pos[seg], b = rr->pos[seg + 1];
                Vector2 d = Vector2{ b.x - a.x, b.y - a.y };
                float dl = sqrtf(d.x * d.x + d.y * d.y);
                if (dl > 1e-5f) tang = Vector2{ d.x / dl, d.y / dl };
            }
            Vector2 nrm = Vector2{ -tang.y, tang.x };
            DrawLineEx(Vector2{ top.x - nrm.x * 8.0f, top.y - nrm.y * 8.0f },
                Vector2{ top.x + nrm.x * 8.0f, top.y + nrm.y * 8.0f }, 4.5f, metalDark);
            DrawCircleV(top, 3.0f, metal);
        }
        else
        {
            DrawCircleLines((int)top.x, (int)top.y, 5.0f, metal);
        }

        DrawLineEx(top, stemEnd, 3.0f, metal);
        DrawRingLines(Vector2{ stemEnd.x, stemEnd.y + 4.0f }, 2.0f, 4.8f, 30.0f, 320.0f, 14, metal);

        Rectangle body = Rectangle{ stemEnd.x - radPx, stemEnd.y + 6.0f, radPx * 2.0f, bodyPx };
        DrawRectangleRounded(body, 0.25f, 6, sel ? Color{ 220, 230, 245, 255 } : Color{ 152, 164, 180, 255 });
        DrawRectangleRoundedLinesEx(body, 0.25f, 6, 1.5f, Color{ 70, 80, 95, 255 });
        DrawTextEx(font, TextFormat("%.1fkg", h.mass), Vector2{ body.x - 4.0f, body.y + body.height + 2.0f }, 16, 1, WHITE);

        if (h.ropeId != -1) {
            ForceVisual fv = { h.mass * world.gravity, Vector2{ 0, 1 }, RED };
            DrawForceDot(font, Vector2{ body.x + body.width * 0.5f, body.y + body.height * 0.5f }, fv, 0, 1);
        }
    }

    for (auto& f : flashes) {
        Vector2 p = Vector2{ origin.x + f.pos.x * PPM, origin.y - f.pos.y * PPM };
        float progress = 1.0f - (f.timer / 0.3f);
        float radius = progress * 60.0f;
        float alpha = f.timer / 0.3f;
        DrawCircleLines((int)p.x, (int)p.y, radius, Fade(WHITE, alpha));
        DrawCircleLines((int)p.x, (int)p.y, radius * 0.8f, Fade(YELLOW, alpha));
    }

    if (isDraggingItem) {
        if (itemList[selectedItemIndex].type == ITEM_BOX)
            DrawRectanglePro(Rectangle{ mouse.x, mouse.y, 0.8f * PPM, 0.8f * PPM }, Vector2{ 0.8f * PPM / 2, 0.8f * PPM / 2 }, 0, Fade(ORANGE, 0.6f));
        else if (itemList[selectedItemIndex].type == ITEM_BALL)
            DrawCircleV(mouse, 0.4f * PPM, Fade(RED, 0.6f));
        else if (itemList[selectedItemIndex].type == ITEM_BOARD)
            DrawRectanglePro(Rectangle{ mouse.x, mouse.y, 2.5f * PPM, 0.2f * PPM }, Vector2{ 2.5f * PPM / 2, 0.1f * PPM }, -90.0f, Fade(Color{ 200,180,140,255 }, 0.6f));
        else if (itemList[selectedItemIndex].type == ITEM_TABLE)
            DrawRectanglePro(Rectangle{ mouse.x, mouse.y, 3.0f * PPM, 3.0f * PPM }, Vector2{ 3.0f * PPM / 2, 3.0f * PPM / 2 }, 0, Fade(BROWN, 0.6f));
        else if (itemList[selectedItemIndex].type == ITEM_ROPE) {
            float L = fmaxf(0.6f, fminf(14.0f, editRopeLen)) * PPM;
            Vector2 prev = Vector2{ mouse.x - L * 0.5f, mouse.y };
            for (int k = 1; k <= 12; k++) {
                float u = (float)k / 12.0f;
                Vector2 cur = Vector2{ mouse.x - L * 0.5f + L * u, mouse.y + sinf(u * PI) * 8.0f };
                DrawLineEx(prev, cur, 3.0f, Fade(Color{ 205, 168, 105, 255 }, 0.75f));
                prev = cur;
            }
            DrawCircleV(Vector2{ mouse.x - L * 0.5f, mouse.y }, 5.0f, Fade(GREEN, 0.8f));
            DrawCircleV(Vector2{ mouse.x + L * 0.5f, mouse.y }, 5.0f, Fade(GREEN, 0.8f));
        }
        else if (itemList[selectedItemIndex].type == ITEM_HOOK) {
            Rectangle body = Rectangle{ mouse.x - 11.0f, mouse.y - 6.0f, 22.0f, 30.0f };
            DrawLineEx(Vector2{ mouse.x, mouse.y - 22.0f }, Vector2{ mouse.x, mouse.y - 6.0f }, 3.0f, Fade(LIGHTGRAY, 0.8f));
            DrawRectangleRounded(body, 0.25f, 6, Fade(Color{ 150, 162, 178, 255 }, 0.75f));
        }
        else if (itemList[selectedItemIndex].type == ITEM_METER) {
            DrawRingLines(mouse, 5.0f, 8.0f, 0.0f, 360.0f, 20, Fade(LIGHTGRAY, 0.9f));
            DrawRectangleRounded(Rectangle{ mouse.x - 18.0f, mouse.y - 60.0f, 36.0f, 52.0f }, 0.14f, 6, Fade(Color{ 235, 240, 246, 255 }, 0.75f));
            DrawRectangleRounded(Rectangle{ mouse.x - 15.0f, mouse.y - 56.0f, 30.0f, 20.0f }, 0.12f, 5, Fade(Color{ 14, 26, 38, 255 }, 0.9f));
            DrawRingLines(Vector2{ mouse.x, mouse.y - 66.0f }, 4.0f, 6.0f, 0.0f, 360.0f, 16, Fade(LIGHTGRAY, 0.8f));
        }
        else
            DrawCircleV(mouse, 10, Fade(PURPLE, 0.6f));
    }
}

void GameApp::DrawUI(float playAreaRight, float scrH, Vector2 mouse)
{
    float UI_RIGHT_WIDTH = 280.0f;
    DrawRectangle((int)playAreaRight, 0, (int)UI_RIGHT_WIDTH, (int)scrH, Color{ 25, 35, 55, 255 });

    DrawTextEx(font, "1. Objects", Vector2{ playAreaRight + 20, 12 }, 22, 2, SKYBLUE);
    BeginScissorMode((int)playAreaRight, 32, (int)UI_RIGHT_WIDTH, 268);
    for (int i = 0; i < itemList.size(); i++)
    {
        int col = i % 2, row = i / 2;
        Rectangle cellRect = Rectangle{ playAreaRight + 6.0f + col * 136.0f, 40.0f + row * 45.0f - itemListScroll, 132.0f, 40.0f };
        if (cellRect.y + 40 < 32 || cellRect.y > 300) continue;
        bool isSelected = (i == selectedItemIndex);
        DrawRectangleRec(cellRect, isSelected ? DARKGRAY : BLACK);
        DrawRectangleLinesEx(cellRect, 2, isSelected ? WHITE : GRAY);
        if (itemList[i].type == ITEM_BOX)
            DrawRectangle((int)(cellRect.x + 8), (int)(cellRect.y + 11), 18, 18, ORANGE);
        else if (itemList[i].type == ITEM_BALL)
            DrawCircle((int)(cellRect.x + 17), (int)(cellRect.y + 20), 9, Color{ 230, 60, 60, 255 });
        else if (itemList[i].type == ITEM_BOARD)
            DrawRectangle((int)(cellRect.x + 7), (int)(cellRect.y + 17), 20, 7, Color{ 200, 180, 140, 255 });
        else if (itemList[i].type == ITEM_TABLE)
            DrawRectangle((int)(cellRect.x + 8), (int)(cellRect.y + 11), 18, 18, BROWN);
        else if (itemList[i].type == ITEM_ROPE) {
            Vector2 prev = Vector2{ cellRect.x + 8.0f, cellRect.y + 22.0f };
            for (int k = 1; k <= 8; k++) {
                float u = (float)k / 8.0f;
                Vector2 cur = Vector2{ cellRect.x + 8.0f + 26.0f * u, cellRect.y + 22.0f + sinf(u * PI) * 4.0f };
                DrawLineEx(prev, cur, 2.0f, Color{ 205, 168, 105, 255 });
                prev = cur;
            }
        }
        else if (itemList[i].type == ITEM_HOOK) {
            DrawCircleLines((int)(cellRect.x + 17), (int)(cellRect.y + 13), 4.0f, LIGHTGRAY);
            DrawRectangleRounded(Rectangle{ cellRect.x + 10.0f, cellRect.y + 18.0f, 14.0f, 14.0f }, 0.25f, 5, Color{ 150, 162, 178, 255 });
        }
        else if (itemList[i].type == ITEM_METER) {
            DrawRingLines(Vector2{ cellRect.x + 17, cellRect.y + 4 }, 3.0f, 5.0f, 0.0f, 360.0f, 12, LIGHTGRAY);
            DrawRectangleRounded(Rectangle{ cellRect.x + 8.0f, cellRect.y + 10.0f, 18.0f, 22.0f }, 0.16f, 5, Color{ 235, 240, 246, 255 });
            DrawRectangleRounded(Rectangle{ cellRect.x + 10.0f, cellRect.y + 12.0f, 14.0f, 8.0f }, 0.12f, 4, Color{ 14, 26, 38, 255 });
            DrawCircleLines((int)(cellRect.x + 17), (int)(cellRect.y + 35), 3.0f, LIGHTGRAY);
        }
        else
            DrawSpringOnly(Vector2{ cellRect.x + 8.0f, cellRect.y + 20.0f }, Vector2{ cellRect.x + 34.0f, cellRect.y + 20.0f }, 2.0f, PURPLE);
        DrawTextEx(font, itemList[i].name, Vector2{ cellRect.x + 34.0f, cellRect.y + 11.0f }, 18, 1, WHITE);
    }
    EndScissorMode();

    DrawLine((int)playAreaRight, (int)(envBaseY - 10), (int)(playAreaRight + UI_RIGHT_WIDTH), (int)(envBaseY - 10), GRAY);
    DrawTextEx(font, "2. Environment", Vector2{ playAreaRight + 20, envBaseY }, 22, 2, SKYBLUE);
    DrawRectangleRec(btnEnvToggle, CheckCollisionPointRec(mouse, btnEnvToggle) ? Color{ 40, 55, 80, 255 } : Color{ 30, 42, 64, 255 });
    DrawRectangleLinesEx(btnEnvToggle, 1, SKYBLUE);
    DrawTextEx(font, showEnv ? "Collapse" : "Expand", Vector2{ btnEnvToggle.x + 22, btnEnvToggle.y + 4 }, 16, 1, WHITE);
    if (showEnv)
    {
        DrawTextEx(font, "Ground", Vector2{ playAreaRight + 22.0f,  envAngle.rect.y + 3.0f }, 15, 1, YELLOW);
        DrawTextEx(font, "Gravity", Vector2{ playAreaRight + 162.0f, envGravity.rect.y + 3.0f }, 15, 1, YELLOW);
        DrawTextEx(font, "Box-Box", Vector2{ playAreaRight + 22.0f,  envMuBB.rect.y + 3.0f }, 15, 1, YELLOW);
        DrawTextEx(font, "Box-Gnd", Vector2{ playAreaRight + 162.0f, envMuBG.rect.y + 3.0f }, 15, 1, YELLOW);
        DrawTextEx(font, "Box-Tbl", Vector2{ playAreaRight + 22.0f,  envMuBT.rect.y + 3.0f }, 15, 1, YELLOW);
        DrawTextEx(font, "Box-Brd", Vector2{ playAreaRight + 162.0f, envMuBBd.rect.y + 3.0f }, 15, 1, YELLOW);
        DrawTextEx(font, "Restit.", Vector2{ playAreaRight + 22.0f,  envRest.rect.y + 3.0f }, 15, 1, YELLOW);
        InputBox* envBoxes[7] = { &envAngle, &envGravity, &envMuBB, &envMuBG, &envMuBT, &envMuBBd, &envRest };
        for (int bi = 0; bi < 7; bi++) {
            InputBox& eb = *envBoxes[bi];
            DrawRectangleRec(eb.rect, eb.isActive ? DARKGRAY : BLACK);
            DrawRectangleLinesEx(eb.rect, 2, eb.isActive ? SKYBLUE : GRAY);
            DrawTextEx(font, eb.text, Vector2{ eb.rect.x + 6.0f, eb.rect.y + 2.0f }, 15, 1, WHITE);
        }
    }

    DrawLine((int)playAreaRight, (int)(selBaseY - 10), (int)(playAreaRight + UI_RIGHT_WIDTH), (int)(selBaseY - 10), GRAY);
    DrawTextEx(font, "3. Selection", Vector2{ playAreaRight + 20, selBaseY }, 22, 2, SKYBLUE);

    if (selectedEntityId == SELECT_GROUND)
    {
        DrawTextEx(font, "Ground", Vector2{ playAreaRight + 30, selBaseY + 22 }, 18, 2, WHITE);
        DrawTextEx(font, "(Edit in Environment)", Vector2{ playAreaRight + 30, selBaseY + 48 }, 15, 2, DARKGRAY);
    }
    else if (selectedEntityId > 0)
    {
        Entity* selE = nullptr;
        for (auto& e : entities) if (e.id == selectedEntityId) selE = &e;
        if (selE)
        {
            if (selE->type == TYPE_BOX || selE->type == TYPE_BALL)
            {
                DrawTextEx(font, "Mass", Vector2{ playAreaRight + 20.0f, selMass.rect.y + 4.0f }, 15, 1, YELLOW);
                DrawRectangleRec(selMass.rect, selMass.isActive ? DARKGRAY : BLACK);
                DrawRectangleLinesEx(selMass.rect, 2, selMass.isActive ? SKYBLUE : GRAY);
                DrawTextEx(font, selMass.text, Vector2{ selMass.rect.x + 6.0f, selMass.rect.y + 2.0f }, 15, 1, WHITE);

                for (int i = 0; i < 3; i++)
                {
                    DrawTextEx(font, TextFormat("F%d", i + 1), Vector2{ playAreaRight + 20.0f, selForce[i].rect.y + 4.0f }, 15, 1, YELLOW);
                    DrawRectangleRec(selForce[i].rect, selForce[i].isActive ? DARKGRAY : BLACK);
                    DrawRectangleLinesEx(selForce[i].rect, 2, selForce[i].isActive ? SKYBLUE : GRAY);
                    DrawTextEx(font, selForce[i].text, Vector2{ selForce[i].rect.x + 6.0f, selForce[i].rect.y + 2.0f }, 15, 1, WHITE);

                    DrawTextEx(font, TextFormat("A%d", i + 1), Vector2{ playAreaRight + 150.0f, selAngle[i].rect.y + 4.0f }, 15, 1, YELLOW);
                    DrawRectangleRec(selAngle[i].rect, selAngle[i].isActive ? DARKGRAY : BLACK);
                    DrawRectangleLinesEx(selAngle[i].rect, 2, selAngle[i].isActive ? SKYBLUE : GRAY);
                    DrawTextEx(font, selAngle[i].text, Vector2{ selAngle[i].rect.x + 6.0f, selAngle[i].rect.y + 2.0f }, 15, 1, WHITE);
                }
            }
            else if (selE->type == TYPE_TABLE)
            {
                DrawTextEx(font, "Height(m)", Vector2{ playAreaRight + 20.0f, selTableHeight.rect.y + 4.0f }, 15, 1, YELLOW);
                DrawRectangleRec(selTableHeight.rect, selTableHeight.isActive ? DARKGRAY : BLACK);
                DrawRectangleLinesEx(selTableHeight.rect, 2, selTableHeight.isActive ? SKYBLUE : GRAY);
                DrawTextEx(font, selTableHeight.text, Vector2{ selTableHeight.rect.x + 6.0f, selTableHeight.rect.y + 2.0f }, 15, 1, WHITE);
            }
            else if (selE->type == TYPE_BOARD)
            {
                DrawTextEx(font, "Angle(deg)", Vector2{ playAreaRight + 20.0f, selBoardAngle.rect.y + 4.0f }, 15, 1, YELLOW);
                DrawRectangleRec(selBoardAngle.rect, selBoardAngle.isActive ? DARKGRAY : BLACK);
                DrawRectangleLinesEx(selBoardAngle.rect, 2, selBoardAngle.isActive ? SKYBLUE : GRAY);
                DrawTextEx(font, selBoardAngle.text, Vector2{ selBoardAngle.rect.x + 6.0f, selBoardAngle.rect.y + 2.0f }, 15, 1, WHITE);

                DrawTextEx(font, "Length(m)", Vector2{ playAreaRight + 20.0f, selBoardLen.rect.y + 4.0f }, 15, 1, YELLOW);
                DrawRectangleRec(selBoardLen.rect, selBoardLen.isActive ? DARKGRAY : BLACK);
                DrawRectangleLinesEx(selBoardLen.rect, 2, selBoardLen.isActive ? SKYBLUE : GRAY);
                DrawTextEx(font, selBoardLen.text, Vector2{ selBoardLen.rect.x + 6.0f, selBoardLen.rect.y + 2.0f }, 15, 1, WHITE);

                DrawTextEx(font, "Friction", Vector2{ playAreaRight + 20.0f, selBoardMu.rect.y + 4.0f }, 15, 1, YELLOW);
                DrawRectangleRec(selBoardMu.rect, selBoardMu.isActive ? DARKGRAY : BLACK);
                DrawRectangleLinesEx(selBoardMu.rect, 2, selBoardMu.isActive ? SKYBLUE : GRAY);
                DrawTextEx(font, selBoardMu.text, Vector2{ selBoardMu.rect.x + 6.0f, selBoardMu.rect.y + 2.0f }, 15, 1, WHITE);
            }
        }
    }
    else if (selectedRopeId > 0)
    {
        Rope* selR = FindRopeById(selectedRopeId);
        InputBox* ropeBoxes[2] = { &selRopeLen, &selRopeStick };
        for (int bi = 0; bi < 2; bi++) {
            InputBox& rb = *ropeBoxes[bi];
            DrawTextEx(font, rb.label, Vector2{ playAreaRight + 20.0f, rb.rect.y + 4.0f }, 15, 1, YELLOW);
            DrawRectangleRec(rb.rect, rb.isActive ? DARKGRAY : BLACK);
            DrawRectangleLinesEx(rb.rect, 2, rb.isActive ? SKYBLUE : GRAY);
            DrawTextEx(font, rb.text, Vector2{ rb.rect.x + 6.0f, rb.rect.y + 2.0f }, 15, 1, WHITE);
        }
        if (selR) {
            DrawTextEx(font, TextFormat("%d nodes  %.2fm", (int)selR->pos.size(), selR->length),
                Vector2{ playAreaRight + 20.0f, selRopeStick.rect.y + 32.0f }, 15, 1, LIGHTGRAY);
            DrawTextEx(font, selR->active ? "Hooked to meter / rope" : "Held: drag an end",
                Vector2{ playAreaRight + 20.0f, selRopeStick.rect.y + 54.0f }, 15, 1, selR->active ? GREEN : ORANGE);
            DrawTextEx(font, "onto a meter or rope end",
                Vector2{ playAreaRight + 20.0f, selRopeStick.rect.y + 74.0f }, 15, 1, LIGHTGRAY);
        }
    }
    else if (selectedHookId > 0)
    {
        HookWeight* selH = FindHookById(selectedHookId);
        DrawTextEx(font, "Mass(kg)", Vector2{ playAreaRight + 20.0f, selHookMass.rect.y + 4.0f }, 15, 1, YELLOW);
        DrawRectangleRec(selHookMass.rect, selHookMass.isActive ? DARKGRAY : BLACK);
        DrawRectangleLinesEx(selHookMass.rect, 2, selHookMass.isActive ? SKYBLUE : GRAY);
        DrawTextEx(font, selHookMass.text, Vector2{ selHookMass.rect.x + 6.0f, selHookMass.rect.y + 2.0f }, 15, 1, WHITE);
        if (selH) {
            if (selH->ropeId != -1) {
                DrawTextEx(font, TextFormat("On rope, slides (%.0f%%)", selH->u * 100.0f),
                    Vector2{ playAreaRight + 20.0f, selHookMass.rect.y + 32.0f }, 15, 1, GREEN);
            }
            else {
                DrawTextEx(font, "Free (drop on a rope)",
                    Vector2{ playAreaRight + 20.0f, selHookMass.rect.y + 32.0f }, 15, 1, ORANGE);
            }
        }
    }
    else if (selectedSpringIdx != -1 && selectedSpringIdx < springs.size())
    {
        InputBox* springBoxes[3] = { &selK, &selL0, &selDamp };
        for (int bi = 0; bi < 3; bi++) {
            InputBox& sb = *springBoxes[bi];
            DrawTextEx(font, sb.label, Vector2{ playAreaRight + 20.0f, sb.rect.y + 4.0f }, 15, 1, YELLOW);
            DrawRectangleRec(sb.rect, sb.isActive ? DARKGRAY : BLACK);
            DrawRectangleLinesEx(sb.rect, 2, sb.isActive ? SKYBLUE : GRAY);
            DrawTextEx(font, sb.text, Vector2{ sb.rect.x + 6.0f, sb.rect.y + 2.0f }, 15, 1, WHITE);
        }
    }
    else
    {
        DrawTextEx(font, "Nothing selected", Vector2{ playAreaRight + 30, selBaseY + 22 }, 18, 2, LIGHTGRAY);
        DrawTextEx(font, "Click objects to edit", Vector2{ playAreaRight + 30, selBaseY + 48 }, 15, 2, DARKGRAY);
    }

    Rectangle btnApply = Rectangle{ playAreaRight + 10.0f,  scrH - 42.0f, 125.0f, 32.0f };
    Rectangle btnDelete = Rectangle{ playAreaRight + 145.0f, scrH - 42.0f, 125.0f, 32.0f };
    if (selectedEntityId != -1 || selectedSpringIdx != -1 || selectedRopeId > 0 || selectedHookId > 0) {
        DrawRectangleRec(btnApply, CheckCollisionPointRec(mouse, btnApply) ? GREEN : DARKGREEN);
        DrawTextEx(font, "Apply", Vector2{ btnApply.x + 40, btnApply.y + 6 }, 18, 2, WHITE);
    }
    DrawRectangleRec(btnDelete, CheckCollisionPointRec(mouse, btnDelete) ? RED : MAROON);
    DrawTextEx(font, "Delete", Vector2{ btnDelete.x + 38, btnDelete.y + 6 }, 18, 2, WHITE);
}
