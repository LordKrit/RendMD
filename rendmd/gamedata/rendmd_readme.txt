RendMD: cinematic rend2 for Movie Duels (pass 4)

Start:     RendMD.bat in GameData.
Maps:      Own traced light: duel_dotf, duel_mustafar, duel_mus_both, md_afif_jedi, md_afif_sith, md_afif2_jedi, md_afif2_sith, md_mus_jump.
           Every other map runs RendMD with the light it came with (rmd_allMaps 0 turns that off).
Settings:  Setup > Rend2 > pages "RendMD" and "RendMD Sabers".
Console:   exec rmd_fast    exec rmd_high (default)    exec rmd_film (lens blur, four shadowed blades, finest reflections)
Sabers:    rmd_3dSabers 1/0     rmd_saberShadows 0..4     rmd_saberBlur 0..2     rmd_clash 0..2
           rmd_saberStyle 0 = the film picked in the saber menu
             1 Ep1  2 Ep2  3 Ep3  4 Ep4  5 Ep5  6 Ep6  7 Ep7  8 Ep8  9 Ep9  10 BetterSabers
             11 Clone Wars  12 Shadow Lord  13 Clone Wars rough  14 Rebels
Faces:     rmd_faces 1/0 (next map load). Characters listed in rendmd/leave_alone.cfg are never changed.
Lava:      rmd_heat 0..4, shimmer and embers
Tatooine:  map tatooine    (MD_TattooineSWG.pk3). Time of day: exec tatooine_day, tatooine_sunset, tatooine_night, or the settings page
           rmd_time 0 day, 1 sunset, 2 night     rmd_actors 0..4 people, ships and vehicles, how far they are seen (0 none)
           rmd_dust 0..2 wind, whirlwinds and dust behind fast things     rmd_glare 0..1 sun glare
           What moves is in rendmd/tatooine/rides.cfg, music and air in sound.cfg, people in actors.cfg
Off:       rmd_enable 0, then load the map again. Or start the game with the normal launcher.

Credits:   Clone Wars and Shadow Lord blades follow the saber pack by Zinney. His pictures are not in this folder.
