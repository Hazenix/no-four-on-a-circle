#pragma once
#include <unordered_map>
struct Shield{
    int m;
    vector<int> group,weight,count,credit;
    explicit Shield(const Graph& g):m(g.m),group(m*m,-1),weight(m*m),count(m*m),credit(m){
        assert(paired);
        for(int p=0;p<m;p++){
            unordered_map<int64_t,int> classes;
            for(int x=0;x<m;x++)if(x!=p){
                int v=g.last-p;
                auto key=abs(cotKey(g.x[p]-g.x[x],g.y[p]-g.y[x],g.x[v]-g.x[x],g.y[v]-g.y[x]));
                int label=classes.emplace(key,int(classes.size())).first->second;
                group[p*m+x]=p*m+label;
                weight[p*m+x]=1+(key==0 || key==INT64_MAX);
            }
        }
    }
    // For fixed +/-p each other orbit sees its chord at cotangents +/-h.
    // Equal |h| means one mirror class, two if h=0 or infinity. Such an
    // exceptional orbit also makes a fixed conflict by itself with +/-p.
    void update(int x,int delta){
        for(int p=0;p<m;p++)if(p!=x){
            int h=group[p*m+x],w=weight[p*m+x];
            if(delta<0)count[h]--;
            credit[p]+=delta*(count[h]*w+w-1);
            if(delta>0)count[h]++;
        }
    }
    int contribution(int p,int x,bool selected)const{
        int h=group[p*m+x],w=weight[p*m+x];
        return (count[h]-selected)*w+w-1;
    }
    int mark(const State& s,mt19937& rng)const{
        int best=-1,ties=0,pick=-1;
        for(int i=0;i<s.g.k;i++){
            int p=s.points[i],value=credit[p];
            if(value<best)continue;
            if(value>best){ties=0;best=value;}
            if(rng()%++ties==0)pick=p;
        }
        assert(best<=s.cost);
        return pick;
    }
};
