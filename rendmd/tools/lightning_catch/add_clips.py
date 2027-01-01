# Puts the clips of the lightning catch behind the last frame of any Movie Duels skeleton (_humanoid.gla, pal_f9.gla ...) and their names into animation.cfg.
#   add_clips.py <in.gla> <out.gla> [<animation.cfg> <new animation.cfg>]
# Every frame the skeleton has keeps its number. Put the results into a pk3 (models/players/_humanoid/...).
# One animation.cfg serves all skeletons of that folder: they all need the same number of frames before the clips are added. Only standard Python.
import sys, os
import clipsc
def main(src, dst, cfg=None, out_cfg=None):
    d = open(src, 'rb').read(); n = clipsc.head(d)[0]; out, k = clipsc.extend(d, clipsc.data(), n)
    open(dst, 'wb').write(out); print('%s: %d -> %d frames' % (os.path.basename(src), n, k))
    if cfg: open(out_cfg, 'wb').write(clipsc.names(open(cfg, 'rb').read(), n)); print('%s: %d names' % (os.path.basename(out_cfg), len(clipsc.CLIPS)))
if __name__ == '__main__':
    if len(sys.argv) not in (3, 5): sys.exit('add_clips.py <in.gla> <out.gla> [<animation.cfg> <new animation.cfg>]')
    main(*sys.argv[1:])
