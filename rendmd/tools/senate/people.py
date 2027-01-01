from who import *; import bpy,pickle
from PIL import Image
def smd3(path,surfs,name):    # own small writer: [(shader,T,uv,[P],[N])], clockwise triangles as the game wants them. At most 990 corners a surface
    import struct; out=[]
    for sh,T,uv,Ps,Ns in surfs:
        T=np.asarray(T); uv=np.asarray(uv); k=0
        while k<len(T):
            m=min(len(T),k+1900)
            while len(np.unique(T[k:m]))>990: m=k+(m-k)*7//8
            u,inv=np.unique(T[k:m],return_inverse=True); out.append((sh,inv.reshape(-1,3),uv[u],[np.asarray(P)[u] for P in Ps],[np.asarray(N)[u] for N in Ns])); k=m
    surfs=out; nf=len(surfs[0][3]); A=[np.concatenate([s[3][f] for s in surfs]) for f in range(nf)]; fr=b''.join(struct.pack('<3f3f3ff16s',*a.min(0),*a.max(0),0,0,0,float(np.linalg.norm(a,axis=1).max()),b'f%d'%f) for f,a in enumerate(A)); S=b''
    for i,(sh,T,uv,Ps,Ns) in enumerate(surfs):
        nv=len(Ps[0]); sd=struct.pack('<64si',sh.encode(),0); tr=np.asarray(T)[:,[0,2,1]].astype('<i4').tobytes(); st=np.asarray(uv,'<f4').tobytes(); xn=b''
        for P,N in zip(Ps,Ns):
            N=nrm(np.asarray(N)); lat=(np.arctan2(N[:,1],N[:,0])*128/np.pi).round().astype(int)&255; lng=(np.arccos(np.clip(N[:,2],-1,1))*128/np.pi).round().astype(int)&255; a=np.zeros(nv,dtype=[('p','<i2',3),('n','u1',2)]); q=np.rint(np.asarray(P)*64); assert abs(q).max()<32767,path; a['p']=q; a['n']=np.c_[lng,lat]; xn+=a.tobytes()
        o=108; S+=struct.pack('<4s64siiiiiiiiii',b'IDP3',b's%d'%i,0,nf,1,nv,len(T),o+len(sd),o,o+len(sd)+len(tr),o+len(sd)+len(tr)+len(st),o+len(sd)+len(tr)+len(st)+len(xn))+sd+tr+st+xn
    open(path,'wb').write(struct.pack('<4si64siiiiiiiii',b'IDP3',15,name.encode(),0,nf,0,len(surfs),0,108,108+len(fr),108+len(fr),108+len(fr)+len(S))+fr+S)
def figure(i):
    f,s=WHO[i]; D,m=model(f,s); D=[d for d in D if d['im'].shape[0]>8]; big={}
    for d in D:
        k=d['im'].tobytes()[:60000]; a=np.linalg.norm(np.cross(d['P'][d['T'][:,1]]-d['P'][d['T'][:,0]],d['P'][d['T'][:,2]]-d['P'][d['T'][:,0]]),axis=1).sum(); big.setdefault(k,[0,d['im']])[0]+=a; d['k']=k
    o=sorted(big,key=lambda k:-big[k][0]); cx,cy=(i%8)*512,(i//8)*512; slot={}; n=len(o); free=[(0,0,256),(256,0,256),(0,256,256)]
    if n<=3: free=[(0,0,256),(256,0,256),(0,256,256)]
    elif n==4: free+=[(256,256,256)]
    elif n<=7: free+=[(256+128*(j%2),256+128*(j//2),128) for j in range(4)]
    else: free+=[(256+85*(j%3),256+85*(j//3),85) for j in range(9)]
    if n==1: free=[(0,0,512)]
    for k,(x,y,w) in zip(o,free): slot[k]=(x,y,w); AT[cy+y:cy+y+w,cx+x:cx+x+w]=cv2.resize(big[k][1],(w,w),interpolation=cv2.INTER_AREA)
    for d in D:
        u=d['uv'][d['T']]; u=u-np.floor(u.mean(1,keepdims=True)*.999999); u=np.clip(u,0,1); x,y,w=slot[d['k']]; d['tu']=(u*(w-3)+1.5+[cx+x,cy+y])/[4096,2048]
    return D
def posed(D,S):
    P,N,U,T=[],[],[],[]; n=0
    for (p,nn,t,_,_),d in zip(pose(D,S),D): q=p[t].reshape(-1,3); P.append(np.stack([-q[:,1],q[:,0],q[:,2]+24],1)); q=nn[t].reshape(-1,3); N.append(np.stack([-q[:,1],q[:,0],q[:,2]],1)); U.append(d['tu'].reshape(-1,2))
    P,N,U=np.concatenate(P),np.concatenate(N),np.concatenate(U); q=P.reshape(-1,3,3); c=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]); 
    if (c*N.reshape(-1,3,3).sum(1)).sum(1).mean()<0: P,N,U=[x.reshape(len(q),3,-1)[:,[0,2,1]].reshape(len(x),-1) for x in(P,N,U)]     # counter clockwise from outside
    return P,N,U
def weld(P,N,U,first=None):
    k=np.round(np.c_[first if first is not None else P,N*3 if first is None else N*0,U*4096]).astype(int); _,i,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); return i,inv.reshape(-1,3)
def slim(P,N,U,T,n):
    # by place only, so that seams of the picture do not tear; each corner of a triangle keeps its own place on the picture
    _,i,inv=np.unique(np.round(P*16).astype(int),axis=0,return_index=True,return_inverse=True); inv=inv.reshape(-1); Q=P[i]; F=inv[T]; C=U[T]
    k=(F[:,0]!=F[:,1])&(F[:,1]!=F[:,2])&(F[:,0]!=F[:,2]); F,C=F[k],C[k]; _,j=np.unique(np.sort(F,1),axis=0,return_index=True); j=np.sort(j); F,C=F[j],C[j]
    me=bpy.data.meshes.new('m'); me.from_pydata(Q.tolist(),[],F.tolist()); u=me.uv_layers.new(); u.data.foreach_set('uv',C.ravel()); o=bpy.data.objects.new('m',me); bpy.context.collection.objects.link(o)
    if len(F)>n: q=o.modifiers.new('d','DECIMATE'); q.ratio=n/len(F); q.use_collapse_triangulate=True
    e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); v=np.zeros(len(e.vertices)*3); e.vertices.foreach_get('co',v); v=v.reshape(-1,3); vn=np.zeros(len(e.vertices)*3); e.vertices.foreach_get('normal',vn); vn=vn.reshape(-1,3); L=np.zeros(len(e.loop_triangles)*3,int); e.loop_triangles.foreach_get('loops',L); vi=np.zeros(len(e.loops),int); e.loops.foreach_get('vertex_index',vi); uu=np.zeros(len(e.loops)*2); e.uv_layers[0].data.foreach_get('uv',uu); uu=uu.reshape(-1,2)[L]; vi=vi[L]
    k=np.c_[vi,np.round(uu*1024)].astype(int); _,i,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); bpy.data.objects.remove(o); bpy.data.meshes.remove(me); return v[vi[i]],vn[vi[i]],uu[i],inv.reshape(-1,3)
if __name__=='__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); AT=np.full((2048,4096,3),40,np.uint8); OUT={}; M='/tmp/sen/out/models/senate/'; os.makedirs(M,exist_ok=True); tot=0
    LIVE=dict(stand1=(14694,150,10,2),sit4=(13573,40,5,2.5),sit5=(13613,40,5,2.5),gest=(35955,168,8,2.5),stand5=(15360,150,10,2)); ST=dict(stand1=14694,stand5=15372,sit1=13448,sit4=13573,sit5=13620,gest=36010)
    for i in range(len(WHO)):
        D=figure(i)
        for a,f in ST.items():
            P,N,U=posed(D,skins('_humanoid',[f])[0]); k,T=weld(P,N,U); P,N,U=P[k],N[k],U[k]; low=P[:,2].min(); P[:,2]-=min(low,0)*.5
            OUT[i,a,0]=slim(P,N,U,T,560 if i==4 else 320); OUT[i,a,1]=slim(P,N,U,T,420 if i==4 else 210)
        if sum(len(d['T']) for d in D)<6000:
            for a,(f,n,st,fps) in LIVE.items():
                S=skins('_humanoid',list(range(f,f+n,st))); R=[posed(D,s) for s in S]; k,T=weld(R[0][0],R[0][1],R[0][2]); T=T[np.array([len(set(t))==3 for t in T.tolist()])]; smd3(M+'who%d_%s.md3'%(i,a),[('textures/senate/crowd',T,R[0][2][k],[r[0][k] for r in R],[r[1][k] for r in R])],'who'); tot+=os.path.getsize(M+'who%d_%s.md3'%(i,a))
        print(i,WHO[i],[(len(OUT[i,a,0][0]),len(OUT[i,a,0][3]),len(OUT[i,a,1][3])) for a in ('stand1','sit1')])
    cv2.imwrite('/tmp/sen/out/textures/senate/crowd.jpg',np.clip(((AT/255.)**.74)*255*1.06,0,255).astype(np.uint8),[1,92])     # lit by little: cloth a shade lighter; pickle.dump(OUT,open('/tmp/sen/people.pkl','wb')); print('live',tot//1024,'KB')
    # a look at the light ones in a pod
    L=[]
    for i in range(18): L.append(np.concatenate([shot([(np.stack([p[0][:,1],-p[0][:,0],p[0][:,2]-24],1),np.stack([p[1][:,1],-p[1][:,0],p[1][:,2]],1),np.r_[p[3],p[3][:,::-1]],p[2],AT)],-25,8,110,190,(0,0,4),2.4) for p in (OUT[i,a,q] for a in('stand1','sit4','gest') for q in(0,1))],1))
    cv2.imwrite('/tmp/sen/s.png',np.concatenate([np.concatenate(L[k:k+6],0) for k in(0,6,12)],1))
