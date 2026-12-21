"""Exercise both orders of the separate speed and collision registrations."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
if not os.environ.get('OPENEE64'):
    raise SystemExit('Set OPENEE64 to the OpenEE64 source checkout')
engine = Path(os.environ['OPENEE64'])
src = (root / 'openee64/api/movement.cpp').read_text()
aoc = (engine / 'src/Art of Conquest/Empire Earth/Physics Thread/EEPMSpaceship.cpp').read_text()
forward = aoc[aoc.index('void EEPMSpaceship::AfterStep('):].split('\n}', 1)[0] + '\n}'
assert 'EEPhysicsModel::AfterStep(inUnit);' in forward
# Run the production class discriminator, registration and dispatch bodies with
# distinct model objects. The synthetic next entry records the stock fallback.
last_slot = 'static speed_decide_hook sHook_space_speed_decide;'
parts = [
    src[src.index('static int CollideModel('):src.index('extern "C" void eepm_land_collide')],
    src[src.index('extern "C" {\ntypedef int (*speed_decide_hook)'):src.index(last_slot) + len(last_slot)],
    src[src.index('extern "C" int patch_spaceship('):src.index('extern "C" double (*sNext_speed_step)')],
    forward,
]
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work / 'movement.inc').write_text('\n'.join(parts))
    exe = work / 'check'
    subprocess.run(['clang++', '-std=c++17', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', work, root / 'tests/space_collision.cpp', '-o', exe], check=True)
    # A new process gives each order empty callback slots.
    results = [subprocess.run([exe, *args], timeout=10).returncode for args in ([], ['reverse'])]
    if any(results):
        raise SystemExit(f'Spaceship checks failed (speed first, collision first): {results}')
print('PASS spaceship registration in both orders, AoC forwarding, naval independence and stock fallback')
