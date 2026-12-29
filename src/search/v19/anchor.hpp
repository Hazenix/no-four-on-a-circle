// Generate all conflicts containing a singleton. Each quartet is charged
// exactly once, even when it uses both endpoints of an internal pair.
template<class Two,class Three> void anchorEdges(Two two,Three three) {
    fill(banned,banned+m,false);
    vector<int> pts=anchors;
    assert(anchors.size()<=3 && !center && paired);
    for(int a:anchors){
        assert(0<=a && a<n*n && count(anchors.begin(),anchors.end(),a)==1);
        if(a<=last && fold(a)<m)banned[fold(a)]=true;
    }
    for(int p=0;p<=last;p++)if(fold(p)<m && !banned[fold(p)])pts.push_back(p);
    int single=anchors.size(),countP=pts.size();
    for(int i=0;i<single;i++)for(int j=i+1;j<countP;j++){
        int a=pts[i],b=pts[j];
        fill(head,head+4096,-1);
        for(int l=j+1;l<countP;l++){
            int d=pts[l];
            int64_t z=cotKey(a%n-d%n,a/n-d/n,b%n-d%n,b/n-d/n);
            unsigned h=uint64_t(z)*11400714819323198485ull>>52;
            for(int t=head[h];t!=-1;t=next[t])if(key[t]==z){
                int labels[3],kinds=0;
                for(int pos:{j,t,l})if(pos>=single){
                    int v=fold(pts[pos]);
                    if(find(labels,labels+kinds,v)==labels+kinds)labels[kinds++]=v;
                }
                assert(kinds>=1);
                if(kinds==1)banned[labels[0]]=true;
                else if(kinds==2)two(labels[0],labels[1]);
                else three(labels[0],labels[1],labels[2]);
            }
            key[l]=z;next[l]=head[h];head[h]=l;
        }
    }
}
