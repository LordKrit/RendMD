"""adds the RendMD page to the graphics settings menus. usage: menu.py <ui dir> <out dir>"""
import sys,re,os
src,out=sys.argv[1:3]; os.makedirs(out,exist_ok=True)
ROWS=[
 ('RendMD Lighting:','rmd_enable',[('@MENUS_OFF',0),('@MENUS_ON',1)],'The cinematic renderer. Takes effect when the map is loaded again.'),
 ('On Every Map:','rmd_allMaps',[('@MENUS_OFF',0),('@MENUS_ON',1)],'Maps without RendMD light of their own as well, with the light they came with. Next map load.'),
 ('Film Room Light:','rmd_filmLight',[('@MENUS_OFF',0),('@MENUS_ON',1)],'Rooms lit after the film, with traced shadows. Takes effect when the map is loaded again.'),
 ('Reflections:','rmd_reflections',[('@MENUS_OFF',0),('Soft',.5),('Normal',.85),('Strong',1)],'How strong polished floors and metal mirror the room.'),
 ('Reflection Quality:','rmd_reflectionSteps',[('Fast',12),('Normal',24),('Film',40)],'Finer reflections cost frame rate.'),
 ('Contact Shadows:','rmd_contactShadows',[('@MENUS_OFF',0),('Soft',.5),('Normal',.75),('Strong',1)],'Small shadows where things touch.'),
 ('Character Shadows:','rmd_characterShadows',[('@MENUS_OFF',0),('Soft',.5),('Normal',.8),('Strong',1)],'Soft shadows characters leave on floors and walls.'),
 ('Better Faces:','rmd_faces',[('@MENUS_OFF',0),('@MENUS_ON',1)],'Skin, eyes and hair of the Movie Duels characters. Next map load.'),
 ('Character Light:','rmd_characterLight',[('Natural',1),('Normal',1.5),('Bright',2),('Hero',2.6)],'Extra light on characters, so faces read in dark rooms.'),
 ('Lamp Glow:','rmd_lights',[('Soft',5),('Normal',9),('Bright',14)],'Brightness of lamps and light strips.'),
 ('Bloom:','rmd_bloom',[('@MENUS_OFF',0),('Soft',.03),('Normal',.05),('Strong',.1)],'Glow around bright things.'),
 ('Haze:','rmd_fog',[('@MENUS_OFF',0),('Light',.5),('Normal',1),('Thick',2)],'Air you can see in big rooms.'),
 ('Heat And Embers:','rmd_heat',[('@MENUS_OFF',0),('Light',.6),('Normal',1),('Strong',2)],'Shimmering air and glowing ash over lava.'),
 ('Motion Blur:','rmd_motionBlur',[('@MENUS_OFF',0),('Light',.25),('Film',.5),('Strong',1)],'Blur of fast movement.'),
 ('Lens Blur:','rmd_lensBlur',[('@MENUS_OFF',0),('Light',.5),('Film',1),('Strong',2)],'Out of focus background. The lens follows the nearest character. For screenshots and filming.'),
 ('Smooth Edges (TAA):','rmd_taa',[('@MENUS_OFF',0),('@MENUS_ON',1)],'Temporal anti-aliasing.'),
 ('Room Lights:','rmd_roomLights',[('@MENUS_OFF',0),('Low',.15),('Half',.4),('@MENUS_ON',1)],'Lamps of the room, for filming in the dark. Works at once, on maps made for it.'),
 ('Exposure:','rmd_exposure',[('Darker',-.5),('Normal',0),('Brighter',.5),('Brightest',1)],'Overall brightness of the picture.'),
 ('Film Grain:','rmd_grain',[('@MENUS_OFF',0),('Light',.35),('Strong',.8)],'Fine film grain.'),
 ('Vignette:','rmd_vignette',[('@MENUS_OFF',0),('Light',.25),('Strong',.5)],'Darker corners.'),
]
SABERS=[
 ('3D Blades:','rmd_3dSabers',[('@MENUS_OFF',0),('@MENUS_ON',1)],'Blades as solid rods of light. Off shows the pictures of the game.'),
 ('Blade Style:','rmd_saberStyle',[('From saber menu',0),('Ep. 1 Phantom Menace',1),('Ep. 2 Attack Of The Clones',2),('Ep. 3 Revenge Of The Sith',3),('Ep. 4 A New Hope',4),('Ep. 5 Empire Strikes Back',5),('Ep. 6 Return Of The Jedi',6),('Ep. 7 Force Awakens',7),('Ep. 8 Last Jedi',8),('Ep. 9 Rise Of Skywalker',9),('BetterSabers',10),('Clone Wars (Zinney)',11),('Clone Wars Rough (Zinney)',13),('Shadow Lord (Zinney)',12),('Rebels',14)],'Look of the blades. The first choice follows the film picked in the saber menu.'),
 ('Blade Width:','rmd_saberWidth',[('Thin',.8),('Normal',1),('Wide',1.25)],'Width of the blades.'),
 ('Saber Brightness:','rmd_sabers',[('Soft',3),('Normal',5),('Bright',8)],'Brightness of the blades.'),
 ('Saber Room Light:','rmd_saberLight',[('Soft',.5),('Normal',1),('Strong',1.6)],'How strong sabers light rooms and characters.'),
 ('Saber Glow:','rmd_saberGlow',[('Soft',.6),('Normal',1),('Strong',1.5)],'Coloured glow around the blades.'),
 ('Swing Blur:','rmd_saberBlur',[('@MENUS_OFF',0),('Light',.5),('Film',1),('Long',2)],'Blur of the blade along its swing.'),
 ('Saber Light Reach:','rmd_saberReach',[('Near',260),('Normal',420),('Far',640)],'How far the light of a blade goes. Far costs frame rate.'),
 ('Saber Shadows:','rmd_saberShadows',[('@MENUS_OFF',0),('One Blade',1),('Two Blades',2),('Four Blades',4)],'Shadows thrown by the light of the nearest blades. Costs frame rate.'),
 ('Clash Flash:','rmd_clash',[('@MENUS_OFF',0),('Soft',.6),('Normal',1),('Strong',1.5)],'Flash, sparks and light when blades meet.'),
]
def item(i,t,group='rendmd'):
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
    m=re.search(r'\bname\s+'+name+r'\s*\n',s); i=s.rindex('itemDef',0,m.start()); i=s.rindex('\n',0,i)+1; d=0; j=s.index('{',i)
    k=j
    while True:
        d+=s[k]=='{'; d-=s[k]=='}'; k+=1
        if d==0: break
    return i,s.index('\n',k)+1
for f in('setup.menu','ingamesetup.menu'):
    s=open(f'{src}/{f}',encoding='latin1',newline='').read(); nl='\r\n' if '\r\n' in s else '\n'; s=s.replace('\r\n','\n')
    n0=s.count('itemDef')
    s=re.sub(r'(hide\s+rend2_page2 ;)',r'\1 hide			rendmd ; hide			rendmd2 ;',s)
    parts={n:s[slice(*block(s,n))] for n in('rightarrow_rend2_page2','leftarrow_rend2_page2','page_rend2_page2')}
    s,k1=re.subn(r'(@MENUS_ON ,\s*\n\s*"MovieDuels-rdsp-rend2")(\s*\n)',r'\1 ,\n				"RendMD" ,\n				"MovieDuels-RendMD-rend2"\2',s)
    s,k2=re.subn(r'\{\s*"MovieDuels-rdsp-rend2"\s*\}','{ "MovieDuels-rdsp-rend2" ; "MovieDuels-RendMD-rend2" }',s); print(f,'renderer lists',k1,'tests',k2)
    # page 1 -> RendMD -> page 3 -> page 1
    def edit(name,fn):
        global s
        i,j=block(s,name); s=s[:i]+fn(s[i:j])+s[j:]
    edit('rightarrow_rend2',lambda b:b.replace('show			rend2_page2','show			rendmd').replace('setfocus		rightarrow_rend2_page2','setfocus		rightarrow_rendmd'))
    edit('leftarrow_rend2_page2',lambda b:b.replace('show			rend2\n','show			rendmd2\n').replace('setfocus		leftarrow_rend2\n','setfocus		leftarrow_rendmd2\n'))
    edit('page_rend2_page2',lambda b:b.replace('@MD_MENU_MAIN_PAGE_2','@MD_MENU_MAIN_PAGE_3'))
    R=parts['rightarrow_rend2_page2'].replace('rightarrow_rend2_page2','rightarrow_rendmd').replace('group				rend2_page2','group				rendmd').replace('hide			rend2_page2','hide			rendmd').replace('show			rend2\n','show			rendmd2\n').replace('setfocus		rightarrow_rend2\n','setfocus		rightarrow_rendmd2\n')
    L=parts['leftarrow_rend2_page2'].replace('leftarrow_rend2_page2','leftarrow_rendmd').replace('group				rend2_page2','group				rendmd').replace('hide			rend2_page2','hide			rendmd')
    P=parts['page_rend2_page2'].replace('page_rend2_page2','page_rendmd').replace('group				rend2_page2','group				rendmd').replace('@MD_MENU_MAIN_PAGE_2','"RendMD"')
    G=lambda b:b.replace('group				rend2_page2','group				rendmd2').replace('hide			rend2_page2','hide			rendmd2')
    R2=G(parts['rightarrow_rend2_page2'].replace('rightarrow_rend2_page2','rightarrow_rendmd2')).replace('show			rend2\n','show			rend2_page2\n').replace('setfocus		rightarrow_rend2\n','setfocus		rightarrow_rend2_page2\n')
    L2=G(parts['leftarrow_rend2_page2'].replace('leftarrow_rend2_page2','leftarrow_rendmd2')).replace('show			rend2\n','show			rendmd\n').replace('setfocus		leftarrow_rend2\n','setfocus		leftarrow_rendmd\n')
    P2=G(parts['page_rend2_page2'].replace('page_rend2_page2','page_rendmd2')).replace('@MD_MENU_MAIN_PAGE_2','"RendMD Sabers"')
    i,j=block(s,'page_rend2_page2')
    new='\n		// RendMD: the cinematic renderer (rendmd/menu.py)\n'+''.join(item(k,t) for k,t in enumerate(ROWS))+R+'\n'+L+'\n'+P+'\n'+''.join(item(k,t,'rendmd2') for k,t in enumerate(SABERS))+R2+'\n'+L2+'\n'+P2+'\n'
    s=s[:j]+new+s[j:]
    assert s.count('{')==s.count('}'); open(f'{out}/{f}','w',encoding='latin1',newline='').write(s.replace('\n',nl)); print(f,n0,'->',s.count('itemDef'),'items, hides',s.count('hide			rendmd ;'))
