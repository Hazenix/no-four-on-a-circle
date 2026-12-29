#pragma once
#include "extend.hpp"
#include <functional>

// The base is already legal. Count the new constraints involving both
// the next cell and one or more of the previously added cells.
int interactions(int n,const vector<int>& base,const vector<int>& added,int p,int limit){
    int cost=0;
    for(size_t t=0;t<added.size();t++){
        int q=added[t];
        auto angle=[&](int c){
            return cotKey(p%n-c%n,p/n-c/n,q%n-c%n,q/n-c/n);
        };
        int64_t key[100];
        int head[256],next[100];
        fill(head,head+256,-1);
        for(size_t i=0;i<base.size()+t;i++){
            key[i]=angle(i<base.size()?base[i]:added[i-base.size()]);
            int slot=(uint64_t(key[i])*11400714819323198485ULL)>>56;
            for(int j=head[slot];j!=-1;j=next[j]){
                if(key[i]==key[j] && ++cost>limit)return cost;
            }
            next[i]=head[slot];head[slot]=i;
        }
    }
    return cost;
}

