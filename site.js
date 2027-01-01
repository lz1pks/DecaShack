// DecaShack website - Copyright (C) 2026 LZ1PKS - GNU GPL version 3
{
const $=s=>document.querySelector(s);
// name, file, place in the waterfall in %, text
const M=[
["CW","cw",3.12,"Morse code from the keyboard. The decoder follows the other station's speed."],
["PSK31","psk31",8.41,"Relaxed keyboard chat in a very narrow signal."],
["WSPR","wspr",13.7,"A two-minute beacon that shows how far low power gets."],
["FT8","ft8",18.99,"Short contacts with weak signals, in 15-second turns."],
["JS8","js8",24.28,"Typed messages that get through like FT8. Works with JS8Call."],
["FT4","ft4",29.57,"Like FT8, but twice as fast: 7.5-second turns."],
["FT2","ft2",34.86,"Faster again, 3.75-second turns. A young mode."],
["RTTY","rtty",40.95,"The classic radioteletype, 45.45 baud and 170 Hz shift."],
["Olivia","olivia",50.48,"Slow text that stays readable through noise and fading."],
["Stork HF","stork",78.04,"Messages and files. Developed for DecaShack."],
["Stork FM","storkfm",0,"The same over FM radios on 2 m and 70 cm, much faster."]];
const P='<svg viewBox="0 0 12 12" aria-hidden="true"><path d="M2 0l10 6-10 6z"/></svg>',Q='<svg viewBox="0 0 12 12" aria-hidden="true"><path d="M1 1h10v10H1z"/></svg>';
$("#tags").innerHTML=M.filter(m=>m[2]).map(m=>`<button class="play" data-m="${m[1]}" style="left:${m[2]}%" aria-label="Hear ${m[0]}">${P}${m[0].replace(" HF","")}</button>`).join("");
$("#grid").innerHTML=M.map(m=>`<article><img src="img/m-${m[1]}.webp" width="600" height="340" loading="lazy" alt="${m[0]} on the waterfall"><button class="play" data-m="${m[1]}" aria-label="Hear ${m[0]}">${P}<span>Hear it</span></button><h3>${m[0]}</h3><p>${m[3]}</p></article>`).join("");
const au=new Audio(); au.volume=.5; let now="";
const mark=()=>document.querySelectorAll(".play").forEach(b=>{const on=b.dataset.m===now;b.classList.toggle("on",on);b.setAttribute("aria-pressed",on);b.querySelector("svg").outerHTML=on?Q:P;const s=b.querySelector("span");if(s)s.textContent=on?"Stop":"Hear it"});
document.addEventListener("click",e=>{const b=e.target.closest(".play");if(!b)return;if(now===b.dataset.m){au.pause();now=""}else{now=b.dataset.m;au.src=`audio/${now}.mp3`;au.play().catch(()=>{now="";mark()})}mark()});
au.addEventListener("ended",()=>{now="";mark()});
// name | transmit by CAT, kind of meter, frequency can be read
const R=["Aerial-51 ALT-512|101","Icom IC-78|001","Icom IC-271|001","Icom IC-275|001","Icom IC-471|001","Icom IC-475|001","Icom IC-575|001","Icom IC-703|161","Icom IC-705|161","Icom IC-706|001","Icom IC-706MKII|001","Icom IC-706MKIIG|001","Icom IC-707|001","Icom IC-718|001","Icom IC-725|001","Icom IC-726|001","Icom IC-728|001","Icom IC-729|001","Icom IC-735|001","Icom IC-736|001","Icom IC-737|001","Icom IC-738|001","Icom IC-746|161","Icom IC-746PRO / IC-7400|161","Icom IC-751/751A|001","Icom IC-756|001","Icom IC-756PRO|161","Icom IC-756PROII|161","Icom IC-756PROIII|161","Icom IC-761|001","Icom IC-765|001","Icom IC-775DSP|001","Icom IC-781|001","Icom IC-905|161","Icom IC-910H|101","Icom IC-970|001","Icom IC-7000|161","Icom IC-7100|161","Icom IC-7200|161","Icom IC-7300|161","Icom IC-7300MK2|161","Icom IC-7410|161","Icom IC-7600|161","Icom IC-7610|161","Icom IC-7700|161","Icom IC-7760|161","Icom IC-7800|161","Icom IC-7850/7851|161","Icom IC-9100|161","Icom IC-9700|161","Kenwood TS-50S|101","Kenwood TS-140S / TS-680S|101","Kenwood TS-440S|101","Kenwood TS-450S|111","Kenwood TS-480HX/SAT|121","Kenwood TS-570D/S|111","Kenwood TS-590S|121","Kenwood TS-590SG|121","Kenwood TS-690S|111","Kenwood TS-711|101","Kenwood TS-790|101","Kenwood TS-811|101","Kenwood TS-850S|111","Kenwood TS-870S|111","Kenwood TS-890S|131","Kenwood TS-940S|101","Kenwood TS-950S/SDX|111","Kenwood TS-990S|131","Kenwood TS-2000|111","Yaesu FT-100/100D|101","Yaesu FT-450/450D|151","Yaesu FT-600|101","Yaesu FT-710|151","Yaesu FT-736R|100","Yaesu FT-747GX|101","Yaesu FT-757GX|000","Yaesu FT-757GXII|001","Yaesu FT-817/817ND|141","Yaesu FT-818/818ND|141","Yaesu FT-840|101","Yaesu FT-847|101","Yaesu FT-857/857D|141","Yaesu FT-890|101","Yaesu FT-891|151","Yaesu FT-897/897D|141","Yaesu FT-900|101","Yaesu FT-920|101","Yaesu FT-950|151","Yaesu FT-990|101","Yaesu FT-991/991A|151","Yaesu FT-1000/1000D|101","Yaesu FT-1000MP|101","Yaesu FT-1000MP MARK-V|101","Yaesu FT-1000MP MARK-V Field|101","Yaesu FT-2000/2000D|151","Yaesu FTDX10|151","Yaesu FTDX101D/MP|151","Yaesu FTDX1200|151","Yaesu FTDX3000|151","Yaesu FTDX5000|151","Yaesu FTDX9000|151","Yaesu FTX-1|151"];
const KB=[[30,5267],[20,3415],[10,1387],[5,768],[0,293]]; // docs/COMPARISON.md, "Poor"
const what=c=>[c[2]==="1"?"Frequency":"Frequency (set only)",c[0]==="1"?"transmit by cable command":"transmit by RTS, DTR or VOX",c[1]==="0"?"":c[1]==="4"?"high-SWR warning":"SWR stop"].filter(Boolean).join(", ");
const flat=s=>s.toLowerCase().replace(/[^a-z0-9]/g,"");
const list=()=>{const w=$("#q").value.toLowerCase().split(/\s+/).map(flat).filter(Boolean),h=R.map(r=>r.split("|")).filter(r=>w.every(x=>flat(r[0]).includes(x)));
$("#rigs").innerHTML=h.map(r=>`<li><b>${r[0]}</b><span>${what(r[1])}${/TS-570|706MKIIG$/.test(r[0])?"<em>Tested with the real radio</em>":""}</span></li>`).join("")||"<li><b>Not on the list</b><span>Use VOX and set the frequency by hand</span></li>";$("#rigs").scrollTop=0;
$("#n").textContent=w.length?(h.length===1?"1 radio found":h.length+" radios found"):"All "+R.length+" radios"};
$("#q").addEventListener("input",list);list();
$("#bars").innerHTML=KB.map(([d,v])=>`<div class="bar"><span>${d} dB</span><div><i style="width:${(v/KB[0][1]*80).toFixed(1)}%"></i><b>${v.toLocaleString("en")}</b></div></div>`).join("");
}
