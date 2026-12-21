# Lista os NPCs mais próximos do player no PIE (distância 2D, cm).
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
if not world:
    print("SEM PIE")
else:
    pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
    p = pawn.get_actor_location()
    out = []
    for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.load_class(None, "/Script/UmbraEternumUE.UmbraNpcCharacter")):
        l = a.get_actor_location()
        d = ((l.x - p.x) ** 2 + (l.y - p.y) ** 2) ** 0.5
        out.append((d, a.get_name(), round(l.x), round(l.y), round(l.z)))
    out.sort()
    print("PLAYER", round(p.x), round(p.y), round(p.z), round(pawn.get_actor_rotation().yaw))
    for row in out[:5]:
        print("NPC", round(row[0]), row[1:])
