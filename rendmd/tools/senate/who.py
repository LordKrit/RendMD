from pbase import *
WHO=[('SenatorAang','default'),('SenatorAsk','default'),('SenatorBlount','default'),('SenatorBlount','aide'),('SenatorChuchi','default'),('SenatorConcorkill','default'),('SenatorHalleBurtoni','default'),('SenatorIthorian','default'),('SenatorMothma','default'),('SenatorSaam','default'),('SenatorTikkes','default'),('SenatorTills','default'),('ev_orn_free_taa','default'),('ev_san_hill','default'),('siobibble','default'),('sim_aloo','default'),('ev_alien_priest','default'),('BailOrgana','default')]
ANIM=dict(stand1=14694,stand2=14971,stand5=15360,sit1=13448,sit2=13450,sit3=13534,sit4=13573,sit5=13613,sit6=13736,sit7=13776,talk5=13673,gest=35955,gest4=37050)
if __name__=='__main__':
    L=[];W,H=150,190
    for f,s in WHO:
        D,m=model(f,s); u=np.concatenate([d['uv'] for d in D]); print(f,s,'nb',m.nb,'lods',[sum(len(x.T) for x in l) for l in m.lods],'used tris',sum(len(d['T']) for d in D),'surf',len(D),'ims',len({id(d['im']) for d in D}),[d['im'].shape[:2] for d in D][:7],'uv',u.min(0).round(2),u.max(0).round(2))
        row=[]
        for a in ('stand1','stand5','sit1','sit4','sit5','sit7','gest'):
            S=skins('_humanoid',[ANIM[a]+1])[0]; P=pose(D,S); im=shot(P,-25,8,W,H,(0,0,4),2.4); row.append(im)
        L.append(np.concatenate(row,1))
    k=len(L)//2; cv2.imwrite('/tmp/sen/s.png',np.concatenate([np.concatenate(L[:k],0),np.concatenate(L[k:],0)],1))
