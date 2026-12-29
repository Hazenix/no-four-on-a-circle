#include "geometry.hpp"
#include <chrono>
#include <climits>
#include <fstream>
#include <iostream>
#include <sstream>
#include <random>
#include <string>
#include <numeric>
using namespace std;
using Clock=chrono::steady_clock;
auto t0=Clock::now();
double elapsed(){return chrono::duration<double>(Clock::now()-t0).count();}
constexpr int MAX=650;
using Edge=array<uint16_t,4>;
int choose2(int i){return i*(i-1)/2;}
int choose3(int i){return i*(i-1)*(i-2)/6;}
int index3(int a,int b,int c){return a+choose2(b)+choose3(c);}

// Each edge of arity 2 or 3 is padded with permanent dummy vertices.
// The table maps three selected orbits to every fourth that causes a violation.
struct Graph{
    int n,m,k;
    vector<uint32_t> offset;
    vector<uint16_t> fourth;
    Graph(int n,int target):n(n),m(n*n/2),k(target/2){
        assert(m+2<MAX && (!(target%2)||n%2));
        vector<Edge> edges;
        circles(n,[&](int a,int b,int c,int d){
            // Keep one representative of each reflected pair of violations.
            if(a+d>n*n-1 || (a+d==n*n-1 && b+c>n*n-1))return;
            Edge e{};
            int r=0;
            for(int p:{a,b,c,d}){
                int u=min(p,n*n-1-p);
                if(u==m){
                    if(!(target%2)) return;
                    continue;
                }
                if(find(e.begin(),e.begin()+r,u)==e.begin()+r)e[r++]=u;
            }
            assert(r>=2);
            if(r<4)e[r++]=m;
            if(r<4)e[r++]=m+1;
            sort(e.begin(),e.end());
            edges.push_back(e);
        });
        offset.resize(choose3(m+2)+1);
#ifdef REDUCE
        // A forbidden subset makes every containing edge redundant for feasibility.
        vector<bool> pair(m*m),triple(choose3(m));
        for(auto [a,b,c,d]:edges){
            if(c==m)pair[a*m+b]=true;
            else if(d==m)triple[index3(a,b,c)]=true;
        }
        edges.erase(remove_if(edges.begin(),edges.end(),[&](const Edge &e){
            auto [a,b,c,d]=e;
            if(c==m)return false;
            if(pair[a*m+b] || pair[a*m+c] || pair[b*m+c])return true;
            if(d==m)return false;
            if(pair[a*m+d] || pair[b*m+d] || pair[c*m+d])return true;
            return triple[index3(a,b,c)] || triple[index3(a,b,d)] ||
                triple[index3(a,c,d)] || triple[index3(b,c,d)];
        }),edges.end());
#endif
        auto each=[&](auto fn){
            for(auto [a,b,c,d]:edges){
                fn(index3(a,b,c),d);
                if(c<m)fn(index3(a,b,d),c);
                fn(index3(a,c,d),b);fn(index3(b,c,d),a);
            }
        };
        each([&](int i,int v){if(v<m)offset[i]++;});
        partial_sum(offset.begin(),offset.end(),offset.begin());
        fourth.resize(offset.back());
        each([&](int i,int v){if(v<m)fourth[--offset[i]]=v;});
#ifdef REDUCE
        int write=0;
        for(size_t t=0;t+1<offset.size();t++){
            auto left=fourth.begin()+offset[t],right=fourth.begin()+offset[t+1];
            sort(left,right);
            offset[t]=write;
            for(auto it=left;it!=right;){
                auto x=*it;
                fourth[write++]=x;
                do{it++;}while(it!=right && *it==x);
            }
        }
        offset.back()=write;
        fourth.resize(write);
#endif
#ifdef PACKED
        // Inline up to three 10-bit labels. A set high bit indexes a longer list.
        vector<uint16_t> bucket;
        for(size_t t=0;t+1<offset.size();t++){
            unsigned start=offset[t],end=offset[t+1],length=end-start;
            if(length<=3){
                uint32_t code=0;
                for(unsigned i=start;i<end;i++)code=(code<<10)|(fourth[i]+1);
                offset[t]=code;
            }else{
                assert(bucket.size()<(1u<<31) && length<=65535);
                offset[t]=(1u<<31)|uint32_t(bucket.size());
                bucket.push_back(length);
                bucket.insert(bucket.end(),fourth.begin()+start,fourth.begin()+end);
            }
        }
        bucket.swap(fourth);
#endif
        cerr<<"edges="<<edges.size()<<" entries="<<fourth.size()<<" setup="<<elapsed()<<endl;
    }
};
struct State{
    const Graph& g;
    int used=2, cost=0;
    int points[MAX], score[MAX]={};
    bool active[MAX]={};
    int16_t shared[MAX][MAX]={};
    explicit State(const Graph& graph):g(graph){
        points[0]=g.m;points[1]=g.m+1;
    }
    template<int delta> void update(int p){
        const auto *off=g.offset.data();
        const auto *to=g.fourth.data();
        if(delta>0) fill(shared[p],shared[p]+g.m,0);
#ifdef PREFETCH
        uint32_t work[800];
        int head=0;
        assert(choose2(used)<=800);
        for(int j=1;j<used;j++){
            int q=points[j],hi=choose3(max(p,q)),lo=min(p,q);
            unsigned row=hi+choose2(lo);
            for(int i=0;i<j;i++){
                int r=points[i];
                unsigned ix=r<lo?row+r:hi+choose2(r)+lo;
                __builtin_prefetch(off+ix);
                work[head++]=ix;
            }
        }
        for(int t=0;t<head;t++){
            auto ix=off+work[t];
#ifdef PACKED
            work[t]=*ix;
            if(*ix>>31)__builtin_prefetch(to+(*ix&0x7fffffff));
#else
            if(ix[0]!=ix[1])__builtin_prefetch(to+ix[0]);
#endif
        }
        head=0;
#endif
        for(int j=1;j<used;j++){
#ifdef PREFETCH
            int q=points[j];
            for(int i=0;i<j;i++){
                int r=points[i];
#ifdef PACKED
                auto code=work[head++];
#else
                auto ix=off+work[head++];
#endif
#else
            int q=points[j], hi=choose3(max(p,q)), lo=min(p,q);
            const auto *row=off+hi+choose2(lo);
            for(int i=0;i<j;i++){
                int r=points[i];
                auto ix=r<lo?row+r:off+hi+choose2(r)+lo;
#endif
                auto bump=[&](int v){
                    score[v]+=delta;
                    if(delta>0)shared[p][v]++;
                    shared[q][v]+=delta;
                    shared[r][v]+=delta;
                };
#ifdef PACKED
                if(code>>31){
                    auto list=to+(code&0x7fffffff);
                    for(int t=1;t<=list[0];t++)bump(list[t]);
                }else{
                    while(code){bump((code&1023)-1);code>>=10;}
                }
#else
                for(unsigned t=ix[0];t<ix[1];t++)bump(to[t]);
#endif
            }
        }
    }
    void add(int p){
        assert(p>=0 && p<g.m && !active[p]);
        cost+=score[p];update<1>(p);
        int i=used++;
        while(i>0 && points[i-1]>p){points[i]=points[i-1];i--;}
        points[i]=p; active[p]=true;
    }
    int remove(int i){
        int p=points[i];
        assert(active[p]);
        active[p]=false;
        --used;
        for(int j=i;j<used;j++)points[j]=points[j+1];
        cost-=score[p];update<-1>(p);
        return p;
    }
    string json(int target)const{
        ostringstream out;
        out<<"[";
        auto put=[&](int p){out<<"["<<p%g.n<<","<<p/g.n<<"]";};
        for(int i=0;i<used-2;i++){
            int p=points[i]; if(i)out<<",";
            put(p);out<<",";put(g.n*g.n-1-p);
        }
        if(target%2){out<<",";put(g.m);}
        out<<"]";return out.str();
    }
};
vector<int> read_seed(const Graph& g,const string& file){
    vector<int> seed;
    if(file=="-")return seed;
    ifstream in(file);
    assert(in);
    string s((istreambuf_iterator<char>(in)),{});
    for(char &c:s)if(c<'0'||c>'9')c=' ';
    istringstream values(s);
    int x,y;
    while(values>>x>>y){
        int p=x+g.n*y;
        if(p<g.m)seed.push_back(p);
    }
    return seed;
}
#ifndef TABU_SEARCH
int main(int argc,char** argv){
    if(argc!=10){
        cerr<<"usage: paired n target seed runs steps tenure noise_per_mille initial.json|- prefix\n";
        return 2;
    }
    for(int i=0;i<argc;i++)cout<<argv[i]<<" ";
    cout<<endl;
    int n=stoi(argv[1]), target=stoi(argv[2]), runs=stoi(argv[4]), steps=stoi(argv[5]);
    int tenure=stoi(argv[6]), noise=stoi(argv[7]);
    mt19937 rng(stoul(argv[3]));
    string prefix=argv[9];
    Graph g(n,target);
    auto base=read_seed(g,argv[8]);
    int best=INT_MAX;long long moves=0;
    for(int run=0;run<runs;run++){
        State state(g);
        int tabu[MAX]={},hold[MAX]={};
        for(int p:base)state.add(p);
        while(state.used<g.k+2){
            int p=rng()%g.m;
            if(!state.active[p])state.add(p);
        }
        assert(state.used==g.k+2);
        int low=INT_MAX, first=0;
        for(int step=0;step<=steps;step++){
            if(state.cost<low){
                low=state.cost;first=step;
                if(low<best || low<=1){
                    best=min(low,best);
                    string points=state.json(target);
                    cout<<"best "<<low<<" run "<<run<<" step "<<step<<" moves "<<moves<<" sec "<<elapsed()<<" "<<points<<endl;
                    ofstream(prefix+"-"+to_string(low)+".json")<<points<<'\n';
                    if(!low)return 0;
                }
            }
            if(step==steps)break;
            int count=0, index=-1, in=-1, bestDelta=INT_MAX;
            bool kick=int(rng()%1000)<noise;
            int16_t score[MAX];
            for(int p=0;p<g.m;p++){
                score[p]=(state.active[p] || tabu[p]>step)?16000:state.score[p];
            }
            int pick=kick?rng()%g.k:-1;
            for(int i=0;i<g.k;i++){
                int out=state.points[i], loss=state.score[out];
                if(kick? i!=pick : hold[out]>step)continue;
                auto row=state.shared[out];
                for(int p=0;p<g.m;p++){
                    int change=score[p]-row[p]-loss;
                    if(change>bestDelta)continue;
                    if(change<bestDelta){count=0;bestDelta=change;}
                    if(rng()%++count==0){index=i;in=p;}
                }
            }
            assert(index>=0 && bestDelta<16000 && !state.active[in]);
            int expected=state.cost+bestDelta;
            int old=state.remove(index);
            tabu[old]=step+1+rng()%tenure;
            hold[in]=step+2+rng()%3;
            state.add(in);
            assert(state.cost==expected);
            moves++;
        }
        cout<<"run "<<run<<" low "<<low<<" first "<<first<<" end "<<state.cost<<" moves "<<moves<<" sec "<<elapsed()<<endl;
    }
}
#endif
