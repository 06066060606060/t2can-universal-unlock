// Browser regression for the Wi-Fi timing card (Wireless panel): slow start
// and hidden SSID. Runs dashboard_source.html, the embedded index_html.h bytes
// and the zh-CN source against a mocked /api/wifi/timing.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {launchBrowser,dashboardArtifacts}=require('./browser_test_runtime');
const root=path.resolve(__dirname,'..');

async function check(html,label,zh=false){
  const browser=await launchBrowser();
  try{
    const page=await browser.newPage({viewport:{width:360,height:800}}),requests=[];
    const wifi={ok:true,slowStartEnabled:false,startDelayS:30,hideEnabled:false,hideDelayS:300,hiddenNow:false,startDelayAppliedS:0,apUptimeS:12,setupMode:false};
    let failNext=false;
    page.on('pageerror',e=>{throw e});
    await page.route('http://wifi.test/**',async route=>{
      const request=route.request(),url=new URL(request.url());
      requests.push(`${request.method()} ${url.pathname}${url.search}`);
      if(url.pathname==='/')return route.fulfill({contentType:'text/html',body:html});
      let status=200,body={};
      if(url.pathname==='/api/profile/status')body={setupMode:false,profile:2,topology:2,turn:1};
      else if(url.pathname==='/api/features/status')body={lab:false,s3xy:false,doorCancel:false};
      else if(url.pathname==='/api/wifi/timing'){
        if(request.method()==='POST'){
          if(failNext){failNext=false;status=500;body={ok:false,error:'NVS write failed'}}
          else{for(const[k,v]of url.searchParams)wifi[k]=k.endsWith('Enabled')?v==='1':Number(v);body=wifi}
        }else body=wifi;
      }
      await route.fulfill({status,contentType:'application/json',body:JSON.stringify(body)});
    });
    await page.goto('http://wifi.test/',{waitUntil:'domcontentloaded'});
    await page.waitForFunction(()=>universalBootReady);
    await page.evaluate(()=>{showPage('settings');openPanel('panelWireless')});
    await page.waitForFunction(()=>document.getElementById('wifiStartDelay').value==='30',null,{timeout:5000});
    assert.equal(await page.locator('#wifiHideDelay').inputValue(),'300');
    assert.match(await page.locator('#wifiTimingCard').textContent(),zh?/Wi-Fi 延迟启动[\s\S]*隐藏 Wi-Fi 名称/:/Wi-Fi Slow Start[\s\S]*Hide Wi-Fi Name/,label);
    // Toggle slow start: saved at once.
    await page.locator('#wifiSlowToggle').locator('xpath=..').click();
    await page.waitForFunction(()=>document.getElementById('wifiSlowToggle').checked);
    assert.ok(requests.includes('POST /api/wifi/timing?slowStartEnabled=1'),requests.join('\n'));
    // Delays with the save button.
    await page.locator('#wifiStartDelay').fill('45');
    await page.locator('#wifiHideDelay').fill('120');
    await page.locator('#wifiHideToggle').evaluate(e=>{e.checked=true});
    await page.locator('#wifiTimingApply').click();
    await page.waitForFunction(()=>true);
    await page.waitForTimeout(100);
    assert.ok(requests.includes('POST /api/wifi/timing?slowStartEnabled=1&startDelayS=45&hideEnabled=1&hideDelayS=120'),requests.join('\n'));
    assert.equal(wifi.startDelayS,45);
    assert.equal(wifi.hideDelayS,120);
    // Out-of-range values are never posted.
    await page.locator('#wifiStartDelay').fill('700');
    let before=requests.length;
    await page.locator('#wifiTimingApply').click();
    await page.waitForTimeout(100);
    assert.equal(requests.slice(before).some(r=>r.startsWith('POST /api/wifi/timing')),false,'invalid delay must not be posted');
    // "Hidden now" is shown next to the hide description.
    wifi.hiddenNow=true;
    await page.evaluate(()=>window.fetchWifiTiming());
    await page.waitForFunction(()=>/ · /.test(document.getElementById('wifiHideDesc').textContent));
    // A failed save reverts the toggle.
    failNext=true;
    await page.locator('#wifiHideToggle').locator('xpath=..').click();
    await page.waitForTimeout(200);
    assert.equal(await page.locator('#wifiHideToggle').isChecked(),true,'failed save reverts the toggle');
    const wide=await page.evaluate(()=>[...document.querySelectorAll('#wifiTimingCard *')].filter(e=>{const r=e.getBoundingClientRect();return r.width>0&&r.right>window.innerWidth+1}).length);
    assert.equal(wide,0,`${label}: card fits 360 px`);
  }finally{await browser.close()}
}

(async()=>{
  for(const {label,html}of dashboardArtifacts(root))await check(html,label);
  await check(fs.readFileSync(path.join(root,'zh-CN','dashboard_source_zh-CN.html'),'utf8'),'zh-CN',true);
  console.log('PASS Wi-Fi timing card (source, embedded, zh-CN)');
})().catch(e=>{console.error(e);process.exit(1)});
