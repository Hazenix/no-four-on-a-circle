// Independent bulk check. Expand the 4x4 determinant in the first two rows.
#include <array>
#include <iostream>
#include <cstdint>
#include <vector>
#include <set>
using namespace std;
using Row=array<int64_t,4>;
using Minors=array<int64_t,6>;
int main(){
    int n,k;
    while(cin>>ws && cin.peek()!=EOF){
        if(!(cin>>n>>k))return 2;
        if(n<1 || n>50 || k<4 || k>100)return 2;
        vector<Row> rows;
        set<pair<int,int>> used;
        for(int i=0;i<k;i++){
            int x,y;
            if(!(cin>>x>>y) || x<0 || x>=n || y<0 || y>=n || !used.emplace(x,y).second)return 3;
            rows.push_back({x,y,x*x+y*y,1});
        }
        Minors minor[100][100];
        for(int i=0;i<k;i++)for(int j=i+1;j<k;j++){
            int t=0;
            for(int a=0;a<4;a++)for(int b=a+1;b<4;b++)
                minor[i][j][t++]=rows[i][a]*rows[j][b]-rows[i][b]*rows[j][a];
        }
        int checked=0,bad=0;
        for(int i=0;i<k;i++)for(int j=i+1;j<k;j++){
            const auto &p=minor[i][j];
            for(int a=j+1;a<k;a++)for(int b=a+1;b<k;b++){
                const auto &q=minor[a][b];
                int64_t det=p[0]*q[5]-p[1]*q[4]+p[2]*q[3]+p[3]*q[2]-p[4]*q[1]+p[5]*q[0];
                checked++;
                bad+=det==0;
            }
        }
        cout<<checked<<" "<<bad<<"\n";
    }
    return cin.eof()?0:4;
}
