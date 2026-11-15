const canvas = document.getElementById('eyes');
const ctx = canvas.getContext('2d');
const statusEl = document.getElementById('status');
const modeEl = document.getElementById('mode');
const stateEl = document.getElementById('state');
const controlsEl = document.getElementById('controls');

function setText(el, text) {
  if (el) el.textContent = text;
}

function fillCircle(cx, cy, r, color) {
  ctx.fillStyle = color;
  ctx.beginPath();
  ctx.arc(cx, cy, r, 0, Math.PI * 2);
  ctx.fill();
}

function fillRoundRect(x, y, w, h, r, color) {
  const radius = Math.max(0, Math.min(r, Math.floor(w / 2), Math.floor(h / 2)));
  ctx.fillStyle = color;
  ctx.beginPath();
  ctx.moveTo(x + radius, y);
  ctx.lineTo(x + w - radius, y);
  ctx.quadraticCurveTo(x + w, y, x + w, y + radius);
  ctx.lineTo(x + w, y + h - radius);
  ctx.quadraticCurveTo(x + w, y + h, x + w - radius, y + h);
  ctx.lineTo(x + radius, y + h);
  ctx.quadraticCurveTo(x, y + h, x, y + h - radius);
  ctx.lineTo(x, y + radius);
  ctx.quadraticCurveTo(x, y, x + radius, y);
  ctx.fill();
}

function fillTriangle(x0, y0, x1, y1, x2, y2, color) {
  ctx.fillStyle = color;
  ctx.beginPath();
  ctx.moveTo(x0, y0);
  ctx.lineTo(x1, y1);
  ctx.lineTo(x2, y2);
  ctx.closePath();
  ctx.fill();
}

const EVA_BACKGROUND = {
  src: '/static/eva-background.png',
  opacity: 1,
  heightRatio: 0.70,
  xShift: -3,
  yShift: 3,
};

let evaBackgroundImage = new Image();
let lastState = null;

function loadBackgroundImage() {
  evaBackgroundImage = new Image();
  evaBackgroundImage.onload = () => {
    if (lastState) {
      draw(lastState);
    }
  };
  evaBackgroundImage.src = `${EVA_BACKGROUND.src}?v=${Date.now()}`;
}

loadBackgroundImage();

function drawBackground(state) {
  if (!evaBackgroundImage.complete || !evaBackgroundImage.naturalWidth || !evaBackgroundImage.naturalHeight) {
    return;
  }

  const bgH = Math.max(1, state.height * EVA_BACKGROUND.heightRatio);
  const bgW = bgH * (evaBackgroundImage.naturalWidth / evaBackgroundImage.naturalHeight);
  const bgX = ((state.width - bgW) / 2) + EVA_BACKGROUND.xShift;
  const bgY = ((state.height - bgH) / 2) + EVA_BACKGROUND.yShift;

  ctx.save();
  ctx.globalAlpha = EVA_BACKGROUND.opacity;
  ctx.drawImage(evaBackgroundImage, bgX, bgY, bgW, bgH);
  ctx.restore();
}

function draw(state) {
  if (canvas.width !== state.width || canvas.height !== state.height) {
    canvas.width = state.width;
    canvas.height = state.height;
    canvas.style.aspectRatio = `${state.width} / ${state.height}`;
  }

  const scaleX = canvas.width / state.width;
  const scaleY = canvas.height / state.height;
  const scale = Math.min(scaleX, scaleY);
  const displayW = state.width * scale;
  const displayH = state.height * scale;
  const ox = (canvas.width - displayW) / 2;
  const oy = (canvas.height - displayH) / 2;

  ctx.save();
  ctx.clearRect(0, 0, canvas.width, canvas.height);
  ctx.fillStyle = '#000';
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  ctx.translate(ox, oy);
  ctx.scale(scale, scale);
  drawBackground(state);

  const areaX = state.movement_area_x ?? 0;
  const areaY = state.movement_area_y ?? 0;
  const areaW = state.movement_area_w ?? state.width;
  const areaH = state.movement_area_h ?? state.height;

  const headX = state.head_area_x ?? 0;
  const headY = state.head_area_y ?? 0;
  const headW = state.head_area_w ?? state.width;
  const headH = state.head_area_h ?? state.height;
  const mouthX = state.mouth_space_x ?? 0;
  const mouthY = state.mouth_space_y ?? 0;
  const mouthW = state.mouth_space_w ?? 0;
  const mouthH = state.mouth_space_h ?? 0;
  const noseX = state.nose_area_x ?? 0;
  const noseY = state.nose_area_y ?? 0;
  const noseW = state.nose_area_w ?? 0;
  const noseH = state.nose_area_h ?? 0;
  const headVisible = state.head_area_visible !== false;
  const noseVisible = state.nose_area_visible !== false;
  const mouthVisible = state.mouth_space_visible !== false;

  if (headVisible) {
    ctx.save();
    ctx.strokeStyle = state.head_area_color || 'rgba(0, 255, 0, 0.85)';
    ctx.fillStyle = state.head_area_color || 'rgba(0, 255, 0, 0.85)';
    ctx.globalAlpha = 0.08;
    ctx.fillRect(headX, headY, headW, headH);
    ctx.globalAlpha = 1;
    ctx.lineWidth = Math.max(1, (Number.isFinite(state.head_area_thickness) ? state.head_area_thickness : 1) / scale);
    ctx.shadowColor = 'transparent';
    ctx.shadowBlur = 0;
    ctx.strokeRect(headX + ctx.lineWidth / 2, headY + ctx.lineWidth / 2, Math.max(0, headW - ctx.lineWidth), Math.max(0, headH - ctx.lineWidth));
    ctx.restore();
  }

  if (noseVisible) {
    ctx.save();
    ctx.strokeStyle = state.nose_area_color || state.head_area_color || 'rgba(0, 255, 0, 0.85)';
    ctx.fillStyle = '#000';
    ctx.globalAlpha = 0.35;
    ctx.fillRect(noseX, noseY, noseW, noseH);
    ctx.globalAlpha = 1;
    ctx.lineWidth = Math.max(1, (Number.isFinite(state.nose_area_thickness) ? state.nose_area_thickness : 1) / scale);
    ctx.shadowColor = 'transparent';
    ctx.shadowBlur = 0;
    ctx.strokeRect(noseX + ctx.lineWidth / 2, noseY + ctx.lineWidth / 2, Math.max(0, noseW - ctx.lineWidth), Math.max(0, noseH - ctx.lineWidth));
    ctx.restore();
  }

  if (mouthVisible) {
    ctx.save();
    ctx.strokeStyle = state.mouth_space_color || state.head_area_color || 'rgba(0, 255, 0, 0.85)';
    ctx.fillStyle = '#000';
    ctx.globalAlpha = 0.35;
    ctx.fillRect(mouthX, mouthY, mouthW, mouthH);
    ctx.globalAlpha = 1;
    ctx.lineWidth = Math.max(1, (Number.isFinite(state.mouth_space_thickness) ? state.mouth_space_thickness : 1) / scale);
    ctx.shadowColor = 'transparent';
    ctx.shadowBlur = 0;
    ctx.strokeRect(mouthX + ctx.lineWidth / 2, mouthY + ctx.lineWidth / 2, Math.max(0, mouthW - ctx.lineWidth), Math.max(0, mouthH - ctx.lineWidth));
    ctx.restore();
  }


  const lx = state.draw_eyeL_x;
  const ly = state.draw_eyeL_y;
  const rx = state.draw_eyeR_x;
  const ry = state.draw_eyeR_y;

  const eyeColor = state.eye_color || '#fff';

  fillRoundRect(lx, ly, state.eyeL_w, state.eyeL_h, state.eyeL_r, eyeColor);
  if (!state.cyclops) {
    fillRoundRect(rx, ry, state.eyeR_w, state.eyeR_h, state.eyeR_r, eyeColor);
  }

  if (state.tired) {
    const eh = state.eyeL_h / 2;
    fillTriangle(lx, ly - 1, lx + state.eyeL_w, ly - 1, lx, ly + eh, '#000');
    if (!state.cyclops) {
      fillTriangle(rx, ry - 1, rx + state.eyeR_w, ry - 1, rx + state.eyeR_w, ry + eh, '#000');
    }
  }

  if (state.angry) {
    const eh = state.eyeL_h / 2;
    fillTriangle(lx, ly - 1, lx + state.eyeL_w, ly - 1, lx + state.eyeL_w, ly + eh, '#000');
    if (!state.cyclops) {
      fillTriangle(rx, ry - 1, rx + state.eyeR_w, ry - 1, rx, ry + eh, '#000');
    }
  }

  if (state.happy) {
    const off = state.eyeL_h / 2;
    fillRoundRect(lx - 1, ly + state.eyeL_h - off, state.eyeL_w + 2, state.eyeL_h_def, state.eyeL_r, '#000');
    if (!state.cyclops) {
      fillRoundRect(rx - 1, ry + state.eyeR_h - off, state.eyeR_w + 2, state.eyeR_h_def, state.eyeR_r, '#000');
    }
  }

  if (state.sweat) {
    fillRoundRect(8, 6, 4, 9, 2, '#fff');
    fillRoundRect(116, 7, 4, 8, 2, '#fff');
  }

  if (state.movement_area_visible !== false) {
    ctx.save();
    ctx.strokeStyle = state.movement_area_color || 'rgba(0, 255, 0, 0.75)';
    const areaThickness = Number.isFinite(state.movement_area_thickness)
      ? state.movement_area_thickness
      : 1;
    const strokeWidth = Math.max(1, areaThickness / scale);
    const halfStroke = strokeWidth / 2;
    const borderX = areaX + halfStroke;
    const borderY = areaY + halfStroke;
    const borderW = Math.max(0, areaW - strokeWidth);
    const borderH = Math.max(0, areaH - strokeWidth);
    ctx.globalAlpha = 0.06;
    ctx.fillStyle = state.movement_area_color || 'rgba(0, 255, 0, 0.75)';
    ctx.fillRect(areaX, areaY, areaW, areaH);
    ctx.globalAlpha = 1;
    ctx.lineWidth = strokeWidth;
    ctx.shadowColor = 'transparent';
    ctx.shadowBlur = 0;
    ctx.strokeRect(borderX, borderY, borderW, borderH);
    ctx.restore();
  }

  ctx.restore();
}

function updateStatePanel(state) {
  lastState = state;
  if (stateEl) {
    stateEl.textContent = JSON.stringify(state, null, 2);
  }

  if (modeEl) {
    const mood = state.tired ? 'tired' : state.angry ? 'angry' : state.happy ? 'happy' : 'default';
    const toggles = [];
    if (state.curious) toggles.push('curious');
    if (state.cyclops) toggles.push('cyclops');
    if (state.autoblinker) toggles.push('autoblinker');
    if (state.idle) toggles.push('idle');
    if (state.sweat) toggles.push('sweat');
    modeEl.textContent = `${mood}${toggles.length ? ' · ' + toggles.join(', ') : ''}`;
  }
}

function renderField(param, value) {
  if (param.type === 'bool') {
    const wrapper = document.createElement('label');
    wrapper.className = 'checkbox-row';
    const input = document.createElement('input');
    input.type = 'checkbox';
    input.checked = value !== undefined ? Boolean(value) : Boolean(param.default);
    wrapper.appendChild(input);
    const span = document.createElement('span');
    span.textContent = param.name;
    wrapper.appendChild(span);
    return { wrapper, input, getValue: () => input.checked };
  }

  if (param.type === 'enum') {
    const row = document.createElement('div');
    row.className = 'field-row';
    const label = document.createElement('label');
    label.textContent = param.name;
    const select = document.createElement('select');
    for (const option of param.options) {
      const opt = document.createElement('option');
      opt.value = String(option.value);
      opt.textContent = option.label;
      select.appendChild(opt);
    }
    select.value = String(value !== undefined ? value : param.default);
    row.appendChild(label);
    row.appendChild(select);
    return { wrapper: row, input: select, getValue: () => Number(select.value) };
  }

  if (param.type === 'color') {
    const row = document.createElement('div');
    row.className = 'field-row';
    const label = document.createElement('label');
    label.textContent = param.name;
    const input = document.createElement('input');
    input.type = 'color';
    input.value = value !== undefined ? value : param.default || '#ffffff';
    row.appendChild(label);
    row.appendChild(input);
    return { wrapper: row, input, getValue: () => input.value };
  }

  const row = document.createElement('div');
  row.className = 'field-row';
  const label = document.createElement('label');
  label.textContent = param.name;
  const input = document.createElement('input');
  input.type = 'number';
  input.step = '1';
  input.value = String(value !== undefined ? value : param.default ?? 0);
  row.appendChild(label);
  row.appendChild(input);
  return { wrapper: row, input, getValue: () => Number(input.value) };
}

function currentMoodValue(state) {
  if (state.tired) return 1;
  if (state.angry) return 2;
  if (state.happy) return 3;
  return 0;
}

function currentValueForField(fnName, param, state) {
  if (!state) return undefined;

  const mapping = {
    set_width: {
      left: state.eyeL_w,
      right: state.eyeR_w,
    },
    set_height: {
      left: state.eyeL_h,
      right: state.eyeR_h,
    },
    set_border_radius: {
      left: state.eyeL_r,
      right: state.eyeR_r,
    },
    set_space_between: {
      space: state.space,
    },
    set_head_area: {
      width: state.head_area_w,
      height: state.head_area_h,
    },
    set_movement_area: {
      width: state.movement_area_w,
      height: state.movement_area_h,
      x: state.movement_area_x,
      y: state.movement_area_y,
    },
    set_nose_area: {
      width: state.nose_area_w,
      height: state.nose_area_h,
    },
    set_movement_area_style: {
      thickness: state.movement_area_thickness,
      visible: state.movement_area_visible,
    },
    set_head_area_style: {
      color: state.head_area_color,
      thickness: state.head_area_thickness,
      visible: state.head_area_visible,
    },
    set_mouth_space_style: {
      thickness: state.mouth_space_thickness,
      visible: state.mouth_space_visible,
    },
    set_nose_area_style: {
      thickness: state.nose_area_thickness,
      visible: state.nose_area_visible,
    },
    set_eye_color: {
      color: state.eye_color,
    },
    set_mood: {
      mood: currentMoodValue(state),
    },
    set_curiosity: {
      on: state.curious,
    },
    set_cyclops: {
      on: state.cyclops,
    },
    set_autoblinker: {
      on: state.autoblinker,
      interval_s: Math.round((state.blink_interval_ms ?? 0) / 1000),
      variation_s: Math.round((state.blink_variation_ms ?? 0) / 1000),
    },
    set_idle_mode: {
      on: state.idle,
      interval_s: Math.round((state.idle_interval_ms ?? 0) / 1000),
      variation_s: Math.round((state.idle_variation_ms ?? 0) / 1000),
    },
    set_h_flicker: {
      on: state.h_flicker,
      amp: state.h_flicker_amp,
    },
    set_v_flicker: {
      on: state.v_flicker,
      amp: state.v_flicker_amp,
    },
    set_sweat: {
      on: state.sweat,
    },
    close: {
      left: true,
      right: true,
    },
    open: {
      left: true,
      right: true,
    },
    blink: {
      left: true,
      right: true,
    },
    set_left_size: {
      w: state.eyeL_w,
      h: state.eyeL_h,
    },
    set_right_size: {
      w: state.eyeR_w,
      h: state.eyeR_h,
    },
    set_left_position: {
      x: state.eyeL_x,
      y: state.eyeL_y,
    },
    set_right_position: {
      x: state.eyeR_x,
      y: state.eyeR_y,
    },
    set_mouth_space: {
      width: state.mouth_space_w,
      height: state.mouth_space_h,
    },
    set_nose_area: {
      width: state.nose_area_w,
      height: state.nose_area_h,
    },
  };

  return mapping[fnName]?.[param.name];
}

async function callFunction(name, args = [], kwargs = {}) {
  const response = await fetch('/api/call', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ name, args, kwargs }),
  });
  const data = await response.json();
  if (!data.ok) {
    throw new Error(data.error || 'call failed');
  }
  return data;
}

const KIOSK_LABELS = { roboteyes: 'Robot eyes', homeassistant: 'Home Assistant', off: 'Nothing (desktop)' };

async function kioskRequest(path, body) {
  const options = body === undefined
    ? {}
    : { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) };
  const response = await fetch(path, options);
  return response.json();
}

function makeKioskCard() {
  const card = document.createElement('div');
  card.className = 'control-card';

  const title = document.createElement('h4');
  title.textContent = 'kiosk display';
  card.appendChild(title);

  const desc = document.createElement('p');
  desc.textContent = 'Choose what the Pi screen shows in fullscreen. "Show now" switches immediately; "At startup" is saved and used at every boot/login.';
  card.appendChild(desc);

  const form = document.createElement('div');
  form.className = 'control-form';

  const nowInfo = document.createElement('div');
  nowInfo.className = 'hint';
  nowInfo.textContent = 'Screen now: ...';

  const showRow = document.createElement('div');
  showRow.className = 'inline-actions';
  for (const target of ['roboteyes', 'homeassistant', 'off']) {
    const btn = document.createElement('button');
    btn.type = 'button';
    if (target === 'off') btn.className = 'secondary';
    btn.textContent = target === 'off' ? 'Close kiosk' : `Show ${KIOSK_LABELS[target]}`;
    btn.addEventListener('click', async () => {
      setText(statusEl, 'switching screen...');
      const result = await kioskRequest('/api/kiosk/show', { target });
      apply(result);
      setText(statusEl, result.ok ? `screen: ${KIOSK_LABELS[result.current]}` : `kiosk error: ${result.error}`);
    });
    showRow.appendChild(btn);
  }

  const startupRow = document.createElement('div');
  startupRow.className = 'field-row';
  const startupLabel = document.createElement('label');
  startupLabel.textContent = 'At startup';
  const startupSelect = document.createElement('select');
  for (const target of ['roboteyes', 'homeassistant', 'off']) {
    const option = document.createElement('option');
    option.value = target;
    option.textContent = KIOSK_LABELS[target];
    startupSelect.appendChild(option);
  }
  startupRow.appendChild(startupLabel);
  startupRow.appendChild(startupSelect);

  const urlRow = document.createElement('div');
  urlRow.className = 'field-row';
  const urlLabel = document.createElement('label');
  urlLabel.textContent = 'Home Assistant URL';
  const urlInput = document.createElement('input');
  urlInput.type = 'url';
  urlInput.placeholder = 'http://127.0.0.1:8123/lovelace/0';
  urlRow.appendChild(urlLabel);
  urlRow.appendChild(urlInput);

  const saveRow = document.createElement('div');
  saveRow.className = 'inline-actions';
  const saveBtn = document.createElement('button');
  saveBtn.type = 'button';
  saveBtn.textContent = 'Save kiosk settings';
  saveRow.appendChild(saveBtn);

  const tip = document.createElement('div');
  tip.className = 'hint';
  tip.textContent = 'Home Assistant keeps its own browser profile: log in once on the Pi screen and it stays logged in. Tip: add ?kiosk to the URL if you use the kiosk-mode HACS card.';

  function apply(result) {
    if (!result) return;
    const current = result.current || 'off';
    nowInfo.textContent = `Screen now: ${KIOSK_LABELS[current] || current}` +
      (result.display_found === false ? ' · no desktop session found' : '') +
      (result.browser ? '' : ' · Chromium not installed');
    if (result.settings) {
      startupSelect.value = result.settings.startup;
      urlInput.value = result.settings.homeassistant_url;
    }
  }

  saveBtn.addEventListener('click', async () => {
    setText(statusEl, 'saving kiosk settings...');
    const result = await kioskRequest('/api/kiosk/settings', {
      startup: startupSelect.value,
      homeassistant_url: urlInput.value,
    });
    apply(result);
    setText(statusEl, result.ok ? 'kiosk settings saved' : `kiosk error: ${result.error}`);
  });

  form.appendChild(nowInfo);
  form.appendChild(showRow);
  form.appendChild(startupRow);
  form.appendChild(urlRow);
  form.appendChild(saveRow);
  form.appendChild(tip);
  card.appendChild(form);

  kioskRequest('/api/kiosk').then(apply).catch((error) => {
    console.error(error);
    nowInfo.textContent = 'Screen now: unknown (API error)';
  });
  return card;
}

function makeBackgroundConfigCard() {
  const card = document.createElement('div');
  card.className = 'control-card';

  const title = document.createElement('h4');
  title.textContent = 'background image';
  card.appendChild(title);

  const desc = document.createElement('p');
  desc.textContent = 'Send a PNG/WebP/JPG to replace /static/eva-background.png. PNG with transparency is recommended.';
  card.appendChild(desc);

  const form = document.createElement('div');
  form.className = 'control-form';

  const fileRow = document.createElement('div');
  fileRow.className = 'field-row';
  const fileLabel = document.createElement('label');
  fileLabel.textContent = 'Image file';
  const fileInput = document.createElement('input');
  fileInput.type = 'file';
  fileInput.accept = 'image/*';
  fileRow.appendChild(fileLabel);
  fileRow.appendChild(fileInput);

  const hint = document.createElement('div');
  hint.className = 'hint';
  hint.textContent = 'Tip: use a larger PNG if you want sharper results when the image is scaled down.';

  const actions = document.createElement('div');
  actions.className = 'inline-actions';
  const uploadBtn = document.createElement('button');
  uploadBtn.type = 'button';
  uploadBtn.textContent = 'Save as background';
  const refreshBtn = document.createElement('button');
  refreshBtn.type = 'button';
  refreshBtn.className = 'secondary';
  refreshBtn.textContent = 'Reload current background';
  actions.appendChild(uploadBtn);
  actions.appendChild(refreshBtn);

  const info = document.createElement('div');
  info.className = 'hint';
  info.textContent = 'Current file: /static/eva-background.png';

  const readAsDataUrl = (file) => new Promise((resolve, reject) => {
    const reader = new FileReader();
    reader.onload = () => resolve(String(reader.result || ''));
    reader.onerror = () => reject(new Error('Could not read file'));
    reader.readAsDataURL(file);
  });

  uploadBtn.addEventListener('click', async () => {
    const file = fileInput.files && fileInput.files[0];
    if (!file) {
      setText(statusEl, 'select an image first');
      return;
    }
    try {
      setText(statusEl, 'uploading background...');
      const dataUrl = await readAsDataUrl(file);
      const response = await fetch('/api/background', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ dataUrl }),
      });
      const result = await response.json();
      if (!result.ok) {
        throw new Error(result.error || 'background upload failed');
      }
      setText(statusEl, 'background saved');
      info.textContent = `Current file: ${result.path} · ${result.size[0]}x${result.size[1]}`;
      loadBackgroundImage();
    } catch (error) {
      console.error(error);
      setText(statusEl, 'error');
    }
  });

  refreshBtn.addEventListener('click', () => {
    loadBackgroundImage();
    setText(statusEl, 'background reloaded');
  });

  form.appendChild(fileRow);
  form.appendChild(hint);
  form.appendChild(actions);
  form.appendChild(info);
  card.appendChild(form);
  return card;
}

function makeControlCard(fn, state) {
  const card = document.createElement('div');
  card.className = 'control-card';

  const title = document.createElement('h4');
  title.textContent = fn.label || fn.name;
  card.appendChild(title);

  if (fn.description) {
    const desc = document.createElement('p');
    desc.textContent = fn.description;
    card.appendChild(desc);
  }

  const form = document.createElement('form');
  form.className = 'control-form';

  const fields = [];
  for (const param of fn.params || []) {
    const field = renderField(param, currentValueForField(fn.name, param, state));
    fields.push(field);
    form.appendChild(field.wrapper);
  }

  const submit = document.createElement('button');
  submit.type = 'submit';
  submit.textContent = fn.params && fn.params.length ? 'Run' : 'Trigger';
  form.appendChild(submit);

  form.addEventListener('submit', async (event) => {
    event.preventDefault();
    const args = fields.map((field) => field.getValue());
    try {
      await callFunction(fn.name, args);
    } catch (error) {
      console.error(error);
      setText(statusEl, 'error');
    }
  });

  card.appendChild(form);
  return card;
}

function renderControls(meta) {
  if (!controlsEl) return;
  controlsEl.innerHTML = '';
  const state = meta.state || {};
  const groups = new Map();
  for (const fn of meta.functions) {
    const group = fn.group || 'misc';
    if (!groups.has(group)) {
      groups.set(group, []);
    }
    groups.get(group).push(fn);
  }

  if (location.pathname === '/config') {
    controlsEl.appendChild(makeKioskCard());
    controlsEl.appendChild(makeBackgroundConfigCard());
  }

  for (const [group, functions] of groups.entries()) {
    const groupCard = document.createElement('div');
    groupCard.className = 'control-card';
    const title = document.createElement('h4');
    title.textContent = group;
    groupCard.appendChild(title);

    const actions = document.createElement('div');
    actions.className = 'inline-actions';
    for (const fn of functions) {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.textContent = fn.label || fn.name;
      btn.addEventListener('click', async () => {
        try {
          const args = (fn.params || []).map((param) => currentValueForField(fn.name, param, state) ?? param.default);
          await callFunction(fn.name, args);
        } catch (error) {
          console.error(error);
          setText(statusEl, 'error');
        }
      });
      actions.appendChild(btn);
    }
    groupCard.appendChild(actions);
    controlsEl.appendChild(groupCard);
  }

  const fullListCard = document.createElement('div');
  fullListCard.className = 'control-card';
  const title = document.createElement('h4');
  title.textContent = 'all functions';
  fullListCard.appendChild(title);

  for (const fn of meta.functions) {
    fullListCard.appendChild(makeControlCard(fn, state));
  }

  controlsEl.appendChild(fullListCard);
}

async function loadMeta() {
  if (!controlsEl && !stateEl && !modeEl && !statusEl) return;
  const response = await fetch('/api/functions');
  const meta = await response.json();
  if (meta.state) {
    updateStatePanel(meta.state);
    draw(meta.state);
  }
  renderControls(meta);
}

function connect() {
  const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
  const ws = new WebSocket(`${proto}//${location.host}/ws`);

  ws.onopen = () => setText(statusEl, 'connected');
  ws.onclose = () => {
    setText(statusEl, 'reconnecting...');
    setTimeout(connect, 1000);
  };
  ws.onerror = () => setText(statusEl, 'error');
  ws.onmessage = (event) => {
    const state = JSON.parse(event.data);
    updateStatePanel(state);
    draw(state);
  };
}

loadMeta().catch((error) => {
  console.error(error);
  setText(statusEl, 'metadata error');
});
connect();
