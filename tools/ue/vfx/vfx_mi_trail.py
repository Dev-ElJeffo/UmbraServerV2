# Ajusta MI_VFX_Trail_Barb: faixa sólida que desfaz só na cauda.
# Com PIE rodando o ajuste fica só em memória (o editor recusa salvar); rode de novo fora do PIE.
import unreal

MEL = unreal.MaterialEditingLibrary
mi = unreal.load_asset("/Game/VFX/Lib/Materials/MI_VFX_Trail_Barb")
for k, v in dict(Breakup=0.2, TipPower=0.25, PanU=-0.8, TileU=0.8, TileV=0.35, HotPower=10.0,
                 TailPower=1.3, EdgeSharp=3.0, Emissive=2.5).items():
    MEL.set_material_instance_scalar_parameter_value(mi, k, v)
MEL.update_material_instance(mi)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
if world:
    print("MI trail ajustado em memória (PIE rodando: não salvou)")
else:
    unreal.EditorAssetLibrary.save_loaded_asset(mi)
    print("MI trail ajustado e salvo")
