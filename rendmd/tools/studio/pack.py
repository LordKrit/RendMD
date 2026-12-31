"""python pack.py OUT.pk3 [folder with levelshots]: makes the two film sets and packs them with the looks of the film mode (RendMD_film.pk3)."""
import sys, os, subprocess, zipfile, tempfile, glob
here = os.path.dirname(os.path.abspath(__file__)); data = os.path.join(here, '..', '..', 'gamedata')
with tempfile.TemporaryDirectory() as t:
    subprocess.check_call([sys.executable, os.path.join(here, 'sets.py'), t])
    with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        put = lambda root, sub: [z.write(f, os.path.relpath(f, root).replace('\\', '/')) for f in sorted(glob.glob(os.path.join(root, sub, '**', '*'), recursive=True)) if os.path.isfile(f)]
        for d in ('maps', 'shaders', 'textures', 'rendmd'): put(t, d)
        for m in ('rmd_studio', 'rmd_stage'): put(data, 'rendmd/' + m)
        z.write(os.path.join(data, 'rendmd', 'film.cfg'), 'rendmd/film.cfg')
        for f in glob.glob(os.path.join(sys.argv[2], 'rmd_*.jpg')) if len(sys.argv) > 2 else []: z.write(f, 'levelshots/' + os.path.basename(f))
        print(sys.argv[1], len(z.namelist()), 'files')
