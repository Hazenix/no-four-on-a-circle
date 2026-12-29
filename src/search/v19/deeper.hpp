#pragma once
#include "join.hpp"
// A single violated clause gives a branching set of at most four labels.
// Remove one, then solve the two-deletion problem on the reduced state.
// Every legal repair with at most three deleted pairs is covered.
struct Deeper:Finish{
    using Finish::Finish;
    long long roots=0,firstChoices=0;
    vector<int> witness(const State& s)const{
        int a=-1,b=-1;
        for(int i=0;i<s.used-2;i++){
            int p=s.points[i];
            if(a<0 || s.score[a]<s.score[p])a=p;
        }
        assert(s.score[a]);
        for(int i=0;i<s.used-2;i++){
            int p=s.points[i];
            if(p!=a && (b<0 || s.shared[a][b]<s.shared[a][p]))b=p;
        }
        assert(s.shared[a][b]>0);
        if(overlap.binary[a*g.m+b])return {a,b};
        int z=-1;
        overlap.each(index3(min(a,b),max(a,b),g.m),[&](int c){if(s.active[c])z=c;});
        if(z>=0)return {a,b,z};
        for(int i=0;i<s.used-2;i++){
            int c=s.points[i];if(c==a || c==b)continue;
            overlap.each(overlap.triple(a,b,c),[&](int d){if(s.active[d])z=d;});
            if(z>=0)return {a,b,c,z};
        }
        abort();
    }
    pair<int,string> examine(State& s,bool record){
        roots++;
        if(!s.cost)return Finish::examine(s,record);
        auto labels=witness(s);
        int old=s.cost;
        extra+=2;
        for(int p:labels){
            firstChoices++;
            s.remove(lower_bound(s.points,s.points+s.used,p)-s.points);
            auto result=Finish::examine(s,false);
            s.add(p);assert(s.cost==old);
            if(!result.first){extra-=2;return result;}
        }
        extra-=2;
        // Recover a scored target-size witness only when the caller
        // requested one. The two-deletion search is then redundant.
        if(record)return Finish::examine(s,true);
        return {INT_MAX,""};
    }
};
