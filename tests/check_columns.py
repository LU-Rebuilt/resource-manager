#!/usr/bin/env python3
"""Checks src/core/columns.json against databases made from a cdclient.fdb.

  tests/check_columns.py cdclient.sqlite [another.sqlite ...]

Every table and column must have an entry, and no entry may be for something none of the databases
has. Every list of values must cover what occurs. Exits with 1 if not; exceptions are listed below.
"""
import json
import pathlib
import re
import sqlite3
import sys

FIELDS = {"about", "unit", "values", "refers", "used", "sure", "source"}
# Broken rows in LEGO's own data: values that mean nothing
EXCEPTIONS = {
    ("mapIcon", "iconState"): {"183"},  # one vendor of the later database; the number of its icon by mistake
    ("ItemComponent", "itemType"): {"87"},  # two hats of 0.190.28 to 1.9.76; 2 before and after
}

# Not in 1.10.64 or the version after it: from older versions, a later one, or modifications. Give a
# database that has them to check these too.
OTHER_VERSIONS = {
    "AICombatBehaviorTypes", "AICombatRoleTypes", "ComponentsRegistryServer", "CurrencyIndex", "FaceItemComponent",
    "Footsteps", "LUPObjects", "NPCCreateData", "PreconditionTypes", "XrefPet2PropertyPet", "mapAnimationFlags",
    "mapComponentType", "mapFacesAndHair", "testCharacters", "testtable2", ("SurfaceType", "Name"),
}

# The same for columns of tables that the newer versions have too
OTHER_COLUMNS = {
    "AICombatRoles": "description",
    "Activities": "Description ActivityName scoreName value1Name value2Name scoreSort value1Sort value2Sort",
    "ActivityText": "text subjectText",
    "Animations": "sound1 sound2 sound3 sound4 sound5 leftSound rightSound",
    "BehaviorEffect": "soundName soundIs3D",
    "BehaviorParameter": "_internalSkillID",
    "BuffDefinitions": "Name",
    "CelebrationParameters": "description",
    "DeletionRestrictions": "failureReason",
    "DestructibleComponent": "protection_disruption protection_elemental protection_physical",
    "Emotes": "outputText targetText",
    "Factions": "description",
    "ItemComponent": "weaponType reqFactionID",
    "ItemSets": "displayName description kitName skillWith2 skillWith3 skillWith4 skillWith5 castType2 castType3 castType4 castType5",
    "LootMatrixIndex": "description",
    "LootTableIndex": "description",
    "MinifigDecals_Legs": "_description",
    "MinifigDecals_Torsos": "_description",
    "MissionEmail": "senderName subjectText bodyText announceText",
    "MissionTasks": "description",
    "MissionText": "description offer offer_repeatable in_progress ready_to_complete completion_fail_tip completion_succeed_tip accept_chat_bubble bubble_prereq_not_met chat_state_1 chat_state_2 chat_state_3 chat_state_4 chat_state_3_turnin chat_state_4_turnin",
    "Missions": "name requirement_mission",
    "NpcIcons": "description",
    "PetAbilities": "DisplayName",
    "PetComponent": "description eggLotId playerFlag",
    "PlayerFlags": "description",
    "PlayerStatistics": "statStr description",
    "Preconditions": "description FailureReason",
    "PropertyEntranceComponent": "description",
    "PropertyTemplate": "name description reputationPerVote",
    "RarityTableIndex": "description",
    "RebuildComponent": "prerequisite_imagination",
    "RenderComponent": "footstepType animationGroupID",
    "RewardCodes": "subjectText bodyText",
    "RocketLaunchpadControlComponent": "description",
    "SkillBehavior": "name description descriptionUI imHealUI lifeHealUI armorHealUI",
    "SpeedchatMenu": "menuText",
    "TrailEffects": "description",
    "UGBehaviorSounds": "name",
    "VehiclePhysics": "name",
    "WhatsCoolItemSpotlight": "description",
    "WhatsCoolNewsAndTips": "storyTitle text",
    "ZoneLoadingTips": "title tip1 tip2",
    "ZoneTable": "summary",
    "brickAttributes": "name",
    "mapTextureResource": "soundtype",
}
OTHER_VERSIONS |= {(table, column) for table, columns in OTHER_COLUMNS.items() for column in columns.split()}


def values_of(value):
    """The numbers of a cell: one, or several in a text."""
    if isinstance(value, float) and value.is_integer():
        value = int(value)
    if isinstance(value, str):
        return [part.strip() for part in re.split(r"[,;|]", value) if part.strip()]
    return [str(value)]


def main(paths):
    columns = json.loads((pathlib.Path(__file__).parent.parent / "src/core/columns.json").read_text(encoding="utf-8"))
    columns.pop("_about")
    errors, tables, seen = [], 0, set()
    for table, entry in columns.items():
        if not entry.get("about"):
            errors.append(f"{table}: says nothing")
        for name, column in entry["columns"].items():
            at = f"{table}.{name}"
            if not column.get("about") or not column.get("source") or set(column) - FIELDS:
                errors.append(f"{at}: about or source missing, or an unknown field")
            if column.get("used") not in ("client", "server", "both", "nothing") or column.get("sure") not in ("code", "data", "server", "guess"):
                errors.append(f"{at}: wrong used or sure")
            if refers := column.get("refers"):
                parent, key = refers.split(".")
                if key not in columns.get(parent, {"columns": {}})["columns"]:
                    errors.append(f"{at}: refers to {refers}, which is not there")
    for path in paths:
        db = sqlite3.connect(f"{pathlib.Path(path).resolve().as_uri()}?mode=ro", uri=True)
        db.text_factory = lambda b: b.decode("utf-8", "replace")
        for (table,) in db.execute("SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%' ORDER BY name").fetchall():
            tables += 1
            known = columns.get(table, {"columns": {}})["columns"]
            if table not in columns:
                errors.append(f"{table}: no entry")
            for row in db.execute(f'PRAGMA table_info("{table}")').fetchall():
                name = row[1]
                seen.add((table, name))
                if name not in known:
                    errors.append(f"{table}.{name}: no entry")
                    continue
                values = known[name].get("values")
                if not values:
                    continue
                for (value,) in db.execute(f'SELECT DISTINCT "{name}" FROM "{table}" WHERE "{name}" IS NOT NULL').fetchall():
                    for part in values_of(value):
                        if part not in values:
                            known_exception = part in EXCEPTIONS.get((table, name), ())
                            (print if known_exception else errors.append)(
                                f"{table}.{name}: value {part} has no meaning" + (" (known)" if known_exception else ""))
    for table, entry in columns.items():
        for name in entry["columns"]:
            elsewhere = (table, name) in OTHER_VERSIONS or (table in OTHER_VERSIONS and table not in {t for t, _ in seen})
            if (table, name) not in seen and not elsewhere:
                errors.append(f"{table}.{name}: not in any of the databases")
    for e in sorted(set(errors)):
        print(e)
    print(f"{len(paths)} databases, {tables} tables, {len(seen)} columns with an entry, {len(set(errors))} errors")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]) if len(sys.argv) > 1 else __doc__)
