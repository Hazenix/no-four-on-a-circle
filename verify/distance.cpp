// Standalone check of the minimum exchange distance for each predecessor.
// Input: the predecessor and the expected solution, as two n k x0 y0 ... rows.
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <map>
#include <set>
#include <vector>
using namespace std;
using Mask=__uint128_t;
int n,countOld,radius;
struct Site{int64_t x,y;};
Site grid[48*48];
vector<int> readSet(){
    int side,k;cin>>side>>k;
    assert(cin && side==n && k==countOld);
    vector<int> pts;
    set<int> distinct;
    for(int i=0;i<k;i++){
        int x,y;cin>>x>>y;
        assert(cin && x>=0 && x<n && y>=0 && y<n && distinct.insert(x+n*y).second);
        pts.push_back(x+n*y);
    }
    return pts;
}
bool bad(int a,int b,int c,int d){
    // Translate a to the origin. A zero scalar triple product detects both
    // forbidden cases. All coordinate differences have magnitude at most 47.
    auto vectorFromA=[a](int i){
        int64_t x=grid[i].x-grid[a].x,y=grid[i].y-grid[a].y;
        return array<int64_t,3>{x,y,x*x+y*y};
    };
    auto u=vectorFromA(b),v=vectorFromA(c),w=vectorFromA(d);
    return (u[0]*v[1]-u[1]*v[0])*w[2]+(v[0]*w[1]-v[1]*w[0])*u[2]+(w[0]*u[1]-w[1]*u[0])*v[2]==0;
}
void check(array<int,4> record){
    n=record[0];countOld=record[1];radius=record[2];
    for(int i=0;i<n*n;i++)grid[i]={i%n,i/n};
    auto original=readSet(),expected=readSet();
    set<int> selected(original.begin(),original.end()),target(expected.begin(),expected.end());
    vector<Mask> id(countOld);
    for(int i=0;i<countOld;i++)id[i]=Mask(1)<<i;
    vector<Mask> inside;
    for(int i=0;i<countOld;i++)for(int j=0;j<i;j++)for(int t=0;t<j;t++)for(int l=0;l<t;l++)
        if(bad(original[i],original[j],original[t],original[l]))inside.push_back(id[i]|id[j]|id[t]|id[l]);
    assert(int(inside.size())==record[3]);
    int total=0,lightest=1000000,heaviest=0;
    vector<int> places;
    // Each new forbidden quadruple consists of the new site and an old triple.
    for(int cell=0;cell<n*n;cell++)if(!target.count(cell)){
        int cost=0;
        for(int i=0;i<countOld;i++)for(int j=0;j<i;j++)for(int t=0;t<j;t++)
            cost+=bad(cell,expected[i],expected[j],expected[t]);
        if(cost<lightest){lightest=cost;places.clear();}
        if(cost==lightest)places.push_back(cell);
        heaviest=max(cost,heaviest);total+=cost;
    }
    assert(lightest>0);
    cout<<"n "<<n<<" min "<<lightest<<" max "<<heaviest<<" sum "<<total<<" at";
    for(int cell:places)cout<<" ("<<cell%n<<","<<cell/n<<")";
    cout<<endl;
    // Transpose the lists. For each deletion mask keep every outsider
    // that is individually admissible with the retained sites.
    map<Mask,vector<int>> eligible;
    int tried=0;
    for(int cell=0;cell<n*n;cell++)if(!selected.count(cell)){
        tried++;
        auto constraints=inside;
        for(int i=0;i<countOld;i++)for(int j=0;j<i;j++)for(int t=0;t<j;t++)
            if(bad(cell,original[i],original[j],original[t]))constraints.push_back(id[i]|id[j]|id[t]);
        auto record=[&](auto&& self,Mask gone,Mask available,int left)->void{
            auto& bucket=eligible[gone];
            assert(eligible.size()<2000000 && (bucket.empty() || bucket.back()!=cell));
            bucket.push_back(cell);
            if(!left)return;
            while(available){
                auto bit=available&-available;available^=bit;
                self(self,gone|bit,available,left-1);
            }
        };
        auto visit=[&](auto&& self,Mask gone,Mask available,int left,size_t pos)->void{
            while(pos<constraints.size() && (gone&constraints[pos]))pos++;
            if(pos==constraints.size()){record(record,gone,available,left);return;}
            if(!left)return;
            // Disjoint branches by the first deleted member of this edge.
            Mask options=constraints[pos]&available;
            while(options){
                auto bit=options&-options;options^=bit;available^=bit;
                self(self,gone|bit,available,left-1,pos+1);
            }
        };
        visit(visit,0,(Mask(1)<<countOld)-1,radius,0);
    }
    assert(tried==n*n-countOld);
    cout<<"old "<<inside.size()<<" outsiders "<<tried<<" covers "<<eligible.size()<<endl;
    int buckets[7]={},maxSites[7]={},survive[7]={},hits[7]={};
    for(const auto& row:eligible){
        Mask mask=row.first;
        const auto& sites=row.second;
        vector<int> pts;
        for(int i=0;i<countOld;i++)if(!(mask&id[i]))pts.push_back(original[i]);
        int d=countOld-int(pts.size());
        assert(1<=d && d<=radius);
        buckets[d]++;maxSites[d]=max(maxSites[d],int(sites.size()));
        if(int(sites.size())<d)continue;
        survive[d]++;
        auto fill=[&](auto&& self,int from,int needed)->void{
            if(!needed){
                hits[d]++;
                assert(set<int>(pts.begin(),pts.end())==target);
                return;
            }
            for(int i=from;i+needed<=int(sites.size());i++){
                bool ok=true;
                for(int a=0;a<int(pts.size()) && ok;a++)for(int b=0;b<a && ok;b++)for(int c=0;c<b && ok;c++)
                    if(bad(sites[i],pts[a],pts[b],pts[c]))ok=false;
                if(!ok)continue;
                pts.push_back(sites[i]);self(self,i+1,needed-1);pts.pop_back();
            }
        };
        fill(fill,0,d);
    }
    for(int d=1;d<=radius;d++){
        cout<<"distance "<<d<<" nonempty "<<buckets[d]<<" maxSites "<<maxSites[d]<<" enough "<<survive[d]<<" valid "<<hits[d]<<endl;
        assert(hits[d]==(d==radius));
    }
}

int main(){
    check({32,62,2,4});
    check({33,64,4,8});
    check({48,90,6,6});
    assert((cin>>ws).eof());
}
