#pragma once
// Evaluate two removed and two inserted orbits without disturbing the state.
// Short edges have virtual labels in the packed table. Reverse lookups must
// explicitly handle the two- and three-label cases.
struct DoubleMove{
    int a=-1,b=-1,x=-1,y=-1,delta=INT_MAX;
};
struct Overlaps{
    const Graph& g;
    vector<int> binary;
    long long scans=0,accepted=0;
    explicit Overlaps(const Graph& board):g(board),binary(g.m*g.m){
        for(int p=0;p<g.m;p++)each(index3(p,g.m,g.m+1),[&](int q){binary[p*g.m+q]++;});
    }
    template<class F>void each(int pos,F visit)const{
        uint32_t code=g.offset[pos];
        if(code>>31){
            auto list=g.fourth.get()+(code&0x7fffffff);
            for(int i=1;i<=list[0];i++)visit(list[i]);
        }else while(code){visit((code&2047)-1);code>>=11;}
    }
    int triple(int p,int q,int r)const{
        if(p>q)swap(p,q);
        return r<p?index3(r,p,q):r<q?index3(p,r,q):index3(p,q,r);
    }
    int solo(const State& s,int a,int b,int x)const{
        int result=s.score[x]-s.shared[a][x]-s.shared[b][x];
        each(triple(a,b,x),[&](int p){result+=s.active[p];});
        each(index3(min(a,b),max(a,b),g.m),[&](int p){result+=(p==x);});
        assert(result>=0);return result;
    }
    int joint(const State& s,int a,int b,int x,int y,int cap)const{
        int result=binary[x*g.m+y];
        each(index3(min(x,y),max(x,y),g.m),[&](int p){result+=s.active[p] && p!=a && p!=b;});
        for(int i=0;i<g.k && result<=cap;i++){
            int r=s.points[i];
            if(r==a || r==b)continue;
            each(triple(x,y,r),[&](int p){
                result+=p>r && s.active[p] && p!=a && p!=b;
            });
        }
        return result;
    }
#ifndef CHECK_OVERLAP
    DoubleMove scan(const State& s,const Visited& seen,int step,const int* hold,const int* tabu,int ceiling,mt19937& rng){
        scans++;
        DoubleMove best;best.delta=ceiling;
        int ties=0;
        int avail[MAX],cost[MAX];
        for(int i=0;i<g.k;i++)for(int j=i+1;j<g.k;j++){
            int a=s.points[i],b=s.points[j];
            if(hold[a]>step || hold[b]>step)continue;
            int gain=s.score[a]+s.score[b]-s.shared[a][b];
            if(!gain || gain+best.delta<0)continue;
            int count=0;
            for(int x=0;x<g.m;x++){
                if(s.score[x]-s.shared[a][x]-s.shared[b][x]>gain+best.delta || s.active[x] || tabu[x]>step)continue;
                int v=solo(s,a,b,x);
                if(v>gain+best.delta)continue;
                for(int t=0;t<count;t++){
                    int y=avail[t],d=v+cost[t]-gain;
                    if(d>best.delta)continue;
                    uint64_t h=seen.hash^seen.labels[a]^seen.labels[b]^seen.labels[x]^seen.labels[y];
                    auto old=seen.table[h%seen.slots];
                    if(h==old.hash && old.step+seen.window>=step)continue;
                    d+=joint(s,a,b,x,y,best.delta-d);
                    if(d>best.delta)continue;
                    if(d<best.delta)ties=0;
                    if(rng()%++ties==0)best={a,b,x,y,d};
                }
                avail[count]=x;cost[count++]=v;
            }
        }
        return best;
    }
#endif
};
