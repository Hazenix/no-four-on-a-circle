#pragma once
#include "geometry.hpp"
#include <chrono>
#include <climits>
#include <fstream>
#include <iostream>
#include <sstream>
#include <random>
#include <string>
#include <numeric>
#include <memory>
using namespace std;
using Clock=chrono::steady_clock;
auto t0=Clock::now();
double elapsed(){return chrono::duration<double>(Clock::now()-t0).count();}
constexpr int MAX=1254;
int choose2(int i){return i*(i-1)/2;}
int choose3(int i){return int(int64_t(i)*(i-1)*(i-2)/6);}
int index3(int a,int b,int c){return a+choose2(b)+choose3(c);}
#ifdef PLAIN
constexpr bool paired=false;
#else
constexpr bool paired=true;
#endif
// Generate completion lists directly for each pair of smallest triple labels.
// The full 4-uniform hypergraph is never materialized, even at side 50.
struct Graph{
    int n,m,k,last;
    bool center;
    vector<int> anchors;
    bool banned[MAX]={};
    #include "anchor.hpp"
    vector<uint32_t> offset;
    unique_ptr<uint16_t[]> fourth;
    size_t used=0,capacity=0,entries=0;
    int x[2500],y[2500],next[2500],head[4096];
    int64_t key[2500];
    int fold(int p)const{return paired?min(p,last-p):p;}
    void group(int a,int b,bool withCenter){
        fill(head,head+4096,-1);
        for(int p=0;p<=last;p++){
            int v=fold(p);
            if(v==fold(a)||v==fold(b)||(!withCenter && v==m))continue;
            int64_t q=cotKey(x[a]-x[p],y[a]-y[p],x[b]-x[p],y[b]-y[p]);
            key[p]=q;
            unsigned h=uint64_t(q)*11400714819323198485ull>>52;
            next[p]=head[h];head[h]=p;
        }
    }
    template<class F>void match(int p,F emit)const{
        unsigned h=uint64_t(key[p])*11400714819323198485ull>>52;
        for(int d=head[h];d!=-1;d=next[d])if(d!=p && key[d]==key[p])emit(d);
    }
    void put(int index,const vector<uint16_t>& list){
        size_t len=list.size();
        entries+=len;
        if(len<=2){
            uint32_t code=0;
            for(int v:list)code=(code<<11)|(v+1);
            offset[index]=code;
        }else{
            if(len>=65536 || used+1+len>capacity)throw length_error("completion table cap");
            offset[index]=(1u<<31)|uint32_t(used);
            fourth[used++]=uint16_t(len);
            copy(list.begin(),list.end(),fourth.get()+used);used+=len;
        }
    }
    Graph(int side,int target,int cut=0):n(side),m(paired?n*(n-cut)/2:n*n),k(paired?target/2:target),last(n*(n-cut)-1),center(paired && target%2){
        assert((!cut || (cut==1 && paired && !center)) && n>=3 && n<=50 && m+2<=MAX && (!center||n%2) && k>=2 && k<=min(62,m));
        offset.resize(choose3(m+2));
        // Uninitialized allocation, touched pages only. Total table cap <3.44 GB.
        capacity=min<size_t>(1050000000,6*offset.size()+100000);
        fourth.reset(new uint16_t[capacity]);
        for(int p=0;p<=last;p++){x[p]=p%n;y[p]=p/n;}
        if(paired)shortEdges();
        vector<vector<uint16_t>> neighbors(m);
        for(int a=0;a<m-2;a++)for(int b=a+1;b<m-1;b++){
            for(int phase=0;phase<=(paired?1:0);phase++){
                group(a,phase?last-b:b,false);
                for(int c=b+1;c<m;c++){
                    auto collect=[&](int d){if(fold(d)!=c)neighbors[c].push_back(fold(d));};
                    match(c,collect);
                    if(paired)match(last-c,collect);
                }
            }
            for(int c=b+1;c<m;c++){
                put(index3(a,b,c),neighbors[c]);
                neighbors[c].clear();
            }
        }
        cerr<<"side="<<n<<" orbits="<<m<<" entries="<<entries<<" packed="<<used<<" bytes="<<offset.size()*4+used*2<<" setup="<<elapsed()<<endl;
    }
    void shortEdges(){
        vector<vector<uint16_t>> low(choose2(m)+m);
        auto two=[&](int a,int b){
            assert(a!=b && b<m);
            low[choose2(m)+a].push_back(b);low[choose2(m)+b].push_back(a);
        };
        auto three=[&](int a,int b,int c){
            auto add=[&](int i,int j,int p){low[choose2(max(i,j))+min(i,j)].push_back(p);};
            assert(a!=b && a!=c && b!=c && max({a,b,c})<m);
            add(a,b,c);add(a,c,b);add(b,c,a);
        };
        for(int a=0;a<m;a++){
            // Repeated orbit +/-a. Retain one of each pair of opposite conflicts.
            group(a,last-a,center);
            for(int b=0;b<m;b++)if(b!=a)match(b,[&](int c){
                if(c<=b || b+c>last)return;
                if(c==m && last%2==0)two(a,b);
                else if(b+c==last){if(a<b)two(a,b);}
                else three(a,b,fold(c));
            });
            if(center){
                // Center plus three distinct orbits. Anchor at the least positive label.
                group(a,m,false);
                for(int b=a+1;b<m;b++)for(int p:{b,last-b})match(p,[&](int c){
                    if(fold(c)>b)three(a,b,fold(c));
                });
            }
        }
        if(!anchors.empty())anchorEdges(two,three);
        for(int a=0;a<m;a++){
            put(index3(a,m,m+1),low[choose2(m)+a]);
            for(int b=a+1;b<m;b++)put(index3(a,b,m),low[choose2(b)+a]);
        }
    }
};
