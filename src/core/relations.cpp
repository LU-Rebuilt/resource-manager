#include "relations.h"
#include "columns.h"

#include <QRegularExpression>
#include <QStringList>
#include <algorithm>
#include <set>

namespace resource_manager {

namespace {
const QString kNotThere = ": not there";
}

const std::vector<Relation>& relations() {
    static const std::vector<Relation> list = {
        {"Activities", "optionalCostLOT", "Objects", "id"},
        {"BrickIDTable", "NDObjectID", "Objects", "id"},
        {"CelebrationParameters", "cameraPathLOT", "Objects", "id"},
        {"ComponentsRegistry", "id", "Objects", "id"},
        {"CurrencyDenominations", "objectid", "Objects", "id"},
        {"InventoryComponent", "itemid", "Objects", "id"},
        {"ItemComponent", "currencyLOT", "Objects", "id"},
        {"ItemComponent", "commendationLOT", "Objects", "id"},
        {"LUPExhibitModelData", "LOT", "Objects", "id"},
        {"LootTable", "itemid", "Objects", "id"},
        {"MissionEmail", "attachmentLOT", "Objects", "id"},
        {"Missions", "offer_objectID", "Objects", "id"},
        {"Missions", "target_objectID", "Objects", "id"},
        {"Missions", "reward_item1", "Objects", "id"},
        {"Missions", "reward_item2", "Objects", "id"},
        {"Missions", "reward_item3", "Objects", "id"},
        {"Missions", "reward_item4", "Objects", "id"},
        {"Missions", "reward_item1_repeatable", "Objects", "id"},
        {"Missions", "reward_item2_repeatable", "Objects", "id"},
        {"Missions", "reward_item3_repeatable", "Objects", "id"},
        {"Missions", "reward_item4_repeatable", "Objects", "id"},
        {"ModularBuildComponent", "createdLOT", "Objects", "id"},
        {"NpcIcons", "LOT", "Objects", "id"},
        {"NpcIcons", "compositeLOTMultiMission", "Objects", "id"},
        {"NpcIcons", "compositeLOTMultiMissionVentor", "Objects", "id"},
        {"ObjectSkills", "objectTemplate", "Objects", "id"},
        {"RebuildSections", "objectID", "Objects", "id"},
        {"RewardCodes", "attachmentLOT", "Objects", "id"},
        {"TamingBuildPuzzles", "PuzzleModelLot", "Objects", "id"},
        {"TamingBuildPuzzles", "NPCLot", "Objects", "id"},
        {"WhatsCoolItemSpotlight", "itemID", "Objects", "id"},
        {"mapIcon", "LOT", "Objects", "id"},
        {"CelebrationParameters", "iconID", "Icons", "IconID"},
        {"ItemSets", "kitImage", "Icons", "IconID"},
        {"MissionTasks", "IconID", "Icons", "IconID"},
        {"MissionTasks", "largeTaskIconID", "Icons", "IconID"},
        {"MissionText", "IconID", "Icons", "IconID"},
        {"MissionText", "turnInIconID", "Icons", "IconID"},
        {"Missions", "missionIconID", "Icons", "IconID"},
        {"Preconditions", "iconID", "Icons", "IconID"},
        {"RenderComponent", "IconID", "Icons", "IconID"},
        {"SkillBehavior", "skillIcon", "Icons", "IconID"},
        {"WhatsCoolNewsAndTips", "iconID", "Icons", "IconID"},
        {"mapIcon", "iconID", "NpcIcons", "id"},
        {"MissionEmail", "missionID", "Missions", "id"},
        {"MissionNPCComponent", "missionID", "Missions", "id"},
        {"MissionTasks", "id", "Missions", "id"},
        {"MissionText", "id", "Missions", "id"},
        {"CollectibleComponent", "requirement_mission", "Missions", "id"},
        {"ItemSetSkills", "SkillID", "SkillBehavior", "skillID"},
        {"ObjectSkills", "skillID", "SkillBehavior", "skillID"},
        {"BehaviorParameter", "behaviorID", "BehaviorTemplate", "behaviorID"},
        {"SkillBehavior", "behaviorID", "BehaviorTemplate", "behaviorID"},
        {"BehaviorTemplate", "templateID", "BehaviorTemplateName", "templateID"},
        {"BaseCombatAIComponent", "tetherEffectID", "BehaviorEffect", "effectID"},
        {"BehaviorTemplate", "effectID", "BehaviorEffect", "effectID"},
        {"BuffParameters", "EffectID", "BehaviorEffect", "effectID"},
        {"ModuleComponent", "assembledEffectID", "BehaviorEffect", "effectID"},
        {"SkillBehavior", "oomBehaviorEffectID", "BehaviorEffect", "effectID"},
        {"RenderComponent", "effect1", "BehaviorEffect", "effectID"},
        {"RenderComponent", "effect2", "BehaviorEffect", "effectID"},
        {"RenderComponent", "effect3", "BehaviorEffect", "effectID"},
        {"RenderComponent", "effect4", "BehaviorEffect", "effectID"},
        {"RenderComponent", "effect5", "BehaviorEffect", "effectID"},
        {"RenderComponent", "effect6", "BehaviorEffect", "effectID"},
        {"ActivityRewards", "LootMatrixIndex", "LootMatrixIndex", "LootMatrixIndex"},
        {"DestructibleComponent", "LootMatrixIndex", "LootMatrixIndex", "LootMatrixIndex"},
        {"LootMatrix", "LootMatrixIndex", "LootMatrixIndex", "LootMatrixIndex"},
        {"PackageComponent", "LootMatrixIndex", "LootMatrixIndex", "LootMatrixIndex"},
        {"VendorComponent", "LootMatrixIndex", "LootMatrixIndex", "LootMatrixIndex"},
        {"SmashableComponent", "LootMatrixIndex", "LootMatrixIndex", "LootMatrixIndex"},
        {"SmashableChain", "lootMatrixID", "LootMatrixIndex", "LootMatrixIndex"},
        {"LootMatrix", "LootTableIndex", "LootTableIndex", "LootTableIndex"},
        {"LootTable", "LootTableIndex", "LootTableIndex", "LootTableIndex"},
        {"LootMatrix", "RarityTableIndex", "RarityTableIndex", "RarityTableIndex"},
        {"RarityTable", "RarityTableIndex", "RarityTableIndex", "RarityTableIndex"},
        {"SmashableChain", "rarityTableIndex", "RarityTableIndex", "RarityTableIndex"},
        {"DestructibleComponent", "CurrencyIndex", "CurrencyTable", "currencyIndex"},
        {"ActivityRewards", "CurrencyIndex", "CurrencyTable", "currencyIndex"},
        {"SmashableChain", "currencyIndex", "CurrencyTable", "currencyIndex"},
        {"CurrencyIndex", "CurrencyIndex", "CurrencyTable", "currencyIndex"},  // older clients: its name
        {"ActivityRewards", "objectTemplate", "Activities", "ActivityID"},
        {"ActivityText", "activityID", "Activities", "ActivityID"},
        {"RebuildComponent", "activityID", "Activities", "ActivityID"},
        {"Animations", "animationGroupID", "AnimationIndex", "animationGroupID"},
        {"Activities", "instanceMapID", "ZoneTable", "zoneID"},
        {"LUPZoneIDs", "zoneID", "ZoneTable", "zoneID"},
        {"PropertyEntranceComponent", "mapID", "ZoneTable", "zoneID"},
        {"PropertyTemplate", "mapID", "ZoneTable", "zoneID"},
        {"PropertyTemplate", "vendorMapID", "ZoneTable", "zoneID"},
        {"ZoneSummary", "zoneID", "ZoneTable", "zoneID"},
        {"ZoneLoadingTips", "zoneid", "ZoneTable", "zoneID"},
        {"RocketLaunchpadControlComponent", "targetZone", "ZoneTable", "zoneID"},
        {"RocketLaunchpadControlComponent", "defaultZoneID", "ZoneTable", "zoneID"},
        {"BuffParameters", "BuffID", "BuffDefinitions", "ID"},
        {"Missions", "reward_emote", "Emotes", "id"},
        {"SpeedchatMenu", "emoteId", "Emotes", "id"},
        {"RebuildSections", "rebuildID", "RebuildComponent", "id"},
        {"RenderComponent", "shader_id", "mapShaders", "id"},
        {"BehaviorEffect", "motionID", "MotionFX", "id"},
        {"BehaviorEffect", "trailID", "TrailEffects", "trailID"},
        {"BaseCombatAIComponent", "combatRole", "AICombatRoles", "id"},
        {"ItemComponent", "offsetGroupID", "AccessoryDefaultLoc", "GroupID"},
        {"PossessableComponent", "controlSchemeID", "ControlSchemes", "control_scheme"},
        {"DestructibleComponent", "faction", "Factions", "faction"},
        // More of them in conditional_relations(). A flag can also be named in scripts and zones
        {"Missions", "UIPrereqID", "PlayerFlags", "id"},
        {"ItemComponent", "reqFlagID", "PlayerFlags", "id"},
        {"LootMatrix", "flagID", "PlayerFlags", "id"},
        {"Activities", "CommunityActivityFlagID", "PlayerFlags", "id"},  // empty since 1.9
        {"PetComponent", "playerFlag", "PlayerFlags", "id"},  // up to 1.4
        // Columns that only older clients have
        {"Missions", "requirement_mission", "Missions", "id"},  // prereqMissionID since 0.185
        {"RenderComponent", "animationGroupID", "AnimationIndex", "animationGroupID"},  // animationGroupIDs since 0.185
        {"XrefPet2PropertyPet", "realPetLOT", "Objects", "id"},
        {"XrefPet2PropertyPet", "propertyPetLOT", "Objects", "id"},
        {"BehaviorParameter", "_internalSkillID", "SkillBehavior", "skillID"},
        // Sounds of an animation: "name,seconds", or the number of an effect instead of the name
        {"Animations", "sound1", "BehaviorEffect", "effectID", true},
        {"Animations", "sound2", "BehaviorEffect", "effectID", true},
        {"Animations", "sound3", "BehaviorEffect", "effectID", true},
        {"Animations", "sound4", "BehaviorEffect", "effectID", true},
        {"Animations", "sound5", "BehaviorEffect", "effectID", true},
    };
    return list;
}

const Relation* relation_of(const std::string& table, const std::string& column) {
    for (const Relation& r : relations())
        if (table == r.table && column == r.column) return &r;
    return nullptr;
}

std::string number_of(const Relation& r) {
    const std::string column = DbManager::quoted(r.table, r.column);
    return r.first ? "CAST(" + column + " AS INTEGER)" : column;
}

// Each line was checked in every client from 0.179.12 to 1.10.64 by comparing the numbers, and against
// what the 1.10.64 client does with them. Left out: columns the client does not read for that kind,
// though some rows have a number there (the target of taskType 12, 17 and 24, conditions 11, 13, 19
// and 20), and those that name nothing with a table of its own here (teams and levels).
const std::vector<ConditionalRelation>& conditional_relations() {
    static const std::vector<ConditionalRelation> list = {
        // 7, 13, 19 and 29 occur in other versions only, and the client does not compare the target of 19.
        // That 25 names models is seen from the data of older versions; in 1.10.64 it is empty
        {"MissionTasks", "target", "taskType", {0, 1, 3, 4, 5, 7, 9, 10, 11, 13, 15, 19, 22, 25}, "Objects", "id"},
        {"MissionTasks", "target", "taskType", {2}, "Activities", "ActivityID"},
        {"MissionTasks", "target", "taskType", {14}, "Activities", "ActivityID", false, "Objects", "id"},  // the object: four tasks of 1.4.49
        {"MissionTasks", "target", "taskType", {16}, "Missions", "id"},
        {"MissionTasks", "target", "taskType", {21}, "SkillBehavior", "skillID"},
        // Customizing a car: the client only compares the number. The one such task with a target, in
        // 0.179, most likely names who gives the mission; it is no zone in any version
        {"MissionTasks", "target", "taskType", {23}, "Objects", "id", false, nullptr, nullptr, "taskParam1", {6}},
        {"MissionTasks", "target", "taskType", {23, 29, 30}, "ZoneTable", "zoneID"},
        // Donating counts any brick unless taskParam1 is 1; all rows have 0, and 9999 as a target that is not read
        {"MissionTasks", "target", "taskType", {32}, "Objects", "id", false, nullptr, nullptr, "taskParam1", {1}},
        {"MissionTasks", "targetGroup", "taskType", {32}, "Objects", "id", true, nullptr, nullptr, "taskParam1", {1}},
        {"MissionTasks", "targetGroup", "taskType", {0, 1, 3, 10, 11, 15, 22, 25}, "Objects", "id", true},
        // Quick Builds that share an activity with others are named by their object
        {"MissionTasks", "targetGroup", "taskType", {2}, "Activities", "ActivityID", true, "Objects", "id"},
        {"MissionTasks", "targetGroup", "taskType", {16}, "Missions", "id", true},
        {"MissionTasks", "targetGroup", "taskType", {21}, "SkillBehavior", "skillID", true},
        {"MissionTasks", "targetGroup", "taskType", {30}, "ZoneTable", "zoneID", true},
        {"MissionTasks", "targetGroup", "taskType", {23}, "Missions", "id", true, nullptr, nullptr, "taskParam1", {4, 5}},
        {"MissionTasks", "targetGroup", "taskType", {23}, "ZoneTable", "zoneID", true, nullptr, nullptr, "taskParam1", {10, 11, 12, 13, 14, 15, 16}},
        {"MissionTasks", "targetGroup", "taskType", {23}, "Objects", "id", true, nullptr, nullptr, "taskParam1", {17}},
        // Only here: target has the object that sets the flags, or repeats one of them, see Numbers::change()
        {"MissionTasks", "targetGroup", "taskType", {24}, "PlayerFlags", "id", true},
        {"MissionTasks", "taskParam1", "taskType", {5}, "Emotes", "id", true},
        {"MissionTasks", "taskParam1", "taskType", {10}, "SkillBehavior", "skillID", true},
        {"Preconditions", "targetLOT", "type", {0, 1, 2, 3, 10}, "Objects", "id", true},
        {"Preconditions", "targetLOT", "type", {4, 5, 6, 7, 21}, "Missions", "id", true},
        {"Preconditions", "targetLOT", "type", {9, 23}, "PlayerFlags", "id", true},
        {"Rewards", "value", "RewardType", {0}, "Objects", "id"},
        {"DeletionRestrictions", "ids", "checkType", {0}, "Objects", "id", true},
        // From the data: the client creates nothing for such a row and gives this part to the player itself
        {"ComponentsRegistry", "component_id", "component_type", {57}, "Preconditions", "id"},
    };
    return list;
}

Cell cells_of(const RowValues& row) {
    return [&row](const std::string& column) {
        for (const auto& [name, value] : row)
            if (name == column) return value;
        return QVariant();
    };
}

Cell cells_of(DbManager& db, sqlite3_stmt* s, const std::vector<std::string>& columns, int first) {
    return [&db, s, &columns, first](const std::string& column) {
        const auto it = std::find(columns.begin(), columns.end(), column);
        return it == columns.end() ? QVariant() : db.value(s, first + static_cast<int>(it - columns.begin()));
    };
}

bool applies(const ConditionalRelation& r, const Cell& cell) {
    auto one_of = [&](const char* column, const std::vector<int>& values) {
        const QVariant v = cell(column);
        bool number = false;
        const int n = v.isValid() ? v.toString().trimmed().toInt(&number) : 0;
        return number && std::find(values.begin(), values.end(), n) != values.end();
    };
    return one_of(r.by, r.is) && (!r.by2 || one_of(r.by2, r.is2));
}

const ConditionalRelation* conditional_relation_of(const std::string& table, const std::string& column, const Cell& cell) {
    if (!cell) return nullptr;
    for (const ConditionalRelation& r : conditional_relations())
        if (table == r.table && column == r.column && applies(r, cell)) return &r;
    return nullptr;
}

bool counts(const ConditionalRelation& r, const Cell& cell) {
    return applies(r, cell) && conditional_relation_of(r.table, r.column, cell) == &r;
}

std::optional<Target> target_of(const std::string& table, const std::string& column, const Cell& cell) {
    if (const Relation* r = relation_of(table, column)) return Target{r->parent, r->parent_column, r->first, nullptr, nullptr, r->first};
    if (const ConditionalRelation* r = conditional_relation_of(table, column, cell); r) return Target{r->parent, r->parent_column, r->list, r->also, r->also_column};
    if (cell && table == "ComponentsRegistry" && column == "component_id")
        if (const QVariant type = cell("component_type"); type.isValid())
            if (const ComponentType* c = component_type(type.toInt()); c && *c->table) return Target{c->table, c->key};
    return {};
}

std::vector<qlonglong> numbers_in(const QVariant& value) {
    std::vector<qlonglong> out;
    auto add = [&](qlonglong n) { if (n > 0) out.push_back(n); };
    if (value.typeId() != QMetaType::QString) {
        if (value.isValid()) add(value.toLongLong());
        return out;
    }
    static const QRegularExpression number(kNumberInText);
    for (auto m = number.globalMatch(value.toString()); m.hasNext();) add(m.next().captured().toLongLong());
    return out;
}

std::vector<qlonglong> numbers_in(const QVariant& value, const Target& to) {
    return numbers_in(to.first && value.isValid() ? QVariant(value.toString().section(',', 0, 0)) : value);
}

std::vector<qlonglong> rows_naming(DbManager& db, const ConditionalRelation& r, const std::string& parent, qlonglong number) {
    std::vector<qlonglong> out;
    const bool other = r.also && parent == r.also;
    if ((parent != r.parent && !other) || number <= 0) return out;
    try {
        // A number that the first table has is meant there
        if (other && db.first("SELECT 1 FROM " + DbManager::quoted(r.parent) + " WHERE " + DbManager::quoted(r.parent_column) + "=? LIMIT 1;", {number}).isValid()) return out;
        const std::string column = DbManager::quoted(r.table, r.column), n = std::to_string(number);
        const auto columns = db.column_names(r.table);
        db.query("SELECT rowid, * FROM " + DbManager::quoted(r.table) + " WHERE " + column + "=" + n + " OR " + column + " LIKE '%" + n + "%';", [&](sqlite3_stmt* s) {
            const Cell cell = cells_of(db, s, columns, 1);
            const auto named = numbers_in(cell(r.column));
            if (std::find(named.begin(), named.end(), number) != named.end() && counts(r, cell)) out.push_back(sqlite3_column_int64(s, 0));
        });
    } catch (const DbError&) {}  // a version without that table or column
    return out;
}

const std::vector<ValueList>& value_lists() {
    static const std::vector<ValueList> list = {
        {"ItemComponent", "itemType", "mapItemTypes", "id"},
        {"AICombatRoles", "preferredRole", "AICombatRoleTypes", "id"},
        {"BaseCombatAIComponent", "behaviorType", "AICombatBehaviorTypes", "id"},
        {"Preconditions", "type", "PreconditionTypes", "id"},
        {"ComponentsRegistry", "component_type", "mapComponentType", "id"},
        {"mapTextureResource", "SurfaceType", "SurfaceType", "SurfaceType"},
    };
    return list;
}

const ValueList* value_list_of(const std::string& table, const std::string& column) {
    for (const ValueList& v : value_lists())
        if (table == v.table && column == v.column) return &v;
    return nullptr;
}

const std::vector<ComponentType>& component_types() {
    static const std::vector<ComponentType> list = {
        {1, "ControllablePhysics", "PhysicsComponent", "id"},
        {2, "Render", "RenderComponent", "id"},
        {3, "SimplePhysics", "PhysicsComponent", "id"},
        {4, "Character", "", ""},
        {5, "Script", "ScriptComponent", "id"},
        {6, "Bouncer", "", ""},
        {7, "Destroyable", "DestructibleComponent", "id"},
        {9, "Skill", "", ""},
        {10, "Spawner", "", ""},
        {11, "Item", "ItemComponent", "id"},
        // The list of older clients says RebuildComponent, which has these ids too. But the rows of
        // ModularBuildComponent are exactly these, and name the rocket or car that is built there.
        {12, "Rebuild", "ModularBuildComponent", "id"},
        {13, "RebuildStart", "", ""},  // has ids, but the client loads no row for them
        {14, "RebuildActivator", "", ""},
        {15, "IconOnly", "", ""},  // creates nothing; one object has it, with the number of a look that is gone
        {16, "Vendor", "VendorComponent", "id"},
        {17, "Inventory", "InventoryComponent", "id"},
        {18, "ProjectilePhysics", "PhysicsComponent", "id"},
        {19, "ShootingGallery", "Activities", "ActivityID"},
        {20, "RigidBodyPhantomPhysics", "PhysicsComponent", "id"},
        {22, "Chest", "", ""},
        {23, "Collectible", "CollectibleComponent", "id"},
        {24, "Blueprint", "Blueprints", "id"},  // registered for it, though the client reads no row
        {25, "MovingPlatform", "MovingPlatforms", "id"},
        {26, "Pet", "PetComponent", "id"},
        {27, "PlatformBoundary", "", ""},
        {28, "Module", "ModuleComponent", "id"},
        {29, "Arcade", "JetPackPadComponent", "id"},
        {30, "HavokVehiclePhysics", "VehiclePhysics", "id"},
        {31, "MovementAI", "MovementAIComponent", "id"},
        {32, "Exhibit", "ExhibitComponent", "id"},
        {35, "Minifig", "MinifigComponent", "id"},
        {36, "Property", "", ""},
        {37, "PetNest", "PetNestComponent", "id"},
        {38, "ModelBuilder", "", ""},
        {39, "ScriptedActivity", "Activities", "ActivityID"},
        {40, "PhantomPhysics", "PhysicsComponent", "id"},
        {41, "Springpad", "", ""},
        {42, "Model", "", ""},
        {43, "PropertyEntrance", "PropertyEntranceComponent", "id"},
        {45, "PropertyManagement", "", ""},
        {46, "VehiclePhysics", "VehiclePhysics", "id"},
        {47, "PhysicsSystem", "PhysicsComponent", "id"},
        {48, "QuickBuild", "RebuildComponent", "id"},
        {49, "Switch", "", ""},
        {50, "MiniGameControl", "", ""},
        {51, "Changling", "", ""},
        {52, "ChoiceBuild", "ChoiceBuildComponent", "id"},
        {53, "Package", "PackageComponent", "id"},
        {54, "SoundRepeater", "", ""},
        {55, "SoundAmbient2D", "", ""},
        {56, "SoundAmbient3D", "", ""},
        {57, "Precondition", "", ""},  // the number is a condition, see conditional_relations()
        {59, "CustomBuildAssembly", "", ""},
        {60, "BaseCombatAI", "BaseCombatAIComponent", "id"},
        {61, "ModuleAssembly", "ModularBuildComponent", "id"},
        {62, "ShowcaseModelHandler", "", ""},
        {63, "RacingModule", "RacingModuleComponent", "id"},
        {64, "GenericActivator", "", ""},
        {65, "PropertyVendor", "", ""},
        {66, "HFLightDirectionGadget", "", ""},
        {67, "RocketLaunch", "RocketLaunchpadControlComponent", "id"},
        {68, "RocketLanding", "", ""},
        {71, "RacingControl", "Activities", "ActivityID"},
        {72, "FactionTrigger", "", ""},
        {73, "MissionOffer", "MissionNPCComponent", "id"},
        {74, "RacingStats", "", ""},  // worked out from the modules of the car
        {75, "LupExhibit", "LUPExhibitComponent", "id"},
        {76, "BBB", "", ""},
        {77, "SoundTrigger", "", ""},
        {78, "ProximityMonitor", "ProximityMonitorComponent", "id"},
        {79, "RacingSoundTrigger", "", ""},
        {95, "UserControl", "", ""},  // the client gives it to the local player itself
        {97, "MultiZoneEntrance", "", ""},
        {100, "DonationVendor", "", ""},
        {102, "AchievementVendor", "", ""},
        {103, "GateRushControl", "Activities", "ActivityID"},
        {104, "RailActivator", "RailActivatorComponent", "id"},
        {105, "Roller", "", ""},
        {106, "PlayerForcedMovement", "", ""},
        {107, "Crafting", "", ""},
        {108, "Possessable", "PossessableComponent", "id"},
        {110, "Possessor", "", ""},
        {111, "MountControl", "", ""},
        {113, "PropertyPlaque", "", ""},
        {114, "BuildBorder", "", ""},
        {116, "CullingPlane", "", ""},
    };
    return list;
}

const ComponentType* component_type(int type) {
    for (const ComponentType& c : component_types())
        if (c.type == type) return &c;
    return nullptr;
}

const char* faction_name(int faction) {
    static const std::map<int, const char*> names = {
        {-1, "none"}, {0, "Generic enemy"}, {1, "Player"}, {2, "Interactives"}, {3, "Friendly NPC"}, {4, "Enemy of players"}, {5, "Flowers"},
        {6, "Smashable"}, {7, "Only the soap spray hits it"}, {8, "Nexus Tower imagination mission"}, {11, "Trap"}, {12, "Gnarled Forest infected chest"},
        {13, "Dragon Hammer smashables"}, {14, "Ninjago staff smashables"}, {16, "Smashable for NPCs only"}, {20, "Activity 1"}, {21, "Activity 2"},
        {22, "Activity 3"}, {23, "Activity 4"}, {24, "Trampoline"}, {25, "Collectible"}, {26, "Power-up"}, {27, "Vignette A"}, {28, "Vignette B"},
        {29, "Pet dig treasure"}, {31, "Vignette"}, {36, "Spider rocket guy"}, {37, "Wall for the spider"}, {38, "Spider boss, invulnerable"},
        {55, "Guards"}, {88, "Smashable by scripts"}, {99, "Player's pets"}, {100, "PvP team 1"}, {101, "PvP team 2"}, {106, "Turrets against smashables"},
        {107, "Spider against the turret"}, {108, "Spider cave moving platform"}, {109, "Spider against the platform"}, {110, "Spider, vulnerable"},
        {111, "Turret"}, {112, "Turret attacker"}, {113, "Cars"}, {114, "Wild skunk pet"}, {115, "Siren"}, {500, "Ninjago pads"},
        {665, "Smashes itself"}, {777, "Turret of players"}, {888, "Explosion test"}, {99998, "Unit test"}, {99999, "Unit test"},
    };
    const auto it = names.find(faction);
    return it == names.end() ? "" : it->second;
}

namespace {
struct Source { const char *table, *key, *name, *phrase; };  // name: an SQL expression
const Source* source(const std::string& table) {
    static const Source sources[] = {
        {"Objects", "id", "COALESCE(NULLIF(displayName,''), name)", "Objects_%1_name"},
        {"Missions", "id", "defined_type || ' / ' || COALESCE(defined_subtype,'')", "Missions_%1_name"},
        {"SkillBehavior", "skillID", "", "SkillBehavior_%1_name"},
        {"ZoneTable", "zoneID", "COALESCE(NULLIF(DisplayDescription,''), zoneName)", "ZoneTable_%1_DisplayDescription"},
        {"Activities", "ActivityID", "(SELECT description FROM ActivityRewards WHERE objectTemplate=ActivityID AND description<>'' LIMIT 1)", "Activities_%1_ActivityName"},
        {"ItemSets", "setID", "", "ItemSets_%1_kitName"},
        {"Icons", "IconID", "COALESCE(NULLIF(IconName,''), IconPath)", ""},
        {"BehaviorEffect", "effectID", "COALESCE(NULLIF(effectName,''), effectType)", ""},
        {"BehaviorTemplateName", "templateID", "name", ""},
        {"BehaviorTemplate", "behaviorID", "(SELECT n.name FROM BehaviorTemplateName n WHERE n.templateID=BehaviorTemplate.templateID)", ""},
        {"AnimationIndex", "animationGroupID", "description", ""},
        {"Emotes", "id", "animationName", ""},
        {"mapShaders", "id", "label", ""},
        {"ControlSchemes", "control_scheme", "scheme_name", ""},
        {"Preconditions", "id", "", "Preconditions_%1_FailureReason"},
        {"PropertyTemplate", "id", "spawnName", "PropertyTemplate_%1_name"},
        {"BuffDefinitions", "ID", "(SELECT group_concat(ParameterName, ', ') FROM BuffParameters WHERE BuffID=BuffDefinitions.ID)", ""},
        {"NpcIcons", "id", "Texture", ""},
        {"RenderComponent", "id", "render_asset", ""},
        {"PhysicsComponent", "id", "physics_asset", ""},
        {"ScriptComponent", "id", "COALESCE(NULLIF(script_name,''), client_script_name)", ""},
        {"Blueprints", "id", "name", ""},
        // Lists and notes that only older clients have; Factions has LEGO's own notes there
        {"Factions", "faction", "description", ""},
        {"PlayerFlags", "id", "description", ""},
        {"CurrencyTable", "currencyIndex", "(SELECT i.description FROM CurrencyIndex i WHERE i.CurrencyIndex=CurrencyTable.currencyIndex)", ""},
        {"mapItemTypes", "id", "description", ""},
        {"AICombatRoleTypes", "id", "name", ""},
        {"AICombatBehaviorTypes", "id", "name", ""},
        {"PreconditionTypes", "id", "description", ""},
        {"mapComponentType", "id", "label", ""},
        {"SurfaceType", "SurfaceType", "Name", ""},
    };
    for (const Source& s : sources)
        if (table == s.table) return &s;
    return nullptr;
}
} // namespace

QString Names::name(const std::string& table, qlonglong key) {
    const Source* s = source(table);
    if (!s) return {};
    const QString text = *s->phrase ? phrase(QString(s->phrase).arg(key)) : QString();
    if (!text.isEmpty() || !*s->name) return text;
    // A database of another version may lack the table or a column.
    QString own;
    try {
        own = db_.first(std::string("SELECT ") + s->name + " FROM " + s->table + " WHERE " + s->key + "=? LIMIT 1;", {key}).toString().trimmed();
    } catch (const DbError&) {}
    return own.isEmpty() && table == "Factions" ? QString(faction_name(static_cast<int>(key))) : own;
}

std::map<qlonglong, QString> Names::all(const std::string& table, const std::string& key) {
    std::map<qlonglong, QString> out;
    const Source* s = source(table);
    const std::string from = " FROM " + DbManager::quoted(table) + " WHERE " + DbManager::quoted(key) + " IS NOT NULL;";
    auto read = [&](const std::string& name) {
        db_.query("SELECT " + DbManager::quoted(key) + ", " + name + from, [&](sqlite3_stmt* st) {
            QString& text = out[sqlite3_column_int64(st, 0)];
            if (text.isEmpty()) text = db_.value(st, 1).toString().trimmed();
        });
    };
    try {
        read(s && *s->name ? s->name : "NULL");
    } catch (const DbError&) {
        out.clear();
        read("NULL");
    }
    if (s && *s->phrase)
        for (auto& [k, text] : out)
            if (const QString p = phrase(QString(s->phrase).arg(k)); !p.isEmpty()) text = p;
    if (table == "Factions")
        for (auto& [k, text] : out)
            if (text.isEmpty()) text = faction_name(static_cast<int>(k));
    return out;
}

QString Names::thing(const char* parent, const char* parent_column, qlonglong key) {
    const QString at = QString("%1 %2").arg(parent).arg(key), text = name(parent, key);
    if (!text.isEmpty()) return at + ": " + text;
    try {
        const QVariant there = db_.first("SELECT 1 FROM " + DbManager::quoted(parent) + " WHERE " + DbManager::quoted(parent_column) + "=? LIMIT 1;", {key});
        return there.isValid() ? at : at + kNotThere;
    } catch (const DbError&) {
        return {};
    }
}

QString Names::meaning(const std::string& table, const std::string& column, const QVariant& value, const Cell& cell) {
    if (value_list_of(table, column)) return kind(table, column, value);
    const auto to = target_of(table, column, cell);
    if (!to || !value.isValid()) return {};
    std::vector<qlonglong> numbers = to->list ? numbers_in(value, *to) : std::vector<qlonglong>{value.toLongLong()};
    std::erase_if(numbers, [](qlonglong n) { return n <= 0; });
    QStringList out;
    constexpr size_t kShown = 12;
    for (size_t i = 0; i < numbers.size() && i < kShown; ++i) {
        QString text = thing(to->parent, to->parent_column, numbers[i]);
        if (to->also && text.endsWith(kNotThere))
            if (const QString other = thing(to->also, to->also_column, numbers[i]); !other.isEmpty() && !other.endsWith(kNotThere)) text = other;
        if (!text.isEmpty()) out << text;
    }
    if (numbers.size() > kShown) out << QString("… and %1 more").arg(numbers.size() - kShown);
    return out.join("; ");
}

QString Names::kind(const std::string& table, const std::string& column, const QVariant& value) {
    if (!value.isValid()) return {};
    QString built_in = value_meaning(table, column, value);
    if (table == "ComponentsRegistry" && column == "component_type")
        if (const ComponentType* c = component_type(value.toInt())) built_in = c->name;
    const ValueList* list = value_list_of(table, column);
    const QString own = list ? name(list->list, value.toLongLong()) : QString();
    // "Quick Build" and "QuickBuild" say the same
    auto letters = [](const QString& text) {
        QString out;
        for (const QChar c : text)
            if (c.isLetterOrNumber()) out += c.toLower();
        return out;
    };
    if (own.isEmpty() || built_in.isEmpty() || letters(own) == letters(built_in)) return own.isEmpty() ? built_in : own;
    return letters(built_in).startsWith(letters(own)) ? built_in : QString("%1 (%2)").arg(own, built_in);
}

} // namespace resource_manager
