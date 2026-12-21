# Dispara uma skill no PIE pelo GameInstance (UseSkill), como a barra faria.
# A tecla simulada pelo MCP não passa pelo FUmbraSkillbarInputProcessor (Slate), por isso este atalho.
# Lê Saved/MCP/pie_use_skill.json: {"skill": 1, "target": 0}  (target 0 = alvo selecionado)
import json
import unreal

cfg = json.load(open(unreal.Paths.project_saved_dir() + "MCP/pie_use_skill.json"))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
if not world:
    print("SEM PIE")
else:
    gi = unreal.GameplayStatics.get_game_instance(world)
    gi.use_skill(int(cfg.get("skill", 1)), int(cfg.get("target", 0)))
    print("USE_SKILL", cfg)
