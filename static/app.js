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

function draw(state) {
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

  ctx.restore();
}

function updateStatePanel(state) {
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

function makeControlCard(fn) {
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
    const field = renderField(param);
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
  const groups = new Map();
  for (const fn of meta.functions) {
    const group = fn.group || 'misc';
    if (!groups.has(group)) {
      groups.set(group, []);
    }
    groups.get(group).push(fn);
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
          const args = (fn.params || []).map((param) => param.default);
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
    fullListCard.appendChild(makeControlCard(fn));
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
