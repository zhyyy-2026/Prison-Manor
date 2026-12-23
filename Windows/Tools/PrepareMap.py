"""Run on a throwaway editor project before adding the runtime module."""
import os
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
if not (root / ".manor-player-stage").is_file() or root != Path(os.environ["MANOR_PLAYER_STAGE"]).resolve():
    raise RuntimeError("Expected an isolated player build directory")

world = ue.EditorLoadingAndSavingUtils.load_map("/Game/Manor/Manor")
if not world:
    raise RuntimeError("Could not open Manor")
lights = ue.GameplayStatics.get_all_actors_of_class(world, ue.PointLight)
tagged = 0
for light in lights:
    label = light.get_actor_label()
    if not label.startswith(("Sky bounce ", "WLight_Daylight", "Prism_Casement")):
        continue
    tags = list(light.get_editor_property("tags"))
    if {"ArcDay", "ArcNight"}.intersection(map(str, tags)):
        continue
    key = "ManorSkyBounce" if label.startswith("Sky bounce ") else "ManorWindow"
    if key not in map(str, tags):
        tags.append(ue.Name(key))
        light.set_editor_property("tags", tags)
    tagged += 1

if tagged == 0:
    raise RuntimeError("No daylight sources found")
# Asset usage flags must be persisted before cooking, even with a null RHI.
pine = ue.EditorAssetLibrary.load_asset("/Game/Manor/Surfaces/M_Pine_Indigo")
if pine:
    pine.set_editor_property("used_with_nanite", True)
    if not ue.EditorAssetLibrary.save_loaded_asset(pine, only_if_is_dirty=False):
        raise RuntimeError("Could not save pine material")

if not ue.EditorLoadingAndSavingUtils.save_current_level():
    raise RuntimeError("Could not save runtime level")
ue.log("MANOR_MAP_READY daylight=%d lights=%d" % (tagged, len(lights)))
