Empire Earth: Age of AI
=======================

An unofficial fan mod for Empire Earth 1.04 and The Art of Conquest. Not
affiliated with or endorsed by the rights holders of Empire Earth.

Computer players that play fair - they pay full price and see only what they
have scouted - and still build, expand, defend and attack like a player. Plus
fixes for the game itself: windowed and borderless mode, a camera that zooms
out further, selections of more than 63 units, smoother movement and more.

The mod was written largely with AI coding tools.


Installing
----------

Unpack the zip into your Empire Earth folder, next to "Empire Earth.exe".
It adds:

  ageofai.dll          the mod (the game loads it by itself)
  ageofai_config.exe   every setting in one window, with its explanation
  ageofai\             the settings (ageofai.ini), the AI personalities,
                       the log, this file and changelog.md

Then start Empire Earth as usual.

Updating from an older version: let the zip replace every file, ageofai.ini
included - settings change between versions - and make your own changes to
it again. What changed, and what to change in your own personalities:
changelog.md in this folder.

Works with: the GOG version, the Steam Gold Edition, the Vanilla setup from
empireearth.eu and NeoEE (Empire Earth 1.04), and The Art of Conquest
(EE-AOC.exe). Big maps and armies need 4 GB of memory: ageofai_config.exe,
page Game, button Game exe.


Switching it off
----------------

To play the original game, set enabled=0 at the top of ageofai\ageofai.ini.
To uninstall, delete ageofai.dll, ageofai_config.exe and the ageofai folder.
If you switched on "Settings in a file" in ageofai_config.exe, switch it off
there first - the game won't start without the DLL while it is on.


Multiplayer
-----------

Not ready yet: the main menu's Multiplayer button shows a box and stays in the
menu. To try it anyway, every player sets multiplayer=1 in ageofai.ini. The
host's Start then waits until every PC has the same mod version,
personalities and settings, and says what differs; a PC that differs gets a
"Host's settings" button in the lobby. Expect problems even then. Never in
NeoEE's ranked games. To play with players who don't have the mod, set
vanilla_compatible=1 (the game plays as the original, the mod keeps only the
picture, camera, sound and interface) or enabled=0.


More
----

Source code, documentation and bug reports:
  https://github.com/Grille/Empire-Earth-Age-of-AI

If something goes wrong, the log ageofai\ageofai_log.csv helps with a report.


License
-------

Copyright (C) 2026 Paul Hirch and the Age of AI contributors (see the git
history). Free software under the GNU General Public License v3.0 (LICENSE.txt
in this folder), with an additional permission (LICENSE-EXCEPTION.txt): you
may use, share and change it, and anything you distribute that is built from
it must be published under the same license, with its source code - the
source is at the address above. The permission lets it be shipped together
with Empire Earth, The Art of Conquest or a program built from them, such as
OpenEE64, without the GPL applying to the game's own code.

Empire Earth and its files belong to their rights holders and are not part of
this mod.
