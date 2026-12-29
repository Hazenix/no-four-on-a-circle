// Optional offline regression test. Requires Playwright and Chromium.
const {chromium} = require("playwright");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const {pathToFileURL} = require("node:url");
(async()=>{
  const browser=await chromium.launch({headless:true,executablePath:process.env.BROWSER});
  try{
    for(const [width,height,locale] of [[1320,996,"en-US"],[390,844,"zh-CN"]]){
      const page=await browser.newPage({viewport:{width,height},locale,offline:true});
      const errors=[];
      page.on("pageerror",error=>errors.push(String(error)));
      page.on("request",req=>{if(req.url().startsWith("http"))errors.push(req.url())});
      await page.goto(pathToFileURL(path.resolve("docs/index.html")).href);
      await page.waitForSelector(".dot",{timeout:10000});
      assert.equal(await page.locator(".dot").count(),90);
      assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth),width);
      if(process.argv[2]) await page.screenshot({path:path.join(process.argv[2],width+".png"),fullPage:true});
      for(const [n,k,bad,removed] of [[32,62,4,2],[33,64,8,4],[48,90,6,6]]){
        await page.click('[data-n="'+n+'"]');
        for(const phase of [0,1,2]){
          await page.click('[data-step="'+phase+'"]');
          const size=phase===1?k-removed:k;
          assert.equal(await page.locator(".dot").count(),size);
          await page.click("#verify");
          const result=await page.locator("#checked").innerText();
          assert.ok(result.includes((size*(size-1)*(size-2)*(size-3)/24).toLocaleString("en-US")));
          assert.ok(result.includes("· "+(phase===0?bad:0)+" "));
          if(phase===0) for(let j=0;j<bad;j++){
            assert.equal(await page.locator(".dot.focus").count(),4);
            await page.click("#violation");
          }
          for(const sel of ["#line","#example"]){
            await page.click(sel);
            assert.ok(await page.locator(".dot.focus").count()>=3);
            assert.equal(await page.locator("#plot > "+(sel==="#line"?"path":"circle")+"[clip-path]").count(),1);
          }
          await page.click("#pairs");
          assert.equal(await page.locator(".sym").count(),size/2);
          await page.click("#clear");
          assert.equal(await page.locator(".dot.focus").count(),0);
          if(phase===2){
            const wait=page.waitForEvent("download");
            await page.click("#download");
            const download=await wait;
            assert.deepEqual(JSON.parse(fs.readFileSync(await download.path())),JSON.parse(fs.readFileSync("data/solutions/n"+n+"-k"+k+".json")));
          }
          console.log(width,n,phase,result);
        }
      }
      await page.click("#lang");
      await page.click("#zoom");
      assert.equal(await page.locator(".scroll.enlarged").count(),1);
      await page.click("#zoom");
      await page.focus(".dot[tabindex='0']");
      await page.keyboard.press("ArrowRight");await page.keyboard.press("Enter");
      assert.equal(await page.locator(".dot.focus").count(),1);
      assert.deepEqual(errors,[]);
      await page.close();
    }
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
