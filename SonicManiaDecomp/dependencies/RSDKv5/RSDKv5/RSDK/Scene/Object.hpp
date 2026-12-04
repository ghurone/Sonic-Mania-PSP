#ifndef OBJECT_H
#define OBJECT_H

#if RETRO_USE_MOD_LOADER
#include <functional>
#endif

namespace RSDK
{

#define RSDK_SIGNATURE_OBJ (0x4A424F) // "OBJ"

#define OBJECT_COUNT (0x400)

// 0x800 scene objects, 0x40 reserved ones, and 0x100 spare slots for creation
#define RESERVE_ENTITY_COUNT (0x40)
#define TEMPENTITY_COUNT     (0x100)
#define SCENEENTITY_COUNT    (0x800)
#define ENTITY_COUNT         (RESERVE_ENTITY_COUNT + SCENEENTITY_COUNT + TEMPENTITY_COUNT)
#define TEMPENTITY_START     (ENTITY_COUNT - TEMPENTITY_COUNT)

#define TYPE_COUNT        (0x100)
#define EDITABLEVAR_COUNT (0x100)
#define TYPEGROUP_COUNT   (0x104)

#define FOREACH_STACK_COUNT (0x400)

// Used for DefaultObject & DevOutput
#define RSDK_THIS(class) Entity##class *self = (Entity##class *)sceneInfo.entity

enum StaticVariableTypes {
    SVAR_UINT8,
    SVAR_UINT16,
    SVAR_UINT32,
    SVAR_INT8,
    SVAR_INT16,
    SVAR_INT32,
    SVAR_BOOL,
    SVAR_POINTER,
    SVAR_VECTOR2,
    SVAR_STRING,
    SVAR_ANIMATOR,
    SVAR_HITBOX,
    SVAR_SPRITEFRAME,
};

enum TypeGroups {
    GROUP_ALL = 0,

    GROUP_CUSTOM0 = TYPE_COUNT,
    GROUP_CUSTOM1,
    GROUP_CUSTOM2,
    GROUP_CUSTOM3,
};

enum VariableTypes {
    VAR_UINT8,
    VAR_UINT16,
    VAR_UINT32,
    VAR_INT8,
    VAR_INT16,
    VAR_INT32,
    VAR_ENUM,
    VAR_BOOL,
    VAR_STRING,
    VAR_VECTOR2,
    VAR_FLOAT, // Not actually used in Sonic Mania so it's just an assumption, but this is the only thing that'd fit the 32 bit limit and make sense
    VAR_COLOR,
};

enum ActiveFlags {
    ACTIVE_NEVER,   // never update
    ACTIVE_ALWAYS,  // always update (even if paused/frozen)
    ACTIVE_NORMAL,  // always update (unless paused/frozen)
    ACTIVE_PAUSED,  // update only when paused/frozen
    ACTIVE_BOUNDS,  // update if in x & y bounds
    ACTIVE_XBOUNDS, // update only if in x bounds (y bounds dont matter)
    ACTIVE_YBOUNDS, // update only if in y bounds (x bounds dont matter)
    ACTIVE_RBOUNDS, // update based on radius boundaries (updateRange.x == radius)

    // Not really even a real active value, but some objects set their active states to this so here it is I suppose
    ACTIVE_DISABLED = 0xFF,
};

enum DefaultObjects {
    TYPE_DEFAULTOBJECT = 0,
#if RETRO_REV02
    TYPE_DEVOUTPUT,
#endif

    TYPE_DEFAULT_COUNT, // max
};

struct Object {
    int16 classID;
    uint8 active;
};

struct Entity {
#if RETRO_REV0U
    // used for languages such as beeflang that always have vfTables in classes
    void *vfTable;
#endif
    Vector2 position;
    Vector2 scale;
    Vector2 velocity;
    Vector2 updateRange;
    int32 angle;
    int32 alpha;
    int32 rotation;
    int32 groundVel;
    int32 zdepth;
    uint16 group;
    uint16 classID;
    bool32 inRange;
    bool32 isPermanent;
    bool32 tileCollisions;
    bool32 interaction;
    bool32 onGround;
    uint8 active;
#if RETRO_REV02
    uint8 filter;
#endif
    uint8 direction;
    uint8 drawGroup;
    uint8 collisionLayers;
    uint8 collisionPlane;
    uint8 collisionMode;
    uint8 drawFX;
    uint8 inkEffect;
    uint8 visible;
    uint8 onScreen;
};

struct EntityBase : Entity {
    void *data[0x100];
#if RETRO_REV0U
    void *unknown;
#endif
};

struct ObjectClass {
    RETRO_HASH_MD5(hash);

    // Events
#if RETRO_USE_MOD_LOADER // using std::function makes it easier to use stuff like lambdas
    std::function<void()> update;
    std::function<void()> lateUpdate;
    std::function<void()> staticUpdate;
    std::function<void()> draw;
    std::function<void(void *)> create;
    std::function<void()> stageLoad;
    std::function<void()> editorLoad;
    std::function<void()> editorDraw;
    std::function<void()> serialize;
#if RETRO_REV0U
    std::function<void(Object *)> staticLoad;
#endif
#else
    void (*update)();
    void (*lateUpdate)();
    void (*staticUpdate)();
    void (*draw)();
    void (*create)(void *);
    void (*stageLoad)();
    void (*editorLoad)();
    void (*editorDraw)();
    void (*serialize)();
#if RETRO_REV0U
    void (*staticLoad)(Object *);
#endif
#endif

    // Classes
    Object **staticVars;
    int32 entityClassSize;
    int32 staticClassSize;

#if RETRO_USE_MOD_LOADER
    ObjectClass *inherited;
#endif

#if !RETRO_USE_ORIGINAL_CODE
    const char *name; // for debugging purposes
#endif
};

struct EditableVarInfo {
    RETRO_HASH_MD5(hash);
    int32 offset;
    int32 active;
    uint8 type;
};

struct ForeachStackInfo {
    int32 id;
};

#if RETRO_PLATFORM == RETRO_PSP && PSP_MEM_SAVING
// PSP-1000 build: the groups are lists through one shared node pool instead of an ENTITY_COUNT array each (1.2MB for
// 0x104 groups, nearly all of it unused: an entity is in at most 3 groups). Same members, same order.
#define TYPEGROUP_NODE_COUNT (ENTITY_COUNT * 3)
#define TYPEGROUP_NODE_NONE  (0xFFFF)
struct TypeGroupList {
    int32 entryCount;
    uint16 head, tail; // nodes (TYPEGROUP_NODE_NONE: empty)
};
extern uint16 typeGroupNodeEntity[TYPEGROUP_NODE_COUNT];
extern uint16 typeGroupNodeNext[TYPEGROUP_NODE_COUNT];
extern int32 typeGroupNodeCount;
#else
struct TypeGroupList {
    uint16 entries[ENTITY_COUNT];
    int32 entryCount;
};
#endif

extern ObjectClass objectClassList[OBJECT_COUNT];
extern int32 objectClassCount;

// Loaded Global Objects
extern int32 globalObjectCount;
extern int32 globalObjectIDs[OBJECT_COUNT];

// Loaded Stage Objects (includes Globals if "loadGlobals" is enabled)
extern int32 stageObjectIDs[OBJECT_COUNT];

extern EntityBase objectEntityList[ENTITY_COUNT];

#if RETRO_PLATFORM == RETRO_PSP
// ProcessObjects' 2nd/3rd passes used to walk all ENTITY_COUNT (~1.1KB each) entities, a cache miss per slot on
// hardware. Instead they walk this compact per-slot table and only touch flagged entities:
//   PSP_SLOT_INRANGE : entity was in range this frame (or was copied in-range) -> typeGroups/lateUpdate candidate
//   PSP_SLOT_ONSCREEN: entity->onScreen may be non-zero and must be cleared
enum { PSP_SLOT_INRANGE = 1, PSP_SLOT_ONSCREEN = 2 };
extern uint8 pspSlotFlags[ENTITY_COUNT];

// entities only gain inRange/onScreen through the engine passes, the draw lists, or a whole-entity copy
inline void PSPMarkEntitySlot(void *entity)
{
    if ((uint8 *)entity >= (uint8 *)objectEntityList && (uint8 *)entity < (uint8 *)&objectEntityList[ENTITY_COUNT]) {
        EntityBase *e = (EntityBase *)entity;
        int32 slot    = (int32)(e - objectEntityList);
        if (e->inRange)
            pspSlotFlags[slot] |= PSP_SLOT_INRANGE;
        if (e->onScreen)
            pspSlotFlags[slot] |= PSP_SLOT_ONSCREEN;
    }
}
#endif

extern EditableVarInfo *editableVarList;
extern int32 editableVarCount;

extern ForeachStackInfo foreachStackList[FOREACH_STACK_COUNT];
extern ForeachStackInfo *foreachStackPtr;

extern TypeGroupList typeGroups[TYPEGROUP_COUNT];

// empties every group / appends entity e to group g (in order)
inline void ClearTypeGroups()
{
#if RETRO_PLATFORM == RETRO_PSP && PSP_MEM_SAVING
    for (int32 i = 0; i < TYPEGROUP_COUNT; ++i) {
        typeGroups[i].entryCount = 0;
        typeGroups[i].head = typeGroups[i].tail = TYPEGROUP_NODE_NONE;
    }
    typeGroupNodeCount = 0;
#else
    for (int32 i = 0; i < TYPEGROUP_COUNT; ++i) typeGroups[i].entryCount = 0;
#endif
}

inline void AddToTypeGroup(uint16 g, uint16 e)
{
#if RETRO_PLATFORM == RETRO_PSP && PSP_MEM_SAVING
    if (typeGroupNodeCount >= TYPEGROUP_NODE_COUNT)
        return; // (can't happen: at most 3 groups per entity)
    uint16 node              = (uint16)typeGroupNodeCount++;
    typeGroupNodeEntity[node] = e;
    typeGroupNodeNext[node]   = TYPEGROUP_NODE_NONE;
    TypeGroupList *list      = &typeGroups[g];
    if (list->tail == TYPEGROUP_NODE_NONE)
        list->head = node;
    else
        typeGroupNodeNext[list->tail] = node;
    list->tail = node;
    ++list->entryCount;
#else
    typeGroups[g].entries[typeGroups[g].entryCount++] = e;
#endif
}

extern bool32 validDraw;

#if RETRO_REV0U
void RegisterObject(Object **staticVars, const char *name, uint32 entityClassSize, uint32 staticClassSize, void (*update)(), void (*lateUpdate)(),
                    void (*staticUpdate)(), void (*draw)(), void (*create)(void *), void (*stageLoad)(), void (*editorLoad)(), void (*editorDraw)(),
                    void (*serialize)(), void (*staticLoad)(Object *));

#if RETRO_USE_MOD_LOADER
void RegisterObject_STD(Object **staticVars, const char *name, uint32 entityClassSize, uint32 staticClassSize, std::function<void()> update,
                        std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
                        std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
                        std::function<void()> editorDraw, std::function<void()> serialize, std::function<void(Object *)> staticLoad);
#endif
#else
void RegisterObject(Object **staticVars, const char *name, uint32 entityClassSize, uint32 staticClassSize, void (*update)(), void (*lateUpdate)(),
                    void (*staticUpdate)(), void (*draw)(), void (*create)(void *), void (*stageLoad)(), void (*editorLoad)(), void (*editorDraw)(),
                    void (*serialize)());

#if RETRO_USE_MOD_LOADER
void RegisterObject_STD(Object **staticVars, const char *name, uint32 entityClassSize, uint32 staticClassSize, std::function<void()> update,
                        std::function<void()> lateUpdate, std::function<void()> staticUpdate, std::function<void()> draw,
                        std::function<void(void *)> create, std::function<void()> stageLoad, std::function<void()> editorLoad,
                        std::function<void()> editorDraw, std::function<void()> serialize);
#endif
#endif

#if RETRO_REV02 || RETRO_USE_MOD_LOADER
void RegisterStaticVariables(void **varClass, const char *name, uint32 classSize);
#endif

void LoadStaticVariables(uint8 *classPtr, uint32 *hash, int32 readOffset);

#define RSDK_EDITABLE_VAR(object, type, var) RSDK.SetEditableVar(type, #var, (uint8)object->classID, offsetof(Entity##object, var))

// Bug Details(?):
// classID isn't used AND is a uint8, how strange
// assuming classID would be used in-editor (it is in RetroED2, but not sure about official RSDK SDK)
// not sure why it's a uint8, given the original value is a uint16, so there's some small warnings about that
inline void SetEditableVar(uint8 type, const char *name, uint8 classID, int32 offset)
{
    if (editableVarCount < EDITABLEVAR_COUNT - 1) {
        EditableVarInfo *var = &editableVarList[editableVarCount];

        GEN_HASH_MD5(name, var->hash);
        var->type   = type;
        var->offset = offset;
        var->active = true;

        editableVarCount++;
    }
}

inline void SetActiveVariable(int32 classID, const char *name)
{
    // Editor-Only function
}
inline void AddEnumVariable(const char *name)
{
    // Editor-Only function
}

void InitObjects();
void ProcessObjects();
void ProcessPausedObjects();
void ProcessFrozenObjects();
void ProcessObjectDrawLists();

uint16 FindObject(const char *name);

inline Entity *GetEntity(uint16 slot) { return &objectEntityList[slot < ENTITY_COUNT ? slot : (ENTITY_COUNT - 1)]; }
inline int32 GetEntitySlot(EntityBase *entity) { return (int32)((uint32)(entity - objectEntityList) < ENTITY_COUNT ? entity - objectEntityList : 0); }
int32 GetEntityCount(uint16 classID, bool32 isActive);

void ResetEntity(Entity *entity, uint16 classID, void *data);
void ResetEntitySlot(uint16 slot, uint16 classID, void *data);
Entity *CreateEntity(uint16 classID, void *data, int32 x, int32 y);

inline void CopyEntity(void *destEntity, void *srcEntity, bool32 clearSrcEntity)
{
    if (destEntity && srcEntity) {
        memcpy(destEntity, srcEntity, sizeof(EntityBase));
#if RETRO_PLATFORM == RETRO_PSP
        PSPMarkEntitySlot(destEntity);
#endif

        if (clearSrcEntity)
            memset(srcEntity, 0, sizeof(EntityBase));
    }
}

bool32 GetActiveEntities(uint16 group, Entity **entity);
bool32 GetAllEntities(uint16 classID, Entity **entity);

inline void BreakForeachLoop() { --foreachStackPtr; }

// CheckPosOnScreen but if range is NULL it'll use entity->updateRange
bool32 CheckOnScreen(Entity *entity, Vector2 *range);
// Checks if a position is on screen & within range
bool32 CheckPosOnScreen(Vector2 *position, Vector2 *range);

void ClearStageObjects();

#if RETRO_REV0U
#include "Legacy/ObjectLegacy.hpp"
#endif

} // namespace RSDK

#endif // !OBJECT_H
