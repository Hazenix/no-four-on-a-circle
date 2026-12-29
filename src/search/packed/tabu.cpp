#define TABU_SEARCH
#include "swap.cpp"
#include <unordered_set>
#include <ctime>
#ifdef EXTEND
#include "extend.hpp"
#endif
#ifdef FILL
#include "fill.hpp"
#endif
#ifdef DEEP
#include "deep.hpp"
#endif

uint64_t keyOf(const State &s){
    uint64_t h=0;
    for(int i=0;i<s.used-2;i++)h=h*0x9e3779b97f4a7c15ULL+s.points[i]+1;
    return h;
}

// Recent sets are used only to break cycles. They never certify feasibility.
struct Visited {
    static constexpr int slots=1<<16;
    struct Entry{uint64_t hash; int step;};
    vector<Entry> table=vector<Entry>(slots);
    uint64_t labels[MAX], hash=0;
    int window;
    explicit Visited(const State& s,int w):window(w){
        mt19937_64 gen(637122);
        for(auto &z:labels)z=gen();
        for(int i=0;i<s.g.k;i++)hash^=labels[s.points[i]];
    }
    void mark(int step){table[hash%slots]={hash,step};}
    bool blocked(int out,int in,int step)const{
        uint64_t h=hash^labels[out]^labels[in];
        auto x=table[h%slots];
        return x.hash==h && x.step+window>=step;
    }
};

// Test whether two replacements can solve a promising state. Individual
// contributions may overlap, so their sum is only an upper bound.
bool repair(State &s){
    const int k=s.g.k, m=s.g.m;
    for(int i=0;i<k;i++){
        int p=s.points[i];
        if(s.score[p]!=s.cost)continue;
        for(int x=0;x<m;x++)if(!s.active[x] && s.score[x]==s.shared[p][x]){
            s.remove(i);s.add(x);
            assert(!s.cost);return true;
        }
    }
    for(int i=0;i<k;i++)for(int j=i+1;j<k;j++){
        int p=s.points[i],q=s.points[j];
        if(s.score[p]+s.score[q]-s.shared[p][q]!=s.cost)continue;
        int eligible=0;
        for(int x=0;x<m;x++)
            eligible+=!s.active[x] && s.score[x]<=s.shared[p][x]+s.shared[q][x];
        if(eligible<2)continue;
        s.remove(j);s.remove(i);
        assert(!s.cost);
        for(int x=0;x<m;x++){
            if(x==p || x==q || s.active[x] || s.score[x])continue;
            s.add(x);
            for(int y=x+1;y<m;y++)if(y!=p && y!=q && !s.active[y] && !s.score[y]){
                s.add(y);assert(!s.cost);return true;
            }
            s.remove(find(s.points,s.points+s.used,x)-s.points);
        }
        s.add(p);s.add(q);
    }
    return false;
}

int main(int argc,char** argv){
    if(argc<13 || argc>15){
        cerr<<"usage: tabu n target seed runs steps tabu_min tabu_max hold_min hold_max noise_per_mille init.json|- out_prefix [window [tie]]\n";
        return 2;
    }
    for(int i=0;i<argc;i++)cout<<argv[i]<<" ";
    cout<<endl;
    int n=stoi(argv[1]), target=stoi(argv[2]), runs=stoi(argv[4]), steps=stoi(argv[5]);
    int outLo=stoi(argv[6]),outHi=stoi(argv[7]),inLo=stoi(argv[8]),inHi=stoi(argv[9]),noise=stoi(argv[10]);
    int window=argc>=14?stoi(argv[13]):0;
    int tie=argc>=15?stoi(argv[14]):0;
    mt19937 rng(stoul(argv[3]));
    string prefix=argv[12];
    Graph g(n,target);
    int radius[MAX],rim[MAX],degree[MAX]={};
    for(int p=0;p<g.m;p++){
        int x=2*(p%n)+1-n,y=2*(p/n)+1-n;
        radius[p]=(x*x+y*y)/128;
        rim[p]=max(abs(x),abs(y));
    }
    if(abs(tie)==7){
        circles(n,[&](int a,int b,int c,int d){
            for(int x:{a,b,c,d})++degree[min(x,n*n-1-x)];
        });
    }
    assert(outLo>=0 && outHi>=outLo && inLo>=0 && inHi>=inLo && inHi<g.k);
    auto base=read_seed(g,argv[11]);
#ifdef FILL
    int record=3;
#elif !defined(EXTEND)
    int best=INT_MAX;
#endif
    long long moves=0;
    unordered_set<uint64_t> archive;
#ifdef EXTEND
    assert(!(target%2));
    int extensionBest=INT_MAX;
#endif
    for(int run=0;run<runs;run++){
        State state(g);
        int tabu[MAX]={},hold[MAX]={};
        for(int p:base)state.add(p);
        while(state.used<g.k+2){
            int p=rng()%g.m;
            if(!state.active[p])state.add(p);
        }
        assert(state.used==g.k+2);
        Visited visited(state,window);
        int low=INT_MAX, first=0, distinct[6]={};
        long long total=0;
        unordered_set<uint64_t> seen;
        for(int step=0;step<=steps;step++){
            int value=state.cost;
            total+=value;
            if(value<low){low=value;first=step;}
            if(value<=5 && seen.insert(keyOf(state)).second){
                distinct[value]++;
#if !defined(FILL) && !defined(EXTEND)
                string before;
                if(window && value>0 && value<=4)before=state.json(target);
#endif
                if(window && value>0 && value<=4 && repair(state)){
                    cout<<"repair "<<value<<" run "<<run<<" step "<<step<<endl;
#if !defined(FILL) && !defined(EXTEND)
                    ofstream(prefix+"-before.json")<<before<<'\n';
#endif
#ifndef PILOT55
                    visited.hash=0;
                    for(int i=0;i<g.k;i++)visited.hash^=visited.labels[state.points[i]];
#endif
                    value=0;
                }
#ifdef DEEP
                if(value>0 && value<=3 && deepRepair(state,value==1?6:6-value)){
                    cout<<"deep "<<value<<" run "<<run<<" step "<<step<<endl;
                    value=0;
                }
#endif
            }
#ifdef FILL
            if(!value && archive.insert(keyOf(state)).second){
                vector<int> real;
                for(int i=0;i<g.k;i++){
                    int p=state.points[i];
                    real.push_back(p);real.push_back(n*n-1-p);
                }
                if(target%2)real.push_back(g.m);
                cout<<"base "<<target<<" run "<<run<<" step "<<step<<" moves "<<moves<<" sec "<<elapsed()<<" "<<state.json(target)<<endl;
                if(completeSingles(n,real,57-target,prefix,moves,record))return 0;
            }
#elif defined(EXTEND)
            if(value==0 && archive.insert(keyOf(state)).second){
                vector<int> real;
                for(int i=0;i<g.k;i++){
                    int p=state.points[i];
                    real.push_back(p);real.push_back(n*n-1-p);
                }
                auto scores=extensions(n,real);
                int p=min_element(scores.begin(),scores.end())-scores.begin();
                string points=state.json(target);
                cout<<"legal "<<target<<" run "<<run<<" step "<<step<<" moves "<<moves<<" sec "<<elapsed()<<" extra "<<scores[p]<<" at "<<p<<" center "<<scores[g.m]<<" "<<points<<endl;
                if(scores[p]<extensionBest){
                    extensionBest=scores[p];
                    points.pop_back();
                    points+=",["+to_string(p%n)+","+to_string(p/n)+"]]";
                    ofstream(prefix+"-extra-"+to_string(extensionBest)+".json")<<points<<'\n';
                    if(!extensionBest)return 0;
                }
            }
#else
            if(value==0 || (value<=2 && archive.insert(keyOf(state)).second) || (value<best && value<=6)){
                string points=state.json(target);
                cout<<"best "<<value<<" run "<<run<<" step "<<step<<" moves "<<moves<<" sec "<<elapsed()<<" "<<points<<endl;
                if(value<best)ofstream(prefix+"-"+to_string(value)+".json")<<points<<'\n';
                best=min(value,best);
                if(!value)return 0;
            }
#endif
            if(step==steps)break;
            if(window)visited.mark(step);
            int count=0, index=-1, in=-1, bestDelta=INT_MAX;
            int16_t score[MAX], rowMin[MAX];
            for(int p=0;p<g.m;p++)
                score[p]=(state.active[p] || tabu[p]>step)?16000:state.score[p];
            int pick=int(rng()%1000)<noise?int(rng()%g.k):-1;
            for(int i=0;i<g.k;i++){
                int out=state.points[i];
                rowMin[i]=16000;
                if(pick>=0? i!=pick : hold[out]>step)continue;
                auto row=state.shared[out];
                int16_t cheapest=16000;
                for(int p=0;p<g.m;p++)cheapest=min(cheapest,int16_t(score[p]-row[p]));
                rowMin[i]=cheapest-state.score[out];
                bestDelta=min(bestDelta,int(rowMin[i]));
            }
            int preference=INT_MIN;
            for(int i=0;i<g.k;i++){
                if(rowMin[i]!=bestDelta)continue;
                int out=state.points[i], required=bestDelta+state.score[out];
                auto row=state.shared[out];
                for(int p=0;p<g.m;p++){
                    if(score[p]-row[p]!=required)continue;
                    if(window && visited.blocked(out,p,step))continue;
                    if(tie){
                        int rank=0;
                        switch(abs(tie)){
                            case 1:rank=state.score[out];break;
                            case 2:rank=row[p];break;
                            case 3:rank=radius[p]-radius[out];break;
                            case 4:rank=min(20,step-hold[out]);break;
                            case 5:rank=min(120,step-tabu[p]);break;
                            case 6:rank=rim[p]-rim[out];break;
                            case 7:rank=degree[out]-degree[p];break;
                            case 8:rank=4*(radius[p]-radius[out])+state.score[out];break;
                            case 9:rank=3*state.score[out]+radius[p]-radius[out];break;
                        }
                        if(tie<0)rank=-rank;
                        if(rank<preference)continue;
                        if(rank>preference){preference=rank;count=0;}
                    }
                    if(rng()%++count==0){index=i;in=p;}
                }
            }
            if(!count){
                bestDelta=16000;
                for(int i=0;i<g.k;i++){
                    if(rowMin[i]>bestDelta || rowMin[i]>=16000)continue;
                    int out=state.points[i],loss=state.score[out];
                    auto row=state.shared[out];
                    for(int p=0;p<g.m;p++){
                        int change=score[p]-row[p]-loss;
                        if(change>bestDelta || score[p]==16000 || visited.blocked(out,p,step))continue;
                        if(change<bestDelta){count=0;bestDelta=change;}
                        if(rng()%++count==0){index=i;in=p;}
                    }
                }
            }
            assert(index>=0 && bestDelta<16000 && !state.active[in]);
            if(window)visited.hash^=visited.labels[state.points[index]]^visited.labels[in];
            int expected=state.cost+bestDelta;
            int old=state.remove(index);
            tabu[old]=step+1+outLo+rng()%(outHi-outLo+1);
            hold[in]=step+1+inLo+rng()%(inHi-inLo+1);
            state.add(in);
            assert(state.cost==expected);
            moves++;
        }
        cout<<"run "<<run<<" low "<<low<<" first "<<first<<" mean "<<double(total)/(steps+1)<<" moves "<<moves<<" sec "<<elapsed()<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<" distinct";
        for(int d:distinct)cout<<" "<<d;
        cout<<endl;
    }
}
