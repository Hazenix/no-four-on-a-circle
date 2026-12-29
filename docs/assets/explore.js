"use strict";
const byId = id => document.getElementById(id);
const words = {
  title:["No four on a circle or a line","无四点共圆或共线"],
  intro:["Explore three lower bounds. Pick any three points or replay the last exchange.","三组构造分别给出点数下界。任选三点查看经过它们的圆或直线，也可以回看最后一次修复。"],
  download:["Download JSON","下载坐标"], axes:["(0, 0) at top left   ·   x →   y ↓","(0, 0) 在左上角   ·   x →   y ↓"],
  zoom:["Zoom","放大"], verify:["Check every quadruple","穷举检查全部四元组"],
  inspect:["Three-point test","三点检验"],choose:["Select points on the grid or try an example. A fourth selection starts over.","点击格点，或试用示例。选第四个点会重新开始。"],
  example:["Circle","共圆示例"],line:["Line","共线示例"],pairs:["Half-turn","中心对称"],clear:["Clear","清除"],
  exchange:["The last exchange","最后一次替换"],before:["Before","修复前"],remove:["Remove","删除后"],final:["Rebuild","回填后"],
  list:["All coordinates","全部坐标"],keyboard:["Choose a point here or use the arrow keys on the grid. Press Enter to select.","在列表中选点，或在图上用方向键浏览，按回车选择。"],
  proof:["How the check works","验证原理"],
  proofBody:["For four points, form the rows (x, y, x² + y², 1). A zero determinant gives a common equation ax + by + c(x² + y²) + d = 0. For c = 0 this is a line. Otherwise completing the square gives a circle. The checker uses exact integer operations on these grids. Only the drawing is rounded.","每个点写成一行 (x, y, x² + y², 1)。四行构成的行列式为零时，四点同满足 ax + by + c(x² + y²) + d = 0。若 c = 0 就是直线，否则配方得到圆。判定使用精确整数运算，只有绘图近似。"],
  scope:["The repair distances concern the displayed starting sets only. No claim of optimality is made for any grid.","最少替换数只针对这里展示的前态。三个棋盘的最大合法点数均未由此确定。"],
  plate:["View all three grids ↗","查看三份点阵图 ↗"],offline:["Local computation · No data sent","本机计算 · 不上传数据"]
};
let zh = navigator.language.startsWith("zh"), n = 48, stage = 2, selected = [], symmetry = false;
let pts, gone, added, violation = 0, focusIndex = 0;
const tr = (en,cn) => zh ? cn : en;
const coord = p => "(" + p.join(", ") + ")";
const eq = (p,q) => p[0]===q[0] && p[1]===q[1];
const contains = (list,p) => list.some(q=>eq(p,q));
const fmt = number => number.toLocaleString("en-US");
const opposite = ([x,y]) => [n-1-x,n-1-y];

// Cofactors of the first three lifted rows. The same integer equation tests every site.
function through([x,y],[u,v],[s,t]) {
  const z=x*x+y*y, l=u*u+v*v, h=s*s+t*t;
  const a=y*(l-h)+v*(h-z)+t*(z-l);
  const b=z*(u-s)+l*(s-x)+h*(x-u);
  const c=x*(v-t)+u*(t-y)+s*(y-v);
  return {a,b,c,d:-(a*x+b*y+c*z)};
}
function onCurve({a,b,c,d},[x,y]) { return a*x+b*y+c*(x*x+y*y)+d===0; }

// Separate exhaustive test by complementary minors. For n<=48 each 2x2 minor
// is bounded by 2*47*4418, so all intermediate integers are below 2^53.
function enumerate(points,side,k) {
  if (side<1 || side>48 || !Number.isInteger(side) || points.length!==k ||
      points.some(p=>p.length!==2 || p.some(x=>!Number.isInteger(x)||x<0||x>=side)) ||
      new Set(points.map(String)).size!==k) throw Error("Invalid input");
  const minors = points.map(([x,y])=>points.map(([u,v])=>{
    const z=x*x+y*y, t=u*u+v*v;
    return [x*v-y*u,x*t-z*u,x-u,y*t-z*v,y-v,z-t];
  }));
  let checked=0, bad=0;
  for(let i=0;i<k;i++) for(let j=i+1;j<k;j++){
    const m=minors[i][j];
    for(let r=j+1;r<k;r++) for(let s=r+1;s<k;s++){
      const q=minors[r][s];
      checked++;
      if(m[0]*q[5]-m[1]*q[4]+m[2]*q[3]+m[3]*q[2]-m[4]*q[1]+m[5]*q[0]===0) bad++;
    }
  }
  return {checked,bad};
}
function render() {
  const {before,after,bad} = boards[n];
  gone = before.filter(p=>!contains(after,p));
  added = after.filter(p=>!contains(before,p));
  pts = [before,before.filter(p=>!contains(gone,p)),after][stage];
  document.documentElement.lang=zh?"zh-CN":"en";
  byId("lang").textContent=tr("中文","English");
  document.querySelectorAll("[data-i]").forEach(node=>node.textContent=words[node.dataset.i][Number(zh)]);
  document.querySelectorAll("[data-n]").forEach(node=>node.setAttribute("aria-pressed", +node.dataset.n===n));
  document.querySelectorAll("[data-step]").forEach(node=>node.setAttribute("aria-pressed", +node.dataset.step===stage));
  byId("total").textContent=tr(pts.length+" points",pts.length+" 个点");
  byId("total").className=stage===0?"bad":"";
  byId("result").textContent=stage===0 ? tr("Invalid predecessor · "+bad.length+" violations","非法前态 · "+bad.length+" 个违规四元组") :
      stage===1 ? tr("Admissible core · vacancies remain","合法的剩余点集 · 仍有空位") :
      tr("Lower bound  f("+n+") ≥ "+pts.length+"  ·  "+pts.length/2+" opposite pairs","下界  f("+n+") ≥ "+pts.length+"  ·  "+pts.length/2+" 对中心对称点");
  byId("reason").textContent=[
    tr("The highlighted circle contains four selected points. Inspect each violation in turn.","高亮的圆经过四个已选点。可逐个切换违规四元组。"),
    tr("Remove "+gone.length+" sites. The empty rings mark the vacancies.","删除 "+gone.length+" 个点，空心圈标记原位置。"),
    tr("Squares mark the "+added.length+" new sites. This is the unique nearest repair of the same size for this predecessor.","方块标记回填的 "+added.length+" 个点。对这个前态，保持点数且替换最少的合法修复只有这一种。")
  ][stage];
  if(n===48 && stage!==0) byId("reason").textContent+=tr(" Four deletions break all old violations, but six replacements are necessary to reach 90."," 删四点就能消除旧冲突，恢复至 90 点却至少要换六点。");
  byId("caption").textContent=n+" × "+n+"    /    "+tr(["Predecessor","Retained sites","Certificate"][stage],["修复前","保留点","合法构造"][stage]);
  byId("cursor").textContent="";
  byId("plot").setAttribute("aria-label",byId("caption").textContent);
  byId("violation").hidden=stage!==0;
  byId("violation").textContent=tr("Next violation","切换违规组")+"  ·  "+(violation+1)+" / "+bad.length;
  byId("checked").textContent="";
  byId("coords").replaceChildren(...pts.map((p,i)=>{
    const btn=document.createElement("button");
    btn.textContent=coord(p);
    btn.onclick=()=>{choose(i);byId("plot").scrollIntoView({block:"center"})};
    return btn;
  }));
  draw();
}
function draw(){
  const step=1000/(n-1), pos=v=>v*step, radius=Math.min(11.5,step*.36);
  let svg='<defs><clipPath id="frame"><rect width="1000" height="1000"/></clipPath></defs>';
  for(let i=0;i<n;i++){
    const major=i===0||i===n-1||i%8===0, v=pos(i);
    svg+='<path class="'+(major?"major":"grid")+'" d="M'+v+' 0v1000M0 '+v+'h1000"/>';
    if(major && (n-1-i>2||i===n-1)) svg+='<text class="tick" x="'+v+'" y="-17" text-anchor="middle">'+i+'</text><text class="tick" x="-12" y="'+(v+7)+'" text-anchor="end">'+i+'</text>';
  }
  const selectedPoints=selected.map(i=>pts[i]);
  const curve=selected.length===3 ? through(...selectedPoints) : null;
  const hits=curve ? pts.filter(p=>onCurve(curve,p)) : selectedPoints;
  let info=tr("Choose three points.","请选择三个点。");
  if(symmetry){
    for(const [x,y] of pts) if(y*n+x<(n*n-1)/2) {
      const hot=contains(hits,[x,y])||contains(hits,opposite([x,y]));
      svg+='<path class="sym '+(hot?"hot":"")+'" d="M'+pos(x)+' '+pos(y)+'L'+pos(n-1-x)+' '+pos(n-1-y)+'"/>';
    }
    svg+='<path class="curve" d="M485 500h30M500 485v30"/>';
    info=tr("Every segment passes through ","每条连线均经过 ")+coord([(n-1)/2,(n-1)/2])+".";
    if(selected.length===1) info+=tr(" Opposite "," 对称点 ")+coord(opposite(pts[selected[0]]));
  }
  if(curve){
    const {a,b,c,d}=curve;
    if(c){
      const cx=-a/(2*c),cy=-b/(2*c);
      svg+='<circle clip-path="url(#frame)" class="curve" cx="'+pos(cx)+'" cy="'+pos(cy)+'" r="'+pos(Math.hypot(cx-hits[0][0],cy-hits[0][1]))+'"/>';
    } else {
      const [x,y]=hits[0], [u,v]=hits[1];
      svg+='<path clip-path="url(#frame)" class="curve" d="M'+pos(x-48*(u-x))+' '+pos(y-48*(v-y))+'L'+pos(x+48*(u-x))+' '+pos(y+48*(v-y))+'"/>';
    }
    info=tr((c?"Circle":"Line")+" through "+hits.length+" points. Checked all "+(pts.length-3)+" others"+(hits.length===3?" and found no fourth.":"."),
      (c?"这个圆":"这条直线")+"经过 "+hits.length+" 个点。已检查其余 "+(pts.length-3)+" 个点"+(hits.length===3?"，没有第四点。":"。"));
    const terms=[[c,"(x²+y²)"],[a,"x"],[b,"y"],[d,""]].filter(([v])=>v);
    info+='<span class="values">'+terms.map(([v,l],i)=>(v<0?" − ":i?" + ":"")+Math.abs(v)+l).join("")+" = 0</span>";
  } else if(selected.length && !symmetry) info=tr("Choose "+(3-selected.length)+" more.","再选 "+(3-selected.length)+" 个点。");
  if(stage===1) for(const [x,y] of gone) svg+='<circle class="curve" cx="'+pos(x)+'" cy="'+pos(y)+'" r="'+radius+'"/>';
  pts.forEach((p,i)=>{
    const special=contains(stage===2?added:gone,p), marked=contains(hits,p);
    svg+='<g class="dot '+(marked?"focus ":special?"new ":"")+'" data-id="'+i+'" role="button" tabindex="'+(i===focusIndex?0:-1)+'" aria-label="'+coord(p)+'" aria-pressed="'+selected.includes(i)+'" transform="translate('+pos(p[0])+' '+pos(p[1])+')">';
    svg+='<title>'+coord(p)+'</title><circle class="target" r="'+step*.49+'"/>';
    if(marked) svg+='<circle class="curve" r="'+(radius+4)+'"/>';
    svg+=special?'<rect class="site" x="'+(-radius)+'" y="'+(-radius)+'" width="'+radius*2+'" height="'+radius*2+'"/>':'<circle class="site" r="'+radius+'"/>';
    svg+='</g>';
    byId("coords").children[i].setAttribute("aria-pressed",selected.includes(i));
  });
  byId("plot").innerHTML=svg;
  byId("selection").innerHTML='<span class="values">'+hits.map(coord).join("   ")+'</span>'+info;
  byId("pairs").setAttribute("aria-pressed",symmetry);
}
function choose(i){
  focusIndex=i;
  selected=selected.includes(i)?selected.filter(j=>j!==i):selected.length===3?[i]:[...selected,i];
  draw();
  byId("cursor").textContent=coord(pts[i]);
}
function showConflict(){
  selected=boards[n].bad[violation].slice(0,3).map(p=>boards[n].before.findIndex(q=>eq(p,q)));
  render();
}
function reset(nextN,nextStage){
  n=nextN;stage=nextStage;focusIndex=violation=0;symmetry=false;selected=[];
  byId("plot").parentElement.scrollTo(0,0);
  if(stage===0) showConflict(); else render();
}
byId("plot").onclick=e=>{
  const node=e.target.closest(".dot");
  if(node) choose(+node.dataset.id);
};
byId("plot").onpointerover=e=>{
  const node=e.target.closest(".dot");
  if(node) byId("cursor").textContent=coord(pts[node.dataset.id]);
};
byId("plot").onkeydown=e=>{
  if(!e.target.matches(".dot"))return;
  const i=+e.target.dataset.id;
  if(["Enter"," "].includes(e.key)) choose(i);
  else if(e.key.startsWith("Arrow")){
    focusIndex=(i+(["ArrowRight","ArrowDown"].includes(e.key)?1:-1)+pts.length)%pts.length;
    e.target.tabIndex=-1;
  } else return;
  e.preventDefault();
  const node=byId("plot").querySelector('[data-id="'+focusIndex+'"]');
  node.tabIndex=0;node.focus();byId("cursor").textContent=coord(pts[focusIndex]);
};
document.querySelectorAll("[data-n]").forEach(b=>b.onclick=()=>reset(+b.dataset.n,2));
document.querySelectorAll("[data-step]").forEach(b=>b.onclick=()=>reset(n,+b.dataset.step));
byId("lang").onclick=()=>{zh=!zh;render()};
byId("zoom").onclick=()=>byId("zoom").setAttribute("aria-pressed",byId("plot").parentElement.classList.toggle("enlarged"));
byId("pairs").onclick=()=>{symmetry=!symmetry;if(symmetry)selected=[];draw()};
byId("clear").onclick=()=>{selected=[];symmetry=false;draw()};
byId("violation").onclick=()=>{violation=(violation+1)%boards[n].bad.length;showConflict()};
function example(circle){
  for(let i=0;i<pts.length;i++) for(let j=i+1;j<pts.length;j++) for(let k=j+1;k<pts.length;k++){
    const {a,b,c}=through(pts[i],pts[j],pts[k]);
    if (circle) {
      if (!c) continue;
      const x=-a/(2*c), y=-b/(2*c), r=Math.hypot(pts[i][0]-x,pts[i][1]-y);
      if(r<n*.29 || r+1>Math.min(x,y,n-1-x,n-1-y)) continue;
    } else if(c) continue;
    selected=[i,j,k];symmetry=false;draw();return;
  }
  throw Error("Missing example");
}
byId("example").onclick=()=>example(true);
byId("line").onclick=()=>example(false);
byId("verify").onclick=()=>{
  const result=byId("checked");
  const num={32:62,33:64,48:90}[n]-(stage===1?{32:2,33:4,48:6}[n]:0);
  try{
    const {checked,bad}=enumerate(pts,n,num);
    result.className=bad?"bad":"";
    result.textContent=tr(fmt(checked)+" quadruples · "+bad+" violations",fmt(checked)+" 个四元组 · "+bad+" 个违规");
  }catch(err){result.textContent=tr("Invalid point list","坐标文件不合法")}
};
byId("download").onclick=()=>{
  const a=document.createElement("a");
  a.href=URL.createObjectURL(new Blob([JSON.stringify(pts)+"\n"],{type:"application/json"}));
  a.download="n"+n+"-k"+pts.length+(stage===0?"-invalid":stage===1?"-core":"")+".json";
  a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
};
reset(n,2);
example(true);
