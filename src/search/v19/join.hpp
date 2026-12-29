#pragma once
#include "shield.hpp"
#include "fill.hpp"
#define CHECK_OVERLAP
#include "double.hpp"
// Exact non-symmetric finish. The search state contains no central point.
// Erase any two opposite pairs that hit every violation, then try four
// or five independent cells, allowing old endpoints. EXTRA_CENTER also allows the centre.
struct Finish{
    const Graph& g;
    Overlaps overlap;
    Shield shield;
    int extra;
    vector<int> previous;
    long long visited=0,hits=0,viable=0,branches=0;
    Finish(const Graph& graph,int spare):g(graph),overlap(g),shield(g),extra(spare){
        assert(paired && !g.center && (spare==0 || spare==1));
    }
    void sync(const State& s){
        bool active[MAX]={};
        for(int p:previous){
            if(s.active[p])active[p]=true;else shield.update(p,-1);
        }
        previous.assign(s.points,s.points+s.used-2);
        for(int p:previous)if(!active[p])shield.update(p,1);
    }
    int unpaired(const State& s,int a,int b,int x)const{
        int score=0,credit=shield.credit[x];
        if(x==a || x==b){
            int other=x==a?b:a;
            score=s.score[x]-s.shared[other][x];
            credit-=shield.contribution(x,other,true);
        }else{
            score=overlap.solo(s,a,b,x);
            int row=x*g.m;
            credit-=shield.contribution(x,a,true)+shield.contribution(x,b,true);
            // A class containing both removed labels was subtracted twice.
            if(shield.group[row+a]==shield.group[row+b])credit+=shield.weight[row+a];
        }
        assert(score>=credit && credit>=0);
        return score-credit;
    }
    vector<int> fillFree(const State& s,int a,int b){
        hits++;
        vector<int> sites;
        for(int x=0;x<g.m;x++){
            if(s.active[x]){
                if(x!=a && x!=b)continue;
            }else if(s.score[x]-s.shared[a][x]-s.shared[b][x]>shield.credit[x])continue;
            if(unpaired(s,a,b,x)==0){sites.push_back(x);sites.push_back(g.last-x);}
        }
        bool center=false;
#ifdef EXTRA_CENTER
        center=g.n%2;
#endif
        if(int(sites.size())+center<4+extra)return {};
        vector<int> core,taken;
        for(int x:previous)if(x!=a && x!=b){core.push_back(x);core.push_back(g.last-x);}
        // The centre must avoid every retained triple. Placing it last
        // preserves the first noncentral site's half-turn reduction.
        if(center && !interactions(g.n,{},core,g.m,0))sites.push_back(g.m);
        if(int(sites.size())<4+extra)return {};
        viable++;
        auto dfs=[&](auto&& self,int start)->bool{
            branches++;
            int need=4+extra-int(taken.size());
            if(!need)return true;
            for(int i=start;i+need<=int(sites.size());i++){
                if(taken.empty() && (i&1))continue; // Half-turn of the entire completion.
                int v=sites[i];
                if(interactions(g.n,core,taken,v,0))continue;
                taken.push_back(v);
                if(self(self,i+1))return true;
                taken.pop_back();
            }
            return false;
        };
        if(!dfs(dfs,0))return {};
        core.insert(core.end(),taken.begin(),taken.end());
        return core;
    }
    pair<int,string> examine(const State& s,bool record){
        visited++;
        bool synced=false;
        for(int i=0;i<s.used-2;i++)for(int j=0;j<i;j++){
            int a=s.points[i],b=s.points[j];
            if(s.score[a]+s.score[b]-s.shared[a][b]!=s.cost)continue;
            if(!synced){sync(s);synced=true;}
            auto result=fillFree(s,a,b);
            if(result.empty())continue;
            ostringstream out;out<<"[";
            for(int p:result)out<<"["<<p%g.n<<","<<p/g.n<<"],";
            string ans=out.str();ans.back()=']';
            return {0,ans};
        }
        if(!record)return {INT_MAX,""};
        if(!synced)sync(s);
        int fixed=0;
        for(int a:previous)for(int b:previous)if(a<b)fixed+=shield.weight[a*g.m+b]==2;
        int score=2*s.cost-fixed;
        string pts=s.json(2*g.k);
        if(extra){
            int best=INT_MAX,x=-1;
            for(int p=0;p<g.m;p++)if(!s.active[p]){
                int v=s.score[p]-shield.credit[p];
                if(v<best){best=v;x=p;}
            }
            assert(best>=0 && x>=0);
            score+=best;pts.pop_back();
            pts+=",["+to_string(x%g.n)+","+to_string(x/g.n)+"]]";
        }
        assert(score>0);
        return {score,pts};
    }
};
