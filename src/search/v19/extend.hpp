#pragma once
#include "geometry.hpp"
// Score every additional single cell against a fixed set, once per selected triple.
template<class Edge=uint64_t>
std::vector<int> extensions(int n,const std::vector<int>& real,std::vector<Edge>* edges=nullptr){
    const int k=real.size();
    int x[2500],y[2500],head[512],next[100];
    int64_t key[100];
    assert(n<=50 && k<=100 && (!edges || k<=int(8*sizeof(Edge))));
    std::vector<int> scores(n*n);
    for(int p=0;p<n*n;p++){x[p]=p%n;y[p]=p/n;}
    for(int p:real)scores[p]=1000000;
    for(int i=0;i<k-2;i++)for(int j=i+1;j<k-1;j++){
        int a=real[i],b=real[j];
        auto angle=[&](int p){return cotKey(x[a]-x[p],y[a]-y[p],x[b]-x[p],y[b]-y[p]);};
        auto slot=[](int64_t v){return (uint64_t(v)*11400714819323198485ULL)>>55;};
        std::fill(head,head+512,-1);
        for(int t=j+1;t<k;t++){
            key[t]=angle(real[t]);
            int bucket=slot(key[t]);
            next[t]=head[bucket];head[bucket]=t;
        }
        for(int p=0;p<n*n;p++){
            int64_t q=angle(p);
            for(int t=head[slot(q)];t!=-1;t=next[t])if(key[t]==q){
                scores[p]++;
                if(edges)edges[p].push_back((Edge(1)<<i)|(Edge(1)<<j)|(Edge(1)<<t));
            }
        }
    }
    return scores;
}
