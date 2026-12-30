# Game functions SPOONER-VI calls

Made by `scripts\gen-api.ps1` from the source and the ViceHook 0.38.0 SDK: do not edit.

Every native below is in the SDK's `natives.h`, with this id, for game build 1.0.2.1. The build fails on a name that is not. The last column is what the NativeDB says about the name, not a test of ours:

- **Checked in game**: someone saw it do this in the game.
- **Name fits the code**: the name comes from how the game's code is laid out. Not checked in game.
- **Name inferred**: worked out from what the code around it does. Not checked in game.
- **Third-party name**: from another list. Not checked.

Checked in game: 18 Â· Name fits the code: 95 Â· Name inferred: 11 Â· Third-party name: 4

## Natives (128)

| Native | Id | How sure |
|---|---|---|
| `_UNNAMED::GET_IS_VEHICLE_ENGINE_RUNNING` | `0xD33613CFE552CF8A` | Name inferred (`inferred-high`) |
| `_UNNAMED::VI_CHANGE_PLAYER_PED` | `0x0AB768C90340657C` | Checked in game (`verified-descriptive`) |
| `CAM::GET_GAMEPLAY_CAM_COORD` | `0xF467A691A6ACDFDF` | Name fits the code (`corroborated`) |
| `CAM::GET_GAMEPLAY_CAM_ROT` | `0xA7D6A859FDAD2D4A` | Name fits the code (`corroborated`) |
| `CLOCK::GET_CLOCK_HOURS` | `0x3D4E6E6637D30DF7` | Checked in game (`verified-high`) |
| `CLOCK::GET_CLOCK_MINUTES` | `0x47DC2440B1E9DDCE` | Checked in game (`verified-high`) |
| `CLOCK::PAUSE_CLOCK` | `0x6D40C881B2E5A6F3` | Name fits the code (`corroborated`) |
| `CLOCK::SET_CLOCK_TIME` | `0x04D21127C5AD3A60` | Checked in game (`verified-high`) |
| `ENTITY::_IS_ENTITY_FROZEN` | `0xA848BFF0F7C2B682` | Third-party name (`guide`) |
| `ENTITY::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS` | `0xACCB24C8CE258313` | Name fits the code (`corroborated`) |
| `ENTITY::ATTACH_ENTITY_TO_ENTITY` | `0x54F86920946442C7` | Name fits the code (`corroborated`) |
| `ENTITY::DELETE_ENTITY` | `0x42E65B68B32C7387` | Name fits the code (`corroborated`) |
| `ENTITY::DETACH_ENTITY` | `0x4071352C9B321629` | Name fits the code (`corroborated`) |
| `ENTITY::DOES_ENTITY_EXIST` | `0xD1F0E9882BD42914` | Name fits the code (`corroborated`) |
| `ENTITY::FREEZE_ENTITY_POSITION` | `0x294E68AB82610485` | Name fits the code (`corroborated`) |
| `ENTITY::GET_ENTITY_COORDS` | `0x6C660BB25792A0F9` | Checked in game (`verified-medium`) |
| `ENTITY::GET_ENTITY_FORWARD_VECTOR` | `0xA44F6468DBED263F` | Name fits the code (`corroborated`) |
| `ENTITY::GET_ENTITY_HEADING` | `0x91D0AAF83DCF226A` | Name fits the code (`corroborated`) |
| `ENTITY::GET_ENTITY_MAX_HEALTH` | `0x92E8F3C3EA28A89F` | Checked in game (`verified-high`) |
| `ENTITY::GET_ENTITY_MODEL` | `0x6DEF2C9A2589560C` | Name fits the code (`corroborated`) |
| `ENTITY::GET_ENTITY_ROTATION` | `0x3CD34B701F635079` | Checked in game (`verified-medium`) |
| `ENTITY::GET_ENTITY_SPEED` | `0x5ACC207E04945AEF` | Name fits the code (`corroborated`) |
| `ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS` | `0x4F1ED7B7E7660CD7` | Checked in game (`verified-high`) |
| `ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY` | `0xAD4630A3414E9FF6` | Name fits the code (`corroborated`) |
| `ENTITY::IS_ENTITY_A_PED` | `0xD225B15A307E896E` | Name fits the code (`corroborated`) |
| `ENTITY::IS_ENTITY_A_VEHICLE` | `0xA03313B33C26950B` | Name fits the code (`corroborated`) |
| `ENTITY::IS_ENTITY_AN_OBJECT` | `0x5C8A0210F5D85AB9` | Name fits the code (`corroborated`) |
| `ENTITY::IS_ENTITY_ATTACHED` | `0x40A63F48119529C5` | Name fits the code (`corroborated`) |
| `ENTITY::IS_ENTITY_DEAD` | `0x18AFB44582A4E077` | Name fits the code (`corroborated`) |
| `ENTITY::IS_ENTITY_VISIBLE` | `0x805BFB3500369134` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_ALPHA` | `0xE2618458F20896D4` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_AS_MISSION_ENTITY` | `0xF7D1A79123E63D77` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_CAN_BE_DAMAGED` | `0x46F179E0F2F92ADD` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_COLLISION` | `0xF6BAC47309907DF6` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_COORDS` | `0xF9F5FD94F97BC258` | Checked in game (`verified-medium`) |
| `ENTITY::SET_ENTITY_COORDS_NO_OFFSET` | `0x53E25C7ADC65CCAE` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_HAS_GRAVITY` | `0x5EF7C058F31248D7` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_HEADING` | `0xBA3B9AE430D463F9` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_HEALTH` | `0x742054EA53D89812` | Checked in game (`verified-medium`) |
| `ENTITY::SET_ENTITY_INVINCIBLE` | `0x3BD903475A3C78C9` | Checked in game (`verified-medium`) |
| `ENTITY::SET_ENTITY_LOD_DIST` | `0x58378840A04BF80F` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_ROTATION` | `0x0121BBE16337CEB2` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_VELOCITY` | `0x91692E90E3664484` | Name fits the code (`corroborated`) |
| `ENTITY::SET_ENTITY_VISIBLE` | `0x37B27ED0E86B4B03` | Name fits the code (`corroborated`) |
| `FIRE::ADD_EXPLOSION` | `0x6256DACF8290A709` | Name fits the code (`corroborated`) |
| `FIRE::START_ENTITY_FIRE` | `0x5BB297DD3B238BE7` | Name fits the code (`corroborated`) |
| `HUD::IS_WAYPOINT_ACTIVE` | `0x3954A11BDFD4E440` | Name fits the code (`corroborated`) |
| `MAP::_GET_WAYPOINT_COORDS` | `0x3C0878C4D64CF2F8` | Third-party name (`guide`) |
| `MISC::CLEAR_AREA` | `0x15882A4EC477D569` | Name fits the code (`corroborated`) |
| `MISC::CLEAR_WEATHER_TYPE_PERSIST` | `0xECE1B51627A201A3` | Name fits the code (`corroborated`) |
| `MISC::FORCE_LIGHTNING_FLASH` | `0xAEF05F7FC9624A4D` | Name fits the code (`corroborated`) |
| `MISC::SET_RAIN` | `0xD97CF029E6C203FA` | Name fits the code (`corroborated`) |
| `MISC::SET_TIME_SCALE` | `0xAF7AB7A9697D509F` | Name fits the code (`corroborated`) |
| `MISC::SET_WEATHER_TYPE` | `0x01F6A4A5A6E8B0E5` | Checked in game (`verified-high`) |
| `MISC::SET_WIND_SPEED` | `0x23FB56602FF3D27D` | Name fits the code (`corroborated`) |
| `MISC::WATER_OVERRIDE_SET_STRENGTH` | `0x4D39395F74FBE457` | Name inferred (`inferred-medium`) |
| `OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY` | `0x11DF055CA757AF15` | Name fits the code (`corroborated`) |
| `PED::_RESTORE_PED_STAMINA` | `0x76405DE098A97F2F` | Third-party name (`guide`) |
| `PED::GET_VEHICLE_PED_IS_USING` | `0xE5D157829F6B52FE` | Name fits the code (`corroborated`) |
| `PED::IS_PED_IN_ANY_VEHICLE` | `0xE2DA35F466854298` | Name fits the code (`corroborated`) |
| `PED::IS_PED_JUMPING` | `0xFF5F4068312543A6` | Name fits the code (`corroborated`) |
| `PED::IS_PED_SHOOTING` | `0x32F80E5ECB9E97D7` | Name fits the code (`corroborated`) |
| `PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS` | `0x9268240B607556B2` | Name fits the code (`corroborated`) |
| `PED::SET_CREATE_RANDOM_COPS` | `0xFDB2AC92EFD1974D` | Name fits the code (`corroborated`) |
| `PED::SET_PED_CAN_RAGDOLL` | `0xA95AB1D54ED7C88F` | Name fits the code (`corroborated`) |
| `PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME` | `0x20E10293D13ADD21` | Name inferred (`inferred-medium`) |
| `PED::SET_PED_INTO_VEHICLE` | `0x61E3F9C208A4F29D` | Name fits the code (`corroborated`) |
| `PED::SET_PED_KEEP_TASK` | `0xF043FD1068E2C789` | Name fits the code (`corroborated`) |
| `PED::SET_PED_MOVE_RATE_OVERRIDE` | `0x5AF5C62EF7A407F0` | Name fits the code (`corroborated`) |
| `PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME` | `0x5E3FC76785AA9EBC` | Name fits the code (`corroborated`) |
| `PED::VI_CLEAR_PED_MOVE_RATE_OVERRIDE` | `0xA61F8F084BE6748A` | Name inferred (`inferred-descriptive`) |
| `PED::VI_GET_PED_VITAL_MAX` | `0x9B2B5774602469A3` | Checked in game (`verified-descriptive`) |
| `PED::VI_SET_PED_VITAL` | `0xC3357AF4A6E5DEC9` | Checked in game (`verified-descriptive`) |
| `PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL` | `0xC6E004E4798B2EC7` | Third-party name (`guide`) |
| `PLAYER::CLEAR_PLAYER_WANTED_LEVEL` | `0x6D738559B1B46693` | Checked in game (`verified-medium`) |
| `PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT` | `0xF47CF152597E83EE` | Name fits the code (`corroborated`) |
| `PLAYER::GET_MAX_WANTED_LEVEL` | `0x1D4867B52FB3052E` | Name fits the code (`corroborated`) |
| `PLAYER::GET_PLAYER_INDEX` | `0x26A8372BB81C7A4F` | Name fits the code (`corroborated`) |
| `PLAYER::GET_PLAYER_WANTED_LEVEL` | `0xF6740262543ACD06` | Checked in game (`verified-medium`) |
| `PLAYER::PLAYER_PED_ID` | `0x6471F11FF69D8A77` | Checked in game (`verified-medium`) |
| `PLAYER::SET_EVERYONE_IGNORE_PLAYER` | `0x76DA47ADCB9CF589` | Name fits the code (`corroborated`) |
| `PLAYER::SET_MAX_WANTED_LEVEL` | `0x11DC91E6D75B42D3` | Checked in game (`verified-high`) |
| `PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER` | `0x14308F2177663DBB` | Name fits the code (`corroborated`) |
| `PLAYER::SET_POLICE_IGNORE_PLAYER` | `0x3CDC5451252F7504` | Name inferred (`inferred-high`) |
| `PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL` | `0x88C97E5E37D82C5F` | Name inferred (`inferred-medium`) |
| `STREAMING::HAS_ANIM_DICT_LOADED` | `0xFF64BF35D8009017` | Name fits the code (`corroborated`) |
| `STREAMING::REQUEST_ANIM_DICT` | `0xCDE06B4B579D5D52` | Name fits the code (`corroborated`) |
| `STREAMING::REQUEST_COLLISION_AT_COORD` | `0x9D5FCC36F5C8DF0E` | Name fits the code (`corroborated`) |
| `TASK::CLEAR_PED_TASKS` | `0xE9500D321E10C3ED` | Name fits the code (`corroborated`) |
| `TASK::CLEAR_PED_TASKS_IMMEDIATELY` | `0x834CDF67555CB075` | Name fits the code (`corroborated`) |
| `TASK::PLAY_ENTITY_SCRIPTED_ANIM` | `0xB818030E885E113A` | Name fits the code (`corroborated`) |
| `TASK::STOP_ANIM_TASK` | `0x2BF15FF56800C95E` | Name fits the code (`corroborated`) |
| `TASK::TASK_COMBAT_PED` | `0xF8453B7B0E991B7B` | Name fits the code (`corroborated`) |
| `TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY` | `0xCA847381CFB51BD1` | Name fits the code (`corroborated`) |
| `TASK::TASK_HANDS_UP` | `0x865806EF0D154CE6` | Name fits the code (`corroborated`) |
| `TASK::TASK_STAND_STILL` | `0x126CE6A66E641EC1` | Name fits the code (`corroborated`) |
| `TASK::TASK_START_SCENARIO_IN_PLACE_HASH` | `0xEDD6EAB0ADB4ABC9` | Name fits the code (`corroborated`) |
| `TASK::TASK_VEHICLE_DRIVE_TO_COORD` | `0x9A6288581D5D55D0` | Name fits the code (`corroborated`) |
| `TASK::TASK_VEHICLE_DRIVE_WANDER` | `0x62CC82FFB7FEBD6A` | Name fits the code (`corroborated`) |
| `TASK::TASK_WANDER_STANDARD` | `0xD8B095E444631F88` | Name fits the code (`corroborated`) |
| `VEHICLE::GET_VEHICLE_DIRT_LEVEL` | `0x08DEC77710F86AAA` | Name inferred (`inferred-medium`) |
| `VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS` | `0xB0DB962C379802EB` | Name fits the code (`corroborated`) |
| `VEHICLE::IS_VEHICLE_SEAT_FREE` | `0x355B131B1FAD3E4E` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME` | `0xC729E2B501205689` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_RANDOM_BOATS` | `0xB1C924780BB2BB92` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_RANDOM_TRAINS` | `0x817D5675EEA93911` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME` | `0x6F1E15F3E06E2BBB` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_BODY_HEALTH` | `0x0D73985FAA33551B` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED` | `0x17EEABE3B407ECE5` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE` | `0xAD41E5E73182066B` | Name inferred (`inferred-medium`) |
| `VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME` | `0x03D84ECC9F9C8B14` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_DIRT_LEVEL` | `0x116EA2F58A73CB9F` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_DOOR_OPEN` | `0x5B98DBEDAAF31C6D` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_DOORS_LOCKED` | `0xF8A2AA2669087595` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_DOORS_SHUT` | `0xA4EE0DA55B00329B` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_ENGINE_HEALTH` | `0x74B9AB107423A466` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_ENGINE_ON` | `0x3465D18749B305EB` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_FIXED` | `0x562E51A9867EED7D` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_FORWARD_SPEED` | `0x60ED09180606D50B` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_GRAVITY` | `0x588ADBCC60B33179` | Name inferred (`inferred-medium`) |
| `VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS` | `0xA8F21F3C1960BF50` | Name inferred (`inferred-high`) |
| `VEHICLE::SET_VEHICLE_LIGHTS` | `0x6AD351829D60F5F1` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY` | `0xFE1F80AD8D9CCCDA` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH` | `0x1C4136B3954D6E71` | Name fits the code (`corroborated`) |
| `VEHICLE::SET_VEHICLE_SIREN` | `0x1B9107B9A2DDFF65` | Name inferred (`inferred-high`) |
| `VEHICLE::SET_VEHICLE_TYRES_CAN_BURST` | `0xCAEF901A142F5B16` | Name fits the code (`corroborated`) |
| `WEAPON::SET_CURRENT_PED_WEAPON` | `0xAB6883F352096D4D` | Name fits the code (`corroborated`) |
| `WEAPON::SET_PED_INFINITE_AMMO_CLIP` | `0x494358BE0455E1F9` | Name fits the code (`corroborated`) |

## ViceHook exports it can't do without (16)

`drawRect`, `getGameVersion`, `getHookVersion`, `keyboardHandlerRegister`, `keyboardHandlerUnregister`, `logLine`, `nativeCall`, `nativeExists`, `nativeInit`, `nativePush64`, `scriptRegister`, `scriptRegisterAdditionalThread`, `scriptUnregister`, `scriptWait`, `showNotification`, `unloadHandlerRegister`

## ViceHook exports it looks for (57)

Looked up when the plugin runs. Without one, the options that need it say so and the rest works.

`addVehiclePart`, `autosaveRunning`, `blockGameInput`, `blockGameKey`, `clipBegin`, `clipEnd`, `createFont`, `drawBlur`, `drawGradient`, `drawText`, `drawTextFont`, `entityOwnerSet`, `getMouseState`, `getTextWidthFont`, `getVehicleParts`, `giveWeapon`, `gravityGet`, `gravityReset`, `gravitySet`, `holdGameSaves`, `holdPauseSave`, `inputOwnerPop`, `inputOwnerPush`, `keyIsDown`, `keyToText`, `menuItemInfo`, `menuItemUse`, `menuPageInfo`, `menuPageList`, `outfitApply`, `outfitRelease`, `outfitSave`, `pedAmmo`, `pedAmmoSet`, `pedBody`, `pedBodySet`, `pedWorn`, `pedWornEquip`, `pedWornKeys`, `pedWornRemove`, `raycast`, `removeVehiclePart`, `scriptSpawnCount`, `spawnObject`, `spawnPed`, `spawnVehicle`, `timecycleClear`, `timecycleSet`, `vehicleHandlingGet`, `vehicleHandlingReset`, `vehicleHandlingSet`, `vehicleModFits`, `vehiclePaintNearest`, `vehiclePlateGet`, `vehiclePlateSet`, `worldGetNear`, `worldToScreen`
