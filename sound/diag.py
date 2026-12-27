import sys;sys.argv=['x','0'];exec(open('fitp.py').read().split("if __name__")[0])
np.set_printoptions(linewidth=200)
k=np.loadtxt(sys.argv[1]) if len(sys.argv)>2 else np.loadtxt('eng/palm_new.txt')
x=Srv(0).run(k);f=librosa.mel_frequencies(46,fmin=70,fmax=9000)[1:-1]
def show(ix,name):
    D=[];Rr=[]
    for i in ix:
        q=np.mean([nrm(pic(x[:,c],TT[i])) for c in(0,1)],0);n=min(len(q),len(RP[i]));Rr.append(RP[i][:n]);D.append(q[:n]-RP[i][:n])
    R=np.mean(Rr,0);D=np.mean(D,0);T=[0,2,3,4,6,9,14,20,28,38,48]
    print(name,'  Vorlage | Differenz meins-Vorlage, Spalten ms',[(t-2.5)*4 for t in T])
    for b in range(0,44,4): print('%5d Hz'%f[b+1],R[T][:,b:b+4].mean(1).round(0).astype(int),' | ',D[T][:,b:b+4].mean(1).round(0).astype(int))
show(range(13),'Unbenannt 1');show(range(13,25),'6')
