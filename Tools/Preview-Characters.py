"""M8-02. Preview on spawned PIE characters only. Re-running toggles the hook for future sessions."""
import unreal as ue
import time
import traceback
CHARS={'BP_ThirdPersonCharacter_C':'Pilgrim','BP_ETMeleeEnemy_C':'Foundry','BP_ETRangedGuard_Native_C':'Signal','BP_ETGuardian_C':'Warden'}
PREFIX='/Game/EmberTrial/Tests/Characters/'
def candidate(n):
    mesh=ue.load_asset(PREFIX+n+'/SKM_ET_'+n)
    if not mesh or mesh.get_editor_property('skeleton').get_name()!='SK_Mannequin':
        raise RuntimeError('Skeletal mesh unavailable: '+n)
    slots=mesh.get_editor_property('materials')
    if len(slots)!=1 or slots[0].get_editor_property('material_interface').get_name()!='M_ET_'+n:
        raise RuntimeError('Candidate material mismatch: '+n)
    return mesh
def model_on(actor,meshes):
    role=CHARS.get(actor.get_class().get_name())
    if not role or role not in meshes:return
    if 'UEDPIE_' not in actor.get_path_name():return
    component=actor.get_component_by_class(ue.SkeletalMeshComponent)
    target=meshes[role]
    if component.get_editor_property('skeletal_mesh_asset')==target:return
    if not actor.is_gameplay_ready():return
    component.set_skeletal_mesh_asset(target)
    component.set_editor_property('override_materials',[])
    ue.log('[M8-02] '+role+' '+actor.get_name())
def toggle():
    key='_et_character_preview'
    if hasattr(ue,key):
        ue.unregister_slate_post_tick_callback(getattr(ue,key))
        delattr(ue,key)
        ue.log('[M8-02] Preview off. Stop and Play to see original appearances.')
        return
    meshes={n:candidate(n) for n in CHARS.values()}
    editor=ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
    last=[0.]
    def apply(dt):
        if time.monotonic()-last[0]<.08:return
        last[0]=time.monotonic()
        try:
            world=editor.get_game_world()
            if not world or 'UEDPIE_' not in world.get_path_name():return
            if not any(tag in world.get_path_name() for tag in ['L_ET_LevelSpace','L_ET_TrialRoute']):return
            for actor in ue.GameplayStatics.get_all_actors_of_class(world,ue.EmberTrialCharacter):
                model_on(actor,meshes)
        except Exception:
            ue.log_error(traceback.format_exc())
            toggle()
    setattr(ue,key,ue.register_slate_post_tick_callback(apply))
    ue.log('[M8-02] Preview ready for PIE. Run again to disable.')
if __name__!='et_character_tools':toggle()
