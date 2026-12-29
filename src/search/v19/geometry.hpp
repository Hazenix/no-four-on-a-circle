#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <vector>

inline int64_t cotKey(int ax,int ay,int bx,int by){
    int dot=ax*bx+ay*by, cross=ax*by-ay*bx;
    // |cross| <= 49^2. Distinct rational values differ by >= 1/49^4.
    return cross ? (int64_t(dot)*(1<<23))/cross : INT64_MAX;
}
// A,B fixed. C and D see chord AB at equal directed angles mod pi
// exactly when A,B,C,D are cyclic or collinear. Hash the cotangents.
template<class Emit>
void circles(int n, Emit emit) {
    assert(n >= 2 && n <= 50);
    constexpr int H=4096;
    int x[2500], y[2500], next[2500], head[H];
    int64_t key[2500];
    int m=n*n;
    for(int i=0;i<m;i++){x[i]=i%n; y[i]=i/n;}
    for(int a=0;a<m;a++) for(int b=a+1;b<m;b++) {
        std::fill(head,head+H,-1);
        for(int d=b+1;d<m;d++){
            int ax=x[a]-x[d], ay=y[a]-y[d], bx=x[b]-x[d], by=y[b]-y[d];
            int64_t q=cotKey(ax,ay,bx,by);
            key[d]=q;
            unsigned slot=(uint64_t(q)*11400714819323198485ull)>>52;
            for(int c=head[slot];c!=-1;c=next[c])
                if(key[c]==q) emit(a,b,c,d);
            next[d]=head[slot];head[slot]=d;
        }
    }
}
