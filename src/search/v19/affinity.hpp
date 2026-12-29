#pragma once
#include <cmath>
struct Learner{
    int m;
    vector<int> base,interaction;
    Learner(const Graph& g,const vector<vector<int>>& sources):m(g.m),base(m),interaction(m*m){
        int samples=0;
        assert(!sources.empty());
        int count=int(sources.at(0).size());
        assert(count==g.k || count==g.k-1);
        for(const auto& row:sources){
            assert(int(row.size())==count);
            // One representative per half-turn pair, four remaining D4 images.
            for(int perm=0;perm<4;perm++){
                vector<int> mapped;
                for(int p:row){
                    int x=g.x[p],y=g.y[p];
                    if(perm&1)swap(x,y);
                    if(perm&2)x=g.n-1-x;
                    mapped.push_back(g.fold(x+g.n*y));
                }
                for(int x:mapped){
                    base[x]++;
                    for(int y:mapped)if(x!=y)interaction[m*x+y]++;
                }
                samples++;
            }
        }
        // The prior is five observations for a pair with average frequency.
        // Rounding affects move order only. Legality is checked separately.
        for(int x=0;x<m;x++)for(int y=0;y<m;y++)if(x!=y){
            double expected=double(base[x])*base[y]*(count-1)/(samples*count);
            interaction[x*m+y]=lround(100*log((interaction[x*m+y]+5)/(expected+5)));
        }
        for(int x=0;x<m;x++)base[x]=lround(100*log((base[x]+10)/(double(samples)*count/m+10)));
    }
};
struct Policy{
    const Learner& fit;
    int mode,side,enter[MAX]={},leave[MAX]={},total[MAX]={};
    Policy(const Learner& data,int n,int rule):fit(data),mode(rule),side(n){}
    void update(int x,int sign){
        const int* row=fit.interaction.data()+x*fit.m;
        for(int p=0;p<fit.m;p++)total[p]+=sign*row[p];
    }
    int rank(int loss,int out,int in,int step,int common)const{
        auto radius=[&](int p){
            int x=2*(p%side)+1-side,y=2*(p/side)+1-side;
            return (x*x+y*y)/128;
        };
        int ordinary=3*loss+radius(in)-radius(out);
        int first=fit.base[in]-fit.base[out];
        int joint=total[in]-fit.interaction[out*fit.m+in]-total[out];
#ifdef REFIT
        int combined=joint+3*first;
        int recency=min(40,step-enter[out]);
        switch(mode){
            case 0:return ordinary;
            case 1:return 100*ordinary+combined;
            case 2:return 40*ordinary+combined;
            case 3:return 20*ordinary+joint;
            case 4:return 100*ordinary+2*combined-16*recency;
            case 5:return 60*ordinary+combined-150*common;
            case 6:return 80*ordinary+joint+6*first+110*common;
            case 7:return 90*ordinary+combined*((step%3000)<2200?2:-1);
        }
#else
        switch(mode){
            case 0:return ordinary;
            case 1:return 100*ordinary+first;
            case 2:return 20*ordinary+first;
            case 3:return 100*ordinary+joint;
            case 4:return 100*ordinary+joint+3*first;
            case 5:return 500*ordinary+joint+3*first;
            case 6:return 100*ordinary-joint;
            case 7:return 100*ordinary+((step/3500)%2?joint+3*first:-joint);
        }
#endif
        return 0;
    }
    int scale()const{return 1;}
    int penalty(int p)const{return 0;}
};
