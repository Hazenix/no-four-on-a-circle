#include "state.hpp"
#include <unordered_set>
#include <ctime>
#ifdef LEARN
#include "affinity.hpp"
#ifdef BARRIER
#include "barrier.hpp"
#elif defined(ISLAND)
#include "island.hpp"
#elif defined(AVOID)
#include "avoid.hpp"
#endif
#elif defined(REGULATE)
#include "control.hpp"
#elif defined(POLICIES)
#include "policy.hpp"
#endif
#ifdef DYNAMIC
#include "penalties.hpp"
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

#ifdef CASCADE
#include "double.hpp"
#endif
#ifdef DEEPER
#include "deeper.hpp"
#elif defined(JOIN)
#include "join.hpp"
#endif
#ifndef REUSE_WALK
int main(int argc,char** argv){
    if(argc<13 || argc>16){
        cerr<<"usage: tabu n target seed runs steps tabu_min tabu_max hold_min hold_max noise_per_mille init.json|- out_prefix [window [tie [kick]]]\n";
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
#ifdef ANCHORS
    int singles=stoi(argv[15]);
    assert(argc==16 && (abs(singles)==1 || abs(singles)==3) && (target%2));
    Graph g(n,target-abs(singles),singles<0);
    size_t originalUsed=g.used,originalEntries=g.entries;
#elif defined(JOIN)
    Graph g(n,target-target%2);
#ifdef DEEPER
    Deeper finish(g,target%2);
#else
    Finish finish(g,target%2);
#endif
    assert(argc==16 && stoi(argv[15])>=1 && stoi(argv[15])<=5);
#else
    Graph g(n,target);
#endif
#ifndef POLICIES
    int radius[MAX],rim[MAX],degree[MAX]={};
    for(int p=0;p<g.m;p++){
        int x=2*(p%n)+1-n,y=2*(p/n)+1-n;
        radius[p]=(x*x+y*y)/128;
        rim[p]=max(abs(x),abs(y));
    }
    assert(abs(tie)!=7);
#else
    int requested=tie;
    assert(requested>=-1 && requested<=15);
#endif
    assert(outLo>=0 && outHi>=outLo && inLo>=0 && inHi>=inLo && inHi<g.k);
#ifndef ANCHORS
    int kick=argc>15?stoi(argv[15]):0;
#endif
    vector<vector<int>> sources;
    if(string(argv[11])!="-"){
        ifstream f(argv[11]);assert(f);
        int side,count;
        while(f>>side>>count){
            assert(side==n);
            vector<int> row;
            for(int i=0;i<count;i++){
                int x,y;f>>x>>y;assert(f && x>=0 && x<n && y>=0 && y<n);
                int p=x+n*y;
#ifdef ANCHORS
                row.push_back(p);
#else
                if(!paired || p<g.m)row.push_back(p);
#endif
            }
            sources.push_back(row);
        }
        assert(!sources.empty());
    }
#ifdef LEARN
#ifdef ISLAND
    const Committee training(g,sources,stoul(argv[3]));
#elif defined(AVOID)
    const Neighbours training(g,sources);
#else
    const Learner training(g,sources);
#endif
    sources.clear();
    constexpr int variants=8;
#else
    constexpr int variants=
#ifdef REGULATE
        8;
#else
        16;
#endif
#endif
#ifdef CASCADE
    Overlaps overlap(g);
    const int threshold=abs(kick);
    assert(threshold<=9);
    int includeTies=kick<0;
    kick=0;
#endif
    int best=INT_MAX;
    long long moves=0;
    unordered_set<uint64_t> archive;
    for(int run=0;run<runs;run++){
#ifdef ANCHORS
        g.anchors=sources.at(run%sources.size());
        assert(g.anchors.size()==size_t(abs(singles)));
        g.used=originalUsed;g.entries=originalEntries;
        g.shortEdges();archive.clear();
#endif
#ifdef POLICIES
        int mode=requested<0?run%variants:requested;
        unsigned startSeed=stoul(argv[3])+100003u*(requested<0?run/variants:run);
        rng.seed(startSeed);
#ifdef LEARN
#ifdef BARRIER
        Field policy(training,n,mode);
        // Do not give earlier modes priority when archiving equal states.
        archive.clear();
#elif defined(ISLAND)
        Island policy(training,n,mode,startSeed);
        archive.clear();
#elif defined(AVOID)
        Escape policy(training,n,mode);
        archive.clear();
#else
        Policy policy(training,n,mode);
#endif
#else
        Policy policy(g,mode);
#ifdef REGULATE
        archive.clear();
#endif
#endif
        cout<<"policy "<<mode<<" seed "<<startSeed<<endl;
#endif
        State state(g);
#ifdef DYNAMIC
        assert(argc==16);
        Pressure prices(stoi(argv[15]));
        kick=0;
#endif
        int tabu[MAX]={},hold[MAX]={};
#ifndef ANCHORS
        if(!sources.empty()){
            auto base=sources[(
#ifdef REGULATE
                requested<0?run/variants:
#endif
                run)%sources.size()];
            if(kick>0)shuffle(base.begin(),base.end(),rng);
            int keep=min(g.k,int(base.size())-kick);
            for(int i=0;i<keep;i++)state.add(base[i]);
        }
#endif
        while(state.used<g.k+2){
            int p=rng()%g.m;
            if(!state.active[p] && !g.banned[p])state.add(p);
        }
        assert(state.used==g.k+2);
#ifdef LEARN
        for(int i=0;i<g.k;i++)policy.update(state.points[i],1);
#endif
        Visited visited(state,window);
        int low=INT_MAX, first=0, distinct[6]={};
        long long total=0;
        unordered_set<uint64_t> seen;
#ifdef REGULATE
        int lowPairs=0,centerAtLow=0;
        long long sumPairs=0;
#endif
        for(int step=0;step<=steps;step++){
            int value=state.cost;
#ifdef CASCADE
            bool expand=false;
#endif
#ifdef REGULATE
            policy.adjust(state,step);
            sumPairs+=policy.pairs;
            if(value<low){lowPairs=policy.pairs;centerAtLow=g.m%2 && state.active[g.m/2];}
#endif
            total+=value;
            if(value<low){low=value;first=step;}
            if(value<=5 && seen.insert(keyOf(state)).second){
                distinct[value]++;
#ifdef CASCADE
                expand=value<=threshold;
#endif
#ifdef JOIN
                if(value<=kick && archive.insert(keyOf(state)).second){
                    auto [raw,points]=finish.examine(state,value<=2 || best==INT_MAX);
#ifdef EXTRA_CENTER
                    if(value==0)cout<<"core "
#else
                    if(value<=2)cout<<"core "
#endif
                    <<2*g.k<<" run "<<run<<" step "<<step<<" moves "<<moves<<" sec "<<elapsed()<<" "<<state.json(2*g.k)<<endl;
                    if(raw<best || raw<=2){
                        cout<<"best "<<raw<<" run "<<run<<" step "<<step<<" moves "<<moves<<" sec "<<elapsed()<<" original "<<value<<" "<<points<<endl;
                        if(raw<best)ofstream(prefix+"-"+to_string(raw)+".json")<<points<<'\n';
                        best=min(best,raw);
                        if(!raw)return 0;
                    }
                }
            }
#else
                string before;
                if(window && value>0 && value<=4)before=state.json(target);
                if(window && value>0 && value<=4 && repair(state)){
                    cout<<"repair "<<value<<" run "<<run<<" step "<<step<<endl;
                    ofstream(prefix+"-before.json")<<before<<'\n';
                    visited.hash=0;
                    for(int i=0;i<g.k;i++)visited.hash^=visited.labels[state.points[i]];
                    value=0;
                }
            }
            if(value==0 || (value<=2 && archive.insert(keyOf(state)).second) || (value<best && value<=18)){
                string points=state.json(target);
                cout<<"best "<<value<<" run "<<run<<" step "<<step<<" moves "<<moves<<" sec "<<elapsed()<<" "<<points<<endl;
                if(value<best)ofstream(prefix+"-"+to_string(value)+".json")<<points<<'\n';
                best=min(value,best);
                if(!value)return 0;
            }
#endif
            if(step==steps)break;
            if(window)visited.mark(step);
#ifdef DYNAMIC
            prices.record(state,step);
            prices.adjust(state,1);
#endif
            int count=0, index=-1, in=-1, bestDelta=INT_MAX;
            int score[MAX], rowMin[MAX];
            for(int p=0;p<g.m;p++)
                score[p]=(state.active[p] || tabu[p]>step)?1000000:state.score[p];
#ifdef POLICIES
#ifdef BARRIER
            policy.freeze(step);
#elif defined(ISLAND)
            policy.switchModel(state,step);
#elif defined(AVOID)
            policy.assess(state,value,step);
#endif
            if(policy.scale()>1)for(int p=0;p<g.m;p++)if(score[p]!=1000000)
                score[p]=128*score[p]+policy.penalty(p);
#endif
            int pick=int(rng()%1000)<noise?int(rng()%g.k):-1;
            for(int i=0;i<g.k;i++){
                int out=state.points[i];
                rowMin[i]=1000000;
                if(pick>=0? i!=pick : hold[out]>step)continue;
                auto row=state.shared[out];
                int cheapest=1000000;
#ifdef POLICIES
                if(policy.scale()>1){
#ifdef REGULATE
                    // Replacing an isolated site by its opposite is a flip,
                    // not a newly completed pair. Keep the scan vectorizable.
                    int opposite=g.last-out,prior=score[opposite];
                    if(prior!=1000000)score[opposite]+=policy.weight;
#endif
                    for(int p=0;p<g.m;p++)cheapest=min(cheapest,score[p]-128*row[p]);
#ifdef REGULATE
                    score[opposite]=prior;
#endif
                    rowMin[i]=cheapest-128*state.score[out]-policy.penalty(out);
                    bestDelta=min(bestDelta,rowMin[i]);continue;
                }
#endif
                for(int p=0;p<g.m;p++)cheapest=min(cheapest,int(score[p]-row[p]));
                rowMin[i]=cheapest-state.score[out];
                bestDelta=min(bestDelta,int(rowMin[i]));
            }
            int preference=INT_MIN;
            for(int i=0;i<g.k;i++){
                if(rowMin[i]!=bestDelta)continue;
                int out=state.points[i];
#ifndef POLICIES
                int required=bestDelta+state.score[out];
#endif
                auto row=state.shared[out];
                for(int p=0;p<g.m;p++){
#ifdef POLICIES
                    int cost=score[p]-row[p]*policy.scale();
#ifdef REGULATE
                    cost+=policy.flip(out,p);
#endif
                    if(cost!=bestDelta+policy.scale()*state.score[out]+policy.penalty(out))continue;
#else
                    if(score[p]-row[p]!=required)continue;
#endif
                    if(window && visited.blocked(out,p,step))continue;
#ifdef POLICIES
                    {
                        int rank=policy.rank(state.score[out],out,p,step,row[p]);
#else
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
#endif
                        if(rank<preference)continue;
                        if(rank>preference){preference=rank;count=0;}
                    }
                    if(rng()%++count==0){index=i;in=p;}
                }
            }
            if(!count){
                bestDelta=1000000;
                for(int i=0;i<g.k;i++){
                    if(rowMin[i]>bestDelta || rowMin[i]>=1000000)continue;
                    int out=state.points[i],loss=state.score[out];
                    auto row=state.shared[out];
                    for(int p=0;p<g.m;p++){
#ifdef POLICIES
                        int change=score[p]-(row[p]+loss)*policy.scale()-policy.penalty(out);
#ifdef REGULATE
                        change+=policy.flip(out,p);
#endif
#else
                        int change=score[p]-row[p]-loss;
#endif
                        if(change>bestDelta || score[p]==1000000 || visited.blocked(out,p,step))continue;
                        if(change<bestDelta){count=0;bestDelta=change;}
                        if(rng()%++count==0){index=i;in=p;}
                    }
                }
            }
#ifdef POLICIES
            assert(index>=0);
#ifdef LEARN
#ifdef CASCADE
            if((expand || (value>5 && value<=threshold && !(step%16))) && bestDelta>-value){
                auto v=overlap.scan(state,visited,step,hold,tabu,min(0,bestDelta-1+includeTies),rng);
                if(v.a>=0){
                    overlap.accepted++;
                    for(int p:{v.a,v.b}){
                        policy.update(p,-1);policy.leave[p]=step;
                        state.remove(lower_bound(state.points,state.points+state.used,p)-state.points);
                        tabu[p]=step+1+outLo+rng()%(outHi-outLo+1);
                        visited.hash^=visited.labels[p];
                    }
                    for(int p:{v.x,v.y}){
                        policy.update(p,1);policy.enter[p]=step;
                        state.add(p);hold[p]=step+1+inLo+rng()%(inHi-inLo+1);
                        visited.hash^=visited.labels[p];
                    }
                    assert(state.cost==value+v.delta);
                    moves++;continue;
                }
            }
#endif
            policy.update(state.points[index],-1);policy.update(in,1);
#endif
            policy.enter[in]=step;policy.leave[state.points[index]]=step;
#ifdef REGULATE
            int out=state.points[index];
            int predicted=policy.pairs-int(g.last-out!=out && state.active[g.last-out])+int(in!=g.last-out && state.active[g.last-in]);
            int adjusted=bestDelta;
            bestDelta-=policy.flip(out,in);
#endif
            bestDelta-=policy.penalty(in)-policy.penalty(state.points[index]);
            assert(bestDelta%policy.scale()==0);
            bestDelta/=policy.scale();
#endif
            assert(index>=0 && bestDelta<1000000 && !state.active[in]);
            if(window)visited.hash^=visited.labels[state.points[index]]^visited.labels[in];
#ifdef DYNAMIC
            prices.adjust(state,-1);
            int outPoint=state.points[index];
            int expected=state.cost+state.score[in]-state.shared[outPoint][in]-state.score[outPoint];
            int weighted=state.cost+prices.count(state)+bestDelta;
#else
            int expected=state.cost+bestDelta;
#endif
            int old=state.remove(index);
            tabu[old]=step+1+outLo+rng()%(outHi-outLo+1);
            hold[in]=step+1+inLo+rng()%(inHi-inLo+1);
            state.add(in);
            assert(state.cost==expected);
#ifdef REGULATE
            int check=0;
            for(int i=0;i<g.k;i++){
                int p=state.points[i];check+=p<g.last-p && state.active[g.last-p];
            }
            int centerCost=mode>=4 && mode<=6 && g.m%2?160000:0;
            assert(check==predicted);
            assert(adjusted==128*bestDelta+policy.weight*(policy.pairs-check)+centerCost*((in==g.m/2)-(out==g.m/2)));
#endif
#ifdef DYNAMIC
            assert(weighted==state.cost+prices.count(state));
#endif
            moves++;
        }
#ifdef REGULATE
        cout<<"symmetry "<<run<<" lowPairs "<<lowPairs<<" center "<<centerAtLow<<" avg "<<double(sumPairs)/(steps+1)<<" weight "<<policy.weight<<endl;
#endif
#ifdef CASCADE
        cout<<"double scans "<<overlap.scans<<" chosen "<<overlap.accepted<<endl;
#endif
#ifdef AVOID
        cout<<"pulses "<<policy.hits<<endl;
#endif
#ifdef JOIN
#ifdef DEEPER
        cout<<"deep "<<finish.roots<<" firstChoices "<<finish.firstChoices<<endl;
#endif
        cout<<"finish "<<finish.visited<<" hits "<<finish.hits<<" viable "<<finish.viable<<" branches "<<finish.branches<<endl;
#endif
        cout<<"run "<<run<<" low "<<low<<" first "<<first<<" mean "<<double(total)/(steps+1)<<" moves "<<moves<<" sec "<<elapsed()<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<" distinct";
        for(int d:distinct)cout<<" "<<d;
        cout<<endl;
    }
}
#endif
