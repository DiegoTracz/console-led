// O que o celular vê. PAGINA é o controle; TELA mostra a matriz no navegador, para quem quer assistir ou está sem os LEDs.
#pragma once

static const char PAGINA[] = R"HTML(<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="theme-color" content="#10121c">
<title>Console LED</title>
<style>
:root{--fundo:#10121c;--chao:#1b1f2e;--linha:#343a50;--texto:#f1f3f8;--fraco:#a9b0c4;--c0:#4d94ff;--c1:#ff7a5c;--c2:#4be06a;--c3:#ffc933;--minha:var(--texto)}
*{box-sizing:border-box;margin:0;-webkit-tap-highlight-color:transparent}
html,body{height:100%}
body{background:var(--fundo);color:var(--texto);font:17px/1.4 system-ui,sans-serif;-webkit-user-select:none;user-select:none;overscroll-behavior:none}
main{max-width:460px;min-height:100%;margin:auto;padding:max(16px,env(safe-area-inset-top)) 16px max(16px,env(safe-area-inset-bottom));display:flex;flex-direction:column;gap:18px}
h1{font-size:22px}h2{font-size:17px}p{color:var(--fraco)}
button,select{font:inherit;color:inherit;background:var(--chao);border:2px solid var(--linha);border-radius:8px;min-height:48px;padding:8px 14px}
button:focus-visible,select:focus-visible,input:focus-visible{outline:3px solid var(--texto);outline-offset:2px}
button:disabled{opacity:.45}
.forte{background:var(--minha);border-color:var(--minha);color:#10121c;font-weight:700;font-size:20px;min-height:60px}
.linha{display:flex;gap:10px}.linha>*{flex:1}
[aria-pressed=true]{border-color:var(--minha);box-shadow:inset 0 0 0 2px var(--minha)}
.mesa{display:grid;grid-template:"n n n" 64px "o m l" 1fr "s s s" 64px/64px 1fr 64px;gap:8px;aspect-ratio:1}
.mesa button{font-weight:700;border-color:var(--cor);padding:4px;min-width:0}
.mesa button.cheio{background:var(--cor);color:#10121c;opacity:1}
.mesa button.eu{outline:3px solid var(--texto);outline-offset:2px}
.mesa div{grid-area:m;border:2px solid var(--linha);border-radius:8px;display:grid;place-content:center;text-align:center;padding:12px;color:var(--fraco)}
#l0{grid-area:s;--cor:var(--c0)}#l1{grid-area:l;--cor:var(--c1);writing-mode:vertical-rl}#l2{grid-area:n;--cor:var(--c2)}#l3{grid-area:o;--cor:var(--c3);writing-mode:vertical-rl;transform:rotate(180deg)}
.placar{display:flex;gap:8px;justify-content:center;flex-wrap:wrap}
.placar span{padding:4px 12px;border-radius:8px;border:2px solid var(--cor);font-weight:700;font-variant-numeric:tabular-nums}
.placar .fora{opacity:.4;text-decoration:line-through}
#jogar{flex:1;justify-content:space-between}
#botoes{position:relative;width:100%;max-width:min(100%,56vh);aspect-ratio:1;margin:auto;touch-action:none;background:var(--chao);border:3px solid var(--minha);border-radius:16px}
#botoes i{position:absolute;width:0;height:0;border:26px solid transparent;opacity:.75}
#botoes i:nth-child(1){top:4%;left:50%;margin-left:-26px;border-bottom:36px solid var(--minha)}
#botoes i:nth-child(2){right:4%;top:50%;margin-top:-26px;border-left:36px solid var(--minha)}
#botoes i:nth-child(3){bottom:4%;left:50%;margin-left:-26px;border-top:36px solid var(--minha)}
#botoes i:nth-child(4){left:4%;top:50%;margin-top:-26px;border-right:36px solid var(--minha)}
#botoes i.ja{opacity:1;filter:brightness(1.4)}
section{display:flex;flex-direction:column;gap:14px}[hidden]{display:none!important}
label{display:flex;justify-content:space-between;align-items:center;gap:12px}input[type=range]{flex:1;max-width:60%;height:40px;accent-color:var(--texto)}
fieldset{border:2px solid var(--linha);border-radius:8px;padding:10px;display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}legend{padding:0 6px}
select{width:100%;padding:8px 4px}
</style>
</head>
<body>
<main>
<h1 id="titulo">Console LED</h1>
<p id="aviso" role="status">Procurando o console…</p>

<section id="lugares" hidden>
  <div class="mesa">
    <button id="l2">Norte</button><button id="l3">Oeste</button><div id="meio"></div><button id="l1">Leste</button><button id="l0">Sul</button>
  </div>
</section>

<section id="sala" hidden>
  <div class="placar" data-placar></div>
  <h2>Jogo</h2>
  <div class="linha"><button id="j0">Cobra</button><button id="j1">Raquetes</button></div>
  <p id="regra"></p>
  <div class="linha"><button id="mais">Adicionar robô</button><button id="menos">Tirar robô</button></div>
  <button id="comecar" class="forte">Começar</button>
  <div class="linha"><button id="sair">Sair do lugar</button><button id="abrir">Ajustes</button></div>
</section>

<section id="jogar" hidden>
  <div class="placar" data-placar></div>
  <div id="botoes" role="application" aria-label="Direcional. No teclado, use as setas."><i></i><i></i><i></i><i></i></div>
  <button id="parar">Parar a partida</button>
</section>

<section id="ajustes" hidden>
  <label>Brilho <input id="brilho" type="range" min="5" max="100" step="5"></label>
  <label>Fonte <select id="fonte" style="width:auto"><option value="2">5 V, 2 A</option><option value="3">5 V, 3 A</option><option value="4">5 V, 4 A</option><option value="5">5 V, 5 A</option></select></label>
  <p>O brilho cai sozinho quando a tela pede mais do que a fonte dá.</p>
  <label>Som <button id="som"></button></label>
  <h2>Montagem da tela</h2>
  <p>Com a imagem de teste, quem senta no sul deve ler 1 e 2 em cima, 3 e 4 embaixo, em pé. Se não ler, acerte cada matriz, na ordem em que os dados passam.</p>
  <button id="teste"></button>
  <div id="paineis" style="display:grid;gap:12px"></div>
  <button id="fechar" class="forte">Pronto</button>
</section>
</main>
<script>
const $=id=>document.getElementById(id),NOMES=['Sul','Leste','Norte','Oeste'];
const CORES=['azul','laranja','verde','amarelo'];
let eu=0;try{eu=localStorage.quem}catch(e){}
if(!/^[1-9a-f][0-9a-f]{7}$/.test(eu)){eu=((crypto.getRandomValues(new Uint32Array(1))[0]|0x10000000)>>>0).toString(16);try{localStorage.quem=eu}catch(e){}}
let ws,estado=null,ajustando=false,mexendo=0;
const mandar=t=>{if(ws&&ws.readyState===1)ws.send(t)};
function ligar(){
  ws=new WebSocket((location.protocol==='https:'?'wss://':'ws://')+location.host+'/ws');
  const esta=ws,desiste=setTimeout(()=>esta.close(),5000);
  ws.onopen=()=>{clearTimeout(desiste);mandar('o'+eu)};
  ws.onmessage=e=>{estado=JSON.parse(e.data);mostrar()};
  ws.onclose=()=>{clearTimeout(desiste);if(ws!==esta)return;estado=null;mostrar();setTimeout(ligar,800)};
}
setInterval(()=>mandar('.'),2000);
// na partida, ou no placar dela, vale quem jogou; fora disso, quem está na mesa
const robo=(s,l)=>s.lados[l][1]?s.lados[l][1]===2:s.lados[l][0]===2;
function placar(s){
  for(const p of document.querySelectorAll('[data-placar]')){
    p.replaceChildren(...s.lados.flatMap(([gente,joga,vivo,pontos],l)=>{
      if(!gente&&!joga)return[];
      const e=document.createElement('span');e.style.setProperty('--cor','var(--c'+l+')');
      e.textContent=(l===s.eu?'Você':robo(s,l)?'Robô':NOMES[l])+(joga&&s.fase>1?' '+pontos:'');
      if(s.fase===2&&joga&&!vivo)e.className='fora';
      return[e]}));
  }
}
function mostrar(){
  const s=estado,sentado=s&&s.eu>=0,partida=s&&(s.fase===1||s.fase===2);
  const tela=!s?'':ajustando&&!partida?'ajustes':!sentado?'lugares':partida?'jogar':'sala';
  for(const t of['lugares','sala','jogar','ajustes'])$(t).hidden=t!==tela;
  document.documentElement.style.setProperty('--minha',sentado?'var(--c'+s.eu+')':'var(--texto)');
  $('aviso').hidden=tela==='jogar';$('titulo').hidden=tela==='jogar';
  $('titulo').textContent=tela==='ajustes'?'Ajustes':'Console LED';
  if(!s){$('aviso').textContent='Procurando o console… Confira se o celular está no Wi-Fi dele.';soltou();return}
  placar(s);
  if(tela!=='jogar')soltou();
  const v=s.venceu;
  $('aviso').textContent=tela==='ajustes'?'':tela==='lugares'?(partida?'Partida em andamento. Espere a próxima.':'Em que lado da mesa você está?')
    :s.fase===3||v>=0?(v===s.eu?'Você venceu!':v>=0?(s.lados[v][1]===2?'O robô venceu.':'Venceu o '+CORES[v]+'.'):s.jogo===0&&s.lados.filter(l=>l[1]).length===1?'Fim. Você comeu '+s.lados[s.eu][3]+'.':'Empate.')
    :'Você é o '+CORES[s.eu]+'. "Cima" no controle aponta para o centro da mesa.';
  $('aviso').hidden=$('aviso').hidden||!$('aviso').textContent;
  for(let l=0;l<4;l++){const b=$('l'+l);b.classList.toggle('cheio',!!s.lados[l][0]);b.disabled=partida||s.lados[l][0]===1;b.textContent=s.lados[l][0]===2?'Robô':NOMES[l];b.setAttribute('aria-label',NOMES[l]+(s.lados[l][0]===2?', com um robô. Sentar no lugar dele':''))}
  $('meio').textContent=partida?'Jogando':'Toque no seu lado';
  for(const j of[0,1])$('j'+j).setAttribute('aria-pressed',s.jogo===j);
  const gente=s.lados.filter(l=>l[0]).length;                  // com os robôs
  $('mais').disabled=!vagoParaRobo(s).length;$('menos').disabled=!robosNaMesa(s).length;
  $('regra').textContent=s.jogo===0?(gente>1?'Coma, cresça e não bata em nada. Vence quem sobrar.':'Coma, cresça e não bata em nada. Sozinho, vale quanto você come.')
    :'Defenda o seu lado. Cada um tem 3 vidas.'+(gente<2?' Sozinho, você joga contra um robô.':'');
  const a=s.ajustes;
  if(Date.now()-mexendo>600)$('brilho').value=a.brilho;
  $('fonte').value=a.fonte;$('som').textContent=a.som?'Ligado':'Desligado';$('som').setAttribute('aria-pressed',!!a.som);
  $('teste').textContent=a.teste?'Apagar a imagem de teste':'Mostrar a imagem de teste';
  a.paineis.forEach((p,i)=>p.forEach((x,k)=>{$('p'+i+k).value=x}));
}
for(let l=0;l<4;l++)$('l'+l).onclick=()=>mandar('l'+l);
for(const j of[0,1])$('j'+j).onclick=()=>mandar('j'+j);
// o robô senta primeiro em frente de quem o chamou, e o último a entrar é o primeiro a sair
const ordem=s=>[2,1,3].map(d=>(s.eu+d)%4);
const vagoParaRobo=s=>ordem(s).filter(l=>!s.lados[l][0]),robosNaMesa=s=>ordem(s).filter(l=>s.lados[l][0]===2);
$('mais').onclick=()=>{const l=vagoParaRobo(estado)[0];if(l!==undefined)mandar('r'+l)};
$('menos').onclick=()=>{const l=robosNaMesa(estado).at(-1);if(l!==undefined)mandar('r'+l)};
$('comecar').onclick=()=>mandar('i');$('sair').onclick=()=>mandar('x');$('parar').onclick=()=>mandar('p');
$('abrir').onclick=()=>{ajustando=true;mostrar()};
$('fechar').onclick=()=>{ajustando=false;mandar('t0');mostrar()};
$('brilho').oninput=e=>{mexendo=Date.now();mandar('b'+e.target.value)};
$('fonte').onchange=e=>mandar('f'+e.target.value);
$('som').onclick=()=>mandar('n'+(estado.ajustes.som?0:1));
$('teste').onclick=()=>mandar('t'+(estado.ajustes.teste?0:1));
const OPCOES=[['Alto, esquerda','Alto, direita','Baixo, esquerda','Baixo, direita'],['Sem giro','Giro de 90°','Giro de 180°','Giro de 270°'],['Normal','Espelhada']];
for(let i=0;i<4;i++){
  const f=document.createElement('fieldset'),n=document.createElement('legend');n.textContent=(i+1)+'ª matriz';f.append(n);
  OPCOES.forEach((lista,k)=>{const s=document.createElement('select');s.id='p'+i+k;s.setAttribute('aria-label',['Canto','Giro','Espelho'][k]+' da '+(i+1)+'ª matriz');
    lista.forEach((t,v)=>s.add(new Option(t,v)));s.onchange=()=>mandar('m'+i+$('p'+i+0).value+$('p'+i+1).value+$('p'+i+2).value);f.append(s)});
  $('paineis').append(f);
}
let dedo=null,dir=-1;
const pad=$('botoes');
function apertou(d){if(d===dir)return;dir=d;[...pad.children].forEach((e,i)=>e.classList.toggle('ja',i===d));mandar('d'+d);if(navigator.vibrate)navigator.vibrate(12)}
function soltou(){dedo=null;if(dir<0)return;dir=-1;[...pad.children].forEach(e=>e.classList.remove('ja'));mandar('s')}
function onde(e){const r=pad.getBoundingClientRect(),x=e.clientX-r.left-r.width/2,y=e.clientY-r.top-r.height/2;
  if(Math.hypot(x,y)<r.width*.07)return;apertou(Math.abs(x)>Math.abs(y)?(x>0?1:3):(y>0?2:0))}
pad.onpointerdown=e=>{e.preventDefault();if(dedo!==null)soltou();dedo=e.pointerId;pad.setPointerCapture(e.pointerId);onde(e)};
pad.onpointermove=e=>{if(e.pointerId===dedo)onde(e)};
pad.onpointerup=pad.onpointercancel=e=>{if(e.pointerId===dedo)soltou()};
const TECLAS={ArrowUp:0,ArrowRight:1,ArrowDown:2,ArrowLeft:3};
onkeydown=e=>{if(!$('jogar').hidden&&e.key in TECLAS){e.preventDefault();if(!e.repeat)apertou(TECLAS[e.key])}};
onkeyup=e=>{if(TECLAS[e.key]===dir)soltou()};
onblur=soltou;document.oncontextmenu=e=>e.preventDefault();
ligar();
</script>
</body>
</html>
)HTML";

static const char TELA[] = R"HTML(<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tela do Console LED</title>
<style>body{margin:0;height:100vh;display:grid;place-content:center;gap:12px;background:#10121c;color:#a9b0c4;font:16px system-ui,sans-serif;text-align:center}canvas{width:min(88vw,82vh);aspect-ratio:1;background:#05060a;border:10px solid #232a40;border-radius:14px}</style>
</head>
<body>
<canvas id="c" width="640" height="640" role="img" aria-label="A matriz de 16 por 16 LEDs, ao vivo"></canvas>
<div id="a" role="status">Procurando o console…</div>
<script>
const g=c.getContext('2d');
function ligar(){
  const ws=new WebSocket('ws://'+location.host+'/ws');ws.binaryType='arraybuffer';
  ws.onopen=()=>{ws.send('q');a.textContent='A tela do console, ao vivo, vista do sul.'};
  ws.onmessage=e=>{if(typeof e.data==='string')return;const p=new Uint8Array(e.data);
    for(let i=0;i<256;i++){g.fillStyle='rgb('+p[i*3]+','+p[i*3+1]+','+p[i*3+2]+')';g.fillRect(i%16*40+2,(15-(i>>4))*40+2,36,36)}};
  const vivo=setInterval(()=>ws.readyState===1&&ws.send('q'),2000);
  ws.onclose=()=>{clearInterval(vivo);a.textContent='Procurando o console…';setTimeout(ligar,1000)};
}
ligar();
</script>
</body>
</html>
)HTML";
