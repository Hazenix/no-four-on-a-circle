#pragma once
#include "table.hpp"
struct State{
    const Graph& g;
    int used=2, cost=0;
    int points[MAX], score[MAX]={};
    bool active[MAX]={};
    unique_ptr<int[][MAX]> shared{new int[MAX][MAX]()};
    explicit State(const Graph& graph):g(graph){
        points[0]=g.m;points[1]=g.m+1;
        for(int p=0;p<g.m;p++)if(g.banned[p])score[p]=900000;
    }
    template<int delta> void update(int p){
        const auto *off=g.offset.data();
        const auto *to=g.fourth.get();
        if(delta>0) fill(shared[p],shared[p]+g.m,0);
        uint32_t work[2048];
        int head=0;
        assert(choose2(used)<=2048);
        for(int j=1;j<used;j++){
            int q=points[j],hi=choose3(max(p,q)),lo=min(p,q);
            unsigned row=hi+choose2(lo);
            for(int i=0;i<j;i++){
                int r=points[i];
                unsigned ix=r<lo?row+r:hi+choose2(r)+lo;
                __builtin_prefetch(off+ix);
                work[head++]=ix;
            }
        }
        for(int t=0;t<head;t++){
            auto ix=off+work[t];
            work[t]=*ix;
            if(*ix>>31)__builtin_prefetch(to+(*ix&0x7fffffff));
        }
        head=0;
        for(int j=1;j<used;j++){
            int q=points[j];
            for(int i=0;i<j;i++){
                int r=points[i];
                auto code=work[head++];
                auto bump=[&](int v){
                    score[v]+=delta;
                    if(delta>0)shared[p][v]++;
                    shared[q][v]+=delta;
                    shared[r][v]+=delta;
                };
                if(code>>31){
                    auto list=to+(code&0x7fffffff);
                    for(int t=1;t<=list[0];t++)bump(list[t]);
                }else{
                    while(code){bump((code&2047)-1);code>>=11;}
                }
            }
        }
    }
    void add(int p){
        assert(p>=0 && p<g.m && !active[p] && !g.banned[p]);
        cost+=score[p];update<1>(p);
        int i=used++;
        while(i>0 && points[i-1]>p){points[i]=points[i-1];i--;}
        points[i]=p; active[p]=true;
    }
    int remove(int i){
        int p=points[i];
        assert(active[p]);
        active[p]=false;
        --used;
        for(int j=i;j<used;j++)points[j]=points[j+1];
        cost-=score[p];update<-1>(p);
        return p;
    }
    string json(int target)const{
        ostringstream out;
        out<<"[";
        auto put=[&](int p){out<<"["<<p%g.n<<","<<p/g.n<<"]";};
        for(int i=0;i<used-2;i++){
            int p=points[i]; if(i)out<<",";
            put(p); if(paired){out<<",";put(g.last-p);}
        }
        for(int a:g.anchors){out<<",";put(a);}
        if(g.center){out<<",";put(g.m);}
        out<<"]";return out.str();
    }
};
