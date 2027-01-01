"""Adds "RendMD: more settings" to the settings menu of Movie Duels Build 18 or later (Update 9 of 30 December 2026).
The new settings menu draws every row by itself (shared/ui/ui_settings.c), so a setting is one short itemDef in
ui/settings/graphics.menu. The game's own rows stay as they are; the rows added here come after the last one and are only there
while RendMD is the renderer.      usage: menu.py <ui/settings/graphics.menu of the game> <out file>
(Builds before 18 had setup.menu and ingamesetup.menu instead: see the history of this file.)"""
import sys,re
OFF,ON='@MENUS_OFF','@MENUS_ON'
LOOKS=[('Auto','auto'),('Cinema','cinema'),('Dust and beams','dust'),('Cold','cold'),('Warm','warm'),('Dark','dark'),('Clean','clean')]
if '--looks' in sys.argv:      # more looks of one's own: --looks "Name=look,Name=look"
    i=sys.argv.index('--looks'); LOOKS+=[tuple(x.split('=')) for x in sys.argv[i+1].split(',')]; del sys.argv[i:i+2]
ROWS=[ # text, cvar, default, choices, explanation
 ('GI mode','rmd_film','0',[(OFF,0),(ON,1)],'The lamps of the map light people and cast their shadows on the floor, beams in the air, film lens and colours. Slower.'),
 ('GI look','rmd_filmLook','auto',LOOKS,'Colours, haze and lens of the GI mode. The light is always the map\'s own.'),
 ('GI ray tracing','rmd_filmRays','1',[(OFF,0),('Renders only',1),('Always',2)],'Light that bounces from walls to people and back, and mirrors. Graphics cards with ray tracing. Always is slow.'),
 ('GI quality','rmd_filmQuality','2',[('Fast',1),('Normal',2),('Best',3)],'Steps through the haze, samples of soft shadows, rays for each point.'),
 ('GI blur nearby','rmd_filmBlurNear','0',[(OFF,0),('Light',.5),(ON,1),('Strong',2)],'Depth of field in front of the character: the floor and things near the camera go soft.'),
 ('GI blur background','rmd_filmBlurFar','1',[(OFF,0),('Light',.5),(ON,1),('Strong',2)],'Depth of field behind the character. Both off: everything is sharp.'),
 ('GI black border','rmd_filmBars','0',[(OFF,0),(ON,1)],'Black bars above and below the picture as in the cinema, or the whole screen.'),
 ('Time of day','rmd_time','0',[('Day',0),('Sunset',1),('Night',2)],'Open worlds with day, sunset and night (Tatooine).'),
 ('Room lights','rmd_roomLights','1',[(OFF,0),('Low',.15),('Half',.4),(ON,1)],'Lamps of the room, for filming in the dark. Works at once, on maps made for it.'),
 ('Film room light','rmd_filmLight','1',[(OFF,0),(ON,1)],'Rooms lit after the film, with traced shadows. Takes effect when the map is loaded again.'),
 ('On every map','rmd_allMaps','1',[(OFF,0),(ON,1)],'Maps without RendMD light of their own as well, with the light they came with. Next map load.'),
 ('People in maps','rmd_actors','1',[(OFF,0),('Near',.5),('Normal',1),('Far',2)],'People, droids and ships that live in a map, and how far away they are drawn.'),
 ('Character light','rmd_characterLight','1.5',[('Natural',1),('Normal',1.5),('Bright',2),('Hero',2.6)],'Extra light on characters, so faces read in dark rooms.'),
 ('Character detail','rmd_characterDetail','1',[(OFF,0),('Light',.6),('Normal',1)],'Threads in cloth, pores in skin, grain in leather. Without it characters look like plastic.'),
 ('Lamp glow','rmd_lights','9',[('Soft',5),('Normal',9),('Bright',14)],'Brightness of lamps and light strips.'),
 ('Mirror strength','rmd_reflections','0.85',[(OFF,0),('Soft',.5),('Normal',.85),('Strong',1)],'How strong polished floors and metal mirror the room.'),
 ('Sun glare','rmd_glare','1',[(OFF,0),('Normal',1),('Strong',1.7)],'The glare when you look at the sun.'),
 ('Heat and embers','rmd_heat','0.6',[(OFF,0),('Light',.6),('Normal',1),('Strong',2)],'Shimmering air and glowing ash over lava.'),
 ('Desert dust','rmd_dust','1',[(OFF,0),('Light',.5),('Normal',1),('Heavy',1.7)],'Open maps: wind and sunlight in the dust, plumes behind speeders and feet.'),
 ('Vignette','rmd_vignette','0.25',[(OFF,0),('Light',.25),('Strong',.5)],'Darker corners.'),
 ('Blade style','rmd_saberStyle','0',[('From saber menu',0),('Ep. 1 Phantom Menace',1),('Ep. 2 Attack Of The Clones',2),('Ep. 3 Revenge Of The Sith',3),('Ep. 4 A New Hope',4),('Ep. 5 Empire Strikes Back',5),('Ep. 6 Return Of The Jedi',6),('Ep. 7 Force Awakens',7),('Ep. 8 Last Jedi',8),('Ep. 9 Rise Of Skywalker',9),('BetterSabers',10),('Clone Wars (Zinney)',11),('Clone Wars Rough (Zinney)',13),('Shadow Lord (Zinney)',12),('Rebels',14)],'Look of the solid 3D blades. The first choice follows the film picked in the saber menu.'),
 ('Blade width','rmd_saberWidth','1',[('Thin',.8),('Normal',1),('Wide',1.25)],'Width of the solid 3D blades.'),
 ('Blade glow','rmd_saberGlow','1',[('Soft',.6),('Normal',1),('Strong',1.5)],'Coloured glow around the solid 3D blades.'),
 ('Blade blur','rmd_saberBlur','1',[(OFF,0),('Light',.5),('Film',1),('Long',2)],'Blur of a solid 3D blade along its swing.'),
 ('Swing trail','rmd_saberTrail','0',[(OFF,0),('Light',.5),('Normal',1),('Strong',2)],'A coloured streak behind the white swing of a solid 3D blade. The films have none.'),
 ('Swing stroke','rmd_saberStroke','0',[('As the blade was made',0),('Clone Wars (Zinney)',1),('Shadow Lord (Zinney)',2)],'A stroke drawn by Zinney behind every solid 3D blade.'),
 ('Blade light reach','rmd_saberReach','260',[('Near',260),('Normal',420),('Far',640)],'How far the light of a blade goes. Far costs frame rate.'),
 ('Clash flash','rmd_clash','1',[(OFF,0),('Soft',.6),('Normal',1),('Strong',1.5)],'Flash and light when blades meet.'),
]
MARK='//	RENDMD: MORE SETTINGS'
def add(s):
    if MARK in s: raise SystemExit('the rows are in there already')
    if 'settingsPage' not in s: raise SystemExit('this is not a settings page of Build 18 or later')
    nl='\r\n' if '\r\n' in s else '\n'; t=s.replace('\r\n','\n')
    i=t.rindex('\n\t\t\trow\n'); d=0; i=t.rindex('itemDef',0,i)            # the last row: behind its closing bracket
    for m in re.finditer(r'"[^"\n]*"|//[^\n]*|[{}]',t[i:]):
        d+={'{':1,'}':-1}.get(m[0],0)
        if m[0]=='}' and d==0: i+=m.end(); break
    o=['','','\t\t'+MARK,'','\t\titemDef','\t\t{','\t\t\trow','\t\t\trenderer\t\t3','\t\t\ttype\t\t\tITEM_TYPE_TEXT','\t\t\ttext\t\t\t"RendMD: more settings"','\t\t}']
    for text,cv,de,opts,desc in ROWS:
        if '"%s"'%cv in t: continue                                         # the game has a row for it by now
        words=any(isinstance(v,str) for _,v in opts); assert de in [v for _,v in opts] if words else float(de) in [float(v) for _,v in opts],cv
        o+=['','\t\titemDef','\t\t{','\t\t\tname\t\t\t"%s"'%cv,'\t\t\trow','\t\t\trenderer\t\t3','\t\t\ttype\t\t\tITEM_TYPE_MULTI','\t\t\ttext\t\t\t"%s"'%text,'\t\t\tdesctext\t\t"%s"'%desc,
            '\t\t\tcvar\t\t\t"%s"'%cv,'\t\t\tcvarStrList\t\t{ %s }'%' , '.join('"%s" , "%s"'%x for x in opts) if words else '\t\t\tcvarFloatList\t{ %s }'%' '.join('"%s" %g'%x for x in opts),'\t\t\tdefault\t\t\t"%s"'%de,'\t\t}']
    return (t[:i]+'\n'.join(o)+t[i:]).replace('\n',nl)
if __name__=='__main__':
    s=open(sys.argv[1],encoding='latin1',newline='').read(); open(sys.argv[2],'w',encoding='latin1',newline='').write(add(s))
