"""Adds the page "RendMD: more settings" to Movie Duels' graphics settings menus (Update 9 of 25 December 2026 or later).
The game has its own RendMD page (page 3 of the renderer menu); it stays as it is. The page added here comes after it and has
the settings that page leaves out.      usage: menu.py <folder with setup.menu and ingamesetup.menu> <out folder>"""
import sys,re,os
src,out=sys.argv[1:3]; os.makedirs(out,exist_ok=True)
ROWS=[
 ('Time Of Day:','rmd_time',[('Day',0),('Sunset',1),('Night',2)],'Open worlds with day, sunset and night (Tatooine).'),
 ('Room Lights:','rmd_roomLights',[('@MENUS_OFF',0),('Low',.15),('Half',.4),('@MENUS_ON',1)],'Lamps of the room, for filming in the dark. Works at once, on maps made for it.'),
 ('Blade Style:','rmd_saberStyle',[('From saber menu',0),('Ep. 1 Phantom Menace',1),('Ep. 2 Attack Of The Clones',2),('Ep. 3 Revenge Of The Sith',3),('Ep. 4 A New Hope',4),('Ep. 5 Empire Strikes Back',5),('Ep. 6 Return Of The Jedi',6),('Ep. 7 Force Awakens',7),('Ep. 8 Last Jedi',8),('Ep. 9 Rise Of Skywalker',9),('BetterSabers',10),('Clone Wars (Zinney)',11),('Clone Wars Rough (Zinney)',13),('Shadow Lord (Zinney)',12),('Rebels',14)],'Look of the solid 3D blades. The first choice follows the film picked in the saber menu.'),
 ('Blade Width:','rmd_saberWidth',[('Thin',.8),('Normal',1),('Wide',1.25)],'Width of the solid 3D blades.'),
 ('Saber Glow:','rmd_saberGlow',[('Soft',.6),('Normal',1),('Strong',1.5)],'Coloured glow around the solid 3D blades.'),
 ('Swing Blur:','rmd_saberBlur',[('@MENUS_OFF',0),('Light',.5),('Film',1),('Long',2)],'Blur of a solid 3D blade along its swing.'),
 ('Swing Trail:','rmd_saberStroke',[('Film blur',0),('Clone Wars (Zinney)',1),('Shadow Lord (Zinney)',2)],'What a swing leaves behind: the blade blurred like film, or a stroke drawn by Zinney. For the solid 3D blades.'),
 ('Saber Light Reach:','rmd_saberReach',[('Near',260),('Normal',420),('Far',640)],'How far the light of a blade goes. Far costs frame rate.'),
 ('Clash Flash:','rmd_clash',[('@MENUS_OFF',0),('Soft',.6),('Normal',1),('Strong',1.5)],'Flash, sparks and light when blades meet.'),
 ('Reflections:','rmd_reflections',[('@MENUS_OFF',0),('Soft',.5),('Normal',.85),('Strong',1)],'How strong polished floors and metal mirror the room.'),
 ('Lamp Glow:','rmd_lights',[('Soft',5),('Normal',9),('Bright',14)],'Brightness of lamps and light strips.'),
 ('Character Light:','rmd_characterLight',[('Natural',1),('Normal',1.5),('Bright',2),('Hero',2.6)],'Extra light on characters, so faces read in dark rooms.'),
 ('Heat And Embers:','rmd_heat',[('@MENUS_OFF',0),('Light',.6),('Normal',1),('Strong',2)],'Shimmering air and glowing ash over lava.'),
 ('Desert Dust:','rmd_dust',[('@MENUS_OFF',0),('Light',.5),('Normal',1),('Heavy',1.7)],'Open maps: wind and sunlight in the dust, plumes behind speeders and feet.'),
 ('Sun Glare:','rmd_glare',[('@MENUS_OFF',0),('Normal',1),('Strong',1.7)],'The glare when you look at the sun.'),
 ('People In Maps:','rmd_actors',[('@MENUS_OFF',0),('Near',.5),('Normal',1),('Far',2)],'People, droids and ships that live in a map, and how far away they are drawn.'),
 ('Vignette:','rmd_vignette',[('@MENUS_OFF',0),('Light',.25),('Strong',.5)],'Darker corners.'),
 ('On Every Map:','rmd_allMaps',[('@MENUS_OFF',0),('@MENUS_ON',1)],'Maps without RendMD light of their own as well, with the light they came with. Next map load.'),
 ('Film Room Light:','rmd_filmLight',[('@MENUS_OFF',0),('@MENUS_ON',1)],'Rooms lit after the film, with traced shadows. Takes effect when the map is loaded again.'),
]
def item(i,t,group):
    text,cv,opts,desc=t; y=158+13*i
    o='\n'.join('				%s 	%g '%(n if n[0]=='@' else '"%s"'%n,v) for n,v in opts)
    return f'''		itemDef 
		{{	
			name				{cv}
			group				{group}
			type				ITEM_TYPE_MULTI
			text				"{text}"
			rect				315 {y} 305 13
			textalign			ITEM_ALIGN_RIGHT
			textalignx			150
			textaligny			0
			font 				5
			textscale			0.14
			forecolor			1 1 1 0.9
			descText			"{desc}"
			cvar				"{cv}"
			cvarFloatList		
			{{  
{o}
			}}
			visible				0
			
			mouseenter 
			{{ 
				setitemrect			highlight21			315 {y+1} 305 13
				show			highlight21
			}}
			mouseexit 
			{{ 
				hide			highlight21
			}} 
			action 
			{{ 
				play			"sound/interface/button1.wav" ;
			}}
		}}

'''
def block(s,name):
    m=re.search(r'\bname\s+'+name+r'\s*\n',s); i=s.rindex('itemDef',0,m.start()); i=s.rindex('\n',0,i)+1; d=0; k=s.index('{',i)
    while True:
        d+=s[k]=='{'; d-=s[k]=='}'; k+=1
        if d==0: break
    return i,s.index('\n',k)+1
def one(b,a,c):
    b,n=re.subn(a,c,b); assert n==1,(a,n); return b
for f in('setup.menu','ingamesetup.menu'):
    s=open(f'{src}/{f}',encoding='latin1',newline='').read(); nl='\r\n' if '\r\n' in s else '\n'; s=s.replace('\r\n','\n'); n0=s.count('itemDef')
    assert 'rend2_page3' in s and 'rend2_page4' not in s,'these menus have no RendMD page of the game, or have been worked on already'
    part=lambda n:s[slice(*block(s,n))]
    new4=lambda b:b.replace('rend2_page3','rend2_page4')
    R=one(part('rightarrow_rend2_page3'),r'\bgroup','group'); R=new4(R)                                      # page 4 > page 1
    L=new4(part('leftarrow_rend2_page3')); L=one(L,r'show\s+rend2_page2\b','show			rend2_page3'); L=one(L,r'setfocus\s+leftarrow_rend2_page2\b','setfocus		leftarrow_rend2_page3')
    P=one(new4(part('page_rend2_page3')),r'@MD_MENU_MAIN_PAGE_3','"RendMD +"')
    # whatever closes page 3 closes page 4
    s=re.sub(r'(\bhide\s+rend2_page3\b[ \t]*;?)',lambda m:m.group(1).rstrip(' \t;')+' ; hide			rend2_page4 ;',s)
    i,j=block(s,'rightarrow_rend2_page3'); b=s[i:j]
    b=one(b,r'show\s+rend2\n','show			rend2_page4\n'); b=one(b,r'setfocus\s+rightarrow_rend2\n','setfocus		rightarrow_rend2_page4\n'); b=re.sub(r' ; hide\s+rend2_page4 ;','',b); s=s[:i]+b+s[j:]
    i,j=block(s,'page_rend2_page3')
    s=s[:j]+'\n		// RendMD: more settings (rendmd/tools/menu.py)\n'+''.join(item(k,t,'rend2_page4') for k,t in enumerate(ROWS))+R+'\n'+L+'\n'+P+'\n'+s[j:]
    assert s.count('{')==s.count('}')
    open(f'{out}/{f}','w',encoding='latin1',newline='').write(s.replace('\n',nl)); print(f,n0,'->',s.count('itemDef'),'items; closes page 4 in',len(re.findall(r'hide\s+rend2_page4',s)),'places')
