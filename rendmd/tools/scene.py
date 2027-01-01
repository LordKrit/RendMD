"""profile json -> scene.cfg for the renderer. usage: scene.py profile.json out"""
import json,sys
C=json.load(open(sys.argv[1])); o=['// RendMD: '+C.get('comment','')]
for z in C['zones']: o.append('zone %g %g %g %g %g %g %g %g %g %g   // %s'%(*z['min'],*z['max'],*z['lamp'],z.get('dim',1),z['name']))
for c in C.get('columns',[]): o.append('column %g %g %g %g'%tuple(c))
for k in('plasma','glass','strip'):
    if k in C: o.append(k+' '+C[k])
for d in C.get('drop',[]): o.append('drop '+d)
for q in C.get('retex',[]): o.append('retex '+' '.join(str(x) for x in q))
for q in C.get('shafts',[]): o.append('shaft '+' '.join('%g'%x for x in q))
if 'materials_from' in C: o.append('materials '+C['materials_from'])
if 'haze' in C: o.append('haze %g %g %g %g'%tuple(C['haze']))
if 'embers' in C: o.append('embers %g %g %g %g %g %g %g'%tuple(C['embers']))
if 'sky_tint' in C: o.append('sky %g %g %g'%tuple(C['sky_tint']))
if 'exposure' in C: o.append('exposure %g'%C['exposure'])
o+=C.get('air',[])      # lines for scene.cfg as they are: vapor, mist, more shafts
open(sys.argv[2],'w').write('\n'.join(o)+'\n')
