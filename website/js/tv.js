/* Branch TV display.
   - Reads the same localStorage state as the desk dashboard.
   - Shows the three counters and the waiting queue on a large screen.
   - Announces every newly called token with a chime and speech. */

(() => {
  'use strict';

  const store = window.SBStore;
  const sound = window.SBSound;

  const els = {
    servingGrid: document.getElementById('servingGrid'),
    openCounters: document.getElementById('openCounters'),
    nextList: document.getElementById('nextList'),
    waitingCount: document.getElementById('waitingCount'),
    priorityCount: document.getElementById('priorityCount'),
    avgService: document.getElementById('avgService'),
    tvDate: document.getElementById('tvDate'),
    tvTime: document.getElementById('tvTime'),
    lastUpdate: document.getElementById('lastUpdate'),
    soundBtn: document.getElementById('soundBtn'),
    testBtn: document.getElementById('testBtn'),
    fullscreenBtn: document.getElementById('fullscreenBtn'),
    overlay: document.getElementById('callOverlay'),
    callToken: document.getElementById('callToken'),
    callCounter: document.getElementById('callCounter'),
    callCustomer: document.getElementById('callCustomer'),
    callService: document.getElementById('callService'),
    soundGate: document.getElementById('soundGate'),
    enableSoundBtn: document.getElementById('enableSoundBtn'),
    silentBtn: document.getElementById('silentBtn')
  };

  const GATE_KEY = 'smartbank.tvgate.v1';
  const MINUTE = 60 * 1000;

  const timeFormatter = new Intl.DateTimeFormat(undefined, {
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit'
  });
  const dateFormatter = new Intl.DateTimeFormat(undefined, {
    weekday: 'short',
    day: '2-digit',
    month: 'short',
    year: 'numeric'
  });

  const announced = new Map();
  let firstLoad = true;
  let lastSignature = '';
  let lastChangeAt = Date.now();
  let flashTokenId = null;
  let overlayTimer = null;

  /* ------------------------------ helpers ------------------------------- */

  function escapeHtml(value) {
    return String(value).replace(/[&<>"']/g, (character) => ({
      '&': '&amp;',
      '<': '&lt;',
      '>': '&gt;',
      '"': '&quot;',
      "'": '&#39;'
    }[character]));
  }

  function tokenLabel(number) {
    return 'T-' + String(number).padStart(3, '0');
  }

  function formatDuration(milliseconds) {
    const total = Math.max(0, Math.floor(milliseconds / 1000));
    const hours = Math.floor(total / 3600);
    const minutes = Math.floor((total % 3600) / 60);
    const seconds = total % 60;

    if (hours > 0) {
      return hours + ':' + String(minutes).padStart(2, '0') + ':' +
        String(seconds).padStart(2, '0');
    }
    if (minutes > 0) {
      return String(minutes).padStart(2, '0') + ':' +
        String(seconds).padStart(2, '0');
    }
    return seconds + 's';
  }

  function average(values) {
    if (!values.length) {
      return 0;
    }
    return values.reduce((sum, value) => sum + value, 0) / values.length;
  }

  function waitingTokens(state) {
    return state.tokens
      .filter((token) => token.status === 'waiting')
      .sort((a, b) => {
        const priorityDifference = Number(b.priority) - Number(a.priority);
        return priorityDifference !== 0 ? priorityDifference : a.issuedAt - b.issuedAt;
      });
  }

  /* ------------------------------ rendering ----------------------------- */

  function renderServing(state) {
    const open = state.counters.filter((counter) => counter.currentId).length;
    els.openCounters.textContent =
      open + ' of ' + state.counters.length + ' counters open';

    els.servingGrid.innerHTML = state.counters.map((counter) => {
      const token = state.tokens.find((item) =>
        item.id === counter.currentId && item.status === 'serving');

      if (!token) {
        return '' +
          '<article class="tv-counter idle" data-counter="' + counter.id + '">' +
            '<div class="tv-counter-id">' +
              '<span>Counter</span>' +
              '<strong>' + counter.id + '</strong>' +
              '<span class="tv-since">Free</span>' +
            '</div>' +
            '<div class="tv-token">—</div>' +
            '<div class="tv-person">' +
              '<strong>Counter available</strong>' +
              '<span>Waiting for the next token</span>' +
            '</div>' +
          '</article>';
      }

      return '' +
        '<article class="tv-counter busy" data-token="' + escapeHtml(token.id) +
          '" data-counter="' + counter.id + '">' +
          '<div class="tv-counter-id">' +
            '<span>Counter</span>' +
            '<strong>' + counter.id + '</strong>' +
            '<span class="tv-since" data-since="' + token.calledAt + '">' +
              formatDuration(Date.now() - token.calledAt) + '</span>' +
          '</div>' +
          '<div class="tv-token">' + tokenLabel(token.number) + '</div>' +
          '<div class="tv-person">' +
            '<strong>' + escapeHtml(token.name) + '</strong>' +
            '<span>' + escapeHtml(token.service) + '</span>' +
            (token.priority ? '<span class="tv-priority">Priority</span>' : '') +
          '</div>' +
        '</article>';
    }).join('');

    if (flashTokenId) {
      const card = els.servingGrid.querySelector('[data-token="' +
        flashTokenId.replace(/"/g, '\\"') + '"]');
      if (card) {
        card.classList.add('flash');
      }
    }
  }

  function renderNext(state) {
    const waiting = waitingTokens(state);
    const priorityWaiting = waiting.filter((token) => token.priority).length;

    els.waitingCount.textContent = waiting.length + ' waiting';
    els.priorityCount.textContent = String(priorityWaiting);

    const served = state.tokens.filter((token) => token.status === 'served');
    const durations = served
      .filter((token) => token.calledAt && token.servedAt)
      .map((token) => token.servedAt - token.calledAt);
    els.avgService.textContent = durations.length
      ? formatDuration(average(durations))
      : '--';

    if (!waiting.length) {
      els.nextList.innerHTML =
        '<div class="tv-next-empty">All caught up.<br>No customers are waiting right now.</div>';
      return;
    }

    els.nextList.innerHTML = waiting.slice(0, 7).map((token) => {
      return '' +
        '<div class="tv-next-row' + (token.priority ? ' priority' : '') + '">' +
          '<span class="tv-next-token">' + tokenLabel(token.number) + '</span>' +
          '<span class="tv-next-meta">' +
            '<strong>' + escapeHtml(token.name) + '</strong>' +
            '<span>' + escapeHtml(token.service) +
              (token.priority ? ' · Priority lane' : '') + '</span>' +
          '</span>' +
          '<span class="tv-next-wait" data-since="' + token.issuedAt + '">' +
            formatDuration(Date.now() - token.issuedAt) + '</span>' +
        '</div>';
    }).join('');
  }

  function render(state) {
    renderServing(state);
    renderNext(state);
  }

  /* ---------------------------- announcements --------------------------- */

  function showCall(token, counterId) {
    els.callToken.textContent = tokenLabel(token.number);
    els.callCounter.textContent = 'COUNTER ' + counterId;
    els.callCustomer.textContent = token.name;
    els.callService.textContent = token.service +
      (token.priority ? ' · Priority customer' : '');

    els.overlay.classList.add('show');
    els.overlay.setAttribute('aria-hidden', 'false');

    clearTimeout(overlayTimer);
    overlayTimer = setTimeout(() => {
      els.overlay.classList.remove('show');
      els.overlay.setAttribute('aria-hidden', 'true');
    }, 8000);
  }

  function handleNewCall(token, counterId) {
    flashTokenId = token.id;
    showCall(token, counterId);
    if (sound) {
      sound.announceCall(token.number, counterId);
    }

    setTimeout(() => {
      if (flashTokenId === token.id) {
        flashTokenId = null;
      }
    }, 7000);

    lastChangeAt = Date.now();
  }

  function detectCalls(state) {
    const now = Date.now();

    state.tokens.forEach((token) => {
      if (token.status !== 'serving' || !token.calledAt) {
        return;
      }
      const known = announced.get(token.id);
      if (known === token.calledAt) {
        return;
      }
      announced.set(token.id, token.calledAt);

      /* Ignore tokens that were already being served before this screen
         opened (or a freshly generated demo seed). */
      if (firstLoad || now - token.calledAt > MINUTE) {
        return;
      }
      handleNewCall(token, token.counterId);
    });
  }

  /* -------------------------------- sync -------------------------------- */

  function sync() {
    const state = store.loadState();
    const signature = JSON.stringify(state.tokens.map((token) => [
      token.id, token.status, token.calledAt, token.counterId, token.servedAt
    ])) + '|' + JSON.stringify(state.counters);

    detectCalls(state);

    if (signature !== lastSignature) {
      lastSignature = signature;
      lastChangeAt = Date.now();
      render(state);
      tick();
      updateLastUpdate();
    }

    firstLoad = false;
  }

  function updateLastUpdate() {
    const seconds = Math.max(0, Math.round((Date.now() - lastChangeAt) / 1000));
    els.lastUpdate.textContent = seconds < 3
      ? 'Updated just now'
      : 'Updated ' + formatDuration(seconds * 1000) + ' ago';
  }

  function tick() {
    const now = Date.now();
    els.tvDate.textContent = dateFormatter.format(new Date(now));
    els.tvTime.textContent = timeFormatter.format(new Date(now));

    document.querySelectorAll('[data-since]').forEach((element) => {
      const since = Number(element.dataset.since);
      if (Number.isFinite(since)) {
        element.textContent = formatDuration(now - since);
      }
    });

    updateLastUpdate();
  }

  /* ------------------------------- controls ----------------------------- */

  function updateSoundButton() {
    const enabled = sound ? sound.enabled : false;
    els.soundBtn.textContent = 'Sound: ' + (enabled ? 'On' : 'Off');
    els.soundBtn.setAttribute('aria-pressed', enabled ? 'true' : 'false');
    els.soundBtn.classList.toggle('off', !enabled);
  }

  function dismissGate() {
    els.soundGate.classList.add('hidden');
    try {
      localStorage.setItem(GATE_KEY, 'seen');
    } catch (error) {
      /* ignore */
    }
  }

  function openGateIfNeeded() {
    let seen = false;
    try {
      seen = localStorage.getItem(GATE_KEY) === 'seen';
    } catch (error) {
      seen = false;
    }
    if (seen) {
      els.soundGate.classList.add('hidden');
      return;
    }
    els.soundGate.classList.remove('hidden');
    /* Never block the wall display: fall back to silent after 25 seconds. */
    setTimeout(() => {
      if (!els.soundGate.classList.contains('hidden')) {
        if (sound) {
          sound.setEnabled(false);
        }
        updateSoundButton();
        dismissGate();
      }
    }, 25000);
  }

  els.soundBtn.addEventListener('click', () => {
    if (!sound) {
      return;
    }
    const next = !sound.enabled;
    sound.setEnabled(next);
    if (next) {
      sound.test();
    }
    updateSoundButton();
  });

  els.testBtn.addEventListener('click', () => {
    if (!sound) {
      return;
    }
    sound.test();
    updateSoundButton();
  });

  els.fullscreenBtn.addEventListener('click', () => {
    const root = document.documentElement;
    if (document.fullscreenElement) {
      document.exitFullscreen().catch(() => {});
      return;
    }
    if (root.requestFullscreen) {
      root.requestFullscreen().catch(() => {});
    }
  });

  els.enableSoundBtn.addEventListener('click', () => {
    if (sound) {
      sound.setEnabled(true);
      sound.unlock();
      sound.test();
    }
    updateSoundButton();
    dismissGate();
  });

  els.silentBtn.addEventListener('click', () => {
    if (sound) {
      sound.setEnabled(false);
    }
    updateSoundButton();
    dismissGate();
  });

  /* -------------------------------- start ------------------------------- */

  const tickerTrack = document.querySelector('.ticker-track');
  if (tickerTrack) {
    tickerTrack.innerHTML += tickerTrack.innerHTML;
  }

  updateSoundButton();
  openGateIfNeeded();
  sync();
  setInterval(sync, 1000);
  setInterval(tick, 1000);

  window.addEventListener('storage', (event) => {
    if (event.key === store.KEY) {
      sync();
    }
  });

  document.addEventListener('visibilitychange', () => {
    if (!document.hidden) {
      sync();
    }
  });
})();
