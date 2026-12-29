#pragma once
// Bootstrap committees use fixed samples and a dedicated RNG so different
// policy variants still start from the same set and the same tabu stream.
struct Committee{
    vector<Learner> models;
    Committee(const Graph& g,vector<vector<int>> examples,unsigned seed){
        mt19937 rng(seed+998219);
        models.emplace_back(g,examples);
        assert(examples.size()>=32);
        for(int i=0;i<8;i++){
            shuffle(examples.begin(),examples.end(),rng);
            size_t k=examples.size()/(i<4?2:5);
            models.emplace_back(g,vector<vector<int>>(examples.begin(),examples.begin()+k));
        }
    }
};
struct Island:Policy{
    const vector<Learner>& models;
    int index=0,initial,age[MAX]={};
    Island(const Committee& group,int n,int mode,unsigned seed):
        Policy(group.models[0],n,mode),models(group.models),initial(seed%4){}
    void update(int x,int sign){
        const int* row=models[index].interaction.data()+x*fit.m;
        for(int p=0;p<fit.m;p++)total[p]+=sign*row[p];
    }
    void switchModel(const State& s,int step){
        if(!(step%32)){
            for(int i=0;i<s.g.k;i++)age[s.points[i]]++;
            if(step%4096==0)for(int p=0;p<fit.m;p++)age[p]/=2;
        }
        if(step%4096)return;
        int next=1+(initial+step/4096)%4;
        if(mode==0 || mode==1 || mode==4 || mode==6)next=0;
        if(mode==3)next+=4;
        if(mode==5 && (step/4096)%3==0)next=0;
        if(mode==7 && (step/4096)%2)next+=4;
        if(index==next)return;
        index=next;
        fill(total,total+fit.m,0);
        for(int i=0;i<s.g.k;i++)update(s.points[i],1);
    }
    int rank(int loss,int out,int in,int step,int common)const{
        if(mode==0)return Policy::rank(loss,out,in,step,common);
        auto radius=[&](int p){
            int x=2*(p%side)+1-side,y=2*(p/side)+1-side;
            return (x*x+y*y)/128;
        };
        int joint=total[in]-models[index].interaction[out*fit.m+in]-total[out];
        int gain=3*loss+radius(in)-radius(out);
        int fresh=age[out]-age[in];
        if(mode==4)return 20*gain+joint+6*fresh;
        if(mode==5)return 25*gain+joint+3*fresh;
        if(mode==6)return 20*gain+joint-2*(fit.base[in]-fit.base[out]);
        if(mode==7)return 20*gain+joint+3*(fit.base[in]-fit.base[out])+4*fresh;
        return 20*gain+joint;
    }
};
