(() => {
  'use strict';

  const MAX_SAMPLES = 500;
  const FFT_SIZE = 256;
  const CHANNELS = 8;
  const PACKET_LEN = 49;
  const FULL_SCALE_COUNTS = 8388608.0; // 2^23

  // Okabe-Ito colorblind-safe 8-channel palette
  const CHANNEL_COLORS = [
    '#0072B2',
    '#E69F00',
    '#009E73',
    '#CC79A7',
    '#56B4E9',
    '#D55E00',
    '#F0E442',
    '#8C6BB1',
  ];

  const MONTAGES = {
    general_8ch: {
      names: ['Fp1', 'Fp2', 'C3', 'C4', 'P7', 'P8', 'O1', 'O2'],
      coords: [[-29, -76], [29, -76], [-46, 0], [46, 0], [-74, 48], [74, 48], [-29, 76], [29, 76]],
    },
    ssvep_8ch: {
      names: ['P3', 'Pz', 'P4', 'PO3', 'POz', 'PO4', 'O1', 'O2'],
      coords: [[-42, 46], [0, 46], [42, 46], [-32, 64], [0, 66], [32, 64], [-28, 82], [28, 82]],
    },
    mi_8ch: {
      names: ['FC3', 'FC4', 'C5', 'C3', 'Cz', 'C4', 'C6', 'CPz'],
      coords: [[-44, -24], [44, -24], [-68, 0], [-42, 0], [0, 0], [42, 0], [68, 0], [0, 26]],
    },
    ear_8ch: {
      names: ['EL1', 'EL2', 'EL3', 'EL4', 'ER1', 'ER2', 'ER3', 'ER4'],
      coords: [[-86, -20], [-90, -4], [-88, 12], [-84, 28], [86, -20], [90, -4], [88, 12], [84, 28]],
    },
  };

  const canvas = document.getElementById('plot');
  const ctx = canvas.getContext('2d');
  const psdCanvas = document.getElementById('psdCanvas');
  const psdCtx = psdCanvas.getContext('2d');

  const wsUrl = document.getElementById('wsUrl');
  const connectBtn = document.getElementById('connectBtn');
  const demoMode = document.getElementById('demoMode');
  const demoBtn = document.getElementById('demoBtn');
  const binInput = document.getElementById('binInput');
  const dropzone = document.getElementById('dropzone');
  const montageSelect = document.getElementById('montageSelect');
  const unitSelect = document.getElementById('unitSelect');
  const vrefInput = document.getElementById('vrefInput');
  const gainSelect = document.getElementById('gainSelect');
  const acToggleBtn = document.getElementById('acToggleBtn');
  const pauseBtn = document.getElementById('pauseBtn');
  const exportCsvBtn = document.getElementById('exportCsvBtn');
  const clearBtn = document.getElementById('clearBtn');
  const themeSelect = document.getElementById('themeSelect');

  const stateEl = document.getElementById('state');
  const sequenceEl = document.getElementById('sequence');
  const timestampEl = document.getElementById('timestamp');
  const framesEl = document.getElementById('frames');
  const gapsEl = document.getElementById('gaps');
  const crcStatsEl = document.getElementById('crcStats');
  const statusEl = document.getElementById('status');
  const lsbReadout = document.getElementById('lsbReadout');
  const scaleReadout = document.getElementById('scaleReadout');
  const peakFreqReadout = document.getElementById('peakFreqReadout');
  const loffReadout = document.getElementById('loffReadout');
  const headNodes = document.getElementById('headNodes');

  const barEls = {
    delta: document.getElementById('barDelta'),
    theta: document.getElementById('barTheta'),
    alpha: document.getElementById('barAlpha'),
    beta: document.getElementById('barBeta'),
    gamma: document.getElementById('barGamma'),
  };

  // Raw signed 24-bit ADC codes per channel + metadata history for CSV export
  const rawCodes = Array.from({ length: CHANNELS }, () => []);
  const frameMeta = [];
  let socket = null;
  let demoTimer = null;
  let replayTimer = null;
  let sampleRateHz = 250.0;
  let receivedFrames = 0;
  let sequenceGaps = 0;
  let crcErrors = 0;
  let resyncBytes = 0;
  let lastSequence = null;
  let lastLoffMask = 0;
  let dcBlockEnabled = true;
  let paused = false;
  let needsDraw = true;

  function applyTheme(pref) {
    if (pref === 'light' || pref === 'dark') {
      document.documentElement.dataset.theme = pref;
    } else {
      delete document.documentElement.dataset.theme;
    }
    try {
      localStorage.setItem('ads1299_theme', pref);
    } catch (_) {}
    needsDraw = true;
  }

  try {
    const savedTheme = localStorage.getItem('ads1299_theme') || 'system';
    themeSelect.value = savedTheme;
  } catch (_) {}
  themeSelect.addEventListener('change', () => applyTheme(themeSelect.value));

  function getScaleUvPerCode() {
    const vref = Math.max(0.5, Number(vrefInput.value) || 4.5);
    const gain = Math.max(1, Number(gainSelect.value) || 24);
    return (vref / (gain * FULL_SCALE_COUNTS)) * 1e6;
  }

  function updateLsbReadout() {
    const lsb = getScaleUvPerCode();
    lsbReadout.textContent = `${lsb.toFixed(4)} µV`;
    needsDraw = true;
  }

  vrefInput.addEventListener('input', updateLsbReadout);
  gainSelect.addEventListener('change', updateLsbReadout);
  unitSelect.addEventListener('change', () => { needsDraw = true; });

  function setState(label, level) {
    stateEl.textContent = label;
    stateEl.dataset.status = level;
  }

  function decodeStatusHex(hexStr) {
    const clean = String(hexStr || 'C00000').replace(/[^0-9a-fA-F]/g, '').padEnd(6, '0');
    const b0 = parseInt(clean.slice(0, 2), 16) || 0;
    const b1 = parseInt(clean.slice(2, 4), 16) || 0;
    const b2 = parseInt(clean.slice(4, 6), 16) || 0;
    const loffP = ((b0 & 0x0f) << 4) | ((b1 >> 4) & 0x0f);
    const loffN = ((b1 & 0x0f) << 4) | ((b2 >> 4) & 0x0f);
    return { headerOk: ((b0 >> 4) & 0x0f) === 0x0c, loffMask: (loffP | loffN) & 0xff, gpio: b2 & 0x0f };
  }

  function renderHeadMontage() {
    const preset = MONTAGES[montageSelect.value] || MONTAGES.general_8ch;
    headNodes.innerHTML = '';
    for (let ch = 0; ch < CHANNELS; ch += 1) {
      const [cx, cy] = preset.coords[ch];
      const isOff = Boolean(lastLoffMask & (1 << ch));
      const g = document.createElementNS('http://www.w3.org/2000/svg', 'g');

      const circle = document.createElementNS('http://www.w3.org/2000/svg', 'circle');
      circle.setAttribute('cx', String(cx));
      circle.setAttribute('cy', String(cy));
      circle.setAttribute('r', '13.5');
      circle.setAttribute('fill', isOff ? '#ef4444' : CHANNEL_COLORS[ch]);
      circle.setAttribute('fill-opacity', isOff ? '0.92' : '0.86');
      circle.setAttribute('stroke', isOff ? '#fca5a5' : '#ffffff');
      circle.setAttribute('stroke-width', '1.6');

      const label = document.createElementNS('http://www.w3.org/2000/svg', 'text');
      label.setAttribute('x', String(cx));
      label.setAttribute('y', String(cy + 3.5));
      label.setAttribute('text-anchor', 'middle');
      label.setAttribute('font-size', '8.2');
      label.setAttribute('font-weight', '700');
      label.setAttribute('fill', ch === 6 ? '#0f172a' : '#ffffff');
      label.textContent = preset.names[ch];

      g.appendChild(circle);
      g.appendChild(label);
      headNodes.appendChild(g);
    }
    if (lastLoffMask === 0) {
      loffReadout.textContent = 'LOFF: All 8 OK';
    } else {
      const offNames = [];
      for (let ch = 0; ch < CHANNELS; ch += 1) {
        if (lastLoffMask & (1 << ch)) offNames.push(preset.names[ch]);
      }
      loffReadout.textContent = `Lead-Off: ${offNames.join(', ')}`;
    }
  }

  montageSelect.addEventListener('change', () => {
    renderHeadMontage();
    needsDraw = true;
  });

  function resetData() {
    rawCodes.forEach(ch => ch.splice(0, ch.length));
    frameMeta.splice(0, frameMeta.length);
    receivedFrames = 0;
    sequenceGaps = 0;
    crcErrors = 0;
    resyncBytes = 0;
    lastSequence = null;
    lastLoffMask = 0;
    framesEl.textContent = '0';
    gapsEl.textContent = '0';
    crcStatsEl.textContent = '0 / 0 B';
    sequenceEl.textContent = '-';
    timestampEl.textContent = '-';
    statusEl.textContent = '-';
    peakFreqReadout.textContent = 'Peak: - Hz';
    renderHeadMontage();
    needsDraw = true;
  }

  function pushFrame(frame) {
    if (!Array.isArray(frame.channels) || frame.channels.length !== CHANNELS) return;

    const seq = frame.sequence >>> 0;
    if (lastSequence !== null) {
      const expected = (lastSequence + 1) >>> 0;
      if (seq !== expected) sequenceGaps += 1;
    }
    lastSequence = seq;
    receivedFrames += 1;

    for (let ch = 0; ch < CHANNELS; ch += 1) {
      rawCodes[ch].push(Number(frame.channels[ch]) || 0);
      if (rawCodes[ch].length > MAX_SAMPLES) rawCodes[ch].shift();
    }

    const statusHex = String(frame.status_hex || 'C00000').toUpperCase();
    frameMeta.push({ seq, ts: frame.timestamp_us >>> 0, statusHex });
    if (frameMeta.length > MAX_SAMPLES) frameMeta.shift();

    const st = decodeStatusHex(statusHex);
    if (st.loffMask !== lastLoffMask) {
      lastLoffMask = st.loffMask;
      renderHeadMontage();
    }

    sequenceEl.textContent = String(seq);
    timestampEl.textContent = String(frame.timestamp_us >>> 0);
    framesEl.textContent = String(receivedFrames);
    gapsEl.textContent = String(sequenceGaps);
    crcStatsEl.textContent = `${crcErrors} / ${resyncBytes} B`;
    statusEl.textContent = `0x${statusHex}`;
    if (!paused) needsDraw = true;
  }

  // In-place iterative Radix-2 Cooley-Tukey FFT (zero dependencies)
  function fftRadix2(re, im) {
    const n = re.length;
    let j = 0;
    for (let i = 1; i < n; i += 1) {
      let bit = n >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) {
        const tr = re[i]; re[i] = re[j]; re[j] = tr;
        const ti = im[i]; im[i] = im[j]; im[j] = ti;
      }
    }
    for (let len = 2; len <= n; len <<= 1) {
      const ang = (-2 * Math.PI) / len;
      const wlenRe = Math.cos(ang);
      const wlenIm = Math.sin(ang);
      for (let i = 0; i < n; i += len) {
        let wRe = 1.0;
        let wIm = 0.0;
        for (let k = 0; k < (len >> 1); k += 1) {
          const uRe = re[i + k];
          const uIm = im[i + k];
          const vRe = re[i + k + (len >> 1)] * wRe - im[i + k + (len >> 1)] * wIm;
          const vIm = re[i + k + (len >> 1)] * wIm + im[i + k + (len >> 1)] * wRe;
          re[i + k] = uRe + vRe;
          im[i + k] = uIm + vIm;
          re[i + k + (len >> 1)] = uRe - vRe;
          im[i + k + (len >> 1)] = uIm - vIm;
          const nextWRe = wRe * wlenRe - wIm * wlenIm;
          wIm = wRe * wlenIm + wIm * wlenRe;
          wRe = nextWRe;
        }
      }
    }
  }

  function resizeCanvasHiDpi(targetCanvas) {
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const rect = targetCanvas.getBoundingClientRect();
    const w = Math.max(300, Math.round(rect.width * dpr));
    const h = Math.max(140, Math.round(rect.height * dpr));
    if (targetCanvas.width !== w || targetCanvas.height !== h) {
      targetCanvas.width = w;
      targetCanvas.height = h;
    }
    return { width: w, height: h, dpr };
  }

  function drawPsd(scaleUv) {
    const { width, height, dpr } = resizeCanvasHiDpi(psdCanvas);
    psdCtx.clearRect(0, 0, width, height);

    const nAvail = rawCodes[0].length;
    if (nAvail < FFT_SIZE) return;

    const avgPsd = new Float64Array(FFT_SIZE / 2);
    const re = new Float64Array(FFT_SIZE);
    const im = new Float64Array(FFT_SIZE);

    for (let ch = 0; ch < CHANNELS; ch += 1) {
      const slice = rawCodes[ch].slice(nAvail - FFT_SIZE);
      let mean = 0;
      for (let i = 0; i < FFT_SIZE; i += 1) mean += slice[i];
      mean /= FFT_SIZE;
      for (let i = 0; i < FFT_SIZE; i += 1) {
        const win = 0.5 * (1 - Math.cos((2 * Math.PI * i) / (FFT_SIZE - 1)));
        re[i] = (slice[i] - mean) * scaleUv * win;
        im[i] = 0.0;
      }
      fftRadix2(re, im);
      for (let k = 1; k < FFT_SIZE / 2; k += 1) {
        avgPsd[k] += (re[k] * re[k] + im[k] * im[k]) / (CHANNELS * FFT_SIZE * sampleRateHz);
      }
    }

    const df = sampleRateHz / FFT_SIZE;
    const maxHz = Math.min(60.0, sampleRateHz * 0.48);
    const maxBin = Math.min(FFT_SIZE / 2 - 1, Math.floor(maxHz / df));

    const bands = { delta: 0, theta: 0, alpha: 0, beta: 0, gamma: 0 };
    let peakHz = 0;
    let peakVal = 0;
    let maxDb = -40;
    const dbArr = new Float64Array(maxBin + 1);

    for (let k = 1; k <= maxBin; k += 1) {
      const hz = k * df;
      const p = avgPsd[k];
      if (hz >= 1 && hz < 4) bands.delta += p;
      else if (hz >= 4 && hz < 8) bands.theta += p;
      else if (hz >= 8 && hz < 13) bands.alpha += p;
      else if (hz >= 13 && hz < 30) bands.beta += p;
      else if (hz >= 30 && hz <= 45) bands.gamma += p;

      if (hz >= 2.0 && hz <= 45.0 && p > peakVal) {
        peakVal = p;
        peakHz = hz;
      }
      const db = 10 * Math.log10(Math.max(p, 1e-8));
      dbArr[k] = db;
      if (db > maxDb) maxDb = db;
    }

    const minDb = maxDb - 45;
    const padL = 28 * dpr;
    const padB = 20 * dpr;
    const plotW = width - padL - 10 * dpr;
    const plotH = height - padB - 10 * dpr;

    psdCtx.strokeStyle = getComputedStyle(document.documentElement).getPropertyValue('--grid-line') || 'rgba(127,127,127,0.22)';
    psdCtx.lineWidth = 1;
    for (const markHz of [10, 20, 30, 40, 50]) {
      if (markHz > maxHz) continue;
      const x = padL + (markHz / maxHz) * plotW;
      psdCtx.beginPath();
      psdCtx.moveTo(x, 6 * dpr);
      psdCtx.lineTo(x, 6 * dpr + plotH);
      psdCtx.stroke();
      psdCtx.fillStyle = getComputedStyle(document.documentElement).getPropertyValue('--text-muted') || '#888';
      psdCtx.font = `${10 * dpr}px system-ui`;
      psdCtx.fillText(`${markHz}`, x - 6 * dpr, height - 5 * dpr);
    }

    psdCtx.beginPath();
    psdCtx.lineWidth = 1.8 * dpr;
    psdCtx.strokeStyle = '#38bdf8';
    for (let k = 1; k <= maxBin; k += 1) {
      const x = padL + ((k * df) / maxHz) * plotW;
      const norm = Math.min(1, Math.max(0, (dbArr[k] - minDb) / Math.max(1, maxDb - minDb)));
      const y = 6 * dpr + plotH * (1 - norm);
      if (k === 1) psdCtx.moveTo(x, y);
      else psdCtx.lineTo(x, y);
    }
    psdCtx.stroke();

    if (peakVal > 0) {
      peakFreqReadout.textContent = `Peak: ${peakHz.toFixed(1)} Hz`;
    }

    const totalBand = Math.max(1e-12, bands.delta + bands.theta + bands.alpha + bands.beta + bands.gamma);
    for (const key of Object.keys(barEls)) {
      const pct = Math.min(100, Math.max(6, Math.round((bands[key] / totalBand) * 100)));
      barEls[key].style.height = `${pct}%`;
    }
  }

  function draw() {
    if (!needsDraw) return;
    needsDraw = false;

    const { width, height, dpr } = resizeCanvasHiDpi(canvas);
    ctx.clearRect(0, 0, width, height);

    const gridColor = getComputedStyle(document.documentElement).getPropertyValue('--grid-line') || 'rgba(127,127,127,0.22)';
    const textColor = getComputedStyle(document.documentElement).getPropertyValue('--text-primary') || '#e2e8f0';
    const mutedColor = getComputedStyle(document.documentElement).getPropertyValue('--text-muted') || '#94a3b8';

    ctx.save();
    ctx.strokeStyle = gridColor;
    ctx.lineWidth = 1;
    for (let ch = 0; ch <= CHANNELS; ch += 1) {
      const y = (ch / CHANNELS) * height;
      ctx.beginPath();
      ctx.moveTo(0, y);
      ctx.lineTo(width, y);
      ctx.stroke();
    }
    for (let i = 0; i <= 10; i += 1) {
      const x = (i / 10) * width;
      ctx.beginPath();
      ctx.moveTo(x, 0);
      ctx.lineTo(x, height);
      ctx.stroke();
    }
    ctx.restore();

    const useUv = unitSelect.value === 'uv';
    const scaleFactor = useUv ? getScaleUvPerCode() : 1.0;
    const unitLabel = useUv ? 'µV' : 'codes';
    const preset = MONTAGES[montageSelect.value] || MONTAGES.general_8ch;

    const centered = Array.from({ length: CHANNELS }, () => []);
    const rmsPerCh = new Float64Array(CHANNELS);
    let absMax = useUv ? 25.0 : 1000.0;

    for (let ch = 0; ch < CHANNELS; ch += 1) {
      const src = rawCodes[ch];
      if (!src.length) continue;
      let mean = 0;
      if (dcBlockEnabled) {
        for (let i = 0; i < src.length; i += 1) mean += src[i];
        mean /= src.length;
      }
      let sumSq = 0;
      const dst = centered[ch];
      for (let i = 0; i < src.length; i += 1) {
        const val = (src[i] - mean) * scaleFactor;
        dst.push(val);
        sumSq += val * val;
        if (Math.abs(val) > absMax) absMax = Math.abs(val);
      }
      rmsPerCh[ch] = Math.sqrt(sumSq / src.length);
    }

    scaleReadout.textContent = `±${absMax.toFixed(useUv ? 1 : 0)} ${unitLabel}/lane • ${(MAX_SAMPLES / sampleRateHz).toFixed(1)} s @ ${sampleRateHz} SPS`;

    const laneHeight = height / CHANNELS;
    const yScale = (laneHeight * 0.40) / absMax;

    for (let ch = 0; ch < CHANNELS; ch += 1) {
      const samples = centered[ch];
      const centerY = laneHeight * (ch + 0.5);

      if (samples.length >= 2) {
        ctx.beginPath();
        ctx.lineWidth = 1.6 * dpr;
        ctx.strokeStyle = CHANNEL_COLORS[ch];
        for (let i = 0; i < samples.length; i += 1) {
          const x = (i / Math.max(1, MAX_SAMPLES - 1)) * width;
          const y = centerY - samples[i] * yScale;
          if (i === 0) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }
        ctx.stroke();
      }

      ctx.fillStyle = textColor;
      ctx.font = `600 ${12 * dpr}px system-ui`;
      ctx.fillText(`CH${ch + 1} · ${preset.names[ch]}`, 10 * dpr, centerY - laneHeight * 0.28);

      if (samples.length >= 2) {
        ctx.fillStyle = mutedColor;
        ctx.font = `${11 * dpr}px system-ui`;
        const rmsStr = useUv ? `${rmsPerCh[ch].toFixed(1)} µVrms` : `${Math.round(rmsPerCh[ch])} rms`;
        ctx.fillText(rmsStr, width - 92 * dpr, centerY - laneHeight * 0.28);
      }
    }

    drawPsd(getScaleUvPerCode());
  }

  function renderLoop() {
    draw();
    requestAnimationFrame(renderLoop);
  }

  function stopAllSources() {
    if (socket) {
      socket.onopen = null;
      socket.onclose = null;
      socket.onerror = null;
      socket.onmessage = null;
      socket.close();
      socket = null;
    }
    if (demoTimer !== null) {
      clearInterval(demoTimer);
      demoTimer = null;
    }
    if (replayTimer !== null) {
      clearInterval(replayTimer);
      replayTimer = null;
    }
    connectBtn.textContent = 'Connect';
    demoBtn.textContent = 'Start Demo';
  }

  function connect() {
    stopAllSources();
    setState('Connecting...', 'warn');
    socket = new WebSocket(wsUrl.value.trim());

    socket.onopen = () => {
      setState('Gateway Live', 'live');
      connectBtn.textContent = 'Disconnect';
    };

    socket.onclose = () => {
      setState('Disconnected', 'warn');
      connectBtn.textContent = 'Connect';
      socket = null;
    };

    socket.onerror = () => {
      setState('Connection Error', 'err');
    };

    socket.onmessage = event => {
      try {
        const message = JSON.parse(event.data);
        if (message.type === 'hello' && Number(message.sample_rate_hz) > 0) {
          sampleRateHz = Number(message.sample_rate_hz);
        } else if (message.type === 'eeg') {
          pushFrame(message);
        }
      } catch (err) {
        console.warn('Ignoring invalid gateway message', err);
      }
    };
  }

  // Zero-hardware built-in 250 SPS 8-channel ADS1299 simulator
  function startDemo() {
    stopAllSources();
    resetData();
    sampleRateHz = 250.0;
    const mode = demoMode.value;
    if (mode === 'ssvep') montageSelect.value = 'ssvep_8ch';
    else if (mode === 'alpha') montageSelect.value = 'general_8ch';
    renderHeadMontage();

    let seq = 0;
    const batch = 5; // 5 samples every 20 ms = 250 SPS
    const invScale = 1.0 / getScaleUvPerCode();

    demoTimer = setInterval(() => {
      for (let k = 0; k < batch; k += 1) {
        const t = seq / sampleRateHz;
        const chCodes = new Array(CHANNELS);
        for (let ch = 0; ch < CHANNELS; ch += 1) {
          let uv = 0;
          if (mode === 'cal') {
            uv = Math.sin(2 * Math.PI * 0.9765625 * t) >= 0 ? 1875.0 : -1875.0;
          } else if (mode === 'ssvep') {
            const w = ch >= 3 ? 1.0 : 0.45;
            uv = w * (18.0 * Math.sin(2 * Math.PI * 12.0 * t + ch * 0.12) + 6.0 * Math.sin(2 * Math.PI * 24.0 * t))
              + 3.0 * Math.sin(2 * Math.PI * 6.5 * t + ch) + (Math.random() - 0.5) * 4.5;
          } else if (mode === 'p300') {
            const phase = t % 1.0;
            const erp = 24.0 * Math.exp(-0.5 * Math.pow((phase - 0.32) / 0.042, 2));
            uv = (ch >= 2 && ch <= 5 ? erp : 0.4 * erp)
              + 6.0 * Math.sin(2 * Math.PI * 9.5 * t + ch * 0.4) + (Math.random() - 0.5) * 5.0;
          } else {
            const postBoost = ch >= 6 ? 2.4 : (ch >= 4 ? 1.5 : 0.6);
            uv = postBoost * 16.0 * Math.sin(2 * Math.PI * 10.0 * t + ch * 0.2)
              + 4.0 * Math.sin(2 * Math.PI * 5.5 * t + ch) + (Math.random() - 0.5) * 4.0;
          }
          chCodes[ch] = Math.round(uv * invScale);
        }
        pushFrame({
          sequence: seq,
          timestamp_us: Math.round(t * 1e6),
          status_hex: 'C00000',
          channels: chCodes,
        });
        seq = (seq + 1) >>> 0;
      }
    }, 20);

    demoBtn.textContent = 'Stop Demo';
    setState(`Simulator (${mode.toUpperCase()})`, 'live');
  }

  // CRC-16/IBM-3740 (poly 0x1021, init 0xFFFF) matching firmware & pc_tools
  function crc16Ccitt(bytes, start, end) {
    let crc = 0xffff;
    for (let i = start; i < end; i += 1) {
      crc ^= bytes[i] << 8;
      for (let b = 0; b < 8; b += 1) {
        crc = (crc & 0x8000) ? (((crc << 1) ^ 0x1021) & 0xffff) : ((crc << 1) & 0xffff);
      }
    }
    return crc;
  }

  function decodeBinBuffer(arrayBuffer) {
    const bytes = new Uint8Array(arrayBuffer);
    const view = new DataView(arrayBuffer);
    const frames = [];
    let badCrc = 0;
    let skipped = 0;
    let i = 0;
    while (i + PACKET_LEN <= bytes.length) {
      if (bytes[i] !== 0xa5 || bytes[i + 1] !== 0x5a || bytes[i + 2] !== 0x00) {
        skipped += 1;
        i += 1;
        continue;
      }
      const expected = view.getUint16(i + 47, true);
      const actual = crc16Ccitt(bytes, i + 2, i + 47);
      if (actual !== expected) {
        badCrc += 1;
        i += 1;
        continue;
      }
      const sequence = view.getUint32(i + 4, true);
      const timestamp_us = view.getUint32(i + 8, true);
      const status_hex = [bytes[i + 12], bytes[i + 13], bytes[i + 14]]
        .map(b => b.toString(16).padStart(2, '0'))
        .join('')
        .toUpperCase();
      const channels = new Array(CHANNELS);
      for (let ch = 0; ch < CHANNELS; ch += 1) {
        channels[ch] = view.getInt32(i + 15 + ch * 4, true);
      }
      frames.push({ sequence, timestamp_us, status_hex, channels });
      i += PACKET_LEN;
    }
    return { frames, badCrc, skipped };
  }

  async function loadBinFile(file) {
    if (!file) return;
    stopAllSources();
    resetData();
    const buf = await file.arrayBuffer();
    const parsed = decodeBinBuffer(buf);
    crcErrors = parsed.badCrc;
    resyncBytes = parsed.skipped;
    crcStatsEl.textContent = `${crcErrors} / ${resyncBytes} B`;

    if (!parsed.frames.length) {
      setState('No Valid 49-B Frames', 'err');
      return;
    }
    if (parsed.frames.length >= 3) {
      const dtUs = parsed.frames[1].timestamp_us - parsed.frames[0].timestamp_us;
      if (dtUs > 100 && dtUs < 50000) {
        sampleRateHz = Math.round(1e6 / dtUs);
      }
    }

    let cursor = 0;
    setState(`Replaying ${file.name} (${parsed.frames.length} pkts)`, 'live');
    replayTimer = setInterval(() => {
      for (let k = 0; k < 5; k += 1) {
        if (cursor >= parsed.frames.length) {
          clearInterval(replayTimer);
          replayTimer = null;
          setState(`Replay Complete (${parsed.frames.length} pkts)`, 'ok');
          return;
        }
        pushFrame(parsed.frames[cursor]);
        cursor += 1;
      }
    }, 20);
  }

  function exportCsv() {
    const n = rawCodes[0].length;
    if (!n) return;
    const scaleUv = getScaleUvPerCode();
    const preset = MONTAGES[montageSelect.value] || MONTAGES.general_8ch;
    const header = ['sequence', 'timestamp_us', 'status_hex', ...preset.names.map(nm => `${nm}_uv`)].join(',');
    const rows = [header];
    for (let i = 0; i < n; i += 1) {
      const meta = frameMeta[i] || { seq: i, ts: 0, statusHex: 'C00000' };
      const vals = [];
      for (let ch = 0; ch < CHANNELS; ch += 1) {
        vals.push((rawCodes[ch][i] * scaleUv).toFixed(3));
      }
      rows.push(`${meta.seq},${meta.ts},${meta.statusHex},${vals.join(',')}`);
    }
    const blob = new Blob([rows.join('\n') + '\n'], { type: 'text/csv;charset=utf-8' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `ads1299_window_${Date.now()}.csv`;
    a.click();
    URL.revokeObjectURL(url);
  }

  connectBtn.addEventListener('click', () => {
    if (socket && socket.readyState <= WebSocket.OPEN) {
      stopAllSources();
      setState('Disconnected', 'warn');
    } else {
      connect();
    }
  });

  demoBtn.addEventListener('click', () => {
    if (demoTimer !== null) {
      stopAllSources();
      setState('Simulator Stopped', 'warn');
    } else {
      startDemo();
    }
  });

  binInput.addEventListener('change', () => {
    if (binInput.files && binInput.files[0]) loadBinFile(binInput.files[0]);
  });

  dropzone.addEventListener('dragover', e => {
    e.preventDefault();
    dropzone.classList.add('dragover');
  });
  dropzone.addEventListener('dragleave', () => dropzone.classList.remove('dragover'));
  dropzone.addEventListener('drop', e => {
    e.preventDefault();
    dropzone.classList.remove('dragover');
    if (e.dataTransfer && e.dataTransfer.files && e.dataTransfer.files[0]) {
      loadBinFile(e.dataTransfer.files[0]);
    }
  });

  acToggleBtn.addEventListener('click', () => {
    dcBlockEnabled = !dcBlockEnabled;
    acToggleBtn.setAttribute('aria-pressed', String(dcBlockEnabled));
    acToggleBtn.textContent = dcBlockEnabled ? 'DC Block: ON' : 'DC Block: OFF';
    needsDraw = true;
  });

  pauseBtn.addEventListener('click', () => {
    paused = !paused;
    pauseBtn.setAttribute('aria-pressed', String(paused));
    pauseBtn.textContent = paused ? 'Resume' : 'Freeze';
    if (!paused) needsDraw = true;
  });

  exportCsvBtn.addEventListener('click', exportCsv);
  clearBtn.addEventListener('click', resetData);
  window.addEventListener('resize', () => { needsDraw = true; });

  updateLsbReadout();
  resetData();
  renderLoop();
})();
