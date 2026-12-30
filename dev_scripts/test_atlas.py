#!/usr/bin/env python3
"""Run preserved Atlas host contracts against live source, with sanitizers.
These tests use host mocks, not the GBA ABI or an emulator.
"""
import os
import argparse
from pathlib import Path
import subprocess
R = Path(__file__).resolve().parents[1]
OUT = R / 'build/atlas-tests'
OUT.mkdir(parents=True, exist_ok=True)
world = ['terrain','mountain','tiles','tiles_data','stream','plan','climate','region','habitat','water','geo','ocean']
groups = {
    'group actor_identity': ['group'],
    'transport': ['transport', 'mount_motion'],
    'actor_identity ride_trust': ['ride_trust'],
    'actor_identity spatial_memory': ['spatial_memory'],
    'actor_identity spatial_footprint': ['spatial_footprint'],
    'transport_profile transport': ['transport_profile'],
    ' '.join(world)+' cave transport_terrain': ['transport_terrain'],
    'vitals': ['vitals'],
    'diet actor_identity': ['diet'],
    'water_food': ['water_food'],
    'land_food diet actor_identity': ['land_food'],
    'tiles_data': ['land_habitat','outlet_art43','cliff_art44','cave_facade45','bed_art46','mountain_art49','rapid_art50','shore_art50','stream_polar','stream_frontier_native','stream_poison_native','stream_optics'],
    'sight': ['sight'],
    'calls': ['calls'],
    'relations': ['relations'],
    'sight duel vitals actor_identity tactics calls relations social roam orchard ecology diet water_food land_food group ride_trust transport_profile': ['activity','crop_care','first_aid','flee_native','behavior','tactical_choices','territorial_encounter','perception_native','peer_attention','danger_response','danger_exits','context_reactions','encounters','bonds','orchard','water_ecology','land_ecology','predation','group_native','signal_native','protection','rally_native'],
    ' '.join(world)+' cave': ['caves','cave_art','rock_frames38','rock_frames39','cave_entrance45','cave_physical45','terrain_final54'],
    'climate': ['climate','rain33'],
    'region': ['region'],
    'place': ['place'],
    'state weather': ['state','state_codec','weather'],
    'state weather discovery': ['cave_survey'],
    'state map_nav weather': ['map_nav'],
    'discovery': ['discovery'],
    'pokemon diet field_notes': ['field_notes','field_notes_legacy'],
    'pokemon': ['atlas_pokemon', 'atlas_pokemon_boundaries', 'habitat_fingerprint', 'volcanic_habitat_legacy'],
    'range': ['range'],
    'pokemon range': ['habitat_ranges', 'volcanic_habitat'],
    ' '.join(world)+' pokemon range': ['habitat_witnesses','family_habitat_witnesses','receiving_water_habitat','freshwater_bank'],
    'actor_identity roam': ['roam'],
    'actor_identity': ['atlas_actor_identity', 'actor_identity_property'],
    'actor_identity actor_admission': ['actor_admission'],
    'actor_identity actor_admission actor_runtime': ['actor_runtime'],
    ' '.join(world): ['outlet_water43','elevated_waterfall43','polished_waterfall44','landscape42','gorge_water42','gorge42','route_falls41','visual_geometry','terrain36','hydraulic37','hydraulic_banks38','ground_ecotone','boulders','surface_depth','underwater40','underwater46','deep_ocean47','highland_slopes','mountain35','mountain48','mountain_cover49','water_polish50','coast_morphology51','coast_hydrology51','beach_transition52','beach_cache52','grove_stands53','coastal_groves53','vegetation53','biome_fringe54','water_polish54','ocean33','drain33','planet33','ascent34','slopes','taiga','foliage','visible_banks','ground_junctions','grove_spacing','grove_seam','stream31','landing31','tall_cover','restore','restore_stream','dry_stream','crown_repair','reed_repair','dry_rules','shore','sand_edge_scene','tile_rules','terrain','river_spawn','swim','ford','lilies','regional','biome_art','groves','bank_flowers','crossing','opening','cascades','passes','plan','geo','stream','stream_wrap','ground_presentation','marsh_groups','landing_repair','lake_inlets','confluences','connected_relief','foothills','ocean_generation','relief_generation','bank_generation','erosion_generation','bathymetry','island_generation','volcano','rock_ground','estuary_generation','small_network','floodplain_generation','creek_generation','dune_tiles','dune_generation','material_edges','rock_sand','rock_snow','snow_sand','mesa','headwater_generation','headwater_stream','coast_tiles','coast_generation','coast_stream','karst_stream','karst_search','karst','canyon','canyon_stream','wet_floodplain','wet_floodplain_stream','distributary','distributary_stream','frame_division','climate_transport','vegetation','undergrowth','blooms','ice','sand_corners','material_corners','pair_corners','low_hills','low_hills_water'],
    'habitat': ['habitat_equivalence'],
    'mountain tiles tiles_data': ['atlas_tiles'],
    '': ['gait_score','ground_stride','study_motion','sightings','greeting_feedback','memory_map_colors','canopy54','landform_polish54','beach_vegetation52','coast_warp51','mountain_art48','actor_save_object','gorge_profile42','gorge_profile44','waterfall_profile41','habitat_weight','land_suitability','water_suitability','graphics_guard','intent','schedule','metatile_roles','water_equivalence','water_junctions','bank_profile','canyon_profile','wet_floodplain_profile','estuary_profile','floodplain_profile','creek_profile','creek_budget','headwater_budget','distributary_budget'],
    'plan climate': ['plan_cache_native'],
    ' '.join(world)+' place': ['lake_identity','river_identity','plan_storage'],
}
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--case',action='append',choices=sorted(case for cases in groups.values() for case in cases),
                    help='Run a named contract; repeat for multiple cases. Default: complete suite.')
selected=parser.parse_args().case
if not selected or 'gait_score' in selected:
    subprocess.run(['python3', 'dev_scripts/atlas_pose_art.py', '--check'], cwd=R, check=True)
if not selected or 'transport_profile' in selected:
    subprocess.run(['python3', 'dev_scripts/atlas_transport_profiles.py', '--check'], cwd=R, check=True)
    subprocess.run(['python3', 'tests/atlas/test_transport_profiles.py'], cwd=R, check=True)
if not selected or 'land_food' in selected:
    subprocess.run(['python3', 'dev_scripts/atlas_land_diets.py', '--check'], cwd=R, check=True)
    subprocess.run(['python3', 'tests/atlas/test_land_diet_catalog.py'], cwd=R, check=True)
if not selected or any(case in selected for case in ('range', 'habitat_ranges', 'habitat_witnesses', 'family_habitat_witnesses', 'habitat_weight', 'volcanic_habitat')):
    subprocess.run(['python3', 'dev_scripts/atlas_range_families.py', '--check'], cwd=R, check=True)
    subprocess.run(['python3', 'dev_scripts/atlas_habitat_supplements.py', '--check'], cwd=R, check=True)
    subprocess.run(['python3', 'dev_scripts/atlas_land_calibration.py', '--check'], cwd=R, check=True)
    subprocess.run(['python3', 'tests/atlas/test_land_calibration.py'], cwd=R, check=True)
    subprocess.run(['python3', 'tests/atlas/test_habitat_supplements.py'], cwd=R, check=True)
    subprocess.run(['python3', 'tests/atlas/test_fixture_policy.py'], cwd=R, check=True)
if not selected or 'atlas_pokemon' in selected:
    subprocess.run(['python3', 'dev_scripts/atlas_habitats.py', '--check'], cwd=R, check=True)
    subprocess.run(['python3', 'tests/atlas/test_habitat_candidates.py'], cwd=R, check=True)
    subprocess.run(['python3', 'tests/atlas/test_aquatic_catalog.py'], cwd=R, check=True)
for modules, cases in groups.items():
    for case in cases:
        if selected and case not in selected:continue
        exe = OUT / case
        cmd = [os.environ.get('CC', 'cc'), '-std=c99', '-O1', '-g', '-Wall', '-Wextra',
               '-Werror', '-Wno-unused-parameter', '-fsanitize=address,undefined',
               '-fno-omit-frame-pointer', '-ffunction-sections', '-fdata-sections',
               '-Wl,--gc-sections', '-Itests/atlas/mocks', '-Iinclude']
        if case == "encounters": cmd.append("-DATLAS_MEETING_TEST")
        # Historical climate/roster receipts test the released 400-species
        # broad-pool selector, not the new ecological suitability policy.
        if case in ('atlas_pokemon', 'atlas_pokemon_boundaries', 'habitat_fingerprint', 'volcanic_habitat_legacy', 'field_notes_legacy'):
            cmd.append('-DATLAS_HABITAT_LEGACY')
        test_text = (R / ('tests/atlas/test_' + case + '.c')).read_text()
        cmd += ['src/atlas_' + name + '.c' for name in modules.split()
                if ('/atlas_' + name + '.c\"') not in test_text]
        cmd += ['tests/atlas/test_' + case + '.c', '-o', str(exe)]
        subprocess.run(cmd, cwd=R, check=True)
        subprocess.run([str(exe)], cwd=R, check=True)
        print('PASS:', case, flush=True)
if not selected or 'vitals' in selected:
    subprocess.run(['python3', 'tests/atlas/test_health_overlay_queue.py'], cwd=R, check=True)
if not selected or 'map_nav' in selected:
    subprocess.run(['python3', 'tests/atlas/test_pin_shortcut.py'], cwd=R, check=True)
    subprocess.run(['python3', 'tests/atlas/test_cave_ladder_marker.py'], cwd=R, check=True)
subprocess.run(['python3', str(R / 'tests/atlas/test_object_script.py')], cwd=R, check=True)
subprocess.run(['python3', str(R / 'tests/atlas/test_sky_native_space.py')], cwd=R, check=True)
subprocess.run(['python3', str(R / 'tests/atlas/test_spatial_selector.py')], cwd=R, check=True)
subprocess.run(['python3', str(R / 'tests/atlas/test_native_assets.py')], cwd=R, check=True)

subprocess.run(['python3', str(R / 'tests/atlas/test_emulator_lock.py')], cwd=R, check=True)

if not selected or 'tile_rules' in selected or 'caves' in selected:
    subprocess.run(['python3', str(R / 'tests/atlas/test_tile_evidence.py')], cwd=R, check=True)

if not selected or 'blooms' in selected:
    subprocess.run(['python3', str(R / 'tests/atlas/test_bloom_animation.py')], cwd=R, check=True)
