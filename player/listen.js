'use strict';
const $ = id => document.getElementById(id);
const film = $('film'), sketch = $('sketch'), picture = $('picture');
const mixes = Array.from(document.querySelectorAll('.mix'));
const tracks = [film, ...[
  'We-Gave-the-Sky-a-Mind-Music-and-Effects.flac',
  'A-Room-with-a-View.flac',
  'We-Gave-the-Sky-a-Mind-Effects.flac'
].map((name, i) => {
  const a = new Audio();
  a.preload = 'metadata';
  a.muted = true;
  a.onerror = () => {
    mixes[i+1].disabled = true;
    if (selected === i+1) choose(0);
  };
  a.src = name;
  return a;
})];
let selected = 0, showBoards = false, showText = false, mixing = false;
let lastCue = -1, lastChapter = -1, seeking = false, resume = false;
const clock = s => [Math.floor(s/60),Math.floor(s%60)].map(n => String(n).padStart(2,'0')).join(':');
const press = (element, active) => element.setAttribute('aria-pressed', String(active));
const bound = t => Math.max(0,Math.min(156,t));

chapters.forEach(([at,title],i) => {
  const option = new Option(clock(at) + '   ' + title, String(i));
  $('chapters').add(option);
  const tick = document.createElement('i');
  tick.style.left = at / 156 * 100 + '%';
  document.querySelector('.marks').append(tick);
});

let barWidth = $('scrub').clientWidth, second = -1;
function display(t = film.currentTime) {
  $('needle').style.transform = 'translate3d(' + barWidth*t/156 + 'px,0,0)';
  if (!seeking && (film.paused || second !== Math.floor(t))) $('seek').value = t;
  if (second !== Math.floor(t)) {
    second = Math.floor(t);
    $('clock').textContent = clock(t);
    $('seek').setAttribute('aria-valuetext', clock(t));
  }
  const chapter = chapters.reduce((j, [at], i) => t >= at ? i : j, 0);
  if (lastChapter !== chapter) {
    lastChapter = chapter;
    const [at,title,note] = chapters[chapter];
    $('name').textContent = title;
    $('index').textContent = 'CHAPTER ' + String(chapter+1).padStart(2,'0') + ' / ' + chapters.length;
    $('at').textContent = clock(at);
    $('notes').textContent = note;
    $('chapters').value = String(chapter);
  }
  const cue = showText ? subtitles.findIndex(([a,b]) => t >= a && t < b) : -1;
  if (cue !== lastCue) {
    lastCue = cue;
    $('cc').replaceChildren();
    if (cue >= 0) {
      const line = document.createElement('b');
      line.textContent = subtitles[cue][2];
      $('cc').append(line);
    }
  }
}

// The native film is the clock. The optional audio and drawing never advance it.
function sync(hard=false) {
  if (!mixing && !showBoards) return;
  const sources = mixing ? tracks.slice(1) : [];
  if (showBoards) sources.push(sketch);
  for (const item of sources) {
    if (item.error || item.readyState === 0) continue;
    const difference = item.currentTime - film.currentTime;
    if (hard || (!item.seeking && Math.abs(difference)>0.18)) {
      item.playbackRate = 1;
      item.currentTime = Math.min(film.currentTime, item.duration || 156);
    } else if (item !== sketch || Math.abs(difference) > .045 || item.playbackRate !== 1) {
      const correction = Math.abs(difference)>0.012 ? Math.min(.035,Math.max(-.035, difference*1.7)) : 0;
      if (Math.abs(item.playbackRate - (1-correction)) > .003) item.playbackRate = 1-correction;
    }
  }
}
function pauseExtras() {
  tracks.slice(1).forEach(a=>a.pause());
  sketch.pause();
}
function playBoards() {
  if (!showBoards || film.ended || film.paused || seeking) return;
  sketch.play().catch(err => {
    if (err.name !== 'AbortError' && showBoards) boards();
  });
}
function follow(i) {
  if (film.paused || film.ended || seeking || tracks[i].error || !tracks[i].paused) return;
  tracks[i].play().catch(err => {
    if (i === selected && err.name !== 'AbortError') choose(0);
  });
}
function startExtras() {
  if (film.paused || film.ended || film.seeking || seeking) return;
  playBoards();
  if (!mixing) return;
  // After the first switch, keep all three mixes running quietly under the picture.
  // A change of track then needs no new seek or decoder startup.
  for (const item of tracks.slice(1)) {
    if (item.paused && item.readyState && Math.abs(item.currentTime-film.currentTime)>.015)
      item.currentTime = film.currentTime;
  }
  for (let i=1; i<tracks.length; i++) follow(i);
}
function choose(i) {
  if (mixes[i].disabled || selected === i) return;
  tracks[selected].muted = true;
  selected = i;
  mixes.forEach((b,j) => press(b,j === i));
  tracks[i].muted = false;
  if (i && !mixing) {
    mixing = true;
    sync(true);
    startExtras();
  } else if (i) follow(i);
}
function boards() {
  if ($('board').disabled) return;
  showBoards = !showBoards;
  press($('board'), showBoards);
  sketch.style.display = showBoards ? 'block' : 'none';
  if (showBoards) {
    sketch.currentTime = film.currentTime;
    playBoards();
  } else sketch.pause();
}
function captions() {
  showText = !showText;
  press($('captions'), showText);
  display();
}
function fullscreen() {
  if (document.fullscreenElement) document.exitFullscreen().catch(()=>{});
  else if (picture.requestFullscreen) picture.requestFullscreen().catch(()=>{});
  else if (film.webkitEnterFullscreen) film.webkitEnterFullscreen();
}
function play() {
  if (film.ended) seek(0);
  film.play().catch(err=>{
    if (err.name !== 'AbortError') $('notice').hidden = false;
  });
  startExtras();
}
function toggle() {
  if (film.paused) play();
  else film.pause();
}
function seek(t) {
  $('start').hidden = true;
  film.currentTime = bound(t);
  display(bound(t));
  sync(true);
}
function status() {
  const playing = !film.paused && !film.ended;
  $('glyph').setAttribute('d', playing ? 'M2 1H7V19H2Z M11 1H16V19H11Z' : 'M1 1L17 10L1 19Z');
  $('play').setAttribute('aria-label', playing ? 'Pause' : 'Play');
  if (playing) $('start').hidden = true;
  else pauseExtras();
}
film.addEventListener('play',status);
film.addEventListener('pause',status);
film.addEventListener('ended',()=>{status(); display();});
film.addEventListener('waiting',pauseExtras);
film.addEventListener('playing',startExtras);
film.addEventListener('seeking',pauseExtras);
film.addEventListener('seeked',()=>{display(); sync(true); startExtras();});
film.addEventListener('error',()=>{$('notice').hidden = false;});
if (film.error) $('notice').hidden = false;
sketch.addEventListener('error',()=>{
  if (showBoards) boards();
  $('board').disabled = true;
});
if (sketch.error) $('board').disabled = true;
document.addEventListener('visibilitychange',()=>{if(!document.hidden) sync(true);});
$('chapters').addEventListener('change',e=>{seek(chapters[e.target.selectedIndex][0]); e.target.blur();});
$('seek').addEventListener('input',e => {
  if (!seeking) { resume = !film.paused; seeking = true; film.pause(); }
  seek(Number(e.target.value));
});
$('seek').addEventListener('change',e=>{
  const again = seeking && resume;
  seeking = false;
  resume = false;
  seek(Number(e.target.value));
  if (again) play();
  e.target.blur();
});
$('play').onclick = toggle;
picture.onclick = e=>{if (!$('notice').contains(e.target)) toggle();};
$('board').onclick = boards;
$('captions').onclick = captions;
$('wide').onclick = fullscreen;
mixes.forEach((b,i)=> b.onclick = () => choose(i));
window.addEventListener('keydown',e=>{
  if (e.altKey || e.metaKey || e.ctrlKey || e.target.tagName === 'SELECT') return;
  if (e.target.tagName === 'INPUT' && e.key.startsWith('Arrow')) return;
  const k = e.key.toLowerCase();
  if (k === ' ') toggle();
  else if (k === 'c') captions();
  else if (k === 'b') boards();
  else if (k === 'f') fullscreen();
  else if (k === 'arrowright' || k === 'arrowleft')
    seek(film.currentTime + (k==='arrowright' ? 1 : -1) * (e.shiftKey?1/24:5));
  else if (/^[1-4]$/.test(k)) choose(Number(k)-1);
  else return;
  e.preventDefault();
});
let checked = -1000;
function paint(now, frame) {
  if (!seeking && !film.paused) {
    display(frame ? frame.mediaTime : film.currentTime);
    if (now-checked>150 && !film.seeking && film.readyState >= 3) {sync(); checked=now;}
  }
  next();
}
function next() {
  if (film.requestVideoFrameCallback) film.requestVideoFrameCallback(paint);
  else requestAnimationFrame(paint);
}
window.addEventListener('resize',()=>{
  barWidth = $('scrub').clientWidth;
  display();
});
display();
next();
