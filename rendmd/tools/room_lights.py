"""rmd_roomLights: a room whose lamps can be put out while the map runs.
usage: room_lights.py <scene.bin> <light.rmd> <dark.rmd> <light_off.rmd> <part of the glow shaders' names> x0 y0 z0 x1 y1 z1
light.rmd  the map's light as it is delivered
dark.rmd   a second bake of the same scene (same geometry, same lightmap pages) without the lamps of the room
the box    game units, what the lamps reach; everything outside keeps the light of light.rmd
Only blocks, corners and cells that lie in the box are written."""
import sys,struct,numpy as np
T=32
def rmd(p):
    b=open(p,'rb').read();h=struct.unpack_from('<12i',b);n,S,D,v=h[2:6];vol=h[6:9];o=72
    px=np.frombuffer(b,'<u4',n*S*S,o).reshape(n,S,S);o+=n*S*S*4;d=np.frombuffer(b,'u1',n*D*D*3,o).reshape(n,D,D,3);o+=n*D*D*3
    vi=np.frombuffer(b,'<i4',v,o);o+=v*4;vc=np.frombuffer(b,'<u4',v,o);o+=v*4;c=np.frombuffer(b,'<u4',vol[0]*vol[1]*vol[2]*8,o).reshape(-1,8);f=struct.unpack_from('<6f',b,48);return dict(px=px,d=d,vi=vi,vc=vc,c=c,vol=vol,org=np.array(f[:3]),step=np.array(f[3:]),S=S,D=D,n=n)
def scene(p):   # bake.cpp: head, materials, glow pictures, triangles, corners
    b=open(p,'rb').read();m,mats,gl,nt,nv,pages=struct.unpack_from('<6i',b);o=24+mats*44+gl*128*128*12;t=np.frombuffer(b,'<f4',nt*30,o).reshape(nt,3,10);o+=nt*120;i=np.frombuffer(b,'<i4',nt*4,o).reshape(nt,4);o+=nt*16;vi=np.frombuffer(b,'<i4',nv,o);o+=nv*4;return t,i,vi,np.frombuffer(b,'<f4',nv*6,o).reshape(nv,6)
def main(a):
    import cv2
    L,K=rmd(a[1]),rmd(a[2]);t,ti,vi,vp=scene(a[0]);name=a[4];lo,hi=np.array(list(map(float,a[5:8]))),np.array(list(map(float,a[8:11])));S,D=L['S'],L['D'];U=T*D//S
    assert L['px'].shape==K['px'].shape and np.array_equal(L['vi'],K['vi']) and np.array_equal(vi,L['vi']) and L['vol']==K['vol']
    inb=lambda p:((p>=lo)&(p<=hi)).all(-1)
    # texels of the box, with the rim that filtering reaches
    k=np.nonzero((ti[:,2]>=0)&inb(t[...,:3].mean(1)))[0];M={}
    for i in k:
        g=int(ti[i,2]);m=M.setdefault(g,np.zeros((S,S),'u1'));q=np.round(t[i,:,5:7]*S*16).astype(np.int32).reshape(1,3,2);cv2.fillPoly(m,q,1,shift=4);cv2.polylines(m,q,True,1,5,shift=4)
    tile=[];px=[];dr=[]
    for g,m in sorted(M.items()):
        m=m>0;p=np.where(m,K['px'][g],L['px'][g]);md=m.reshape(D,S//D,D,S//D).any((1,3))[...,None];d=np.where(md,K['d'][g],L['d'][g])
        for y in range(S//T):
            for x in range(S//T):
                if m[y*T:y*T+T,x*T:x*T+T].any():tile.append((g,x,y));px.append(p[y*T:y*T+T,x*T:x*T+T]);dr.append(d[y*U:y*U+U,x*U:x*U+U])
    v=np.nonzero(inb(vp[:,:3])&(L['vc']!=K['vc']))[0];v=v[np.argsort(vi[v])]
    nx,ny,nz=L['vol'];z,y,x=np.mgrid[0:nz,0:ny,0:nx];cp=np.stack([x,y,z],-1).reshape(-1,3)*L['step']+L['org'];edge=((x==0)|(y==0)|(z==0)|(x==nx-1)|(y==ny-1)|(z==nz-1)).ravel();c=np.nonzero(inb(cp)&~edge)[0]
    f=open(a[3],'wb');f.write(struct.pack('<8i',0x4F4C4D52,1,S,D,len(tile),len(v),len(c),0)+struct.pack('<6f',*lo,*hi)+name.encode().ljust(64,b'\0'))
    f.write(np.array(tile,'<i4').tobytes()+np.array(px,'<u4').tobytes()+np.array(dr,'u1').tobytes()+vi[v].astype('<i4').tobytes()+K['vc'][v].astype('<u4').tobytes()+c.astype('<i4').tobytes()+K['c'][c].astype('<u4').tobytes());n=f.tell();f.close();print('blocks',len(tile),'on',len(M),'pages, corners',len(v),', cells',len(c),', %.1f MB'%(n/1e6))
if __name__=='__main__':main(sys.argv[1:])
